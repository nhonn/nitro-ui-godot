import { Android, iOS, type HybridObject } from 'nitro-core'
import type { GodotCapabilities } from '../types/GodotCapabilities'
import type { GodotEngineOptions } from '../types/GodotEngineOptions'
import type { GodotVersionInfo } from '../types/GodotVersionInfo'
import type { GodotInstance } from './GodotInstance.nitro'

export * from '#nitro/GodotEngine'

/**
 * The Godot engine embedded in this app.
 *
 * A process runs at most one engine. It runs on the main thread, like NitroUI's JavaScript, and keeps
 * running when JavaScript reloads.
 * @example
 * ```ts
 * const godot = GodotEngine.getInstance() ?? GodotEngine.start({ projectPath: path })
 * ```
 */
@iOS({
  language: 'c++',
  implementation: {
    className: 'HybridGodotEngine',
    include: '<NitroUiGodot/HybridGodotEngine.hpp>',
  },
})
@Android({
  language: 'c++',
  implementation: {
    className: 'HybridGodotEngine',
    include: '<NitroUiGodot/HybridGodotEngine.hpp>',
  },
})
export declare class GodotEngine extends HybridObject {
  /**
   * Starts the engine and loads the project's main scene. Blocks the main thread while the project loads.
   * @throws If the engine is already running, the project cannot be loaded, or the engine was stopped and
   * {@linkcode GodotCapabilities.supportsRestart} is `false`.
   */
  static start(options: GodotEngineOptions): GodotInstance
  /** Stops the engine and frees every Godot object. Does nothing if it is not running. */
  static stop(): void
  /** Whether the engine is started, including while it is paused. */
  static isRunning(): boolean
  /** Returns the running engine, or `undefined` if it is not running. Use it to reconnect after a reload. */
  static getInstance(): GodotInstance | undefined
  /** Returns the embedded engine's version. Works before the engine starts. */
  static getVersion(): GodotVersionInfo
  /** Returns what the engine supports on this device. Works before the engine starts. */
  static getPlatformCapabilities(): GodotCapabilities
}
