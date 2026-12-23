extends Node2D
## Stress test with a configurable number of moving entities.
##
## Modes: "nodes" moves one node per entity from GDScript, "physics" simulates one rigid body per entity, and
## "multimesh" draws every entity in one draw call.

signal entity_count_changed(count: int)
signal perf_updated(fps: float, process_ms: float, physics_ms: float, entities: int)

const MODE_NODES := "nodes"
const MODE_PHYSICS := "physics"
const MODE_MULTIMESH := "multimesh"
## The highest entity count of each mode.
const LIMITS: Dictionary[String, int] = {
	MODE_NODES: 10000,
	MODE_PHYSICS: 3000,
	MODE_MULTIMESH: 50000,
}
const DEFAULT_COUNT := 200
const MULTIMESH_FLOATS := 12
const FLOOR_HEIGHT := 104.0

## The kind of entity. Changing it recreates the entities, clamped to the new mode's limit.
var mode: String = MODE_NODES:
	set(value):
		if not LIMITS.has(value):
			push_error("Unknown mode '%s'. Expected one of %s." % [value, LIMITS.keys()])
			return
		if value == mode:
			return
		var count := entity_count
		if is_node_ready():
			set_entity_count(0)
		mode = value
		if is_node_ready():
			set_entity_count(count)

## The size of new entities, from 2 to 64. Existing entities keep their size until the mode or count is reset.
var entity_size: float = 10.0:
	set(value):
		entity_size = clampf(value, 2.0, 64.0)

## The speed of new entities, in units per second.
var entity_speed: float = 140.0

## How many entities exist. Setting it is the same as [method set_entity_count].
var entity_count: int:
	set(value):
		set_entity_count(value)
	get:
		return _velocities.size()

var _area: Vector2 = Vector2.ONE
var _positions: PackedVector2Array = PackedVector2Array()
var _velocities: PackedVector2Array = PackedVector2Array()
var _instance_buffer: PackedFloat32Array = PackedFloat32Array()
var _nodes: Array[Node2D] = []
var _mesh: QuadMesh = QuadMesh.new()
var _physics_material: PhysicsMaterial = PhysicsMaterial.new()

@onready var _entities: Node2D = $Entities
@onready var _instances: MultiMeshInstance2D = $Instances
@onready var _stats_timer: Timer = $StatsTimer


func _ready() -> void:
	_mesh.size = Vector2.ONE
	_physics_material.bounce = 0.9
	_physics_material.friction = 0.1
	var multimesh := MultiMesh.new()
	multimesh.transform_format = MultiMesh.TRANSFORM_2D
	multimesh.use_colors = true
	multimesh.mesh = _mesh
	_instances.multimesh = multimesh
	_stats_timer.timeout.connect(_on_stats_timer_timeout)
	get_viewport().size_changed.connect(_layout)
	_layout()
	set_entity_count(DEFAULT_COUNT)


## Adds or removes entities and returns the new count, clamped to [method get_entity_limit].
func set_entity_count(n: int) -> int:
	var count := clampi(n, 0, get_entity_limit())
	var previous := _velocities.size()
	if count == previous:
		return count
	_positions.resize(count)
	_velocities.resize(count)
	for index: int in range(previous, count):
		_positions[index] = Vector2(randf() * _area.x, randf() * _area.y)
		_velocities[index] = Vector2.from_angle(randf() * TAU) * entity_speed * randf_range(0.5, 1.0)
	if mode == MODE_MULTIMESH:
		_resize_multimesh(previous, count)
	else:
		_resize_nodes(count)
	entity_count_changed.emit(count)
	return count


func get_entity_count() -> int:
	return _velocities.size()


## Returns the highest entity count of the current mode.
func get_entity_limit() -> int:
	return LIMITS[mode]


## Returns the modes [member mode] accepts.
func get_modes() -> Array[String]:
	return LIMITS.keys()


