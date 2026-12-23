import { useCallback, useSyncExternalStore } from 'react'
import type { GodotNodeProxy } from '../api/GodotNodeProxy'
import { getGodotSingleton } from '../api/getGodotSingleton'
import type { GodotSingletons } from '../generated/godot-api'
import type { GodotInstance } from '../specs/GodotInstance.nitro'

/**
 * Returns an engine singleton such as `Input`. Returns `undefined` without a running instance, or if there is
 * no such singleton. The same proxy is returned until the engine stops.
 * @example
 * ```tsx
 * const input = useGodotSingleton(instance, 'Input')
 * return <Button onPress={() => input?.actionPress('jump')} />
 * ```
 */
export function useGodotSingleton<Name extends keyof GodotSingletons>(
  instance: GodotInstance | undefined,
  name: Name,
): GodotSingletons[Name] | undefined
export function useGodotSingleton(
  instance: GodotInstance | undefined,
  name: string,
): GodotNodeProxy | undefined
export function useGodotSingleton(
  instance: GodotInstance | undefined,
  name: string,
): GodotNodeProxy | undefined {
  const subscribe = useCallback(
    (listener: () => void) => {
      if (instance === undefined || !instance.isStarted) return () => {}
      return instance.onStateChange(listener)
    },
    [instance],
  )
  return useSyncExternalStore(subscribe, () =>
    instance === undefined ? undefined : getGodotSingleton(instance, name),
  )
}
