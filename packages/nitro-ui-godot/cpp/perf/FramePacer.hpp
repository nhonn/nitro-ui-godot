//
// Picks evenly spaced frames out of display ticks.
//

#pragma once

#include <algorithm>

namespace margelo::nitro::nitrouigodot {

class FramePacer final {
public:
  /** Advances by one tick and returns whether a frame is due. A `maxFps` of 0 runs every tick. */
  bool advance(double deltaSeconds, double maxFps) {
    if (maxFps <= 0) {
      reset();
      return true;
    }
    const double interval = 1 / maxFps;
    const double delta = std::max(deltaSeconds, 0.0);
    _pendingSeconds += delta;
    // Run at the tick closest to the due time. The rest carries over, so the average rate is exact.
    if (_pendingSeconds + std::min(delta, interval) / 2 < interval) {
      return false;
    }
    _pendingSeconds = std::clamp(_pendingSeconds - interval, -interval, interval);
    return true;
  }

  void reset() {
    _pendingSeconds = 0;
  }

private:
  double _pendingSeconds = 0;
};

} // namespace margelo::nitro::nitrouigodot
