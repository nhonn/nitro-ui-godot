import type { GodotClasses } from '../generated/godot-api'
import type { GodotObject } from '../specs/GodotObject.nitro'
import type { GodotDictionaryShape, GodotValue } from '../types/GodotValue'
import type { GodotInput } from './GodotInput'
import type { GodotNodeProxy } from './GodotNodeProxy'
import type { GodotOutput, GodotOutputDictionary } from './GodotOutput'
import { getGodotNameCandidates } from './memberNames'

const objectsByProxy = new WeakMap<object, GodotObject>()
const proxiesByObject = new WeakMap<GodotObject, GodotNodeProxy>()
const identifier = /^[A-Za-z_]\w*$/

type Member = { property: string } | { call: (...args: GodotInput[]) => GodotOutput }

/** Whether a value is a proxy created by {@linkcode wrapGodotObject}. */
export function isGodotNodeProxy(value: unknown): value is GodotNodeProxy {
  return typeof value === 'object' && value !== null && objectsByProxy.has(value)
}

/** Whether a value is an unwrapped {@linkcode GodotObject}. */
export function isGodotObject(value: unknown): value is GodotObject {
  if (typeof value !== 'object' || value === null || objectsByProxy.has(value)) return false
  // No other value contains functions, so this avoids loading the native class.
  return 'callMethod' in value && typeof value.callMethod === 'function'
}

/** Replaces the proxies in a value with their objects, so it can be passed to a {@linkcode GodotObject}. */
export function unwrapGodotValue(value: GodotInput): GodotValue {
  if (typeof value !== 'object' || value === null) return value
  if (isGodotNodeProxy(value)) return value.raw
  if (value instanceof ArrayBuffer || isGodotObject(value)) return value
  if (isInputArray(value)) return value.map(unwrapGodotValue)
  if (ArrayBuffer.isView(value)) {
    throw new TypeError(
      'Typed arrays are not Godot values. Use packedByteArray(...) or another packed array helper.',
    )
  }
  if (value.$type !== undefined) return value
  const dictionary: GodotDictionaryShape = {}
  for (const [key, item] of Object.entries(value)) {
    if (item !== undefined) dictionary[key] = unwrapGodotValue(item)
  }
  return dictionary
}

/** Replaces the objects in a value returned by a {@linkcode GodotObject} with proxies. */
export function wrapGodotValue(value: GodotValue): GodotOutput {
  if (typeof value !== 'object' || value === null || value instanceof ArrayBuffer) return value
  if (isGodotObject(value)) return wrapGodotObject(value)
  if (Array.isArray(value)) return value.map(wrapGodotValue)
  if (value.$type !== undefined) return value
  const dictionary: GodotOutputDictionary = {}
  for (const [key, item] of Object.entries(value)) {
    if (item !== undefined) dictionary[key] = wrapGodotValue(item)
  }
  return dictionary
}

/**
 * Wraps an object so its members are available in camelCase. Wrapping the same reference again returns the same proxy.
 *
 * Pass a class name to check the object's class and get that class's members. For the members of a script,
 * declare an interface and pass it as the type argument, which is not checked at runtime.
 * @throws If the object is not an instance of `className`.
 * @example
 * ```ts
 * interface Player extends Godot.CharacterBody2D {
 *   health: number
 *   takeDamage(amount: number): void
 * }
 * const body = wrapGodotObject(object, 'CharacterBody2D')
 * const player = wrapGodotObject<Player>(object)
 * ```
 */
export function wrapGodotObject<Name extends keyof GodotClasses>(
  object: GodotObject | GodotNodeProxy,
  className: Name,
): GodotClasses[Name]
// The type argument names the members of a script, which nothing at runtime describes.
// eslint-disable-next-line @typescript-eslint/no-unnecessary-type-parameters
export function wrapGodotObject<T extends GodotNodeProxy = GodotNodeProxy>(
  object: GodotObject | GodotNodeProxy,
): T
export function wrapGodotObject(
  object: GodotObject | GodotNodeProxy,
  className?: string,
): GodotNodeProxy {
  const raw = isGodotNodeProxy(object) ? object.raw : object
  if (className !== undefined && !raw.isClass(className)) {
    throw new TypeError(`Expected a ${className}, but got a ${raw.getClassName()}.`)
  }
  const existing = proxiesByObject.get(raw)
  if (existing !== undefined) return existing
  const proxy = createProxy(raw)
  proxiesByObject.set(raw, proxy)
  objectsByProxy.set(proxy, raw)
  return proxy
}

