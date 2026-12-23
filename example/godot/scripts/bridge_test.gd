extends Node
## Test fixture for the JavaScript bridge. Every member is deterministic, and [method reset] restores the defaults.

signal ping(message: String, seq: int)
signal stats_updated(fps: float, nodes: int)
## Emitted by [method emit_value] with its argument.
signal value_emitted(value: Variant)
## Emitted by [method spawn_child] and [method clear_children] with the new count.
signal children_changed(count: int)

const BUFFER_BYTE_RANGE := 256
const MAX_BUFFER_SIZE := 64 * 1024 * 1024
const READOUT_INTERVAL := 0.2
const PROPERTY_NAMES: Array[String] = [
	"int_value",
	"float_value",
	"bool_value",
	"string_value",
	"vector2_value",
	"vector3_value",
	"color_value",
	"bytes_value",
	"array_value",
	"dictionary_value",
]

var int_value: int = 0
var float_value: float = 0.0
var bool_value: bool = false
var string_value: String = ""
var vector2_value: Vector2 = Vector2.ZERO
var vector3_value: Vector3 = Vector3.ZERO
var color_value: Color = Color.WHITE
var bytes_value: PackedByteArray = PackedByteArray()
var array_value: Array = []
var dictionary_value: Dictionary = {}

## The seconds between [signal stats_updated] emissions, at least 0.05.
var stats_interval: float = 1.0:
	set(value):
		stats_interval = maxf(value, 0.05)
		if is_node_ready():
			_stats_timer.start(stats_interval)

## The [code]seq[/code] of the last [signal ping]. Read-only.
var ping_count: int:
	get:
		return _ping_count

var _ping_count: int = 0
var _last_event: String = "none"
var _readout_elapsed: float = READOUT_INTERVAL

@onready var _spawned: Node = $Spawned
@onready var _stats_timer: Timer = $StatsTimer
@onready var _readout: Label = $Overlay/Readout


func _ready() -> void:
	reset()
	_stats_timer.timeout.connect(_on_stats_timer_timeout)


func _process(delta: float) -> void:
	_readout_elapsed += delta
	if _readout_elapsed >= READOUT_INTERVAL:
		_readout_elapsed = 0.0
		_update_readout()


## Restores every property, removes spawned children and restarts the ping sequence at 1.
func reset() -> void:
	int_value = 42
	float_value = 1.5
	bool_value = true
	string_value = "Hello from Godot"
	vector2_value = Vector2(3, 4)
	vector3_value = Vector3(1, 2, 3)
	color_value = Color(0.25, 0.5, 0.75, 1.0)
	bytes_value = PackedByteArray([0, 1, 2, 253, 254, 255])
	array_value = [1, "two", 3.5, true, null]
	dictionary_value = {"name": "Godot", "major": 4, "tags": ["engine", "2d", "3d"], "nested": {"ok": true}}
	stats_interval = 1.0
	_ping_count = 0
	_last_event = "none"
	clear_children()


## Returns [param value] unchanged.
func echo_value(value: Variant) -> Variant:
	return value


## Returns Godot's name of the type [param value] arrived as, such as "Vector2".
func get_type_name(value: Variant) -> String:
	return type_string(typeof(value))


## Returns a fixed value of a Variant type, or null with an error for an unknown name.
func make_value(type_name: String) -> Variant:
	match type_name:
		"Nil":
			return null
		"bool":
			return true
		"int":
			return 42
		"float":
			return 1.5
		"String":
			return "text"
		"Vector2":
			return Vector2(1.5, 2.5)
		"Vector2i":
			return Vector2i(1, 2)
		"Rect2":
			return Rect2(1, 2, 3, 4)
		"Rect2i":
			return Rect2i(1, 2, 3, 4)
		"Vector3":
			return Vector3(1.5, 2.5, 3.5)
		"Vector3i":
			return Vector3i(1, 2, 3)
		"Transform2D":
			return Transform2D(Vector2(1, 2), Vector2(3, 4), Vector2(5, 6))
		"Vector4":
			return Vector4(1.5, 2.5, 3.5, 4.5)
		"Vector4i":
			return Vector4i(1, 2, 3, 4)
		"Plane":
			return Plane(Vector3.UP, 2.0)
		"Quaternion":
			return Quaternion(0.0, 0.0, 0.0, 1.0)
		"AABB":
			return AABB(Vector3(1, 2, 3), Vector3(4, 5, 6))
		"Basis":
			return Basis(Vector3(1, 2, 3), Vector3(4, 5, 6), Vector3(7, 8, 10))
		"Transform3D":
			return Transform3D(Basis.IDENTITY, Vector3(1, 2, 3))
		"Projection":
			return Projection(Vector4(1, 2, 3, 4), Vector4(5, 6, 7, 8), Vector4(9, 10, 11, 12), Vector4(13, 14, 15, 16))
		"Color":
			return Color(0.25, 0.5, 0.75, 1.0)
		"StringName":
			return &"name"
		"NodePath":
			return NodePath("Spawned")
		"RID":
			return _readout.get_canvas_item()
		"Object":
			return self
		"Callable":
			return add_numbers
		"Signal":
			return ping
		"Dictionary":
			return {"key": "value"}
		"Array":
			return [1, 2, 3]
		"PackedByteArray":
			return PackedByteArray([1, 2, 3])
		"PackedInt32Array":
			return PackedInt32Array([1, -2, 3])
		"PackedInt64Array":
			return PackedInt64Array([1, -2, 3])
		"PackedFloat32Array":
			return PackedFloat32Array([0.5, 1.5])
		"PackedFloat64Array":
			return PackedFloat64Array([0.5, 1.5])
		"PackedStringArray":
			return PackedStringArray(["a", "b"])
		"PackedVector2Array":
			return PackedVector2Array([Vector2(1, 2), Vector2(3, 4)])
		"PackedVector3Array":
			return PackedVector3Array([Vector3(1, 2, 3), Vector3(4, 5, 6)])
		"PackedColorArray":
			return PackedColorArray([Color(1, 0, 0, 1), Color(0, 1, 0, 1)])
		"PackedVector4Array":
			return PackedVector4Array([Vector4(1, 2, 3, 4), Vector4(5, 6, 7, 8)])
	push_error("Unknown type '%s'." % type_name)
	return null


