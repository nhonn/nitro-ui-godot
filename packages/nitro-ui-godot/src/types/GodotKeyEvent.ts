/** A key event for {@linkcode GodotInstance.dispatchKey}. */
export interface GodotKeyEvent {
  /** The value of Godot's `Key` enum for the key in the current layout, such as `4194309` for Enter. */
  keycode: number
  /** The value of Godot's `Key` enum for the key's position on a US keyboard. Defaults to {@linkcode keycode}. */
  physicalKeycode?: number
  /** The Unicode code point the key types. Omit it for keys that type nothing. */
  unicode?: number
  pressed: boolean
  /** Whether the event repeats a held key. Defaults to `false`. */
  isEcho?: boolean
  shift?: boolean
  ctrl?: boolean
  alt?: boolean
  meta?: boolean
  /** The window that receives the event. Defaults to the main window. */
  windowName?: string
}
