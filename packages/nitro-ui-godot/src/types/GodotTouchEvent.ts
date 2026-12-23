/** The phase of a {@linkcode GodotTouchEvent}. */
export type GodotTouchPhase = 'began' | 'moved' | 'ended' | 'cancelled'

/** A finger event for {@linkcode GodotInstance.dispatchTouch}. */
export interface GodotTouchEvent {
  phase: GodotTouchPhase
  /** Identifies the finger from `began` to `ended` or `cancelled`. Starts at `0`. */
  index: number
  /** The horizontal position in the window, in pixels. */
  x: number
  /** The vertical position in the window, in pixels. */
  y: number
  /** The pressure from 0 to 1. Defaults to 1. */
  pressure?: number
  /** Whether a `began` touch is the second tap of a double tap. Defaults to `false`. */
  isDoubleTap?: boolean
  /** The window that receives the event. Defaults to the main window. */
  windowName?: string
}
