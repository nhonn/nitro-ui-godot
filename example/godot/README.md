# Godot showcase project

The Godot 4.8 project that the example app runs. It is text only: every mesh, shape, sound and image is created
by scenes, scripts and shaders, so there is nothing to import and no editor is needed. Point
`GodotEngineOptions.projectPath` at this directory.

It uses the `gl_compatibility` renderer on every platform. The base size is 390 x 844 units, and the canvas expands
to the view's aspect ratio.

## Get a demo

The main scene hosts one demo at a time. Its built-in tab bar also switches demos.

```ts
const main = godot.getRoot()?.callMethod('get_node', ['Main'])
if (main instanceof GodotObject) {
  main.setProperty('menu_visible', false)
  main.callMethod('show_demo', ['bridge_test'])
  const demo = main.callMethod('get_demo', []) // The BridgeTest node, ready to use.
}
```

| Key           | Scene                           | Path in the main scene        | Path as the current scene |
| ------------- | ------------------------------- | ----------------------------- | ------------------------- |
|               | `res://scenes/main.tscn`        | `/root/Main`                  | `/root/Main`              |
| `sandbox_2d`  | `res://scenes/sandbox_2d.tscn`  | `/root/Main/Stage/Sandbox2D`  | `/root/Sandbox2D`         |
| `scene_3d`    | `res://scenes/scene_3d.tscn`    | `/root/Main/Stage/Scene3D`    | `/root/Scene3D`           |
| `bridge_test` | `res://scenes/bridge_test.tscn` | `/root/Main/Stage/BridgeTest` | `/root/BridgeTest`        |
| `perf_stress` | `res://scenes/perf_stress.tscn` | `/root/Main/Stage/PerfStress` | `/root/PerfStress`        |

Every demo also works on its own with `changeSceneToFile(path)`. Godot adds that scene at the end of the frame, so
look it up a frame later. `show_demo` is synchronous.

To start with a demo other than `sandbox_2d`, pass `args: ['--', '--demo=bridge_test']` to `GodotEngine.start`.

## Rules for callers

- Types below are GDScript types. A `Vector2` is `{ $type: 'Vector2', x, y }`, a `Color` is
  `{ $type: 'Color', r, g, b, a }`, and a `PackedByteArray` is an `ArrayBuffer`.
- `Vector2`, `Vector3` and `Color` store 32-bit floats. Compare values such as `0.1` with a tolerance.
- Positions are in canvas units, not pixels. `dispatchTouch` takes window pixels.
- Do not set properties marked read-only. Godot ignores the value without an error.
- Unknown keys, names and modes log an error with `push_error`, which `onError` observes. They do not throw.
- `score_changed` is emitted during a physics step. To spawn bodies or switch demos from it, use `callDeferred`.
- Switching demos frees the old one, so its `GodotObject` references become invalid.

## Main

`/root/Main`, `scripts/main.gd`, a `Node`. Children: `Stage`, `Menu` (`CanvasLayer`), and `Menu/Bar` with the buttons
`Sandbox2d`, `Scene3d`, `BridgeTest` and `PerfStress`.

| Property       | Type     | Default        |                                             |
| -------------- | -------- | -------------- | ------------------------------------------- |
| `active_demo`  | `String` | `"sandbox_2d"` | The current key. Setting it switches demos. |
| `menu_visible` | `bool`   | `true`         | Shows the built-in tab bar.                 |

| Method                             |                                                        |
| ---------------------------------- | ------------------------------------------------------ |
| `show_demo(key: String) -> bool`   | Replaces the demo. Returns `false` for an unknown key. |
| `next_demo() -> String`            | Shows the next demo and returns its key.               |
| `reload_demo() -> void`            | Recreates the demo with its default state.             |
| `get_demo() -> Node`               | Returns the demo's root node.                          |
| `get_demo_keys() -> Array[String]` | Returns the four keys.                                 |

| Signal                                  |                        |
| --------------------------------------- | ---------------------- |
| `demo_changed(key: String, demo: Node)` | The new demo is ready. |

## Demo 1: Sandbox2D

`scripts/sandbox_2d.gd`, a `Node2D`. Touch empty space to spawn a body, drag to push the touched body, and drop bodies
into the goal to score. Each body scores once.

