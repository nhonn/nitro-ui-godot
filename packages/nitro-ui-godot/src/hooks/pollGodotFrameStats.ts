import type { GodotInstance } from '../specs/GodotInstance.nitro'
import type { GodotFrameStats } from '../types/GodotFrameStats'

/** Reports frame stats now and every `intervalMs` until the engine stops. Returns a function that stops reporting. */
export function pollGodotFrameStats(
  instance: Pick<GodotInstance, 'isStarted' | 'getFrameStats'>,
  intervalMs: number,
  onStats: (stats: GodotFrameStats) => void,
): () => void {
  if (!(intervalMs > 0))
    throw new RangeError(`intervalMs must be greater than 0, but is ${intervalMs}.`)
  if (!instance.isStarted) return () => {}
  const timer = setInterval(() => {
    if (instance.isStarted) {
      onStats(instance.getFrameStats())
    } else {
      clearInterval(timer)
    }
  }, intervalMs)
  onStats(instance.getFrameStats())
  return () => clearInterval(timer)
}
