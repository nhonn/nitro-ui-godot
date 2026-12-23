//
// Measures the frames that the host's display link drives.
//

#pragma once

#include <chrono>
#include <cstdint>

namespace margelo::nitro::nitrouigodot {

/** Timing measured around Godot's frames, unlike Godot's own monitors, which only see its inside. */
struct FrameTiming final {
  /** Time between the starts of the last two frames. 0 for the first frame after a start or pause. */
  double frameTimeMs = 0;
  /** Time the main thread spent inside Godot for the last frame. */
  double stepMs = 0;
  /** Smoothed frames per second. */
  double fps = 0;
  /** Display refreshes that a frame missed since the engine started. */
  uint64_t droppedFrames = 0;
};

/** Main thread only. */
class FrameMonitor final {
public:
  using Clock = std::chrono::steady_clock;

  /** Sets the display's refresh rate, which decides when a frame counts as dropped. */
  void setRefreshRate(double framesPerSecond);

  void beginFrame(double maxFps);
  void endFrame();
  /** Starts a new series, so a pause does not count as one long frame. */
  void interrupt();
  void reset();

  /** Returns the time since the last frame started, or 0 without one. */
  double secondsSinceLastFrame() const;
  const FrameTiming& timing() const {
    return _timing;
  }

private:
  FrameTiming _timing;
  Clock::time_point _frameStart;
  bool _hasPreviousFrame = false;
  double _refreshRate = 60;
};

} // namespace margelo::nitro::nitrouigodot
