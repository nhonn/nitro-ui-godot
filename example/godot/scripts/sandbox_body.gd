extends RigidBody2D
## A ball or box that draws itself.

const SHAPE_BALL := "ball"
const SHAPE_BOX := "box"

var shape_name: String = SHAPE_BALL
var radius: float = 22.0
var fill_color: Color = Color.WHITE
## Whether the body already reached the goal.
var has_scored: bool = false


## Call once, before adding the body to the tree.
func setup(new_shape_name: String, new_radius: float, color: Color, body_material: PhysicsMaterial) -> void:
	shape_name = new_shape_name
	radius = new_radius
	fill_color = color
	physics_material_override = body_material
	mass = maxf(radius * radius / 484.0, 0.1)
	var collision := CollisionShape2D.new()
	if shape_name == SHAPE_BOX:
		var rectangle := RectangleShape2D.new()
		rectangle.size = Vector2.ONE * radius * 2.0
		collision.shape = rectangle
	else:
		var circle := CircleShape2D.new()
		circle.radius = radius
		collision.shape = circle
	add_child(collision)


func _draw() -> void:
	var outline := fill_color.lightened(0.45)
	if shape_name == SHAPE_BOX:
		var rect := Rect2(Vector2.ONE * -radius, Vector2.ONE * radius * 2.0)
		draw_rect(rect, fill_color)
		draw_rect(rect.grow(-1.0), outline, false, 2.0)
		draw_line(rect.position, rect.end, outline, 1.5, true)
	else:
		draw_circle(Vector2.ZERO, radius, fill_color)
		draw_arc(Vector2.ZERO, radius - 1.0, 0.0, TAU, 32, outline, 2.0, true)
		# Shows the rotation.
		draw_line(Vector2.ZERO, Vector2(radius - 3.0, 0.0), outline, 2.0, true)
