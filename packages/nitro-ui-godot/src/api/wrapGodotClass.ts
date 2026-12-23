import type { GodotStatics } from '../generated/godot-api'
import type { GodotInstance } from '../specs/GodotInstance.nitro'
import type { GodotInput } from './GodotInput'
import type { GodotOutput } from './GodotOutput'
import { getGodotSingleton } from './getGodotSingleton'
import { getGodotNameCandidates } from './memberNames'

/**
 * Returns the static methods of a class in camelCase, such as `FileAccess.open`.
 * @throws If the engine stopped.
 * @example
 * ```ts
 * const files = wrapGodotClass(godot, 'FileAccess')
 * const file = files.open('user://save.json', Godot.FileAccessModeFlags.READ)
 * ```
 */
export function wrapGodotClass<Name extends keyof GodotStatics>(
  instance: GodotInstance,
  className: Name,
): GodotStatics[Name]
export function wrapGodotClass(instance: GodotInstance, className: string): object {
  const classes = getGodotSingleton(instance, 'ClassDB')
  if (classes === undefined) throw new Error('The Godot engine is not running.')
  const methods = new Map<string, (...args: GodotInput[]) => GodotOutput>()
  return new Proxy(
    {},
    {
      get(_, key) {
        if (typeof key === 'symbol' || key === 'then' || key === 'toJSON') return undefined
        const known = methods.get(key)
        if (known !== undefined) return known
        const name = getGodotNameCandidates(key).find((candidate) =>
          classes.classHasMethod(className, candidate),
        )
        if (name === undefined) return undefined
        const method = (...args: GodotInput[]) => classes.classCallStatic(className, name, ...args)
        methods.set(key, method)
        return method
      },
    },
  )
}
