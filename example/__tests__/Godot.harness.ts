import { Platform } from 'nitro-ui-core'
import {
  color,
  GodotEngine,
  isGodotObject,
  resolveBundledPath,
  vec2,
  vec3,
  type GodotInstance,
  type GodotObject,
  type GodotState,
  type GodotValue,
} from 'nitro-ui-godot'
import {
  afterAll,
  afterEach,
  beforeAll,
  beforeEach,
  describe,
  expect,
  fn,
  it,
  waitFor,
} from 'nitro-ui-harness'

// Runs inside the example app against the native module. Name platform-only files `*.ios.harness.ts` or `*.android.harness.ts`.
// The fixture is `example/godot`. Its README lists every node, property, method and signal used here.

/** Starting the engine blocks the main thread while the project loads. */
const startTimeout = 30_000
const frameSeconds = 1 / 60

function startGodot(): GodotInstance {
  return GodotEngine.start({
    // iOS bundles the project directory. Android packages it, because Godot cannot run a directory from its assets.
    projectPath: resolveBundledPath(Platform.select({ ios: 'godot', android: 'godot-demo.zip' })),
    renderer: 'gl_compatibility',
    enableAudio: false,
  })
}

function describeValue(value: unknown): string {
  return value === null ? 'null' : typeof value
}

function expectObject(value: GodotValue | undefined): GodotObject {
  if (value === undefined || !isGodotObject(value)) {
    throw new Error(`Expected a GodotObject, but got ${describeValue(value)}.`)
  }
  return value
}

function expectBuffer(value: GodotValue): ArrayBuffer {
  if (!(value instanceof ArrayBuffer)) {
    throw new Error(`Expected an ArrayBuffer, but got ${describeValue(value)}.`)
  }
  return value
}

/** Copies the bytes, because the matchers do not compare the contents of an `ArrayBuffer`. */
function bytesOf(buffer: ArrayBuffer): number[] {
  return Array.from(new Uint8Array(buffer))
}

function getNode(godot: GodotInstance, path: string): GodotObject {
  return expectObject(expectObject(godot.getRoot()).callMethod('get_node', [path]))
}

/** Shows the fixture demo and returns its node with the default values. */
function showBridgeTest(godot: GodotInstance): GodotObject {
  const main = getNode(godot, '/root/Main')
  if (main.getProperty('active_demo') !== 'bridge_test') {
    expect(main.callMethod('show_demo', ['bridge_test'])).toBe(true)
  }
  const bridge = getNode(godot, '/root/Main/Stage/BridgeTest')
  bridge.callMethod('reset', [])
  return bridge
}

function delay(milliseconds: number): Promise<void> {
  return new Promise((resolve) => setTimeout(resolve, milliseconds))
}

// The engine survives JavaScript reloads, so an earlier run or file may have left it running.
beforeAll(() => GodotEngine.stop())
afterAll(() => GodotEngine.stop())

describe('GodotEngine', () => {
  beforeEach(() => GodotEngine.stop())

  it('reports its version and capabilities before it starts', () => {
    const version = GodotEngine.getVersion()
    expect(version.major).toBe(4)
    expect(version.minor).toBeGreaterThanOrEqual(0)
    expect(version.status).not.toBe('')
    expect(version.displayName).toContain(`${version.major}.${version.minor}`)

    const capabilities = GodotEngine.getPlatformCapabilities()
    expect(capabilities.availableRenderers).toContain('gl_compatibility')
    expect(capabilities.supportsRestart).toBe(true)

    expect(GodotEngine.isRunning()).toBe(false)
    expect(GodotEngine.getInstance()).toBeUndefined()
  })

  it(
    'starts one engine',
    () => {
      const godot = startGodot()
      expect(GodotEngine.isRunning()).toBe(true)
      expect(godot.isStarted).toBe(true)
      expect(godot.isPaused).toBe(false)
      expect(GodotEngine.getInstance()?.isStarted).toBe(true)
      expect(() => startGodot()).toThrow('already running')
      expect(godot.isStarted).toBe(true)
    },
    startTimeout,
  )

  it(
    'stops and starts again',
    () => {
      const first = startGodot()
      const states: GodotState[] = []
      first.onStateChange((state) => states.push(state))
      first.stop()
      expect(states).toEqual(['stopped'])
      expect(first.isStarted).toBe(false)
      expect(GodotEngine.isRunning()).toBe(false)
      expect(GodotEngine.getInstance()).toBeUndefined()

      const second = startGodot()
      expect(second.isStarted).toBe(true)
      expect(first.isStarted).toBe(false)
      expect(showBridgeTest(second).getProperty('int_value')).toBe(42)
    },
    startTimeout,
  )
})

