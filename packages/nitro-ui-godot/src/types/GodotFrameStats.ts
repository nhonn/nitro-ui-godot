/** Performance figures for the most recent frame. */
export interface GodotFrameStats {
  /** Frames rendered in the last second. */
  fps: number
  /** Time spent processing the frame, in milliseconds. */
  processTimeMs: number
  /** Time spent on the last physics step, in milliseconds. */
  physicsTimeMs: number
  /** Frames drawn since the engine started. */
  framesDrawn: number
  drawCallCount: number
  primitiveCount: number
  /** Live Godot objects, including nodes and resources. */
  objectCount: number
  /** Nodes in the scene tree. */
  nodeCount: number
  /** Static memory in use, in bytes. `0` in release builds of the engine, which do not track it. */
  staticMemoryBytes: number
  /** Video memory in use, in bytes. */
  videoMemoryBytes: number
}
