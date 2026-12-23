extends Node
## Hosts one showcase scene at a time under [code]Stage[/code] and switches between them.

## Emitted after a demo entered the tree and is ready.
signal demo_changed(key: String, demo: Node)

const DEMOS: Dictionary[String, String] = {
	"sandbox_2d": "res://scenes/sandbox_2d.tscn",
	"scene_3d": "res://scenes/scene_3d.tscn",
	"bridge_test": "res://scenes/bridge_test.tscn",
	"perf_stress": "res://scenes/perf_stress.tscn",
}
const MENU_TITLES: Dictionary[String, String] = {
	"sandbox_2d": "2D",
	"scene_3d": "3D",
	"bridge_test": "Bridge",
	"perf_stress": "Stress",
}
const DEFAULT_DEMO := "sandbox_2d"
const DEMO_ARGUMENT := "--demo="

## The key of the current demo. Setting it switches demos. Unknown keys are ignored with an error.
var active_demo: String = "":
	set(value):
		if value != active_demo:
			show_demo(value)
	get:
		return _active_demo

## Whether the built-in tab bar is visible. Hide it when the app draws its own controls.
var menu_visible: bool = true:
	set(value):
		menu_visible = value
		if is_node_ready():
			_menu.visible = value

var _active_demo: String = ""
var _demo: Node = null
var _buttons: Dictionary[String, Button] = {}

@onready var _stage: Node = $Stage
@onready var _menu: CanvasLayer = $Menu
@onready var _bar: HBoxContainer = $Menu/Bar


func _ready() -> void:
	_build_menu()
	_menu.visible = menu_visible
	show_demo(_get_initial_demo())


## Replaces the current demo and returns whether [param key] exists. The new demo is ready on return.
## Use a deferred call from a physics signal, such as [code]score_changed[/code].
func show_demo(key: String) -> bool:
	if not DEMOS.has(key):
		push_error("Unknown demo '%s'. Expected one of %s." % [key, DEMOS.keys()])
		return false
	var packed := load(DEMOS[key]) as PackedScene
	if packed == null:
		push_error("Could not load %s." % DEMOS[key])
		return false
	if _demo != null:
		# Removed right away, so the old and new demo never share the physics space or a name.
		_stage.remove_child(_demo)
		_demo.queue_free()
	_active_demo = key
	_demo = packed.instantiate()
	_stage.add_child(_demo)
	for button_key: String in _buttons:
		_buttons[button_key].set_pressed_no_signal(button_key == key)
	demo_changed.emit(key, _demo)
	return true


## Shows the demo after the current one, wrapping around, and returns its key.
func next_demo() -> String:
	var keys := get_demo_keys()
	show_demo(keys[(keys.find(_active_demo) + 1) % keys.size()])
	return _active_demo


## Recreates the current demo with its default state.
func reload_demo() -> void:
	show_demo(_active_demo)


## Returns the root node of the current demo.
func get_demo() -> Node:
	return _demo


## Returns the keys [method show_demo] accepts.
func get_demo_keys() -> Array[String]:
	return DEMOS.keys()


func _get_initial_demo() -> String:
	for argument: String in OS.get_cmdline_user_args():
		if argument.begins_with(DEMO_ARGUMENT):
			var key := argument.trim_prefix(DEMO_ARGUMENT)
			if DEMOS.has(key):
				return key
			push_warning("Ignoring unknown demo '%s'." % key)
	return DEFAULT_DEMO


func _build_menu() -> void:
	for key: String in DEMOS:
		var button := Button.new()
		button.name = key.to_pascal_case()
		button.text = MENU_TITLES[key]
		button.toggle_mode = true
		button.focus_mode = Control.FOCUS_NONE
		button.size_flags_horizontal = Control.SIZE_EXPAND_FILL
		button.pressed.connect(show_demo.bind(key))
		_bar.add_child(button)
		_buttons[key] = button
