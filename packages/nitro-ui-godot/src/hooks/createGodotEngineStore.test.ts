import { describe, expect, mock, test } from 'bun:test'
import { createFakeInstance, type FakeGodotInstance } from '../__fixtures__/fakeGodot'
import { createGodotEngineStore } from './createGodotEngineStore'

function createHost(running?: FakeGodotInstance) {
  let instance = running
  const start = mock(() => {
    instance = createFakeInstance()
    return instance
  })
  return {
    start: start,
    stop: () => instance?.stop(),
    getInstance: () => (instance?.isStarted === true ? instance : undefined),
  }
}

const options = { projectPath: 'bundle://game.pck' }

describe('createGodotEngineStore', () => {
  test('starts the engine once', () => {
    const host = createHost()
    const store = createGodotEngineStore(() => host)
    expect(store.getSnapshot()).toEqual({
      instance: undefined,
      isRunning: false,
      isPaused: false,
      error: undefined,
    })
    const instance = store.start(options)
    expect(store.start(options)).toBe(instance)
    expect(host.start).toHaveBeenCalledTimes(1)
    expect(store.getSnapshot()).toMatchObject({ isRunning: true, isPaused: false })
  })

  test('reuses an engine that survived a reload', () => {
    const running = createFakeInstance()
    const host = createHost(running)
    const store = createGodotEngineStore(() => host)
    expect(store.getSnapshot().instance).toBe(running)
    expect(store.start(options)).toBe(running)
    expect(host.start).not.toHaveBeenCalled()
  })

  test('notifies once for each change, whoever causes it', () => {
    const running = createFakeInstance()
    const store = createGodotEngineStore(() => createHost(running))
    const listener = mock(() => {})
    store.subscribe(listener)
    store.pause()
    expect(store.getSnapshot()).toMatchObject({ isRunning: true, isPaused: true })
    running.resume()
    expect(store.getSnapshot().isPaused).toBe(false)
    running.stop()
    expect(store.getSnapshot()).toMatchObject({ instance: undefined, isRunning: false })
    expect(listener).toHaveBeenCalledTimes(3)
  })

  test('keeps the snapshot while nothing changes', () => {
    const host = createHost(createFakeInstance())
    const store = createGodotEngineStore(() => host)
    const snapshot = store.getSnapshot()
    store.subscribe(() => {})
    store.resume()
    expect(store.getSnapshot()).toBe(snapshot)
  })

  test('observes the engine only while something listens', () => {
    const running = createFakeInstance()
    const store = createGodotEngineStore(() => createHost(running))
    const stops = [store.subscribe(() => {}), store.subscribe(() => {})]
    expect(running.countStateListeners()).toBe(1)
    for (const stop of stops) stop()
    expect(running.countStateListeners()).toBe(0)
    running.pause()
    store.subscribe(() => {})
    expect(store.getSnapshot().isPaused).toBe(true)
  })

  test('reports a failed start until the next one succeeds', () => {
    const host = createHost()
    const store = createGodotEngineStore(() => host)
    const failure = new Error('No such project.')
    host.start.mockImplementationOnce(() => {
      throw failure
    })
    expect(store.start(options)).toBeUndefined()
    expect(store.getSnapshot()).toMatchObject({ isRunning: false, error: failure })
    expect(store.start(options)).toBeDefined()
    expect(store.getSnapshot().error).toBeUndefined()
  })
})
