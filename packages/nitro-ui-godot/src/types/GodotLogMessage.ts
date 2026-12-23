/** The severity of a {@linkcode GodotLogMessage}. */
export type GodotLogSeverity = 'info' | 'warning' | 'error'

/** A line Godot printed, observed with {@linkcode GodotInstance.onLog}. */
export interface GodotLogMessage {
  severity: GodotLogSeverity
  message: string
}
