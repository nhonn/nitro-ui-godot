import type { GodotSingletons } from '../generated/godot-api'
import type { GodotInstance } from '../specs/GodotInstance.nitro'
import type { GodotNodeProxy } from './GodotNodeProxy'
import { wrapGodotObject } from './wrapGodotObject'

const singletonsByInstance = new WeakMap<GodotInstance, Map<string, GodotNodeProxy>>()

/**
 * Returns an engine singleton such as `Input`, or `undefined` if there is none or the engine stopped.
 * Repeated calls return the same proxy.
 * @example
 * ```ts
 * getGodotSingleton(godot, 'Input')?.isActionPressed('jump')
 * ```
 */
export function getGodotSingleton<Name extends keyof GodotSingletons>(
  instance: GodotInstance,
  name: Name,
): GodotSingletons[Name] | undefined
export function getGodotSingleton(instance: GodotInstance, name: string): GodotNodeProxy | undefined
export function getGodotSingleton(
  instance: GodotInstance,
  name: string,
): GodotNodeProxy | undefined {
  if (!instance.isStarted) {
    singletonsByInstance.delete(instance)
    return undefined
  }
  let singletons = singletonsByInstance.get(instance)
  if (singletons === undefined) {
    singletons = new Map()
    singletonsByInstance.set(instance, singletons)
  }
  const known = singletons.get(name)
  if (known !== undefined) return known
  const object = instance.getSingleton(name)
  if (object === undefined) return undefined
  const singleton = wrapGodotObject(object)
  singletons.set(name, singleton)
  return singleton
}
