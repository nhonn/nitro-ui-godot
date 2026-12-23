import { useEffect, useState } from 'react'
import type { GodotInstance } from '../specs/GodotInstance.nitro'
import type { GodotFrameStats } from '../types/GodotFrameStats'
import { pollGodotFrameStats } from './pollGodotFrameStats'

/**
 * Returns the engine's frame stats and renders again with new ones every `intervalMs`.
 * Returns `undefined` until there is an instance.
 * @param intervalMs The time between updates, in milliseconds. Defaults to 1000.
 * @example
 * ```tsx
 * const { instance } = useGodotEngine(options)
 * const stats = useGodotFrameStats(instance, 500)
 * return <Text>{stats?.fps ?? '-'} fps</Text>
 * ```
 */
export function useGodotFrameStats(
  instance: GodotInstance | undefined,
  intervalMs = 1000,
): GodotFrameStats | undefined {
  const [latest, setLatest] = useState<{ instance: GodotInstance; stats: GodotFrameStats }>()
  useEffect(() => {
    if (instance === undefined) return undefined
    return pollGodotFrameStats(instance, intervalMs, (stats) =>
      setLatest({ instance: instance, stats: stats }),
    )
  }, [instance, intervalMs])
  // Stats of a previous engine say nothing about this one.
  return latest !== undefined && latest.instance === instance ? latest.stats : undefined
}
