import type { GodotLogLevel } from './GodotLogLevel'
import type { GodotRenderer } from './GodotRenderer'

/** Configures the engine started by {@linkcode GodotEngine.start}. */
export interface GodotEngineOptions {
  /**
   * The project: a directory containing `project.godot`, a `.pck` or a `.zip`.
   * Either a filesystem path, or a `bundle://` path from {@linkcode resolveBundledPath}.
   */
  projectPath: string
  /** The main pack, if it is separate from {@linkcode projectPath}. A filesystem or `bundle://` path. */
  mainPack?: string
  /** Extra Godot command line arguments, appended after the ones these options produce. */
  args?: string[]
  /**
   * The rendering method or driver.
   * Defaults to the project's setting.
   * @throws If it is not in {@linkcode GodotCapabilities.availableRenderers}.
   */
  renderer?: GodotRenderer
  /** The directory behind `user://`. Defaults to a directory in the app's private storage. */
  userDataDir?: string
  /** The least severe messages Godot logs. Defaults to `info`. */
  logLevel?: GodotLogLevel
  /** The maximum frames per second. `0` means no limit besides the display. Defaults to the project's setting. */
  maxFps?: number
  /** Whether views can show the content behind them. Defaults to `false`. */
  transparentBackground?: boolean
  /** Whether Godot outputs audio. Defaults to `true`. */
  enableAudio?: boolean
  /** Whether Godot runs 2D and 3D physics. Defaults to `true`. */
  enablePhysics?: boolean
  /**
   * Whether Godot may render and load resources on its own threads. Defaults to `false`.
   * The main loop always runs on the main thread.
   */
  enableThreading?: boolean
}
