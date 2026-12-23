export { GodotEngine } from './specs/GodotEngine.nitro'
export { GodotInstance } from './specs/GodotInstance.nitro'
export { GodotObject } from './specs/GodotObject.nitro'
export { GodotView, type GodotViewProps } from './GodotView'
export type { GodotView as GodotViewRef } from './specs/GodotView.nitro'

/** Types and enums of Godot's built-in classes, such as `Godot.Node2D` and `Godot.Key`. */
export * as Godot from './generated/godot-api'

export {
  isGodotNodeProxy,
  isGodotObject,
  unwrapGodotValue,
  wrapGodotObject,
  wrapGodotValue,
} from './api/wrapGodotObject'
export { wrapGodotClass } from './api/wrapGodotClass'
export { getGodotSingleton } from './api/getGodotSingleton'
export {
  vec2,
  vec2i,
  vec3,
  vec3i,
  vec4,
  vec4i,
  color,
  rect2,
  rect2i,
  aabb,
  plane,
  quat,
  basis,
  transform2D,
  transform3D,
  projection,
  stringName,
  nodePath,
  callable,
  signal,
  dictionary,
  packedByteArray,
  packedInt32Array,
  packedInt64Array,
  packedFloat32Array,
  packedFloat64Array,
  packedStringArray,
  packedVector2Array,
  packedVector3Array,
  packedVector4Array,
  packedColorArray,
} from './api/variants'
export {
  getVariantTag,
  isVec2,
  isVec3,
  isVec4,
  isColor,
  isRect2,
  isAABB,
  isPlane,
  isQuat,
  isBasis,
  isTransform2D,
  isTransform3D,
  isProjection,
  isStringName,
  isNodePath,
  isRID,
  isCallable,
  isSignal,
  isPackedByteArray,
  isPackedArray,
  isPackedStringArray,
  isEntryDictionary,
  isDictionary,
} from './api/variantGuards'
export {
  isBundledPath,
  isGodotPath,
  isPackFile,
  resolveBundledPath,
  resourcePath,
  userPath,
} from './api/paths'
export type { GodotInput, GodotInputDictionary } from './api/GodotInput'
export type { GodotNodeProxy, GodotSignalArgs, GodotSignalsOf } from './api/GodotNodeProxy'
export type { GodotOutput, GodotOutputDictionary } from './api/GodotOutput'
export type { GodotPlainValue } from './api/GodotPlainValue'

export {
  useGodotEngine,
  type UseGodotEngineOptions,
  type UseGodotEngineResult,
} from './hooks/useGodotEngine'
export type { GodotEngineSnapshot } from './hooks/createGodotEngineStore'
export { useGodotFrameStats } from './hooks/useGodotFrameStats'
export { useGodotSignal } from './hooks/useGodotSignal'
export { useGodotSingleton } from './hooks/useGodotSingleton'

export type { GodotCapabilities } from './types/GodotCapabilities'
export type { GodotEngineOptions } from './types/GodotEngineOptions'
export type { GodotErrorEvent, GodotErrorKind } from './types/GodotErrorEvent'
export type { GodotFrameStats } from './types/GodotFrameStats'
export type { GodotGesturePolicy } from './types/GodotGesturePolicy'
export type { GodotKeyEvent } from './types/GodotKeyEvent'
export type { GodotLogLevel } from './types/GodotLogLevel'
export type { GodotLogMessage, GodotLogSeverity } from './types/GodotLogMessage'
export type { GodotMethodInfo } from './types/GodotMethodInfo'
export type { GodotPropertyInfo } from './types/GodotPropertyInfo'
export type { GodotRenderer } from './types/GodotRenderer'
export type { GodotState } from './types/GodotState'
export type { GodotSurfaceSize } from './types/GodotSurfaceSize'
export type { GodotTouchEvent, GodotTouchPhase } from './types/GodotTouchEvent'
export type {
  GodotAABB,
  GodotArray,
  GodotBasis,
  GodotCallable,
  GodotColor,
  GodotDictionary,
  GodotDictionaryEntry,
  GodotDictionaryShape,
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
  GodotValue,
  GodotVector2,
  GodotVector3,
  GodotVector4,
} from './types/GodotValue'
export type { GodotVariantTypeName } from './types/GodotVariantTypeName'
export type { GodotVersionInfo } from './types/GodotVersionInfo'
