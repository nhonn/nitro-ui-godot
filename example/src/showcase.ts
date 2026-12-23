import {
  resolveBundledPath,
  wrapGodotObject,
  type Godot,
  type GodotColor,
  type GodotEngineOptions,
  type GodotInput,
  type GodotInstance,
  type GodotOutput,
  type GodotVector2,
} from 'nitro-ui-godot'
import { Platform } from 'nitro-ui-core'

// Describes the parts of the project in example/godot that the app uses.
export const engineOptions: GodotEngineOptions = {
  // Android requires a pack. iOS can run the project directory directly.
  projectPath: resolveBundledPath(Platform.select({ ios: 'godot', android: 'godot-demo.zip' })),
}

export const demos = [
  { key: 'sandbox_2d', title: '2D' },
  { key: 'scene_3d', title: '3D' },
  { key: 'bridge_test', title: 'Bridge' },
  { key: 'perf_stress', title: 'Perf' },
] as const

type DemoKey = (typeof demos)[number]['key']

export interface Main extends Godot.Node {
  readonly activeDemo: DemoKey
  showDemo(key: DemoKey): boolean
  getDemo(): Godot.Node | null
}

export interface Sandbox extends Godot.Node2D {
  readonly score: number
  readonly bodyCount: number
  readonly gravityScale: number
  readonly bounce: number
  readonly spawnShape: 'ball' | 'box' | 'random'
  spawnRandom(count: number): number
  explode(center: GodotVector2, radius: number, strength: number): number
  clearBodies(): void
  resetScore(): void
  getPlayfieldSize(): GodotVector2
  getGoalPosition(): GodotVector2
}

export interface Scene3D extends Godot.Node3D {
  readonly rotationSpeed: number
  readonly objectColor: GodotColor
  readonly shaderColor: GodotColor
  readonly wobbleAmount: number
  resetCamera(): void
}

export interface BridgeTest extends Godot.Node {
  echoValue(value: GodotInput): GodotOutput
  addNumbers(a: number, b: number): number
  computeDistance(a: GodotVector2, b: GodotVector2): number
  sumBuffer(buffer: ArrayBuffer): number
  spawnChild(name: string): Godot.Node
  triggerSignal(payload: string): void
  reset(): void
}

export interface PerfStress extends Godot.Node2D {
  readonly mode: 'nodes' | 'physics' | 'multimesh'
  readonly entityCount: number
  setEntityCount(count: number): number
}

/** The root can exist for a frame before Main has entered the tree. */
export function findMain(godot: GodotInstance): Main | undefined {
  if (!godot.isStarted) return undefined
  const root = godot.getRoot()
  if (root === undefined || !root.isValid()) return undefined
  const node = wrapGodotObject(root, 'Window').getNodeOrNull('Main')
  if (!node?.raw.isValid() || !node.raw.hasMethod('get_demo')) return undefined
  return wrapGodotObject<Main>(node)
}
