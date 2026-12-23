extends Node2D
## Touch-driven 2D physics sandbox.
##
## Touching empty space spawns a body, dragging pushes the touched body, and every body that reaches the
## goal scores once. Positions are in this node's coordinates, from (0, 0) to [method get_playfield_size].

signal body_spawned(count: int, position: Vector2)
signal score_changed(score: int)
signal bodies_cleared

const SandboxBody := preload("res://scripts/sandbox_body.gd")
const SandboxPlayer := preload("res://scripts/sandbox_player.gd")

const SHAPE_RANDOM := "random"
const SHAPES: Array[String] = [SandboxBody.SHAPE_BALL, SandboxBody.SHAPE_BOX, SHAPE_RANDOM]
const PALETTE: Array[Color] = [
	Color(0.98, 0.42, 0.42),
	Color(1.0, 0.72, 0.3),
	Color(0.42, 0.85, 0.55),
	Color(0.4, 0.62, 1.0),
	Color(0.76, 0.5, 0.98),
]
const WALL_THICKNESS := 8.0
const FLOOR_HEIGHT := 104.0
const GRID_SIZE := 39.0
const DRAG_IMPULSE := 9.0
const FIRE_IMPULSE := 900.0
const BLIP_MIX_RATE := 22050

## The shape of new bodies: "ball", "box" or "random".
var spawn_shape: String = SHAPE_RANDOM:
	set(value):
		if value not in SHAPES:
			push_error("Unknown shape '%s'. Expected one of %s." % [value, SHAPES])
			return
		spawn_shape = value

## The radius of new balls and half the side of new boxes, from 6 to 80.
var spawn_radius: float = 22.0:
	set(value):
		spawn_radius = clampf(value, 6.0, 80.0)

## The bounciness of every body, from 0 to 1.
var bounce: float = 0.55:
	set(value):
		bounce = clampf(value, 0.0, 1.0)
		_material.bounce = bounce

## Multiplies the project's gravity for every body and the player. Negative values pull upwards.
var gravity_scale: float = 1.0:
	set(value):
		gravity_scale = value
		if is_node_ready():
			_apply_gravity()

## The oldest bodies are removed above this count.
var max_bodies: int = 120:
	set(value):
		max_bodies = maxi(value, 1)
		if is_node_ready():
			_trim_bodies(max_bodies)

## Whether scoring plays a generated sound.
var sound_enabled: bool = true

## Whether the scene draws an opaque background. Turn it off with a transparent [code]GodotView[/code].
var background_visible: bool = true:
	set(value):
		background_visible = value
		queue_redraw()

## How many bodies scored. Read-only.
var score: int:
	get:
		return _score

## How many bodies exist. Read-only.
var body_count: int:
	get:
		return _live_bodies.size()

var _score: int = 0
var _playfield: Vector2 = Vector2.ZERO
var _material: PhysicsMaterial = PhysicsMaterial.new()
var _live_bodies: Array[SandboxBody] = []
var _grabbed: Dictionary[int, SandboxBody] = {}

@onready var _walls: StaticBody2D = $Walls
@onready var _bodies: Node2D = $Bodies
@onready var _goal: Area2D = $Goal
@onready var _player: SandboxPlayer = $Player
@onready var _burst: CPUParticles2D = $Burst
@onready var _blip: AudioStreamPlayer = $Blip


func _ready() -> void:
	_material.bounce = bounce
	_material.friction = 0.6
	_walls.physics_material_override = _material
	_blip.stream = _create_blip()
	_goal.body_entered.connect(_on_goal_body_entered)
	_goal.draw.connect(_draw_goal)
	_player.fired.connect(_on_player_fired)
	get_viewport().size_changed.connect(_layout_playfield)
	_layout_playfield()
	_player.position = Vector2(_playfield.x * 0.25, _playfield.y - FLOOR_HEIGHT - 40.0)
	_apply_gravity()
	_pulse_goal()