describe('GodotInstance', () => {
  let godot: GodotInstance

  beforeAll(() => {
    godot = GodotEngine.getInstance() ?? startGodot()
  })
  afterEach(() => godot.resume())

  it('pauses and resumes the frame loop', async () => {
    const states: GodotState[] = []
    const stopObservingState = godot.onStateChange((state) => states.push(state))
    const onFrame = fn((_deltaSeconds: number) => {})
    const stopObservingFrames = godot.onFrame(onFrame)
    await waitFor(() => expect(onFrame).toHaveBeenCalled())

    godot.pause()
    expect(godot.isPaused).toBe(true)
    expect(godot.isStarted).toBe(true)
    expect(GodotEngine.isRunning()).toBe(true)
    onFrame.mockClear()
    await delay(200)
    expect(onFrame).not.toHaveBeenCalled()

    godot.resume()
    expect(godot.isPaused).toBe(false)
    await waitFor(() => expect(onFrame).toHaveBeenCalled())
    expect(states).toEqual(['paused', 'running'])

    stopObservingFrames()
    stopObservingState()
  })

  it('steps frames while paused', () => {
    godot.pause()
    const onFrame = fn((_deltaSeconds: number) => {})
    const stopObserving = godot.onFrame(onFrame)
    for (let count = 1; count <= 3; count++) {
      expect(godot.step(frameSeconds)).toBe(true)
      expect(onFrame).toHaveBeenCalledTimes(count)
    }
    expect(godot.isPaused).toBe(true)

    stopObserving()
    godot.step(frameSeconds)
    expect(onFrame).toHaveBeenCalledTimes(3)
    expect(() => godot.step(-1)).toThrow('deltaSeconds')
  })

  it('advances game time by stepping', () => {
    const bridge = showBridgeTest(godot)
    godot.pause()
    const onPing = fn((_args: GodotValue[]) => {})
    const disconnect = bridge.connectSignal('ping', onPing)
    bridge.callMethod('trigger_signal_later', ['later', 0.1])
    expect(onPing).not.toHaveBeenCalled()

    // A step's length is an estimate, so this allows far more steps than needed.
    for (let step = 0; step < 200 && onPing.mock.calls.length === 0; step++) {
      godot.step(frameSeconds)
    }
    expect(onPing).toHaveBeenCalledTimes(1)
    expect(onPing).toHaveBeenCalledWith(['later', 1])
    disconnect()
  })

  it('returns frame stats', () => {
    showBridgeTest(godot)
    godot.step(frameSeconds)
    const stats = godot.getFrameStats()
    for (const value of [
      stats.fps,
      stats.processTimeMs,
      stats.physicsTimeMs,
      stats.framesDrawn,
      stats.drawCallCount,
      stats.primitiveCount,
      stats.staticMemoryBytes,
      stats.videoMemoryBytes,
    ]) {
      expect(Number.isFinite(value)).toBe(true)
      expect(value).toBeGreaterThanOrEqual(0)
    }
    // At least the root, Main, Stage and BridgeTest.
    expect(stats.nodeCount).toBeGreaterThanOrEqual(4)
    expect(stats.objectCount).toBeGreaterThanOrEqual(stats.nodeCount)
  })

  it('counts new nodes in the frame stats', () => {
    const bridge = showBridgeTest(godot)
    // Without frames in between, only this test changes the tree.
    godot.pause()
    const before = godot.getFrameStats().nodeCount
    bridge.callMethod('spawn_child', ['Counted'])
    expect(godot.getFrameStats().nodeCount).toBe(before + 1)
  })
})

