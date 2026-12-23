import { Android, iOS, type HybridObject } from 'nitro-core'
import type { GodotErrorEvent } from '../types/GodotErrorEvent'
import type { GodotFrameStats } from '../types/GodotFrameStats'
import type { GodotKeyEvent } from '../types/GodotKeyEvent'
import type { GodotLogMessage } from '../types/GodotLogMessage'
import type { GodotState } from '../types/GodotState'
import type { GodotTouchEvent } from '../types/GodotTouchEvent'
import type { GodotObject } from './GodotObject.nitro'

export * from '#nitro/GodotInstance'

/**
 * The running engine, returned by {@linkcode GodotEngine.start} and {@linkcode GodotEngine.getInstance}.
 *
 * Every method is synchronous and runs on the main thread. After {@linkcode stop}, only
 * {@linkcode isStarted}, {@linkcode isPaused} and {@linkcode stop} work, and every other member throws.
 */
@iOS({
  language: 'c++',
  implementation: {
    className: 'HybridGodotInstance',
    include: '<NitroUiGodot/HybridGodotInstance.hpp>',
  },
})
@Android({
  language: 'c++',
  implementation: {
    className: 'HybridGodotInstance',
    include: '<NitroUiGodot/HybridGodotInstance.hpp>',
  },
})
export declare class GodotInstance extends HybridObject {
  protected constructor()

  /** Whether the engine is started, including while it is paused. */
  readonly isStarted: boolean
  /** Whether {@linkcode pause} stopped the frame loop. */
  readonly isPaused: boolean
  /** Stops the frame loop, rendering and audio. The scene tree stays accessible. */
  pause(): void
  /** Restarts the frame loop after {@linkcode pause}. */
  resume(): void
  /**
   * Runs one frame immediately. Use it while paused to drive the engine manually.
   * @param deltaSeconds The time the frame advances. Defaults to the time since the previous frame.
   * @returns `false` if the project asked to quit, and `true` otherwise.
   */
  step(deltaSeconds?: number): boolean
  /** Stops the engine. The same as {@linkcode GodotEngine.stop}. */
  stop(): void

  /**
   * Mounts a `.pck` or `.zip` into `res://`.
   * @param path A filesystem path, or a `bundle://` path from {@linkcode resolveBundledPath}.
   * @param replaceFiles Whether its files replace existing ones. Defaults to `true`.
   * @param offset Where the pack starts in the file, in bytes. Defaults to `0`.
   * @returns Whether the pack was mounted.
   */
  loadPack(path: string, replaceFiles?: boolean, offset?: number): boolean
  /** Returns the filesystem path behind `res://`. Empty if the project runs from a pack. */
  getResourcePath(): string
  /** Returns the filesystem path behind `user://`. */
  getUserDataPath(): string

  /** Returns an engine singleton or registered autoload singleton, such as `Input`, or `undefined` if there is none. */
  getSingleton(name: string): GodotObject | undefined
  /** Returns the main loop, or `undefined` before the project created it. */
  getMainLoop(): GodotObject | undefined
  /** Returns the main loop if it is a `SceneTree`, and `undefined` otherwise. */
  getSceneTree(): GodotObject | undefined
  /** Returns the scene tree's root window, or `undefined` without a scene tree. */
  getRoot(): GodotObject | undefined
  /**
   * Creates an object of a built-in class, or returns `undefined` if the class does not exist or is abstract.
   * Add nodes to the tree or {@linkcode GodotObject.free} them, because Godot does not collect them.
   */
  instantiateClass(className: string): GodotObject | undefined
  /** Loads a resource such as `res://player.tscn`, or returns `undefined` if it cannot be loaded. Blocks while loading. */
  loadResource(path: string): GodotObject | undefined
  /** Replaces the current scene with the one at `path`. Returns Godot's `Error` code, which is `0` on success. */
  changeSceneToFile(path: string): number
  /** Replaces the current scene with a loaded `PackedScene`. Returns Godot's `Error` code, which is `0` on success. */
  changeSceneToPacked(packedScene: GodotObject): number

  /** Sends a touch to Godot. A {@linkcode GodotView} already forwards the touches it receives. */
  dispatchTouch(event: GodotTouchEvent): void
  /** Sends a key press or release to Godot. */
  dispatchKey(event: GodotKeyEvent): void
  /**
   * Presses or releases an action of the project's input map.
   * @param strength The strength from 0 to 1. Defaults to 1.
   */
  dispatchAction(action: string, pressed: boolean, strength?: number): void
  /**
   * Moves a joypad axis.
   * @param device The joypad's index, starting at `0`.
   * @param axis The value of Godot's `JoyAxis` enum.
   * @param value The position from -1 to 1.
   */
  dispatchJoypadAxis(device: number, axis: number, value: number): void
  /**
   * Presses or releases a joypad button.
   * @param device The joypad's index, starting at `0`.
   * @param button The value of Godot's `JoyButton` enum.
   * @param pressure The pressure from 0 to 1. Defaults to 1 when pressed.
   */
  dispatchJoypadButton(device: number, button: number, pressed: boolean, pressure?: number): void

  /** Returns performance figures for the most recent frame. */
  getFrameStats(): GodotFrameStats
  /** Limits the frame rate. `0` removes the limit. */
  setMaxFps(fps: number): void
  /** Scales how fast game time passes. `1` is normal speed. */
  setTimeScale(scale: number): void

  /** Observes lines Godot prints, including errors and warnings. Returns a function that stops observing. */
  onLog(listener: (message: GodotLogMessage) => void): () => void
  /** Observes every frame after Godot processed it, with the seconds it advanced. Returns a function that stops observing. */
  onFrame(listener: (deltaSeconds: number) => void): () => void
  /**
   * Observes pausing, resuming and stopping. Returns a function that stops observing.
   * {@linkcode isStarted} and {@linkcode isPaused} already reflect the new state when the listener runs.
   */
  onStateChange(listener: (state: GodotState) => void): () => void
  /** Observes engine, script and shader errors. Returns a function that stops observing. */
  onError(listener: (error: GodotErrorEvent) => void): () => void

  /** Returns the names of all windows a {@linkcode GodotView} can show, including the main window's `main`. */
  listWindows(): string[]
  /**
   * Creates a window that a {@linkcode GodotView} with the same `windowName` shows.
   * @returns Godot's window ID.
   * @throws If the name is taken or {@linkcode GodotCapabilities.supportsEmbeddedWindows} is `false`.
   */
  createEmbeddedWindow(name: string): number
  /**
   * Destroys a window and its nodes. Views showing it become empty.
   * @throws If there is no such window, or it is the main window.
   */
  destroyEmbeddedWindow(name: string): void
}