Children: `Walls` (`StaticBody2D` with `Floor`, `Ceiling`, `Left`, `Right`), `Goal` (`Area2D`), `Bodies` (parent of the
spawned `RigidBody2D`s), `Player` (`CharacterBody2D`), `Burst` (`CPUParticles2D`), `Blip` (`AudioStreamPlayer`).

| Property             | Type     | Default    |                                                   |
| -------------------- | -------- | ---------- | ------------------------------------------------- |
| `spawn_shape`        | `String` | `"random"` | `"ball"`, `"box"` or `"random"`.                  |
| `spawn_radius`       | `float`  | `22.0`     | Size of new bodies, clamped to 6-80.              |
| `bounce`             | `float`  | `0.55`     | Bounciness of every body, clamped to 0-1.         |
| `gravity_scale`      | `float`  | `1.0`      | Multiplies gravity. Negative values pull upwards. |
| `max_bodies`         | `int`    | `120`      | The oldest bodies are removed above this count.   |
| `sound_enabled`      | `bool`   | `true`     | Plays a sound on each score.                      |
| `background_visible` | `bool`   | `true`     | Turn off to see through a `transparent` view.     |
| `score`              | `int`    | `0`        | Read-only.                                        |
| `body_count`         | `int`    | `0`        | Read-only.                                        |

| Method                                                            |                                                              |
| ----------------------------------------------------------------- | ------------------------------------------------------------ |
| `spawn_body(at: Vector2) -> RigidBody2D`                          | Spawns a body, moved inside the walls if needed.             |
| `spawn_random(count: int) -> int`                                 | Spawns up to `max_bodies` bodies and returns the body count. |
| `apply_impulse_to_all(impulse: Vector2) -> void`                  | Pushes every body.                                           |
| `explode(center: Vector2, radius: float, strength: float) -> int` | Pushes bodies away and returns how many were hit.            |
| `clear_bodies() -> void`                                          | Removes every body.                                          |
| `reset_score() -> void`                                           | Sets the score to 0.                                         |
| `get_playfield_size() -> Vector2`                                 | Returns the size of the visible area.                        |
| `get_goal_position() -> Vector2`                                  | Returns the center of the goal.                              |

| Signal                                        |                                        |
| --------------------------------------------- | -------------------------------------- |
| `body_spawned(count: int, position: Vector2)` | `count` is the new body count.         |
| `score_changed(score: int)`                   | A body scored, or the score was reset. |
| `bodies_cleared()`                            | `clear_bodies` was called.             |

`Player` responds to the input actions. It has the property `facing: float` (1 is right, -1 is left) and the signal
`fired(origin: Vector2, direction: Vector2)`.

| Action       | Keyboard  | Joypad button           | `dispatchAction` effect               |
| ------------ | --------- | ----------------------- | ------------------------------------- |
| `move_left`  | A, Left   | D-pad left, left stick  | Moves while pressed.                  |
| `move_right` | D, Right  | D-pad right, left stick | Moves while pressed.                  |
| `jump`       | Space, Up | A / Cross               | Jumps from the floor, once per press. |
| `fire`       | F, Enter  | X / Square              | Shoots a body, once per press.        |

## Demo 2: Scene3D

`scripts/scene_3d.gd`, a `Node3D`. One finger orbits, two fingers zoom, and a tap selects an object.

Children: `WorldEnvironment`, `Sun` (`DirectionalLight3D`), `FillLight` (`OmniLight3D`), `CameraRig/Camera3D`, `Ground`,
`Objects/Box`, `Objects/Sphere`, `Objects/Torus`, `AnimationPlayer`, `Sparks` (`CPUParticles3D`). The sphere uses
`shaders/wobble.gdshader` and the ground uses `shaders/grid.gdshader`.

