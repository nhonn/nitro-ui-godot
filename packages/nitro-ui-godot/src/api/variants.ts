import type { GodotObject } from '../specs/GodotObject.nitro'
import type {
  GodotAABB,
  GodotBasis,
  GodotCallable,
  GodotColor,
  GodotEntryDictionary,
  GodotName,
  GodotPackedArray,
  GodotPackedStringArray,
  GodotPlane,
  GodotProjection,
  GodotQuaternion,
  GodotRect2,
  GodotSignal,
  GodotTransform2D,
  GodotTransform3D,
  GodotVector2,
  GodotVector3,
  GodotVector4,
} from '../types/GodotValue'
import type { GodotInput } from './GodotInput'
import type { GodotNodeProxy } from './GodotNodeProxy'
import { unwrapGodotValue, wrapGodotObject } from './wrapGodotObject'

/** Creates a `Vector2`. */
export function vec2(x: number, y: number): GodotVector2 {
  return { $type: 'Vector2', x: x, y: y }
}

/** Creates a `Vector2i`. */
export function vec2i(x: number, y: number): GodotVector2 {
  return { $type: 'Vector2i', x: Math.trunc(x), y: Math.trunc(y) }
}

/** Creates a `Vector3`. */
export function vec3(x: number, y: number, z: number): GodotVector3 {
  return { $type: 'Vector3', x: x, y: y, z: z }
}

/** Creates a `Vector3i`. */
export function vec3i(x: number, y: number, z: number): GodotVector3 {
  return { $type: 'Vector3i', x: Math.trunc(x), y: Math.trunc(y), z: Math.trunc(z) }
}

/** Creates a `Vector4`. */
export function vec4(x: number, y: number, z: number, w: number): GodotVector4 {
  return { $type: 'Vector4', x: x, y: y, z: z, w: w }
}

/** Creates a `Vector4i`. */
export function vec4i(x: number, y: number, z: number, w: number): GodotVector4 {
  return {
    $type: 'Vector4i',
    x: Math.trunc(x),
    y: Math.trunc(y),
    z: Math.trunc(z),
    w: Math.trunc(w),
  }
}

/** Creates a `Color` from components between 0 and 1. */
export function color(r: number, g: number, b: number, a = 1): GodotColor {
  return { $type: 'Color', r: r, g: g, b: b, a: a }
}

/** Creates a `Rect2`. */
export function rect2(x: number, y: number, width: number, height: number): GodotRect2 {
  return { $type: 'Rect2', position: vec2(x, y), size: vec2(width, height) }
}

/** Creates a `Rect2i`. */
export function rect2i(x: number, y: number, width: number, height: number): GodotRect2 {
  return { $type: 'Rect2i', position: vec2i(x, y), size: vec2i(width, height) }
}

/** Creates an `AABB`. */
export function aabb(position: GodotVector3, size: GodotVector3): GodotAABB {
  return { $type: 'AABB', position: position, size: size }
}

/** Creates a `Plane` from a unit normal and its distance from the origin. */
export function plane(normal: GodotVector3, d: number): GodotPlane {
  return { $type: 'Plane', normal: normal, d: d }
}

/** Creates a `Quaternion`. Defaults to no rotation. */
export function quat(x = 0, y = 0, z = 0, w = 1): GodotQuaternion {
  return { $type: 'Quaternion', x: x, y: y, z: z, w: w }
}

/** Creates a `Basis` from its column vectors. Defaults to the identity. */
export function basis(x = vec3(1, 0, 0), y = vec3(0, 1, 0), z = vec3(0, 0, 1)): GodotBasis {
  return { $type: 'Basis', x: x, y: y, z: z }
}

/** Creates a `Transform2D` from its axes and origin, in the order of Godot's constructor. Defaults to the identity. */
export function transform2D(x = vec2(1, 0), y = vec2(0, 1), origin = vec2(0, 0)): GodotTransform2D {
  return { $type: 'Transform2D', x: x, y: y, origin: origin }
}

/** Creates a `Transform3D` from its basis and origin, in the order of Godot's constructor. Defaults to the identity. */
export function transform3D(rotation = basis(), origin = vec3(0, 0, 0)): GodotTransform3D {
  return { $type: 'Transform3D', basis: rotation, origin: origin }
}

