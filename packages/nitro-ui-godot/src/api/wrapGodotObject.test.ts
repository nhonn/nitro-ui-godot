import { describe, expect, mock, test } from 'bun:test'
import { createFakeInstance, createFakeObject } from '../__fixtures__/fakeGodot'
import type * as Godot from '../generated/godot-api'
import type { GodotValue } from '../types/GodotValue'
import { getGodotSingleton } from './getGodotSingleton'
import type { GodotNodeProxy } from './GodotNodeProxy'
import { vec2 } from './variants'
import { wrapGodotClass } from './wrapGodotClass'
import { isGodotNodeProxy, isGodotObject, wrapGodotObject } from './wrapGodotObject'

const nodeClasses = ['Node2D', 'CanvasItem', 'Node', 'Object']

interface Player extends Godot.Node2D {
  health: number
  takeDamage(amount: number, source?: GodotNodeProxy): void
}

describe('members', () => {
  test('reads and writes properties in camelCase', () => {
    const object = createFakeObject({
      classes: nodeClasses,
      properties: { global_position: vec2(1, 2) },
    })
    const node = wrapGodotObject(object, 'Node2D')
    expect(node.globalPosition).toEqual(vec2(1, 2))
    node.globalPosition = vec2(3, 4)
    expect(object.getProperty('global_position')).toEqual(vec2(3, 4))
  })

  test('calls methods in camelCase, including names with digits', () => {
    const getWorld2d = mock(() => null)
    const node = wrapGodotObject(
      createFakeObject({ classes: nodeClasses, methods: { get_world_2d: getWorld2d } }),
      'Node2D',
    )
    expect(node.getWorld2d()).toBeNull()
    expect(getWorld2d).toHaveBeenCalledTimes(1)
  })

  test('supports script members through an interface and through call', () => {
    const takeDamage = mock((..._args: GodotValue[]) => null)
    const object = createFakeObject({
      properties: { health: 10 },
      methods: { take_damage: takeDamage },
    })
    const player = wrapGodotObject<Player>(object)
    expect(player.health).toBe(10)
    player.takeDamage(5)
    player.takeDamage(6, undefined)
    player.call('take_damage', 7, player)
    expect(takeDamage.mock.calls).toEqual([[5], [6], [7, object]])
  })

  test('rejects undefined before another argument', () => {
    const player = wrapGodotObject<Player>(
      createFakeObject({ methods: { take_damage: () => null } }),
    )
    // @ts-expect-error The first argument is required.
    expect(() => player.takeDamage(undefined, player)).toThrow('Argument 1 is undefined')
  })

  test('unknown members are undefined and cannot be set', () => {
    const player = wrapGodotObject<Player>(createFakeObject({ classes: ['Node'] }))
    expect(player.health).toBeUndefined()
    expect(() => {
      player.health = 1
    }).toThrow('Node has no property "health".')
  })

  test('finds members a script adds later', () => {
    const methods: Record<string, () => null> = {}
    const player = wrapGodotObject<Player>(createFakeObject({ methods: methods }))
    expect(() => player.takeDamage(1)).toThrow(TypeError)
    methods.take_damage = () => null
    expect(() => player.takeDamage(1)).not.toThrow()
  })
})

describe('values', () => {
  test('wraps returned objects and unwraps passed ones, also when nested', () => {
    const child = createFakeObject()
    const received = mock((..._args: GodotValue[]): GodotValue => [child, { first: child }])
    const node = wrapGodotObject(createFakeObject({ methods: { exchange: received } }))
    const result = node.call('exchange', [wrapGodotObject(child)], {
      child: child,
      skipped: undefined,
    })
    expect(received.mock.calls).toEqual([[[child], { child: child }]])
    const proxy = wrapGodotObject(child)
    if (!Array.isArray(result)) throw new Error('Expected an array.')
    expect(result[0]).toBe(proxy)
    expect(result[1]).toEqual({ first: proxy })
  })

  test('rejects typed arrays with a hint', () => {
    const node = wrapGodotObject(createFakeObject({ methods: { send: () => null } }))
    // @ts-expect-error Typed arrays are not Godot values.
    expect(() => node.call('send', new Uint8Array(1))).toThrow('packedByteArray')
  })
})