/** Converts arguments, dropping trailing `undefined` ones so Godot uses their defaults. */
export function unwrapGodotArguments(args: readonly (GodotInput | undefined)[]): GodotValue[] {
  const count = args.findLastIndex((arg) => arg !== undefined) + 1
  return args.slice(0, count).map((arg, index) => {
    if (arg === undefined) {
      throw new TypeError(
        `Argument ${index + 1} is undefined, but a later argument is not. Pass a value or null.`,
      )
    }
    return unwrapGodotValue(arg)
  })
}

function createProxy(object: GodotObject): GodotNodeProxy {
  const connections = new Set<() => void>()
  // Found members only. A script attached later can add names that are missing now.
  const members = new Map<string, Member>()

  function call(method: string, ...args: GodotInput[]): GodotOutput {
    return wrapGodotValue(object.callMethod(method, unwrapGodotArguments(args)))
  }

  function findMember(name: string): Member | undefined {
    const known = members.get(name)
    if (known !== undefined) return known
    if (!identifier.test(name)) return undefined
    const candidates = getGodotNameCandidates(name)
    const property = candidates.find((candidate) => object.hasProperty(candidate))
    const method =
      property === undefined
        ? candidates.find((candidate) => object.hasMethod(candidate))
        : undefined
    let member: Member
    if (property !== undefined) {
      member = { property: property }
    } else if (method !== undefined) {
      member = { call: (...args) => call(method, ...args) }
    } else {
      return undefined
    }
    members.set(name, member)
    return member
  }

  function on(signal: string, listener: (...args: GodotOutput[]) => void): () => void {
    const name = getGodotNameCandidates(signal).find((candidate) => object.hasSignal(candidate))
    if (name === undefined) throw new Error(`${object.getClassName()} has no signal "${signal}".`)
    const disconnect = object.connectSignal(name, (args) => listener(...args.map(wrapGodotValue)))
    function stop() {
      if (connections.delete(stop)) disconnect()
    }
    connections.add(stop)
    return stop
  }

  function disconnectAll() {
    for (const stop of connections) stop()
  }

  const base: GodotNodeProxy = {
    raw: object,
    call: call,
    get: (property) => wrapGodotValue(object.getProperty(property)),
    set: (property, value) => object.setProperty(property, unwrapGodotValue(value)),
    on: on,
    once: (signal: string, listener: (...args: GodotOutput[]) => void) => {
      const stop = on(signal, (...args) => {
        stop()
        listener(...args)
      })
      return stop
    },
    disconnectAll: disconnectAll,
    free: () => {
      disconnectAll()
      object.free()
    },
    toString: () =>
      object.isValid()
        ? `${object.getClassName()}#${object.getInstanceId()}`
        : 'freed Godot object',
  }

  return new Proxy(base, {
    get(target, key) {
      if (typeof key === 'symbol' || Object.hasOwn(target, key)) return Reflect.get(target, key)
      // JavaScript looks these up on any object, for example in `await` and `JSON.stringify`.
      if (key === 'then' || key === 'toJSON') return undefined
      const member = findMember(key)
      if (member === undefined) return undefined
      return 'property' in member ? base.get(member.property) : member.call
    },
    set(target, key, value) {
      if (typeof key === 'symbol' || Object.hasOwn(target, key)) return false
      const member = findMember(key)
      if (member === undefined || !('property' in member)) {
        throw new TypeError(`${object.getClassName()} has no property "${key}".`)
      }
      base.set(member.property, value)
      return true
    },
  })
}

function isInputArray(value: GodotInput): value is readonly GodotInput[] {
  return Array.isArray(value)
}
