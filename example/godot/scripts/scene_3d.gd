extends Node3D
## Procedural 3D scene with an orbit camera.
##
## One finger orbits, two fingers zoom, and a tap selects an object. Camera angles are in degrees.

signal object_selected(object_name: String)
signal camera_changed(yaw: float, pitch: float, distance: float)

const MIN_PITCH := -5.0
const MAX_PITCH := 85.0
const MIN_DISTANCE := 3.0
const MAX_DISTANCE := 18.0
const DEFAULT_YAW := 25.0
const DEFAULT_PITCH := 18.0
const DEFAULT_DISTANCE := 7.5
const ORBIT_DEGREES_PER_UNIT := 0.4
const TAP_MAX_TRAVEL := 10.0
const RAY_LENGTH := 100.0

## How fast the objects turn, in radians per second. Negative values turn the other way.
var rotation_speed: float = 0.8

## The color of the box.
var object_color: Color = Color(1.0, 0.45, 0.35):
	set(value):
		object_color = value
		if is_node_ready():
			(_get_mesh_material("Box") as StandardMaterial3D).albedo_color = value

## The base color of the sphere's shader.
var shader_color: Color = Color(0.35, 0.55, 1.0):
	set(value):
		shader_color = value
		if is_node_ready():
			(_get_mesh_material("Sphere") as ShaderMaterial).set_shader_parameter("base_color", value)

## How far the sphere's shader displaces its surface, from 0 to 0.5.
var wobble_amount: float = 0.08:
	set(value):
		wobble_amount = clampf(value, 0.0, 0.5)
		if is_node_ready():
			(_get_mesh_material("Sphere") as ShaderMaterial).set_shader_parameter("wobble_amount", wobble_amount)

## The brightness of the sun, from 0 to 8.
var light_energy: float = 1.2:
	set(value):
		light_energy = clampf(value, 0.0, 8.0)
		if is_node_ready():
			_sun.light_energy = light_energy

var shadows_enabled: bool = true:
	set(value):
		shadows_enabled = value
		if is_node_ready():
			_sun.shadow_enabled = value

## The horizontal camera angle, wrapped to -180 to 180.
var camera_yaw: float = DEFAULT_YAW:
	set(value):
		camera_yaw = wrapf(value, -180.0, 180.0)
		_update_camera()

## The camera's height angle, from -5 to 85.
var camera_pitch: float = DEFAULT_PITCH:
	set(value):
		camera_pitch = clampf(value, MIN_PITCH, MAX_PITCH)
		_update_camera()

## The distance from the camera to the center, from 3 to 18.
var camera_distance: float = DEFAULT_DISTANCE:
	set(value):
		camera_distance = clampf(value, MIN_DISTANCE, MAX_DISTANCE)
		_update_camera()

## How fast the camera orbits by itself, in degrees per second. 0 stops it.
var auto_orbit_speed: float = 0.0

var _spin: float = 0.0
var _is_moving_camera: bool = false
var _touches: Dictionary[int, Vector2] = {}
var _tap_travel: float = 0.0
var _is_tap: bool = false

@onready var _sun: DirectionalLight3D = $Sun
@onready var _camera_rig: Node3D = $CameraRig
@onready var _camera: Camera3D = $CameraRig/Camera3D
@onready var _objects: Node3D = $Objects


func _ready() -> void:
	# Runs the setters again, now that the nodes they change exist.
	object_color = object_color
	shader_color = shader_color
	wobble_amount = wobble_amount
	light_energy = light_energy
	shadows_enabled = shadows_enabled
	_update_camera()


func _process(delta: float) -> void:
	# Both rotations complete whole turns at this period, so wrapping is invisible.
	_spin = fmod(_spin + rotation_speed * delta, TAU * 5.0)
	var spin_rotation := Quaternion(Vector3.UP, _spin) * Quaternion(Vector3.RIGHT, _spin * 0.6)
	for object: Node3D in _objects.get_children():
		object.quaternion = spin_rotation
	if not is_zero_approx(auto_orbit_speed):
		camera_yaw += auto_orbit_speed * delta


## Moves the camera to an angle and distance with one [signal camera_changed].
func set_camera_orbit(yaw: float, pitch: float, distance: float) -> void:
	_is_moving_camera = true
	camera_yaw = yaw
	camera_pitch = pitch
	camera_distance = distance
	_is_moving_camera = false
	_update_camera()


