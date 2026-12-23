import type { GodotEngine } from '../specs/GodotEngine.nitro'
import type { GodotInstance } from '../specs/GodotInstance.nitro'
import type { GodotEngineOptions } from '../types/GodotEngineOptions'

/** The part of {@linkcode GodotEngine} the store uses. */
export type GodotEngineHost = Pick<typeof GodotEngine, 'start' | 'stop' | 'getInstance'>

/** What the engine is doing. The same object is returned until something changes. */
export interface GodotEngineSnapshot {
  /** The engine, or `undefined` if it is not running. */
  readonly instance: GodotInstance | undefined
  /** Whether the engine is started, including while it is paused. */
  readonly isRunning: boolean
  readonly isPaused: boolean
  /** Why the last `start`, `stop`, `pause` or `resume` failed. The next one clears it. */
  readonly error: Error | undefined
}

/** Shares the state of the process-wide engine between components. */
export interface GodotEngineStore {
  getSnapshot: () => GodotEngineSnapshot
  subscribe: (listener: () => void) => () => void
  /** Starts the engine, or returns the running one. Returns `undefined` and sets `error` if starting fails. */
  start: (options: GodotEngineOptions) => GodotInstance | undefined
  stop: () => void
  pause: () => void
  resume: () => void
}

const stopped: GodotEngineSnapshot = {
  instance: undefined,
  isRunning: false,
  isPaused: false,
  error: undefined,
}

/** Creates the store. `getHost` is called on first use, so importing this package does not load the native engine. */
export function createGodotEngineStore(getHost: () => GodotEngineHost): GodotEngineStore {
  const listeners = new Set<() => void>()
  let snapshot: GodotEngineSnapshot | undefined
  let observed: { instance: GodotInstance; stop: () => void } | undefined

  function readSnapshot(error: Error | undefined): GodotEngineSnapshot {
    const instance = getHost().getInstance()
    if (instance === undefined || !instance.isStarted) return { ...stopped, error: error }
    return { instance: instance, isRunning: true, isPaused: instance.isPaused, error: error }
  }

  /** Observes the current engine while anything listens, and nothing otherwise. */
  function observe(instance: GodotInstance | undefined) {
    const target = listeners.size > 0 ? instance : undefined
    if (observed?.instance === target) return
    observed?.stop()
    observed = undefined
    if (target !== undefined) {
      observed = { instance: target, stop: target.onStateChange(() => update(getSnapshot().error)) }
    }
  }

  function update(error: Error | undefined) {
    const next = readSnapshot(error)
    const previous = snapshot
    observe(next.instance)
    if (
      previous !== undefined &&
      previous.instance === next.instance &&
      previous.isRunning === next.isRunning &&
      previous.isPaused === next.isPaused &&
      previous.error === next.error
    ) {
      return
    }
    snapshot = next
    for (const listener of listeners) listener()
  }

  function getSnapshot(): GodotEngineSnapshot {
    if (snapshot === undefined) snapshot = readSnapshot(undefined)
    return snapshot
  }

  function run(action: () => void) {
    let error: Error | undefined
    try {
      action()
    } catch (thrown) {
      error = thrown instanceof Error ? thrown : new Error(String(thrown))
    }
    update(error)
  }

  return {
    getSnapshot: getSnapshot,
    subscribe(listener) {
      listeners.add(listener)
      // Something else may have started or stopped the engine while nothing listened.
      update(getSnapshot().error)
      return () => {
        listeners.delete(listener)
        observe(getSnapshot().instance)
      }
    },
    start(options) {
      run(() => {
        const host = getHost()
        if (host.getInstance() === undefined) host.start(options)
      })
      return getSnapshot().instance
    },
    stop: () => run(() => getHost().stop()),
    pause: () => run(() => getHost().getInstance()?.pause()),
    resume: () => run(() => getHost().getInstance()?.resume()),
  }
}
