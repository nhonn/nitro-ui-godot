internal import NitroUiGodotCore

extension GodotFrameStats {
  /// Returns the engine's figures for the last frame, or `nil` if it is not running.
  static func current() -> GodotFrameStats? {
    var stats = nitro_godot_frame_stats()
    guard nitro_godot_get_frame_stats(&stats) else { return nil }
    return GodotFrameStats(
      fps: stats.fps,
      processTimeMs: stats.process_time_ms,
      physicsTimeMs: stats.physics_time_ms,
      framesDrawn: stats.frames_drawn,
      drawCallCount: stats.draw_call_count,
      primitiveCount: stats.primitive_count,
      objectCount: stats.object_count,
      nodeCount: stats.node_count,
      staticMemoryBytes: stats.static_memory_bytes,
      videoMemoryBytes: stats.video_memory_bytes)
  }
}
