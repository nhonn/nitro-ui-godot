/** The source of a {@linkcode GodotErrorEvent}. */
export type GodotErrorKind = 'engine' | 'script' | 'shader'

/** An error Godot reported, observed with {@linkcode GodotInstance.onError}. */
export interface GodotErrorEvent {
  kind: GodotErrorKind
  message: string
  /** The script, shader or engine source file that reported the error. */
  file: string
  /** The line in {@linkcode file}. */
  line: number
  /** The function that reported the error. */
  functionName: string
}
