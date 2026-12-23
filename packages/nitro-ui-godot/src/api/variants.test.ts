import { describe, expect, test } from 'bun:test'
import { createFakeObject } from '../__fixtures__/fakeGodot'
import * as guards from './variantGuards'
import * as variants from './variants'
import { wrapGodotObject } from './wrapGodotObject'

const { vec2, vec3, vec4 } = variants

function readFloats(buffer: ArrayBuffer): number[] {
  return [...new Float32Array(buffer)]
}

describe('constructors', () => {
  test('create tagged values', () => {
    expect(vec2(1, 2)).toEqual({ $type: 'Vector2', x: 1, y: 2 })
    expect(variants.vec2i(1.9, -1.9)).toEqual({ $type: 'Vector2i', x: 1, y: -1 })
    expect(variants.color(1, 0, 0)).toEqual({ $type: 'Color', r: 1, g: 0, b: 0, a: 1 })
    expect(variants.rect2(1, 2, 3, 4)).toEqual({
      $type: 'Rect2',
      position: vec2(1, 2),
      size: vec2(3, 4),
    })
    expect(variants.nodePath('../Player')).toEqual({ $type: 'NodePath', value: '../Player' })
  })

  test('default to identities', () => {
    expect(variants.quat()).toEqual({ $type: 'Quaternion', x: 0, y: 0, z: 0, w: 1 })
    expect(variants.transform2D()).toEqual({
      $type: 'Transform2D',
      x: vec2(1, 0),
      y: vec2(0, 1),
      origin: vec2(0, 0),
    })
    expect(variants.transform3D(undefined, vec3(1, 2, 3))).toEqual({
      $type: 'Transform3D',
      basis: variants.basis(),
      origin: vec3(1, 2, 3),
    })
    expect(variants.projection().w).toEqual(vec4(0, 0, 0, 1))
  })

  test('pack vectors and colors in order', () => {
    expect(readFloats(variants.packedVector2Array([vec2(1, 2), vec2(3, 4)]).buffer)).toEqual([
      1, 2, 3, 4,
    ])
    expect(readFloats(variants.packedVector3Array([vec3(1, 2, 3)]).buffer)).toEqual([1, 2, 3])
    expect(readFloats(variants.packedColorArray([variants.color(1, 0, 0.5)]).buffer)).toEqual([
      1, 0, 0.5, 1,
    ])
    expect([...new BigInt64Array(variants.packedInt64Array([-1n, 2n ** 60n]).buffer)]).toEqual([
      -1n,
      2n ** 60n,
    ])
  })

  test('packedByteArray copies only the bytes of a view', () => {
    const source = new Uint8Array([0, 1, 2, 3])
    const bytes = variants.packedByteArray(source.subarray(1, 3))
    source.fill(9)
    expect([...new Uint8Array(bytes)]).toEqual([1, 2])
    expect([...new Uint8Array(variants.packedByteArray([7, 8]))]).toEqual([7, 8])
  })

  test('unwrap proxies in callables, signals and dictionaries', () => {
    const object = createFakeObject()
    const proxy = wrapGodotObject(object)
    expect(variants.callable(proxy, 'jump').object).toBe(object)
    expect(variants.signal(object, 'died').object).toBe(object)
    expect(variants.dictionary([[1, proxy]]).entries[0]?.value).toBe(object)
  })
})

describe('type guards', () => {
  const object = createFakeObject()
  const samples = {
    isVec2: vec2(0, 0),
    isVec3: variants.vec3i(0, 0, 0),
    isVec4: vec4(0, 0, 0, 0),
    isColor: variants.color(0, 0, 0),
    isRect2: variants.rect2i(0, 0, 1, 1),
    isAABB: variants.aabb(vec3(0, 0, 0), vec3(1, 1, 1)),
    isPlane: variants.plane(vec3(0, 1, 0), 0),
    isQuat: variants.quat(),
    isBasis: variants.basis(),
    isTransform2D: variants.transform2D(),
    isTransform3D: variants.transform3D(),
    isProjection: variants.projection(),
    isStringName: variants.stringName('a'),
    isNodePath: variants.nodePath('a'),
    isRID: { $type: 'RID', id: 1n },
    isCallable: variants.callable(object, 'a'),
    isSignal: variants.signal(object, 'a'),
    isPackedByteArray: new ArrayBuffer(1),
    isPackedArray: variants.packedFloat32Array([1]),
    isPackedStringArray: variants.packedStringArray(['a']),
    isEntryDictionary: variants.dictionary([]),
    isDictionary: { a: 1 },
  } as const

  test.each(Object.entries(samples))('only %s accepts its sample', (guardName, sample) => {
    const accepting = Object.entries(guards)
      .filter(([name, guard]) => name.startsWith('is') && guard(sample))
      .map(([name]) => name)
    expect(accepting).toEqual([guardName])
  })

  test('reject every other value', () => {
    const others = [undefined, null, 1, 1n, 'Vector2', true, [], object, wrapGodotObject(object)]
    for (const value of others) {
      const accepting = Object.entries(guards).filter(
        ([name, guard]) => name.startsWith('is') && guard(value),
      )
      expect(accepting).toEqual([])
    }
  })
})
