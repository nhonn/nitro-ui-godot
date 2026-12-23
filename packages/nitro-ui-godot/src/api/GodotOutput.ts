import type { GodotNodeProxy } from './GodotNodeProxy'
import type { GodotPlainValue } from './GodotPlainValue'

/** A value a {@linkcode GodotNodeProxy} returns: any {@linkcode GodotValue}, with proxies in place of objects. */
export type GodotOutput = GodotPlainValue | GodotNodeProxy | GodotOutput[] | GodotOutputDictionary

/** A Godot `Dictionary` with string keys. */
export interface GodotOutputDictionary {
  /** Reserved for tagged values such as {@linkcode GodotVector2}. */
  $type?: undefined
  [key: string]: GodotOutput | undefined
}
