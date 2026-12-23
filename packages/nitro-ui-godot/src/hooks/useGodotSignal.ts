import { useEffect, useEffectEvent } from 'react'
import type { GodotNodeProxy, GodotSignalArgs, GodotSignalsOf } from '../api/GodotNodeProxy'
import type { GodotOutput } from '../api/GodotOutput'
import { wrapGodotObject } from '../api/wrapGodotObject'
import type { GodotObject } from '../specs/GodotObject.nitro'

/**
 * Calls `handler` with a signal's arguments every time it is emitted, until the component unmounts.
 * The latest `handler` is always called, so it does not need `useCallback`.
 * @param object The object to observe. Nothing is observed while it is `undefined` or `null`.
 * @param signalName The signal's camelCase or Godot name. The hook throws if there is no such signal.
 * @example
 * ```tsx
 * useGodotSignal(player, 'bodyEntered', (body) => setTarget(body.name))
 * ```
 */
export function useGodotSignal<
  T extends GodotNodeProxy,
  Name extends keyof GodotSignalsOf<T> & string,
>(
  object: T | undefined | null,
  signalName: Name,
  handler: (...args: GodotSignalArgs<T, Name>) => void,
): void
export function useGodotSignal(
  object: GodotObject | GodotNodeProxy | undefined | null,
  signalName: string,
  handler: (...args: GodotOutput[]) => void,
): void
export function useGodotSignal(
  object: GodotObject | GodotNodeProxy | undefined | null,
  signalName: string,
  handler: (...args: GodotOutput[]) => void,
): void {
  const onSignal = useEffectEvent(handler)
  useEffect(() => {
    if (object === undefined || object === null) return undefined
    return wrapGodotObject(object).on(signalName, (...args: GodotOutput[]) => onSignal(...args))
  }, [object, signalName])
}
