import { useCallback, useLayoutEffect, useRef, useSyncExternalStore } from 'react'
import { GodotEngine } from '../specs/GodotEngine.nitro'
import type { GodotInstance } from '../specs/GodotInstance.nitro'
import type { GodotEngineOptions } from '../types/GodotEngineOptions'
import { createGodotEngineStore, type GodotEngineSnapshot } from './createGodotEngineStore'

const store = createGodotEngineStore(() => GodotEngine)

/** Options for {@linkcode useGodotEngine}. */
export interface UseGodotEngineOptions extends GodotEngineOptions {
  /** Whether the engine starts when the component mounts. Defaults to `true`. */
  autoStart?: boolean
}

/** The engine's state and controls, returned by {@linkcode useGodotEngine}. */
export interface UseGodotEngineResult extends GodotEngineSnapshot {
  /** Starts the engine with the latest options, or returns the running one. Sets `error` if starting fails. */
  start: () => GodotInstance | undefined
  /** Stops the engine for the whole app. */
  stop: () => void
  /** Pauses the frame loop, rendering and audio. */
  pause: () => void
  /** Resumes after `pause`. */
  resume: () => void
}

/**
 * Starts the engine and returns its state and controls.
 *
 * The app has one engine, so every component using this hook shares it. An engine that is already running,
 * for example after a reload, is reused with the options it was started with. Unmounting does not stop it:
 * call `stop()` when the app is done with it, because some platforms cannot start it again.
 * @example
 * ```tsx
 * function Game() {
 *   const { error, isPaused, pause, resume } = useGodotEngine({ projectPath: resolveBundledPath('game.pck') })
 *   if (error !== undefined) return <Text>{error.message}</Text>
 *   return <GodotView layout={{ flex: 1 }} />
 * }
 * ```
 */
export function useGodotEngine({
  autoStart = true,
  ...options
}: UseGodotEngineOptions): UseGodotEngineResult {
  const snapshot = useSyncExternalStore(store.subscribe, store.getSnapshot)
  const latestOptions = useRef(options)
  useLayoutEffect(() => {
    latestOptions.current = options
  })
  const start = useCallback(() => store.start(latestOptions.current), [])
  useLayoutEffect(() => {
    if (autoStart) start()
  }, [autoStart, start])
  return { ...snapshot, start: start, stop: store.stop, pause: store.pause, resume: store.resume }
}
