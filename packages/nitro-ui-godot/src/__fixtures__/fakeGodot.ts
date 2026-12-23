import type { GodotInstance } from '../specs/GodotInstance.nitro'
import type { GodotObject } from '../specs/GodotObject.nitro'
import type { GodotFrameStats } from '../types/GodotFrameStats'
import type { GodotState } from '../types/GodotState'
import type { GodotValue } from '../types/GodotValue'

interface FakeObjectOptions {
  /** The class and its base classes, starting with the class itself. */
  classes?: string[]
  properties?: Record<string, GodotValue>
  methods?: Record<string, (...args: GodotValue[]) => GodotValue>
  signals?: string[]
}

export interface FakeGodotObject extends GodotObject {
  /** Calls the connected listeners. */
  emit(signal: string, ...args: GodotValue[]): void
  countListeners(): number
}

/** An in-memory object with the behavior documented on {@linkcode GodotObject}. */
export function createFakeObject(options: FakeObjectOptions = {}): FakeGodotObject {
  const { classes = ['Object'], methods = {}, signals = [] } = options
  const properties = new Map(Object.entries(options.properties ?? {}))
  const listeners = new Map(
    signals.map((signal) => [signal, new Set<(args: GodotValue[]) => void>()]),
  )
  let isAlive = true
  function assertAlive() {
    if (!isAlive) throw new Error('The object was freed.')
  }
  function emit(signal: string, ...args: GodotValue[]) {
    for (const listener of listeners.get(signal) ?? []) listener(args)
  }
  function callMethod(name: string, args: GodotValue[]): GodotValue {
    assertAlive()
    const method = methods[name]
    if (method === undefined) throw new Error(`No method ${name}.`)
    return method(...args)
  }
  return {
    __type: undefined,
    toString: () => '[HybridObject GodotObject]',
    equals: () => false,
    dispose: () => {},
    isValid: () => isAlive,
    getClassName: () => classes[0] ?? 'Object',
    getInstanceId: () => 42n,
    isClass: (name) => classes.includes(name),
    free: () => {
      isAlive = false
    },
    getProperty: (name) => {
      assertAlive()
      const value = properties.get(name)
      if (value === undefined) throw new Error(`No property ${name}.`)
      return value
    },
    setProperty: (name, value) => {
      assertAlive()
      properties.set(name, value)
    },
    hasProperty: (name) => {
      assertAlive()
      return properties.has(name)
    },
    getPropertyList: () => [],
    callMethod: callMethod,
    callDeferred: callMethod,
    hasMethod: (name) => {
      assertAlive()
      return Object.hasOwn(methods, name)
    },
    getMethodList: () => [],
    connectSignal: (signal, listener) => {
      assertAlive()
      listeners.get(signal)?.add(listener)
      return () => listeners.get(signal)?.delete(listener)
    },
    emitSignal: (signal, args) => {
      emit(signal, ...args)
      return 0
    },
    hasSignal: (signal) => listeners.has(signal),
    getSignalList: () => signals,
    getPackedByteArray: () => new ArrayBuffer(0),
    setPackedByteArray: () => {},
    emit: emit,
    countListeners: () => [...listeners.values()].reduce((count, set) => count + set.size, 0),
  }
}

const emptyStats: GodotFrameStats = {
  fps: 60,
  processTimeMs: 1,
  physicsTimeMs: 1,
  framesDrawn: 1,
  drawCallCount: 1,
  primitiveCount: 1,
  objectCount: 1,
  nodeCount: 1,
  staticMemoryBytes: 0,
  videoMemoryBytes: 0,
}

export interface FakeGodotInstance extends GodotInstance {
  countStateListeners(): number
}

/** An in-memory engine with the behavior documented on {@linkcode GodotInstance}. */
export function createFakeInstance(
  singletons: Record<string, GodotObject> = {},
): FakeGodotInstance {
  const stateListeners = new Set<(state: GodotState) => void>()
  let state: GodotState = 'running'
  function setState(next: GodotState) {
    if (state === next) return
    state = next
    for (const listener of stateListeners) listener(next)
  }
  function assertStarted() {
    if (state === 'stopped') throw new Error('The engine stopped.')
  }
  return {
    __type: undefined,
    toString: () => '[HybridObject GodotInstance]',
    equals: () => false,
    dispose: () => {},
    get isStarted() {
      return state !== 'stopped'
    },
    get isPaused() {
      return state === 'paused'
    },
    pause: () => {
      assertStarted()
      setState('paused')
    },
    resume: () => {
      assertStarted()
      setState('running')
    },
    step: () => true,
    stop: () => setState('stopped'),
    loadPack: () => true,
    getResourcePath: () => '',
    getUserDataPath: () => '',
    getSingleton: (name) => {
      assertStarted()
      return singletons[name]
    },
    getMainLoop: () => undefined,
    getSceneTree: () => undefined,
    getRoot: () => undefined,
    instantiateClass: () => undefined,
    loadResource: () => undefined,
    changeSceneToFile: () => 0,
    changeSceneToPacked: () => 0,
    dispatchTouch: () => {},
    dispatchKey: () => {},
    dispatchAction: () => {},
    dispatchJoypadAxis: () => {},
    dispatchJoypadButton: () => {},
    getFrameStats: () => {
      assertStarted()
      return emptyStats
    },
    setMaxFps: () => {},
    setTimeScale: () => {},
    onLog: () => () => {},
    onFrame: () => () => {},
    onStateChange: (listener) => {
      assertStarted()
      stateListeners.add(listener)
      return () => stateListeners.delete(listener)
    },
    onError: () => () => {},
    listWindows: () => ['main'],
    createEmbeddedWindow: () => 1,
    destroyEmbeddedWindow: () => {},
    countStateListeners: () => stateListeners.size,
  }
}
