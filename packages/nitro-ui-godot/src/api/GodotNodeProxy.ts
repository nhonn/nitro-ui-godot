import type { GodotObject } from '../specs/GodotObject.nitro'
import type { GodotInput } from './GodotInput'
import type { GodotOutput } from './GodotOutput'

/** Key of the type-only member that maps a class's signal names to their arguments. It never exists at runtime. */
export declare const godotSignals: unique symbol

/** The signals the class `T` declares, by camelCase name. */
export type GodotSignalsOf<T extends GodotNodeProxy> = NonNullable<T[typeof godotSignals]>

/** The arguments of the signal `Name` of `T`, or any arguments if the name is unknown. */
export type GodotSignalArgs<T extends GodotNodeProxy, Name> = Name extends keyof GodotSignalsOf<T>
  ? GodotSignalsOf<T>[Name] extends infer Args extends unknown[]
    ? Args
    : never
  : GodotOutput[]

/**
 * A Godot object with camelCase members, created by {@linkcode wrapGodotObject}.
 *
 * Reading a property or calling a method asks Godot for the member, including members of attached scripts.
 * `Godot.Node` and the other generated types describe the members of built-in classes.
 *
 * Structured values are copies. Changing `node.position.x` does nothing, so assign a new `position`.
 * @example
 * ```ts
 * const player = wrapGodotObject(object, 'CharacterBody2D')
 * player.position = vec2(10, 20)
 * player.moveAndSlide()
 * player.call('take_damage', 5)
 * const stop = player.on('visibilityChanged', () => console.log(player.visible))
 * ```
 */
export interface GodotNodeProxy {
  readonly [godotSignals]?: object
  /** The underlying object. */
  readonly raw: GodotObject
  /** Calls a method by its exact Godot name, such as `take_damage`. */
  call(method: string, ...args: GodotInput[]): GodotOutput
  /** Reads a property by its exact Godot name, such as `global_position`. */
  get(property: string): GodotOutput
  /** Sets a property by its exact Godot name, such as `global_position`. */
  set(property: string, value: GodotInput): void
  /**
   * Observes a signal by its camelCase or Godot name. Returns a function that stops observing.
   * {@linkcode free} and {@linkcode disconnectAll} also stop it.
   * @throws If there is no such signal.
   */
  on<Name extends keyof GodotSignalsOf<this> & string>(
    signal: Name,
    listener: (...args: GodotSignalArgs<this, Name>) => void,
  ): () => void
  on(signal: string, listener: (...args: GodotOutput[]) => void): () => void
  /** Observes the next emission of a signal. Returns a function that stops waiting for it. */
  once<Name extends keyof GodotSignalsOf<this> & string>(
    signal: Name,
    listener: (...args: GodotSignalArgs<this, Name>) => void,
  ): () => void
  once(signal: string, listener: (...args: GodotOutput[]) => void): () => void
  /** Stops every listener added through this proxy. */
  disconnectAll(): void
  /** Stops every listener added through this proxy and frees the object. See {@linkcode GodotObject.free}. */
  free(): void
  /** Returns the class and instance ID for debugging. Never throws. */
  toString(): string
}
