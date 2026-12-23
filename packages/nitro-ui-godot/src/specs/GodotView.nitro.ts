import { Android, iOS } from 'nitro-core'
import type { View } from 'nitro-ui-renderer/hybrids'
import type { GodotFrameStats } from '../types/GodotFrameStats'
import type { GodotGesturePolicy } from '../types/GodotGesturePolicy'
import type { GodotSurfaceSize } from '../types/GodotSurfaceSize'

export * from '#nitro/GodotView'

/**
 * The native view behind the `GodotView` component. It shows one window of the running engine.
 *
 * It can be mounted before the engine starts, and shows the window once both exist. Unmounting it does not
 * stop the engine. Callbacks run on the main thread, and never while the view is being mounted or a
 * property is being set.
 */
@iOS({ language: 'swift', implementation: { className: 'HybridGodotView' } })
@Android({ language: 'kotlin', implementation: { className: 'HybridGodotView' } })
export declare class GodotView extends View {
  public constructor()

  /** The window to show. `undefined` shows the main window. A window appears in one view at a time. */
  windowName?: string
  /** Whether this view stops drawing new frames. Use {@linkcode GodotInstance.pause} to pause the game. */
  paused: boolean
  /** Whether the content behind this view shows through. Requires {@linkcode GodotEngineOptions.transparentBackground}. */
  transparent: boolean
  /** The maximum frames per second this view draws. `undefined` follows the engine. */
  maxFps?: number
  /** Pixels rendered per point. `undefined` uses the screen's scale. Lower values render faster. */
  contentScaleFactor?: number
  /** Whether touches on this view reach Godot. */
  touchEnabled: boolean
  /** Whether the keyboard reaches Godot while this view is focused. */
  keyboardEnabled: boolean
  /** Who receives touches that a gesture recognizer also wants. */
  gesturePolicy: GodotGesturePolicy

  /** Called once the first frame is visible, and again after a lost surface is restored. */
  onReady?: () => void
  /** Called when the rendering surface changes size. */
  onResize?: (size: GodotSurfaceSize) => void
  /** Called when the system takes the rendering surface away, for example in the background. */
  onSurfaceLost?: () => void
  /** Called about once per second while the view draws. */
  onFrameStats?: (stats: GodotFrameStats) => void
  /** Called when the view cannot show its window. */
  onError?: (error: Error) => void

  /** Sends keyboard input to this view's window. Returns `false` if the view cannot take focus. */
  focus(): boolean
  /** Stops sending keyboard input to this view's window. Returns whether the view is no longer focused. */
  blur(): boolean
  /**
   * Encodes the next frame this view draws as a PNG.
   * Rejects if the view has no surface or is unmounted before the frame is drawn.
   */
  captureFrame(): Promise<ArrayBuffer>
}