## Spawns a body and returns it. Emits [signal body_spawned].
func spawn_body(at: Vector2) -> RigidBody2D:
	_trim_bodies(max_bodies - 1)
	var shape_name := spawn_shape
	if shape_name == SHAPE_RANDOM:
		shape_name = SandboxBody.SHAPE_BALL if randf() < 0.5 else SandboxBody.SHAPE_BOX
	var margin := Vector2.ONE * (spawn_radius + WALL_THICKNESS)
	var body := SandboxBody.new()
	body.setup(shape_name, spawn_radius, PALETTE.pick_random(), _material)
	body.gravity_scale = gravity_scale
	body.position = at.clamp(margin, (_playfield - margin - Vector2(0.0, FLOOR_HEIGHT)).max(margin))
	_bodies.add_child(body, true)
	_live_bodies.append(body)
	body_spawned.emit(_live_bodies.size(), body.position)
	return body


## Spawns [param count] bodies at random positions in the upper half and returns the new body count.
func spawn_random(count: int) -> int:
	for index: int in clampi(count, 0, max_bodies):
		spawn_body(Vector2(randf() * _playfield.x, randf() * _playfield.y * 0.5))
	return _live_bodies.size()


## Applies the same impulse to every body.
func apply_impulse_to_all(impulse: Vector2) -> void:
	for body: SandboxBody in _live_bodies:
		body.apply_central_impulse(impulse)


## Pushes bodies within [param radius] away from [param center] and returns how many were hit.
func explode(center: Vector2, radius: float, strength: float) -> int:
	var hits := 0
	for body: SandboxBody in _live_bodies:
		var offset := body.position - center
		if radius > 0.0 and offset.length() <= radius:
			var direction := offset.normalized() if not offset.is_zero_approx() else Vector2.UP
			body.apply_central_impulse(direction * strength * (1.0 - offset.length() / radius))
			hits += 1
	_burst_at(center)
	return hits


## Removes every body. Emits [signal bodies_cleared].
func clear_bodies() -> void:
	_trim_bodies(0)
	bodies_cleared.emit()


## Sets the score to zero. Emits [signal score_changed].
func reset_score() -> void:
	_score = 0
	score_changed.emit(_score)


func get_playfield_size() -> Vector2:
	return _playfield


func get_goal_position() -> Vector2:
	return _goal.position


func _unhandled_input(event: InputEvent) -> void:
	var local_event := make_input_local(event)
	if local_event is InputEventScreenTouch:
		var touch := local_event as InputEventScreenTouch
		if touch.pressed:
			var body := _find_body_at(touch.position)
			_grabbed[touch.index] = body if body != null else spawn_body(touch.position) as SandboxBody
		else:
			_grabbed.erase(touch.index)
	elif local_event is InputEventScreenDrag:
		var drag := local_event as InputEventScreenDrag
		if _grabbed.has(drag.index):
			_grabbed[drag.index].apply_central_impulse(drag.relative * DRAG_IMPULSE)


func _draw() -> void:
	if background_visible:
		draw_rect(Rect2(Vector2.ZERO, _playfield), Color(0.055, 0.07, 0.12))
		var grid_color := Color(1, 1, 1, 0.05)
		var grid_points := PackedVector2Array()
		for column: int in ceili(_playfield.x / GRID_SIZE):
			grid_points.append_array([Vector2(column * GRID_SIZE, 0), Vector2(column * GRID_SIZE, _playfield.y)])
		for row: int in ceili(_playfield.y / GRID_SIZE):
			grid_points.append_array([Vector2(0, row * GRID_SIZE), Vector2(_playfield.x, row * GRID_SIZE)])
		draw_multiline(grid_points, grid_color, 1.0)
	var wall_color := Color(0.2, 0.27, 0.42)
	draw_rect(Rect2(0, 0, _playfield.x, WALL_THICKNESS), wall_color)
	draw_rect(Rect2(0, 0, WALL_THICKNESS, _playfield.y), wall_color)
	draw_rect(Rect2(_playfield.x - WALL_THICKNESS, 0, WALL_THICKNESS, _playfield.y), wall_color)
	draw_rect(Rect2(0, _playfield.y - FLOOR_HEIGHT, _playfield.x, FLOOR_HEIGHT), wall_color)


