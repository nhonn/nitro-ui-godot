import { Android, iOS, type HybridObject, type Int64 } from 'nitro-core'
import type { GodotMethodInfo } from '../types/GodotMethodInfo'
import type { GodotPropertyInfo } from '../types/GodotPropertyInfo'
import type { GodotValue } from '../types/GodotValue'

export * from '#nitro/GodotObject'

/**
 * A reference to any Godot object, such as a node, resource or singleton.
 *
 * It keeps a `RefCounted` object alive. It does not keep other objects alive: when Godot frees one,
 * {@linkcode isValid} returns `false` and every other method throws. Names use Godot's `snake_case`.
 * @example
 * ```ts
 * const player = godot.getRoot()?.callMethod('get_node', ['Main/Player'])
 * if (player instanceof GodotObject) {
 *   player.setProperty('position', { $type: 'Vector2', x: 10, y: 20 })
 *   const disconnect = player.connectSignal('died', () => showGameOver())
 * }
 * ```
 */
@iOS({
  language: 'c++',
  implementation: {
    className: 'HybridGodotObject',
    include: '<NitroUiGodot/HybridGodotObject.hpp>',
  },
})
@Android({
  language: 'c++',
  implementation: {
    className: 'HybridGodotObject',
    include: '<NitroUiGodot/HybridGodotObject.hpp>',
  },
})
export declare class GodotObject extends HybridObject {
  protected constructor()

  /** Whether the object still exists. Never throws. */
  isValid(): boolean
  /** Returns the built-in class, such as `CharacterBody2D`. */
  getClassName(): string
  /** Returns the ID that GDScript's `get_instance_id()` returns. It can be negative. */
  getInstanceId(): Int64
  /** Whether the object is an instance of a built-in class or its subclasses. */
  isClass(className: string): boolean
  /**
   * Frees the object immediately. Use `callMethod('queue_free', [])` for a node that may be in use.
   * @throws If the object is `RefCounted`, because Godot frees it with its last reference.
   */
  free(): void

  /**
   * Returns a property, including script variables.
   * @throws If there is no such property.
   */
  getProperty(name: string): GodotValue
  /**
   * Sets a property, including script variables.
   * @throws If there is no such property or the value has the wrong type.
   */
  setProperty(name: string, value: GodotValue): void
  hasProperty(name: string): boolean
  getPropertyList(): GodotPropertyInfo[]

  /**
   * Calls a method, including script methods, and returns its result, or `null` if it returns nothing.
   * @throws If there is no such method or the arguments do not match.
   */
  callMethod(name: string, args: GodotValue[]): GodotValue
  /** Calls a method at the end of the current frame, when changing the scene tree is safe. */
  callDeferred(name: string, args: GodotValue[]): void
  hasMethod(name: string): boolean
  getMethodList(): GodotMethodInfo[]

  /**
   * Calls `callback` with the signal's arguments every time it is emitted.
   * Returns a function that disconnects it. Freeing the object or reloading JavaScript also disconnects it.
   * @throws If there is no such signal.
   */
  connectSignal(signalName: string, callback: (args: GodotValue[]) => void): () => void
  /** Emits a signal. Returns Godot's `Error` code, which is `0` on success. */
  emitSignal(signalName: string, args: GodotValue[]): number
  hasSignal(signalName: string): boolean
  getSignalList(): string[]

  /**
   * Returns a `PackedByteArray` property, or the result of a method without parameters, without copying it.
   * The buffer shares Godot's memory. Treat it as read-only and copy it before changing it.
   * @throws If the value is not a `PackedByteArray`.
   */
  getPackedByteArray(propertyOrMethod: string): ArrayBuffer
  /** Sets a `PackedByteArray` property. Copies the bytes once, because Godot owns the memory of its arrays. */
  setPackedByteArray(property: string, data: ArrayBuffer): void
}