## Returns the values of all ten test properties by name.
func get_snapshot() -> Dictionary:
	var snapshot := {}
	for property: String in PROPERTY_NAMES:
		snapshot[property] = get(property)
	return snapshot


func add_numbers(a: float, b: float) -> float:
	return a + b


func compute_distance(a: Vector2, b: Vector2) -> float:
	return a.distance_to(b)


## Returns [param size] bytes, where each byte is its index modulo 256.
func fill_buffer(size: int) -> PackedByteArray:
	var buffer := PackedByteArray()
	if size < 0 or size > MAX_BUFFER_SIZE:
		push_error("The size must be from 0 to %d, got %d." % [MAX_BUFFER_SIZE, size])
		return buffer
	# Doubling an array is much faster than writing every byte from GDScript.
	for index: int in mini(size, BUFFER_BYTE_RANGE):
		buffer.append(index)
	while buffer.size() < size:
		buffer.append_array(buffer.slice(0, mini(buffer.size(), size - buffer.size())))
	return buffer


## Returns [code]fill_buffer(256)[/code]. Has no parameters, for [code]getPackedByteArray[/code].
func get_test_buffer() -> PackedByteArray:
	return fill_buffer(BUFFER_BYTE_RANGE)


## Returns the sum of all bytes. Runs a script loop, so its time grows with the size.
func sum_buffer(buf: PackedByteArray) -> int:
	var sum := 0
	for byte: int in buf:
		sum += byte
	return sum


## Adds an empty node to [code]Spawned[/code] and returns it. Godot adds a number to a name that is taken.
func spawn_child(child_name: String) -> Node:
	var child := Node.new()
	if not child_name.is_empty():
		child.name = child_name
	_spawned.add_child(child, true)
	children_changed.emit(_spawned.get_child_count())
	return child


## Frees every spawned node immediately, which makes JavaScript references to them invalid.
func clear_children() -> void:
	if _spawned.get_child_count() == 0:
		return
	for child: Node in _spawned.get_children():
		_spawned.remove_child(child)
		child.free()
	children_changed.emit(0)


func get_child_names() -> Array[String]:
	var names: Array[String] = []
	for child: Node in _spawned.get_children():
		names.append(String(child.name))
	return names


## Emits [signal ping] before returning. The sequence starts at 1.
func trigger_signal(payload: String) -> void:
	_ping_count += 1
	_last_event = "ping(%s, %d)" % [payload, _ping_count]
	ping.emit(payload, _ping_count)


## Emits [signal ping] after [param seconds] of game time.
func trigger_signal_later(payload: String, seconds: float) -> void:
	get_tree().create_timer(maxf(seconds, 0.0)).timeout.connect(trigger_signal.bind(payload))


## Emits [signal value_emitted] before returning.
func emit_value(value: Variant) -> void:
	_last_event = "value_emitted(%s)" % get_type_name(value)
	value_emitted.emit(value)


## Calls [param callable] with [param arguments] and returns its result.
func invoke_callable(callable: Callable, arguments: Array) -> Variant:
	if not callable.is_valid():
		push_error("The callable is not valid.")
		return null
	return callable.callv(arguments)


## Logs a message with a severity of "info", "warning" or "error".
func log_message(severity: String, message: String) -> void:
	match severity:
		"info":
			print(message)
		"warning":
			push_warning(message)
		"error":
			push_error(message)
		_:
			push_error("Unknown severity '%s'. Expected info, warning or error." % severity)


func _on_stats_timer_timeout() -> void:
	stats_updated.emit(Engine.get_frames_per_second(), get_tree().get_node_count())


func _update_readout() -> void:
	var lines: Array[String] = ["JS <-> Godot bridge", ""]
	for property: String in PROPERTY_NAMES:
		if property == "bytes_value":
			lines.append("bytes_value: %d bytes" % bytes_value.size())
		else:
			lines.append("%s: %s" % [property, str(get(property)).left(120)])
	lines.append("")
	lines.append("children: %d" % _spawned.get_child_count())
	lines.append("last event: %s" % _last_event.left(120))
	_readout.text = "\n".join(lines)