func _draw_goal() -> void:
	var rect := Rect2(-60, -24, 120, 48)
	_goal.draw_rect(rect, Color(0.35, 1.0, 0.65, 0.18))
	_goal.draw_rect(rect, Color(0.35, 1.0, 0.65), false, 3.0)
	_goal.draw_colored_polygon(
		PackedVector2Array([Vector2(-12, -8), Vector2(12, -8), Vector2(0, 10)]), Color(0.35, 1.0, 0.65)
	)


func _layout_playfield() -> void:
	_playfield = get_viewport_rect().size
	($Walls/Floor as CollisionShape2D).position = Vector2(0, _playfield.y - FLOOR_HEIGHT)
	($Walls/Ceiling as CollisionShape2D).position = Vector2(0, WALL_THICKNESS)
	($Walls/Left as CollisionShape2D).position = Vector2(WALL_THICKNESS, 0)
	($Walls/Right as CollisionShape2D).position = Vector2(_playfield.x - WALL_THICKNESS, 0)
	_goal.position = Vector2(_playfield.x * 0.5, _playfield.y * 0.58)
	queue_redraw()


func _apply_gravity() -> void:
	_player.gravity_scale = gravity_scale
	for body: SandboxBody in _live_bodies:
		body.gravity_scale = gravity_scale
		body.sleeping = false


func _trim_bodies(limit: int) -> void:
	while _live_bodies.size() > limit:
		var body: SandboxBody = _live_bodies.pop_front()
		for index: int in _grabbed.keys():
			if _grabbed[index] == body:
				_grabbed.erase(index)
		body.queue_free()


func _find_body_at(point: Vector2) -> SandboxBody:
	var query := PhysicsPointQueryParameters2D.new()
	query.position = to_global(point)
	for hit: Dictionary in get_world_2d().direct_space_state.intersect_point(query):
		var body := hit["collider"] as SandboxBody
		if body != null and body in _live_bodies:
			return body
	return null


func _pulse_goal() -> void:
	var tween := create_tween().set_loops().set_trans(Tween.TRANS_SINE)
	tween.tween_property(_goal, "modulate:a", 0.55, 0.9)
	tween.tween_property(_goal, "modulate:a", 1.0, 0.9)


func _burst_at(point: Vector2) -> void:
	_burst.position = point
	_burst.restart()


func _on_goal_body_entered(node: Node2D) -> void:
	var body := node as SandboxBody
	if body == null or body.has_scored:
		return
	body.has_scored = true
	_score += 1
	_burst_at(body.position)
	if sound_enabled:
		_blip.play()
	score_changed.emit(_score)


func _on_player_fired(origin: Vector2, direction: Vector2) -> void:
	var body := spawn_body(to_local(origin))
	body.apply_central_impulse(direction * FIRE_IMPULSE * body.mass)


## Synthesizes a short falling tone, so the project needs no audio file.
func _create_blip() -> AudioStreamWAV:
	var frame_count := roundi(BLIP_MIX_RATE * 0.125)
	var data := PackedByteArray()
	data.resize(frame_count * 2)
	var phase := 0.0
	for frame: int in frame_count:
		var progress := float(frame) / frame_count
		phase += TAU * lerpf(1320.0, 660.0, progress) / BLIP_MIX_RATE
		data.encode_s16(frame * 2, int(sin(phase) * (1.0 - progress) * 20000.0))
	var stream := AudioStreamWAV.new()
	stream.format = AudioStreamWAV.FORMAT_16_BITS
	stream.mix_rate = BLIP_MIX_RATE
	stream.data = data
	return stream
