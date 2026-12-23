extends CharacterBody2D
## A small platformer character driven by the input actions.

## Emitted when the [code]fire[/code] action is pressed.
signal fired(origin: Vector2, direction: Vector2)

const SPEED := 220.0
const JUMP_VELOCITY := -520.0
const PUSH_IMPULSE := 40.0
const MUZZLE_OFFSET := 48.0

## 1 when facing right and -1 when facing left.
var facing: float = 1.0
var gravity_scale: float = 1.0

var _gravity: float = ProjectSettings.get_setting("physics/2d/default_gravity")


func _physics_process(delta: float) -> void:
	var direction := Input.get_axis("move_left", "move_right")
	velocity.x = move_toward(velocity.x, direction * SPEED, SPEED * 8.0 * delta)
	velocity.y += _gravity * gravity_scale * delta
	if Input.is_action_just_pressed("jump") and is_on_floor():
		velocity.y = JUMP_VELOCITY
	if not is_zero_approx(direction) and signf(direction) != facing:
		facing = signf(direction)
		queue_redraw()
	move_and_slide()
	for index: int in get_slide_collision_count():
		var collision := get_slide_collision(index)
		var body := collision.get_collider() as RigidBody2D
		if body != null:
			body.apply_central_impulse(-collision.get_normal() * PUSH_IMPULSE)
	if Input.is_action_just_pressed("fire"):
		var aim := Vector2(facing, -1.4).normalized()
		fired.emit(global_position + aim * MUZZLE_OFFSET, aim)


func _draw() -> void:
	var skin := Color(0.45, 0.85, 1.0)
	draw_circle(Vector2(0, -8), 16.0, skin)
	draw_circle(Vector2(0, 8), 16.0, skin)
	draw_rect(Rect2(-16, -8, 32, 16), skin)
	draw_circle(Vector2(facing * 6.0, -10), 4.0, Color(0.05, 0.08, 0.15))
	draw_line(Vector2(facing * 12.0, 2), Vector2(facing * 26.0, -16), skin.lightened(0.5), 5.0, true)