## Returns the latest performance figures. Times are in milliseconds and memory is in bytes.
func get_stats() -> Dictionary:
	return {
		"mode": mode,
		"entities": _velocities.size(),
		"fps": Performance.get_monitor(Performance.TIME_FPS),
		"process_ms": Performance.get_monitor(Performance.TIME_PROCESS) * 1000.0,
		"physics_ms": Performance.get_monitor(Performance.TIME_PHYSICS_PROCESS) * 1000.0,
		"nodes": int(Performance.get_monitor(Performance.OBJECT_NODE_COUNT)),
		"objects": int(Performance.get_monitor(Performance.OBJECT_COUNT)),
		"draw_calls": int(Performance.get_monitor(Performance.RENDER_TOTAL_DRAW_CALLS_IN_FRAME)),
		"active_bodies": int(Performance.get_monitor(Performance.PHYSICS_2D_ACTIVE_OBJECTS)),
		"static_memory": int(Performance.get_monitor(Performance.MEMORY_STATIC)),
		"video_memory": int(Performance.get_monitor(Performance.RENDER_VIDEO_MEM_USED)),
	}


func _process(delta: float) -> void:
	if mode == MODE_PHYSICS:
		return
	for index: int in _velocities.size():
		var next: Vector2 = _positions[index] + _velocities[index] * delta
		if next.x < 0.0 or next.x > _area.x:
			_velocities[index].x = -_velocities[index].x
			next.x = clampf(next.x, 0.0, _area.x)
		if next.y < 0.0 or next.y > _area.y:
			_velocities[index].y = -_velocities[index].y
			next.y = clampf(next.y, 0.0, _area.y)
		_positions[index] = next
	if mode == MODE_NODES:
		for index: int in _nodes.size():
			_nodes[index].position = _positions[index]
	elif not _instance_buffer.is_empty():
		for index: int in _positions.size():
			_instance_buffer[index * MULTIMESH_FLOATS + 3] = _positions[index].x
			_instance_buffer[index * MULTIMESH_FLOATS + 7] = _positions[index].y
		_instances.multimesh.buffer = _instance_buffer


func _resize_nodes(count: int) -> void:
	while _nodes.size() > count:
		var node: Node2D = _nodes.pop_back()
		node.queue_free()
	for index: int in range(_nodes.size(), count):
		var node: Node2D = _create_body(index) if mode == MODE_PHYSICS else _create_quad(index)
		node.position = _positions[index]
		_entities.add_child(node)
		_nodes.append(node)


func _resize_multimesh(previous: int, count: int) -> void:
	# Each instance is two rows of a 2D transform, padded to four floats, and a color.
	_instance_buffer.resize(count * MULTIMESH_FLOATS)
	for index: int in range(previous, count):
		var offset := index * MULTIMESH_FLOATS
		var color := _get_color(index)
		_instance_buffer[offset] = entity_size
		_instance_buffer[offset + 3] = _positions[index].x
		_instance_buffer[offset + 5] = entity_size
		_instance_buffer[offset + 7] = _positions[index].y
		_instance_buffer[offset + 8] = color.r
		_instance_buffer[offset + 9] = color.g
		_instance_buffer[offset + 10] = color.b
		_instance_buffer[offset + 11] = color.a
	_instances.multimesh.instance_count = count
	if count > 0:
		_instances.multimesh.buffer = _instance_buffer


func _create_quad(index: int) -> MeshInstance2D:
	var quad := MeshInstance2D.new()
	quad.mesh = _mesh
	quad.scale = Vector2.ONE * entity_size
	quad.self_modulate = _get_color(index)
	return quad


func _create_body(index: int) -> RigidBody2D:
	var body := RigidBody2D.new()
	var collision := CollisionShape2D.new()
	var rectangle := RectangleShape2D.new()
	rectangle.size = Vector2.ONE * entity_size
	collision.shape = rectangle
	body.physics_material_override = _physics_material
	body.linear_velocity = _velocities[index]
	body.add_child(collision)
	body.add_child(_create_quad(index))
	return body


func _get_color(index: int) -> Color:
	return Color.from_hsv(fmod(index * 0.618034, 1.0), 0.65, 1.0)


func _layout() -> void:
	_area = get_viewport_rect().size - Vector2(0.0, FLOOR_HEIGHT)
	($Walls/Floor as CollisionShape2D).position = Vector2(0.0, _area.y)
	($Walls/Right as CollisionShape2D).position = Vector2(_area.x, 0.0)


func _on_stats_timer_timeout() -> void:
	perf_updated.emit(
		Performance.get_monitor(Performance.TIME_FPS),
		Performance.get_monitor(Performance.TIME_PROCESS) * 1000.0,
		Performance.get_monitor(Performance.TIME_PHYSICS_PROCESS) * 1000.0,
		_velocities.size()
	)