describe('BridgeTest', () => {
  let godot: GodotInstance
  let bridge: GodotObject

  beforeAll(() => {
    godot = GodotEngine.getInstance() ?? startGodot()
  })
  beforeEach(() => {
    bridge = showBridgeTest(godot)
  })

  describe('scene', () => {
    it('finds nodes by path', () => {
      const main = getNode(godot, '/root/Main')
      expect(main.isValid()).toBe(true)
      expect(main.getClassName()).toBe('Node')
      expect(main.isClass('Node')).toBe(true)
      expect(main.isClass('Node3D')).toBe(false)
      expect(main.getProperty('active_demo')).toBe('bridge_test')

      const demo = expectObject(main.callMethod('get_demo', []))
      expect(demo.getInstanceId()).toBe(bridge.getInstanceId())
      expect(demo.getProperty('name')).toBe('BridgeTest')
      expect(
        expectObject(godot.getRoot()).callMethod('get_node_or_null', ['/root/Missing']),
      ).toBeNull()
    })

    it('switches demos', () => {
      const main = getNode(godot, '/root/Main')
      expect(main.callMethod('show_demo', ['perf_stress'])).toBe(true)
      expect(main.getProperty('active_demo')).toBe('perf_stress')
      expect(getNode(godot, '/root/Main/Stage/PerfStress').isClass('Node2D')).toBe(true)

      const next = showBridgeTest(godot)
      expect(main.getProperty('active_demo')).toBe('bridge_test')
      expect(next.getInstanceId()).not.toBe(bridge.getInstanceId())
    })

    it('restores the defaults with reset()', () => {
      bridge.setProperty('int_value', 1)
      bridge.setProperty('string_value', 'changed')
      bridge.callMethod('spawn_child', ['Kid'])
      bridge.callMethod('trigger_signal', ['ignored'])
      bridge.callMethod('reset', [])
      expect(bridge.getProperty('int_value')).toBe(42)
      expect(bridge.getProperty('string_value')).toBe('Hello from Godot')
      expect(bridge.getProperty('ping_count')).toBe(0)
      expect(bridge.callMethod('get_child_names', [])).toEqual([])
    })
  })

  describe('properties', () => {
    const defaults: [name: string, value: GodotValue][] = [
      ['int_value', 42],
      ['float_value', 1.5],
      ['bool_value', true],
      ['string_value', 'Hello from Godot'],
      ['vector2_value', vec2(3, 4)],
      ['vector3_value', vec3(1, 2, 3)],
      ['color_value', color(0.25, 0.5, 0.75, 1)],
      ['array_value', [1, 'two', 3.5, true, null]],
      [
        'dictionary_value',
        { name: 'Godot', major: 4, tags: ['engine', '2d', '3d'], nested: { ok: true } },
      ],
    ]
    for (const [name, value] of defaults) {
      it(`reads ${name}`, () => {
        expect(bridge.hasProperty(name)).toBe(true)
        expect(bridge.getProperty(name)).toEqual(value)
      })
    }

    // Vector and color components are 32-bit floats, so these values are exact in binary.
    const changes: [name: string, values: GodotValue[]][] = [
      ['int_value', [0, -7, Number.MAX_SAFE_INTEGER, 2n ** 60n]],
      ['float_value', [0.1, -2.5, 3]],
      ['bool_value', [false, true]],
      ['string_value', ['', 'Xin chào 🎮\nline two']],
      ['vector2_value', [vec2(10.5, -20.25)]],
      ['vector3_value', [vec3(-1.5, 0, 1024.125)]],
      ['color_value', [color(1, 0, 0.5, 0.25), color(2, 0, 0)]],
      ['array_value', [[], [1, [2, ['three', null]], vec2(1, 2), { key: false }]]],
      ['dictionary_value', [{}, { list: [1, 2], deep: { position: vec3(1, 2, 3), none: null } }]],
    ]
    for (const [name, values] of changes) {
      it(`writes ${name}`, () => {
        for (const value of values) {
          bridge.setProperty(name, value)
          expect(bridge.getProperty(name)).toEqual(value)
        }
      })
    }

    it('rounds vector components to 32-bit floats', () => {
      bridge.setProperty('vector2_value', vec2(0.1, 0.2))
      expect(bridge.getProperty('vector2_value')).toEqual(vec2(Math.fround(0.1), Math.fround(0.2)))
    })

    it('rejects unknown properties and wrong types', () => {
      expect(bridge.hasProperty('missing_value')).toBe(false)
      expect(() => bridge.getProperty('missing_value')).toThrow('missing_value')
      expect(() => bridge.setProperty('missing_value', 1)).toThrow('missing_value')
      expect(() => bridge.setProperty('vector2_value', 'text')).toThrow('vector2_value')
      expect(bridge.getProperty('vector2_value')).toEqual(vec2(3, 4))
    })
  })

  describe('methods', () => {
    it('passes numbers and vectors', () => {
      expect(bridge.callMethod('add_numbers', [2, 3])).toBe(5)
      expect(bridge.callMethod('add_numbers', [0.5, -0.25])).toBe(0.25)
      expect(bridge.callMethod('compute_distance', [vec2(0, 0), vec2(3, 4)])).toBe(5)
    })

    const echoed: [typeName: string, value: GodotValue][] = [
      ['Nil', null],
      ['bool', false],
      ['int', 7],
      ['float', 7.5],
      ['String', 'text'],
      ['Vector2', vec2(1.5, 2.5)],
      ['Vector3', vec3(1.5, 2.5, 3.5)],
      ['Color', color(0.25, 0.5, 0.75, 1)],
      ['Array', [1, 'two', [3]]],
      ['Dictionary', { a: 1, b: { c: [true, null] } }],
    ]
    for (const [typeName, value] of echoed) {
      it(`echoes a ${typeName}`, () => {
        expect(bridge.callMethod('get_type_name', [value])).toBe(typeName)
        expect(bridge.callMethod('echo_value', [value])).toEqual(value)
      })
    }

    it('echoes an object', () => {
      const echo = expectObject(bridge.callMethod('echo_value', [bridge]))
      expect(echo.getInstanceId()).toBe(bridge.getInstanceId())
    })

    it('returns spawned nodes', () => {
      const kid = expectObject(bridge.callMethod('spawn_child', ['Kid']))
      expect(kid.getClassName()).toBe('Node')
      expect(kid.getProperty('name')).toBe('Kid')
      const found = getNode(godot, '/root/Main/Stage/BridgeTest/Spawned/Kid')
      expect(found.getInstanceId()).toBe(kid.getInstanceId())

      bridge.callMethod('spawn_child', ['Kid'])
      expect(bridge.callMethod('get_child_names', [])).toEqual(['Kid', 'Kid2'])
    })

    it('rejects unknown methods and wrong arguments', () => {
      expect(bridge.hasMethod('add_numbers')).toBe(true)
      expect(bridge.hasMethod('missing_method')).toBe(false)
      expect(() => bridge.callMethod('missing_method', [])).toThrow('missing_method')
      expect(() => bridge.callMethod('add_numbers', [1])).toThrow('at least 2 arguments')
      expect(() => bridge.callMethod('compute_distance', ['text', vec2(0, 0)])).toThrow(
        'must be Vector2',
      )
    })
  })

  describe('PackedByteArray', () => {
    it('round-trips a buffer', () => {
      const size = 64 * 1024
      const buffer = expectBuffer(bridge.callMethod('fill_buffer', [size]))
      expect(buffer.byteLength).toBe(size)
      const bytes = new Uint8Array(buffer)
      expect(bytes.every((byte, index) => byte === index % 256)).toBe(true)
      // Each run of 0 to 255 adds up to 32640.
      expect(bridge.callMethod('sum_buffer', [buffer])).toBe((size / 256) * 32640)
    })

    it('accepts a buffer created in JavaScript', () => {
      expect(bridge.callMethod('sum_buffer', [new Uint8Array([1, 2, 255]).buffer])).toBe(258)
    })

    it('passes empty buffers', () => {
      expect(expectBuffer(bridge.callMethod('fill_buffer', [0])).byteLength).toBe(0)
      expect(bridge.callMethod('sum_buffer', [new ArrayBuffer(0)])).toBe(0)
    })

    it('reads properties and methods with getPackedByteArray', () => {
      expect(bytesOf(bridge.getPackedByteArray('bytes_value'))).toEqual([0, 1, 2, 253, 254, 255])
      const buffer = bridge.getPackedByteArray('get_test_buffer')
      expect(buffer.byteLength).toBe(256)
      expect(bridge.callMethod('sum_buffer', [buffer])).toBe(32640)
      expect(() => bridge.getPackedByteArray('int_value')).toThrow('not a PackedByteArray')
    })

    it('writes properties', () => {
      bridge.setPackedByteArray('bytes_value', new Uint8Array([9, 8, 7]).buffer)
      expect(bytesOf(expectBuffer(bridge.getProperty('bytes_value')))).toEqual([9, 8, 7])
      bridge.setProperty('bytes_value', new Uint8Array([6, 5]).buffer)
      expect(bytesOf(bridge.getPackedByteArray('bytes_value'))).toEqual([6, 5])
    })

    it('keeps a shared buffer alive after Godot replaces the array', () => {
      const shared = bridge.getPackedByteArray('bytes_value')
      bridge.setPackedByteArray('bytes_value', new Uint8Array([1]).buffer)
      expect(bytesOf(shared)).toEqual([0, 1, 2, 253, 254, 255])
    })
  })

  describe('signals', () => {
    it('calls listeners until they disconnect', () => {
      const first = fn((_args: GodotValue[]) => {})
      const second = fn((_args: GodotValue[]) => {})
      const disconnectFirst = bridge.connectSignal('ping', first)
      const disconnectSecond = bridge.connectSignal('ping', second)

      // `trigger_signal` emits before it returns.
      bridge.callMethod('trigger_signal', ['one'])
      expect(first.mock.calls).toEqual([[['one', 1]]])
      expect(second.mock.calls).toEqual([[['one', 1]]])

      disconnectFirst()
      bridge.callMethod('trigger_signal', ['two'])
      expect(first).toHaveBeenCalledTimes(1)
      expect(second).toHaveBeenLastCalledWith(['two', 2])

      disconnectSecond()
      bridge.callMethod('trigger_signal', ['three'])
      expect(second).toHaveBeenCalledTimes(2)
      expect(bridge.getProperty('ping_count')).toBe(3)
      expect(() => disconnectFirst()).not.toThrow()
    })

    it('receives signals emitted by later frames', async () => {
      const onPing = fn((_args: GodotValue[]) => {})
      const disconnect = bridge.connectSignal('ping', onPing)
      bridge.callMethod('trigger_signal_later', ['later', 0.05])
      expect(onPing).not.toHaveBeenCalled()
      await waitFor(() => expect(onPing).toHaveBeenCalledWith(['later', 1]), { timeout: 3000 })
      disconnect()
    })

    it('passes structured values', () => {
      const onValue = fn((_args: GodotValue[]) => {})
      const disconnect = bridge.connectSignal('value_emitted', onValue)
      const value = { position: vec2(1, 2), tags: ['a', null] }
      bridge.callMethod('emit_value', [value])
      expect(onValue).toHaveBeenCalledWith([value])
      disconnect()
    })

    it('emits signals from JavaScript', () => {
      const onPing = fn((_args: GodotValue[]) => {})
      const disconnect = bridge.connectSignal('ping', onPing)
      expect(bridge.emitSignal('ping', ['from JS', 7])).toBe(0)
      expect(onPing).toHaveBeenCalledWith(['from JS', 7])
      disconnect()
    })

    it('rejects unknown signals', () => {
      expect(bridge.hasSignal('ping')).toBe(true)
      expect(bridge.hasSignal('missing_signal')).toBe(false)
      expect(() => bridge.connectSignal('missing_signal', () => {})).toThrow('missing_signal')
    })
  })

  describe('freed objects', () => {
    it('invalidates an object after free()', () => {
      const kid = expectObject(bridge.callMethod('spawn_child', ['Kid']))
      const sameKid = getNode(godot, '/root/Main/Stage/BridgeTest/Spawned/Kid')
      kid.free()
      for (const handle of [kid, sameKid]) {
        expect(handle.isValid()).toBe(false)
        expect(() => handle.getProperty('name')).toThrow('freed')
        expect(() => handle.callMethod('get_children', [])).toThrow('freed')
        expect(() => handle.free()).toThrow('freed')
      }
      expect(() => bridge.callMethod('echo_value', [kid])).toThrow('freed')
      expect(bridge.callMethod('get_child_names', [])).toEqual([])
    })

    it('invalidates an object that Godot freed', () => {
      const kid = expectObject(bridge.callMethod('spawn_child', ['Kid']))
      bridge.callMethod('clear_children', [])
      expect(kid.isValid()).toBe(false)
    })

    it('refuses to free a RefCounted object', () => {
      const resource = expectObject(godot.instantiateClass('Resource'))
      expect(() => resource.free()).toThrow('RefCounted')
      expect(resource.isValid()).toBe(true)
    })
  })
})

