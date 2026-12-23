//
// Runs work on the main thread after the current call returned.
//

#pragma once

#include <functional>

namespace margelo::nitro::nitrouigodot::MainQueue {

/** Queues a task from any thread. Tasks run in order, never inside the caller, and even while the engine is paused. */
void post(std::function<void()> task);

} // namespace margelo::nitro::nitrouigodot::MainQueue
