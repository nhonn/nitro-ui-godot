/**
 * Decides who receives a touch when NitroUI gesture recognizers and Godot both want it.
 *
 * - `godot-first`: Godot receives every touch, and recognizers of surrounding views wait for it to end.
 * - `ui-first`: Godot's touch is cancelled once a recognizer claims it.
 * - `simultaneous`: Both receive every touch.
 */
export type GodotGesturePolicy = 'godot-first' | 'ui-first' | 'simultaneous'
