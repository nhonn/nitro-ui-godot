import type { GodotPropertyInfo } from './GodotPropertyInfo'

/** Describes a method listed by {@linkcode GodotObject.getMethodList}. */
export interface GodotMethodInfo {
  name: string
  args: GodotPropertyInfo[]
  /** How many of the last {@linkcode args} have default values. */
  defaultArgCount: number
  returnValue: GodotPropertyInfo
  /** A bit field of Godot's `MethodFlags`. */
  flags: number
}
