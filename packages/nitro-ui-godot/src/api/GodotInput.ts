import type { GodotObject } from '../specs/GodotObject.nitro'
import type { GodotNodeProxy } from './GodotNodeProxy'
import type { GodotPlainValue } from './GodotPlainValue'

/** A value a {@linkcode GodotNodeProxy} accepts: any {@linkcode GodotValue}, with proxies in place of objects. */
export type GodotInput =
  GodotPlainValue | GodotObject | GodotNodeProxy | readonly GodotInput[] | GodotInputDictionary

/** A plain object passed as a Godot `Dictionary`. */
export interface GodotInputDictionary {
  /** Reserved for tagged values such as {@linkcode GodotVector2}. */
  readonly $type?: undefined
  readonly [key: string]: GodotInput | undefined
}
