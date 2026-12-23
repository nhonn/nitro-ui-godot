import type { GodotVariantTypeName } from './GodotVariantTypeName'

/** Describes a property, or a parameter or return value of a method. */
export interface GodotPropertyInfo {
  name: string
  /** The declared type. `Nil` means any type, or no return value. */
  type: GodotVariantTypeName
  /** The class of an `Object`. Empty for other types. */
  className: string
  /** The value of Godot's `PropertyHint` enum. */
  hint: number
  /** Details for {@linkcode hint}, such as `0,100,1` for a range. */
  hintString: string
  /** A bit field of Godot's `PropertyUsageFlags`. */
  usage: number
}