describe('identity and class', () => {
  test('returns one proxy for each object', () => {
    const object = createFakeObject()
    const proxy = wrapGodotObject(object)
    expect(wrapGodotObject(object)).toBe(proxy)
    expect(wrapGodotObject(proxy)).toBe(proxy)
    expect(proxy.raw).toBe(object)
    expect([isGodotNodeProxy(proxy), isGodotNodeProxy(object)]).toEqual([true, false])
    expect([isGodotObject(proxy), isGodotObject(object)]).toEqual([false, true])
  })

  test('checks the class', () => {
    expect(() => wrapGodotObject(createFakeObject({ classes: nodeClasses }), 'Control')).toThrow(
      'Expected a Control, but got a Node2D.',
    )
  })

  test('can be awaited and printed after the object is freed', async () => {
    const proxy = wrapGodotObject(createFakeObject({ classes: nodeClasses }))
    expect(String(proxy)).toBe('Node2D#42')
    proxy.free()
    expect(await Promise.resolve(proxy)).toBe(proxy)
    expect(String(proxy)).toBe('freed Godot object')
  })
})

describe('signals', () => {
  test('passes wrapped arguments and stops once', () => {
    const object = createFakeObject({ classes: nodeClasses, signals: ['child_entered_tree'] })
    const child = createFakeObject()
    const names: string[] = []
    const listener = mock((node: Godot.Node) => {
      names.push(String(node))
    })
    const stop = wrapGodotObject(object, 'Node').on('childEnteredTree', listener)
    object.emit('child_entered_tree', child)
    expect(listener.mock.calls[0]?.[0]).toBe(wrapGodotObject<Godot.Node>(child))
    stop()
    stop()
    object.emit('child_entered_tree', child)
    expect(listener).toHaveBeenCalledTimes(1)
    expect(object.countListeners()).toBe(0)
  })

  test('once stops after one emission', () => {
    const object = createFakeObject({ signals: ['died'] })
    const listener = mock(() => {})
    wrapGodotObject(object).once('died', listener)
    object.emit('died')
    object.emit('died')
    expect(listener).toHaveBeenCalledTimes(1)
  })

  test('disconnectAll and free stop every listener', () => {
    const object = createFakeObject({ signals: ['died', 'health_changed'] })
    const proxy = wrapGodotObject(object)
    proxy.on('died', () => {})
    proxy.on('healthChanged', () => {})
    expect(object.countListeners()).toBe(2)
    proxy.disconnectAll()
    expect(object.countListeners()).toBe(0)
    proxy.on('died', () => {})
    proxy.free()
    expect(object.countListeners()).toBe(0)
  })

  test('throws for an unknown signal', () => {
    expect(() => wrapGodotObject(createFakeObject()).on('missing', () => {})).toThrow(
      'Object has no signal "missing".',
    )
  })
})

describe('singletons and static methods', () => {
  test('caches a singleton until the engine stops', () => {
    const instance = createFakeInstance({
      Input: createFakeObject({ classes: ['Input', 'Object'] }),
    })
    const input = getGodotSingleton(instance, 'Input')
    expect(input).toBeDefined()
    expect(getGodotSingleton(instance, 'Input')).toBe(input)
    expect(getGodotSingleton(instance, 'Missing')).toBeUndefined()
    instance.stop()
    expect(getGodotSingleton(instance, 'Input')).toBeUndefined()
  })

  test('calls static methods through ClassDB', () => {
    const callStatic = mock((..._args: GodotValue[]): GodotValue => true)
    const classDB = createFakeObject({
      methods: {
        class_has_method: (_, method) => method === 'file_exists',
        class_call_static: callStatic,
      },
    })
    const files = wrapGodotClass(createFakeInstance({ ClassDB: classDB }), 'FileAccess')
    expect(files.fileExists('user://save.json')).toBe(true)
    expect(callStatic.mock.calls).toEqual([['FileAccess', 'file_exists', 'user://save.json']])
  })
})

/** Never called. The typecheck verifies it. */
function useTypes(body: Godot.CharacterBody2D, tree: Godot.SceneTree) {
  body.velocity = vec2(1, 2)
  // Any class is accepted where its base class is.
  tree.root?.addChild(body)
  const isMoving: boolean = body.moveAndSlide()
  body.on('childEnteredTree', (node) => node.queueFree())
  body.on('script_signal', (...args) => args.length)
  // @ts-expect-error Positions are vectors.
  body.position = 5
  // @ts-expect-error There is no such method.
  body.moveAndFly()
  return isMoving
}

test('generated types describe built-in classes', () => {
  expect(useTypes).toBeFunction()
})