| Property           | Type    | Default              |                                               |
| ------------------ | ------- | -------------------- | --------------------------------------------- |
| `rotation_speed`   | `float` | `0.8`                | Object rotation in radians per second.        |
| `object_color`     | `Color` | `(1, 0.45, 0.35, 1)` | Color of the box.                             |
| `shader_color`     | `Color` | `(0.35, 0.55, 1, 1)` | Base color of the sphere's shader.            |
| `wobble_amount`    | `float` | `0.08`               | Displacement of the sphere, clamped to 0-0.5. |
| `light_energy`     | `float` | `1.2`                | Brightness of the sun, clamped to 0-8.        |
| `shadows_enabled`  | `bool`  | `true`               | Shadows of the sun.                           |
| `camera_yaw`       | `float` | `25.0`               | Degrees, wrapped to -180 to 180.              |
| `camera_pitch`     | `float` | `18.0`               | Degrees, clamped to -5 to 85.                 |
| `camera_distance`  | `float` | `7.5`                | Clamped to 3-18.                              |
| `auto_orbit_speed` | `float` | `0.0`                | Degrees per second.                           |

| Method                                                                |                                                              |
| --------------------------------------------------------------------- | ------------------------------------------------------------ |
| `set_camera_orbit(yaw: float, pitch: float, distance: float) -> void` | Moves the camera with one `camera_changed`.                  |
| `orbit_by(yaw_delta: float, pitch_delta: float) -> void`              | Turns the camera by an offset in degrees.                    |
| `reset_camera() -> void`                                              | Restores the default camera.                                 |
| `get_object_names() -> Array[String]`                                 | Returns `["Box", "Sphere", "Torus"]`.                        |
| `set_object_visible(object_name: String, is_shown: bool) -> bool`     | Returns `false` for an unknown name.                         |
| `pick_object(screen_position: Vector2) -> String`                     | Returns the object at a position, or `""`. Requires physics. |
| `get_object_screen_position(object_name: String) -> Vector2`          | Returns a position that `pick_object` accepts.               |

| Signal                                                      |                                                             |
| ----------------------------------------------------------- | ----------------------------------------------------------- |
| `object_selected(object_name: String)`                      | An object was tapped.                                       |
| `camera_changed(yaw: float, pitch: float, distance: float)` | The camera moved. Emitted every frame during an auto orbit. |

## Demo 3: BridgeTest

`scripts/bridge_test.gd`, a `Node`. A deterministic fixture for tests. Call `reset()` before each test.

Children: `Spawned` (parent of the spawned nodes), `StatsTimer`, `Overlay/Readout` (a `Label` with the current values).

| Property           | Type              | Value after `reset()`                                                                   |
| ------------------ | ----------------- | --------------------------------------------------------------------------------------- |
| `int_value`        | `int`             | `42`                                                                                    |
| `float_value`      | `float`           | `1.5`                                                                                   |
| `bool_value`       | `bool`            | `true`                                                                                  |
| `string_value`     | `String`          | `"Hello from Godot"`                                                                    |
| `vector2_value`    | `Vector2`         | `(3, 4)`                                                                                |
| `vector3_value`    | `Vector3`         | `(1, 2, 3)`                                                                             |
| `color_value`      | `Color`           | `(0.25, 0.5, 0.75, 1)`                                                                  |
| `bytes_value`      | `PackedByteArray` | `[0, 1, 2, 253, 254, 255]`                                                              |
| `array_value`      | `Array`           | `[1, "two", 3.5, true, null]`                                                           |
| `dictionary_value` | `Dictionary`      | `{"name": "Godot", "major": 4, "tags": ["engine", "2d", "3d"], "nested": {"ok": true}}` |
| `stats_interval`   | `float`           | `1.0`, in seconds, at least 0.05                                                        |
| `ping_count`       | `int`             | `0`, read-only                                                                          |