/** Creates a `Projection` from its column vectors. Defaults to the identity. */
export function projection(
  x = vec4(1, 0, 0, 0),
  y = vec4(0, 1, 0, 0),
  z = vec4(0, 0, 1, 0),
  w = vec4(0, 0, 0, 1),
): GodotProjection {
  return { $type: 'Projection', x: x, y: y, z: z, w: w }
}

/** Creates a `StringName`. Plain strings also work wherever Godot declares the type. */
export function stringName(value: string): GodotName {
  return { $type: 'StringName', value: value }
}

/** Creates a `NodePath`. Plain strings also work wherever Godot declares the type. */
export function nodePath(value: string): GodotName {
  return { $type: 'NodePath', value: value }
}

/** Creates a `Callable` for a method, by its exact Godot name. */
export function callable(object: GodotObject | GodotNodeProxy, method: string): GodotCallable {
  return { $type: 'Callable', object: wrapGodotObject(object).raw, method: method }
}

/** Creates a `Signal`, by its exact Godot name. Use {@linkcode GodotNodeProxy.on} to observe one. */
export function signal(object: GodotObject | GodotNodeProxy, name: string): GodotSignal {
  return { $type: 'Signal', object: wrapGodotObject(object).raw, signal: name }
}

/** Creates a `Dictionary` with keys of any type. Use a plain object when every key is a string. */
export function dictionary(
  entries: Iterable<readonly [GodotInput, GodotInput]>,
): GodotEntryDictionary {
  return {
    $type: 'Dictionary',
    entries: Array.from(entries, ([key, value]) => ({
      key: unwrapGodotValue(key),
      value: unwrapGodotValue(value),
    })),
  }
}

/** Creates a `PackedByteArray` with a copy of the bytes. Pass an `ArrayBuffer` directly to avoid the copy. */
export function packedByteArray(bytes: ArrayBufferView | Iterable<number>): ArrayBuffer {
  if (ArrayBuffer.isView(bytes)) {
    return new Uint8Array(new Uint8Array(bytes.buffer, bytes.byteOffset, bytes.byteLength)).buffer
  }
  return Uint8Array.from(bytes).buffer
}

/** Creates a `PackedInt32Array`. */
export function packedInt32Array(values: Iterable<number>): GodotPackedArray {
  return { $type: 'PackedInt32Array', buffer: Int32Array.from(values).buffer }
}

/** Creates a `PackedInt64Array`. */
export function packedInt64Array(values: Iterable<bigint>): GodotPackedArray {
  return { $type: 'PackedInt64Array', buffer: BigInt64Array.from(values).buffer }
}

/** Creates a `PackedFloat32Array`. */
export function packedFloat32Array(values: Iterable<number>): GodotPackedArray {
  return { $type: 'PackedFloat32Array', buffer: Float32Array.from(values).buffer }
}

/** Creates a `PackedFloat64Array`. */
export function packedFloat64Array(values: Iterable<number>): GodotPackedArray {
  return { $type: 'PackedFloat64Array', buffer: Float64Array.from(values).buffer }
}

/** Creates a `PackedStringArray`. */
export function packedStringArray(values: Iterable<string>): GodotPackedStringArray {
  return { $type: 'PackedStringArray', values: [...values] }
}

/** Creates a `PackedVector2Array` for a single-precision engine build. */
export function packedVector2Array(vectors: Iterable<GodotVector2>): GodotPackedArray {
  const values = Array.from(vectors, ({ x, y }) => [x, y]).flat()
  return { $type: 'PackedVector2Array', buffer: Float32Array.from(values).buffer }
}

/** Creates a `PackedVector3Array` for a single-precision engine build. */
export function packedVector3Array(vectors: Iterable<GodotVector3>): GodotPackedArray {
  const values = Array.from(vectors, ({ x, y, z }) => [x, y, z]).flat()
  return { $type: 'PackedVector3Array', buffer: Float32Array.from(values).buffer }
}

/** Creates a `PackedVector4Array` for a single-precision engine build. */
export function packedVector4Array(vectors: Iterable<GodotVector4>): GodotPackedArray {
  const values = Array.from(vectors, ({ x, y, z, w }) => [x, y, z, w]).flat()
  return { $type: 'PackedVector4Array', buffer: Float32Array.from(values).buffer }
}

/** Creates a `PackedColorArray`. */
export function packedColorArray(colors: Iterable<GodotColor>): GodotPackedArray {
  const values = Array.from(colors, ({ r, g, b, a }) => [r, g, b, a]).flat()
  return { $type: 'PackedColorArray', buffer: Float32Array.from(values).buffer }
}
