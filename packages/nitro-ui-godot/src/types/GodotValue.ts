import type { CustomType, Int64 } from 'nitro-core'
import type { GodotObject } from '../specs/GodotObject.nitro'

/**
 * A Godot value that has no plain JavaScript counterpart.
 *
 * Every structured value shares one handwritten C++ type, `GodotVariant`. Nitrogen cannot generate
 * recursive unions, so its `JSIConverter` reads and writes these shapes, including nested values.
 */
type Structured<T> = CustomType<
  T,
  'GodotVariant',
  { include: 'NitroUiGodot/GodotVariant.hpp'; canBePassedByReference: true }
>

/** A 2D vector. `Vector2i` components are truncated to integers. */
export type GodotVector2 = Structured<{ $type: 'Vector2' | 'Vector2i'; x: number; y: number }>

/** A 3D vector. `Vector3i` components are truncated to integers. */
export type GodotVector3 = Structured<{
  $type: 'Vector3' | 'Vector3i'
  x: number
  y: number
  z: number
}>

/** A 4D vector. `Vector4i` components are truncated to integers. */
export type GodotVector4 = Structured<{
  $type: 'Vector4' | 'Vector4i'
  x: number
  y: number
  z: number
  w: number
}>

/** An RGBA color. Components are usually between 0 and 1, and can exceed 1 for HDR colors. */
export type GodotColor = Structured<{ $type: 'Color'; r: number; g: number; b: number; a: number }>

/** A 2D axis-aligned rectangle. */
export type GodotRect2 = Structured<{
  $type: 'Rect2' | 'Rect2i'
  position: GodotVector2
  size: GodotVector2
}>

/** A 3D axis-aligned bounding box. */
export type GodotAABB = Structured<{ $type: 'AABB'; position: GodotVector3; size: GodotVector3 }>

/** A plane in Hessian normal form: a unit `normal` and its distance `d` from the origin. */
export type GodotPlane = Structured<{ $type: 'Plane'; normal: GodotVector3; d: number }>

/** A unit quaternion representing a 3D rotation. */
export type GodotQuaternion = Structured<{
  $type: 'Quaternion'
  x: number
  y: number
  z: number
  w: number
}>

/** A 3x3 matrix for 3D rotation and scale. `x`, `y` and `z` are its column vectors, as in GDScript. */
export type GodotBasis = Structured<{
  $type: 'Basis'
  x: GodotVector3
  y: GodotVector3
  z: GodotVector3
}>

/** A 2x3 matrix for 2D transforms. `x` and `y` are the axes, as in GDScript. */
export type GodotTransform2D = Structured<{
  $type: 'Transform2D'
  x: GodotVector2
  y: GodotVector2
  origin: GodotVector2
}>

/** A 3x4 matrix for 3D transforms. */
export type GodotTransform3D = Structured<{
  $type: 'Transform3D'
  basis: GodotBasis
  origin: GodotVector3
}>

/** A 4x4 projection matrix. `x`, `y`, `z` and `w` are its column vectors, as in GDScript. */
export type GodotProjection = Structured<{
  $type: 'Projection'
  x: GodotVector4
  y: GodotVector4
  z: GodotVector4
  w: GodotVector4
}>

/**
 * An explicit `StringName` or `NodePath`. Godot returns both as plain strings and converts plain strings
 * for typed parameters, so this is only needed where the exact type matters, such as a dictionary key.
 */
export type GodotName = Structured<{ $type: 'StringName' | 'NodePath'; value: string }>

/** A handle to a low-level server resource. */
export type GodotRID = Structured<{ $type: 'RID'; id: bigint }>

/** A reference to a method of an object. Pass it to Godot APIs that take a `Callable`. */
export type GodotCallable = Structured<{ $type: 'Callable'; object: GodotObject; method: string }>

/** A reference to a signal of an object. Use {@linkcode GodotObject.connectSignal} to observe one. */
export type GodotSignal = Structured<{ $type: 'Signal'; object: GodotObject; signal: string }>

/**
 * A packed numeric array. `buffer` holds tightly packed little-endian elements. Vector and color
 * elements are consecutive 32-bit floats, or 64-bit floats in a double-precision engine build.
 * Buffers read from Godot share its memory. Treat them as read-only and copy them before changing them.
 *
 * A `PackedByteArray` is a plain `ArrayBuffer` instead.
 * @example
 * ```ts
 * const points = new Float32Array([0, 0, 10, 20])
 * line.setProperty('points', { $type: 'PackedVector2Array', buffer: points.buffer })
 * ```
 */
export type GodotPackedArray = Structured<{
  $type:
    | 'PackedInt32Array'
    | 'PackedInt64Array'
    | 'PackedFloat32Array'
    | 'PackedFloat64Array'
    | 'PackedVector2Array'
    | 'PackedVector3Array'
    | 'PackedVector4Array'
    | 'PackedColorArray'
  buffer: ArrayBuffer
}>

/** A packed array of strings. */
export type GodotPackedStringArray = Structured<{ $type: 'PackedStringArray'; values: string[] }>

/**
 * A `Dictionary` that a plain object cannot represent. Godot returns one when a key is not a string or
 * is named `$type`. Every other dictionary is a {@linkcode GodotDictionary}.
 */
export type GodotEntryDictionary = Structured<{
  $type: 'Dictionary'
  entries: GodotDictionaryEntry[]
}>

/** One key and value of a {@linkcode GodotEntryDictionary}. */
export interface GodotDictionaryEntry {
  key: GodotValue
  value: GodotValue
}

/** The plain-object shape of a {@linkcode GodotDictionary}. */
export interface GodotDictionaryShape {
  /** Reserved for tagged values such as {@linkcode GodotVector2}. */
  $type?: undefined
  /** Properties set to `undefined` are skipped. */
  [key: string]: GodotValue | undefined
}

/** A `Dictionary` with string keys, as a plain object. */
export type GodotDictionary = Structured<GodotDictionaryShape>

/** An `Array`, copied element by element. Prefer {@linkcode GodotPackedArray} for large numeric data. */
export type GodotArray = Structured<GodotValue[]>

/**
 * Any value Godot can store in a `Variant`.
 *
 * - `null` is `null`, and `boolean` is `bool`.
 * - `number` becomes `int` if it is a safe integer, and `float` otherwise. Godot converts between the two
 *   for typed properties and parameters. An `int` outside the safe integer range is returned as a `bigint`.
 * - `string` is `String`. `StringName` and `NodePath` are also returned as strings.
 * - `ArrayBuffer` is `PackedByteArray`. Pass the `buffer` of a typed array, not the typed array.
 * - {@linkcode GodotObject} is any `Object`, such as a node or a resource.
 * - Arrays and plain objects are `Array` and `Dictionary`.
 * - Everything else is an object tagged with the Godot type name in `$type`.
 *
 * @example
 * ```ts
 * node.setProperty('position', { $type: 'Vector2', x: 10, y: 20 })
 * node.callMethod('add_to_group', ['enemies'])
 * ```
 */
export type GodotValue =
  | null
  | boolean
  | number
  | Int64
  | string
  | ArrayBuffer
  | GodotObject
  | GodotVector2
  | GodotVector3
  | GodotVector4
  | GodotColor
  | GodotRect2
  | GodotAABB
  | GodotPlane
  | GodotQuaternion
  | GodotBasis
  | GodotTransform2D
  | GodotTransform3D
  | GodotProjection
  | GodotName
  | GodotRID
  | GodotCallable
  | GodotSignal
  | GodotPackedArray
  | GodotPackedStringArray
  | GodotEntryDictionary
  | GodotDictionary
  | GodotArray