| Method                                                             |                                                                                    |
| ------------------------------------------------------------------ | ---------------------------------------------------------------------------------- |
| `reset() -> void`                                                  | Restores the values above and frees spawned nodes.                                 |
| `echo_value(value: Variant) -> Variant`                            | Returns its argument.                                                              |
| `get_type_name(value: Variant) -> String`                          | Returns the Godot type the argument arrived as, such as `"Vector2"`.               |
| `make_value(type_name: String) -> Variant`                         | Returns a fixed value of any `GodotVariantTypeName` or `Packed*Array` type.        |
| `get_snapshot() -> Dictionary`                                     | Returns the first ten properties by name.                                          |
| `add_numbers(a: float, b: float) -> float`                         |                                                                                    |
| `compute_distance(a: Vector2, b: Vector2) -> float`                |                                                                                    |
| `fill_buffer(size: int) -> PackedByteArray`                        | Each byte is its index modulo 256. The limit is 64 MiB.                            |
| `get_test_buffer() -> PackedByteArray`                             | `fill_buffer(256)`, for `getPackedByteArray('get_test_buffer')`. Its sum is 32640. |
| `sum_buffer(buf: PackedByteArray) -> int`                          | Loops in GDScript, so use small buffers.                                           |
| `spawn_child(child_name: String) -> Node`                          | Adds a node to `Spawned`. A taken name gets a number: `Kid`, `Kid2`.               |
| `clear_children() -> void`                                         | Frees the spawned nodes immediately.                                               |
| `get_child_names() -> Array[String]`                               | Returns the names of the spawned nodes.                                            |
| `trigger_signal(payload: String) -> void`                          | Emits `ping` before returning.                                                     |
| `trigger_signal_later(payload: String, seconds: float) -> void`    | Emits `ping` after a delay in game time.                                           |
| `emit_value(value: Variant) -> void`                               | Emits `value_emitted` before returning.                                            |
| `invoke_callable(callable: Callable, arguments: Array) -> Variant` | Calls a `Callable` and returns its result.                                         |
| `log_message(severity: String, message: String) -> void`           | Logs an `"info"`, `"warning"` or `"error"`.                                        |

| Signal                                  |                                                                      |
| --------------------------------------- | -------------------------------------------------------------------- |
| `ping(message: String, seq: int)`       | `seq` starts at 1 after `reset()`.                                   |
| `stats_updated(fps: float, nodes: int)` | Emitted every `stats_interval`. `nodes` counts the whole scene tree. |
| `value_emitted(value: Variant)`         | Carries the argument of `emit_value`.                                |
| `children_changed(count: int)`          | Nodes were spawned or cleared.                                       |

## Demo 4: PerfStress

`scripts/perf_stress.gd`, a `Node2D`. Starts with 200 entities. Children: `Walls`, `Entities` (parent of the entity
nodes), `Instances` (`MultiMeshInstance2D`), `StatsTimer`.

| `mode`        | Stresses                                                         | Limit |
| ------------- | ---------------------------------------------------------------- | ----- |
| `"nodes"`     | GDScript and the scene tree, with one node per entity            | 10000 |
| `"physics"`   | 2D physics, with one `RigidBody2D` per entity                    | 3000  |
| `"multimesh"` | GDScript and buffer uploads, with one draw call for all entities | 50000 |

| Property       | Type     | Default   |                                               |
| -------------- | -------- | --------- | --------------------------------------------- |
| `mode`         | `String` | `"nodes"` | Setting it recreates the entities.            |
| `entity_count` | `int`    | `200`     | Setting it is the same as `set_entity_count`. |
| `entity_size`  | `float`  | `10.0`    | Size of new entities, clamped to 2-64.        |
| `entity_speed` | `float`  | `140.0`   | Speed of new entities, in units per second.   |

| Method                            |                                                                                                                                                       |
| --------------------------------- | ----------------------------------------------------------------------------------------------------------------------------------------------------- |
| `set_entity_count(n: int) -> int` | Returns the new count, clamped to the mode's limit.                                                                                                   |
| `get_entity_count() -> int`       |                                                                                                                                                       |
| `get_entity_limit() -> int`       | Returns the current mode's limit.                                                                                                                     |
| `get_modes() -> Array[String]`    | Returns the three modes.                                                                                                                              |
| `get_stats() -> Dictionary`       | Returns `mode`, `entities`, `fps`, `process_ms`, `physics_ms`, `nodes`, `objects`, `draw_calls`, `active_bodies`, `static_memory` and `video_memory`. |

| Signal                                                                          |                                                                    |
| ------------------------------------------------------------------------------- | ------------------------------------------------------------------ |
| `entity_count_changed(count: int)`                                              | Switching the mode emits it twice: with 0, and with the new count. |
| `perf_updated(fps: float, process_ms: float, physics_ms: float, entities: int)` | Emitted every 0.5 seconds.                                         |

## Edit the project

Keep it runnable without the editor:

- Do not add files that Godot imports, such as `.png`, `.svg`, `.ttf`, `.wav` or `.glb`.
- Do not use `class_name`. It needs a cache that only the editor writes. Use `preload` instead.
- Reference resources by `res://` path, not by `uid://`.
