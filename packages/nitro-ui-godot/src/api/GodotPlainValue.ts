import type { Int64 } from 'nitro-core'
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

/** A {@linkcode GodotValue} that is neither an object, an array nor a plain dictionary. */
export type GodotPlainValue =
  | null
  | boolean
  | number
  | Int64
  | string
  | ArrayBuffer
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
