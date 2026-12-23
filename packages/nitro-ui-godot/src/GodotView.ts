import { registerView, viewPropsSetters, type SharedViewProps } from 'nitro-ui-renderer'
import { GodotView as NativeGodotView } from './specs/GodotView.nitro'
import type { GodotFrameStats } from './types/GodotFrameStats'
import type { GodotGesturePolicy } from './types/GodotGesturePolicy'
import type { GodotSurfaceSize } from './types/GodotSurfaceSize'

/** Props for {@linkcode GodotView}. */
export interface GodotViewProps extends SharedViewProps {
  /** The window to show. Defaults to the main window. A window appears in one view at a time. */
  windowName?: string
  /** Stops drawing new frames in this view while the game keeps running. Defaults to `false`. */
  paused?: boolean
  /** Shows the content behind this view. Requires the engine's `transparentBackground` option. Defaults to `false`. */
  transparent?: boolean
  /** The maximum frames per second this view draws. Defaults to the engine's rate. */
  maxFps?: number
  /** Pixels rendered per point. Defaults to the screen's scale. Lower values render faster. */
  contentScaleFactor?: number
  /** Sends touches on this view to Godot. Defaults to `true`. */
  touchEnabled?: boolean
  /** Sends the keyboard to Godot while this view is focused. Defaults to `true`. */
  keyboardEnabled?: boolean
  /** Who receives touches that a gesture recognizer also wants. Defaults to `godot-first`. */
  gesturePolicy?: GodotGesturePolicy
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
}

declare module 'nitro-ui-renderer' {
  interface ViewDefinitionMap {
    GodotView: { view: NativeGodotView; props: GodotViewProps }
  }
}

/**
 * Shows a window of the running Godot engine. Children are laid out on top of it.
 *
 * Start the engine with `GodotEngine.start(...)`. The view can be mounted before or after that, and
 * unmounting it does not stop the engine. Its `ref` is the native view.
 * @example
 * ```tsx
 * <GodotView layout={{ flex: 1 }} onReady={() => setLoading(false)} />
 * ```
 */
export const GodotView = registerView('GodotView', () => new NativeGodotView(), {
  ...viewPropsSetters,
  windowName: (view, name) => {
    view.windowName = name
  },
  paused: (view, paused) => {
    view.paused = paused ?? false
  },
  transparent: (view, transparent) => {
    view.transparent = transparent ?? false
  },
  maxFps: (view, fps) => {
    view.maxFps = fps
  },
  contentScaleFactor: (view, scale) => {
    view.contentScaleFactor = scale
  },
  touchEnabled: (view, enabled) => {
    view.touchEnabled = enabled ?? true
  },
  keyboardEnabled: (view, enabled) => {
    view.keyboardEnabled = enabled ?? true
  },
  gesturePolicy: (view, policy) => {
    view.gesturePolicy = policy ?? 'godot-first'
  },
  onReady: (view, callback) => {
    view.onReady = callback
  },
  onResize: (view, callback) => {
    view.onResize = callback
  },
  onSurfaceLost: (view, callback) => {
    view.onSurfaceLost = callback
  },
  onFrameStats: (view, callback) => {
    view.onFrameStats = callback
  },
  onError: (view, callback) => {
    view.onError = callback
  },
})
