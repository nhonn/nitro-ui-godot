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
  GodotRID,
  GodotSignal,
  GodotTransform2D,
  GodotTransform3D,
  GodotVector2,
  GodotVector3,
  GodotVector4,
} from '../types/GodotValue'
import type { GodotInput } from './GodotInput'
import type { GodotOutputDictionary } from './GodotOutput'
import { isGodotNodeProxy, isGodotObject } from './wrapGodotObject'

/** A value to test: anything Godot accepts or returns, or `undefined`. */
type Value = GodotInput | undefined

/** Returns the `$type` tag of a structured value, or `undefined` for every other value. */
export function getVariantTag(value: Value): string | undefined {
  if (typeof value !== 'object' || value === null || isGodotNodeProxy(value)) return undefined
  if (!('$type' in value)) return undefined
  return value.$type
}

/** Whether a value is a `Vector2` or `Vector2i`. */
export function isVec2(value: Value): value is GodotVector2 {
  const tag = getVariantTag(value)
  return tag === 'Vector2' || tag === 'Vector2i'
}

/** Whether a value is a `Vector3` or `Vector3i`. */
export function isVec3(value: Value): value is GodotVector3 {
  const tag = getVariantTag(value)
  return tag === 'Vector3' || tag === 'Vector3i'
}

/** Whether a value is a `Vector4` or `Vector4i`. */
export function isVec4(value: Value): value is GodotVector4 {
  const tag = getVariantTag(value)
  return tag === 'Vector4' || tag === 'Vector4i'
}

/** Whether a value is a `Color`. */
export function isColor(value: Value): value is GodotColor {
  return getVariantTag(value) === 'Color'
}

/** Whether a value is a `Rect2` or `Rect2i`. */
export function isRect2(value: Value): value is GodotRect2 {
  const tag = getVariantTag(value)
  return tag === 'Rect2' || tag === 'Rect2i'
}

/** Whether a value is an `AABB`. */
export function isAABB(value: Value): value is GodotAABB {
  return getVariantTag(value) === 'AABB'
}

/** Whether a value is a `Plane`. */
export function isPlane(value: Value): value is GodotPlane {
  return getVariantTag(value) === 'Plane'
}

/** Whether a value is a `Quaternion`. */
export function isQuat(value: Value): value is GodotQuaternion {
  return getVariantTag(value) === 'Quaternion'
}

/** Whether a value is a `Basis`. */
export function isBasis(value: Value): value is GodotBasis {
  return getVariantTag(value) === 'Basis'
}

/** Whether a value is a `Transform2D`. */
export function isTransform2D(value: Value): value is GodotTransform2D {
  return getVariantTag(value) === 'Transform2D'
}

/** Whether a value is a `Transform3D`. */
export function isTransform3D(value: Value): value is GodotTransform3D {
  return getVariantTag(value) === 'Transform3D'
}

/** Whether a value is a `Projection`. */
export function isProjection(value: Value): value is GodotProjection {
  return getVariantTag(value) === 'Projection'
}

/** Whether a value is an explicit `StringName`. Godot returns these as plain strings. */
export function isStringName(value: Value): value is GodotName {
  return getVariantTag(value) === 'StringName'
}

/** Whether a value is an explicit `NodePath`. Godot returns these as plain strings. */
export function isNodePath(value: Value): value is GodotName {
  return getVariantTag(value) === 'NodePath'
}

/** Whether a value is an `RID`. */
export function isRID(value: Value): value is GodotRID {
  return getVariantTag(value) === 'RID'
}

/** Whether a value is a `Callable`. */
export function isCallable(value: Value): value is GodotCallable {
  return getVariantTag(value) === 'Callable'
}

/** Whether a value is a `Signal`. */
export function isSignal(value: Value): value is GodotSignal {
  return getVariantTag(value) === 'Signal'
}

/** Whether a value is a `PackedByteArray`. */
export function isPackedByteArray(value: Value): value is ArrayBuffer {
  return value instanceof ArrayBuffer
}

/** Whether a value is a packed array of numbers, vectors or colors. */
export function isPackedArray(value: Value): value is GodotPackedArray {
  const tag = getVariantTag(value)
  return tag !== undefined && tag.startsWith('Packed') && tag !== 'PackedStringArray'
}

/** Whether a value is a `PackedStringArray`. */
export function isPackedStringArray(value: Value): value is GodotPackedStringArray {
  return getVariantTag(value) === 'PackedStringArray'
}

/** Whether a value is a `Dictionary` with keys that are not all strings. */
export function isEntryDictionary(value: Value): value is GodotEntryDictionary {
  return getVariantTag(value) === 'Dictionary'
}

/** Whether a value is a `Dictionary` with string keys. */
export function isDictionary(value: Value): value is GodotOutputDictionary {
  if (typeof value !== 'object' || value === null || Array.isArray(value)) return false
  if (value instanceof ArrayBuffer || isGodotNodeProxy(value) || isGodotObject(value)) return false
  return getVariantTag(value) === undefined
}