## Turns the camera by an offset in degrees.
func orbit_by(yaw_delta: float, pitch_delta: float) -> void:
	set_camera_orbit(camera_yaw + yaw_delta, camera_pitch + pitch_delta, camera_distance)


func reset_camera() -> void:
	set_camera_orbit(DEFAULT_YAW, DEFAULT_PITCH, DEFAULT_DISTANCE)


## Returns the names [method set_object_visible] accepts.
func get_object_names() -> Array[String]:
	var names: Array[String] = []
	for object: Node in _objects.get_children():
		names.append(String(object.name))
	return names


## Shows or hides an object and returns whether it exists. Hidden objects cannot be picked.
func set_object_visible(object_name: String, is_shown: bool) -> bool:
	if object_name not in get_object_names():
		push_error("Unknown object '%s'. Expected one of %s." % [object_name, get_object_names()])
		return false
	var object := _objects.get_node(object_name) as MeshInstance3D
	object.visible = is_shown
	(object.get_node("Collider/CollisionShape3D") as CollisionShape3D).disabled = not is_shown
	return true


## Returns the name of the object at a viewport position, or an empty string. Requires physics.
func pick_object(screen_position: Vector2) -> String:
	var origin := _camera.project_ray_origin(screen_position)
	var target := origin + _camera.project_ray_normal(screen_position) * RAY_LENGTH
	var hit := get_world_3d().direct_space_state.intersect_ray(PhysicsRayQueryParameters3D.create(origin, target))
	if hit.is_empty():
		return ""
	return String((hit["collider"] as Node).get_parent().name)


## Returns where an object is on screen, in the coordinates [method pick_object] takes.
func get_object_screen_position(object_name: String) -> Vector2:
	if object_name not in get_object_names():
		push_error("Unknown object '%s'. Expected one of %s." % [object_name, get_object_names()])
		return Vector2.ZERO
	return _camera.unproject_position((_objects.get_node(object_name) as Node3D).global_position)


func _unhandled_input(event: InputEvent) -> void:
	if event is InputEventScreenTouch:
		var touch := event as InputEventScreenTouch
		if touch.pressed:
			_is_tap = _touches.is_empty()
			_tap_travel = 0.0
			_touches[touch.index] = touch.position
		else:
			_touches.erase(touch.index)
			if _is_tap and not touch.canceled and _tap_travel <= TAP_MAX_TRAVEL:
				_select_at(touch.position)
			_is_tap = false
	elif event is InputEventScreenDrag:
		var drag := event as InputEventScreenDrag
		if _touches.has(drag.index):
			_handle_drag(drag)


func _handle_drag(drag: InputEventScreenDrag) -> void:
	_tap_travel += drag.relative.length()
	if _touches.size() == 2:
		var previous := _get_touch_distance()
		_touches[drag.index] = drag.position
		var current := _get_touch_distance()
		if previous > 1.0 and current > 1.0:
			camera_distance *= previous / current
	else:
		_touches[drag.index] = drag.position
		if _touches.size() == 1:
			orbit_by(-drag.relative.x * ORBIT_DEGREES_PER_UNIT, drag.relative.y * ORBIT_DEGREES_PER_UNIT)


func _get_touch_distance() -> float:
	var points := _touches.values()
	return (points[0] as Vector2).distance_to(points[1] as Vector2)


func _select_at(screen_position: Vector2) -> void:
	var object_name := pick_object(screen_position)
	if object_name.is_empty():
		return
	var object := _objects.get_node(object_name) as Node3D
	object.scale = Vector3.ONE
	var tween := object.create_tween().set_trans(Tween.TRANS_BACK)
	tween.tween_property(object, "scale", Vector3.ONE * 1.3, 0.12)
	tween.tween_property(object, "scale", Vector3.ONE, 0.25)
	object_selected.emit(object_name)


func _get_mesh_material(object_name: String) -> Material:
	return ((_objects.get_node(object_name) as MeshInstance3D).mesh as PrimitiveMesh).material


func _update_camera() -> void:
	if _is_moving_camera or not is_node_ready():
		return
	_camera_rig.rotation_degrees = Vector3(-camera_pitch, camera_yaw, 0.0)
	_camera.position = Vector3(0.0, 0.0, camera_distance)
	camera_changed.emit(camera_yaw, camera_pitch, camera_distance)