describe('after stop()', () => {
  it(
    'invalidates every handle, also in a new engine',
    () => {
      const stopped = GodotEngine.getInstance() ?? startGodot()
      const bridge = showBridgeTest(stopped)
      const resource = expectObject(stopped.instantiateClass('Resource'))
      const onPing = fn((_args: GodotValue[]) => {})
      const disconnect = bridge.connectSignal('ping', onPing)

      const expectInvalid = () => {
        expect(stopped.isStarted).toBe(false)
        expect(stopped.isPaused).toBe(false)
        expect(() => stopped.getRoot()).toThrow('stopped')
        expect(() => stopped.step()).toThrow('stopped')
        expect(() => stopped.getFrameStats()).toThrow('stopped')
        for (const handle of [bridge, resource]) {
          expect(handle.isValid()).toBe(false)
          expect(() => handle.getClassName()).toThrow('stopped')
          expect(() => handle.callMethod('get_class', [])).toThrow('stopped')
        }
        expect(() => bridge.getProperty('int_value')).toThrow('stopped')
      }

      stopped.stop()
      expectInvalid()
      expect(() => stopped.stop()).not.toThrow()
      expect(() => disconnect()).not.toThrow()

      const restarted = startGodot()
      expectInvalid()
      // Stopping through an old handle must not stop the new engine.
      stopped.stop()
      expect(restarted.isStarted).toBe(true)

      const newBridge = showBridgeTest(restarted)
      expect(newBridge.isValid()).toBe(true)
      expect(() => newBridge.callMethod('echo_value', [bridge])).toThrow('stopped')
      newBridge.callMethod('trigger_signal', ['new engine'])
      expect(onPing).not.toHaveBeenCalled()
    },
    startTimeout,
  )
})
