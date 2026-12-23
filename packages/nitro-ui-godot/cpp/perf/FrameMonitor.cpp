#include "FrameMonitor.hpp"
#include <algorithm>
#include <cmath>

namespace margelo::nitro::nitrouigodot {

namespace {

double toSeconds(FrameMonitor::Clock::duration duration) {
  return std::chrono::duration<double>(duration).count();
}

} // namespace

void FrameMonitor::setRefreshRate(double framesPerSecond) {
  if (framesPerSecond > 0) {
    _refreshRate = framesPerSecond;
  }
}

void FrameMonitor::beginFrame(double maxFps) {
  const Clock::time_point now = Clock::now();
  if (!_hasPreviousFrame) {
    _timing.frameTimeMs = 0;
  } else {
    const double seconds = toSeconds(now - _frameStart);
    _timing.frameTimeMs = seconds * 1000;
    if (seconds > 0) {
      const double fps = 1 / seconds;
      _timing.fps = _timing.fps == 0 ? fps : _timing.fps + (fps - _timing.fps) * 0.1;
    }
    const double expected = 1 / (maxFps > 0 ? std::min(maxFps, _refreshRate) : _refreshRate);
    if (seconds > expected * 1.5) {
      _timing.droppedFrames += static_cast<uint64_t>(std::lround(seconds / expected)) - 1;
    }
  }
  _frameStart = now;
  _hasPreviousFrame = true;
}

void FrameMonitor::endFrame() {
  _timing.stepMs = toSeconds(Clock::now() - _frameStart) * 1000;
}

void FrameMonitor::interrupt() {
  _hasPreviousFrame = false;
}

void FrameMonitor::reset() {
  interrupt();
  _timing = {};
}

double FrameMonitor::secondsSinceLastFrame() const {
  return _hasPreviousFrame ? toSeconds(Clock::now() - _frameStart) : 0;
}

} // namespace margelo::nitro::nitrouigodot
