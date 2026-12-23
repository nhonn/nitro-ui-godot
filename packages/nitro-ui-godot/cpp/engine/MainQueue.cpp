#include "MainQueue.hpp"
#include <NitroModules/Dispatcher.hpp>
#include <NitroModules/GlobalErrorHandler.hpp>
#include <NitroModules/ThreadUtils.hpp>
#include <mutex>
#include <vector>

namespace margelo::nitro::nitrouigodot::MainQueue {

namespace {

struct Queue final {
  std::mutex mutex;
  std::vector<std::function<void()>> tasks;
  std::shared_ptr<Dispatcher> dispatcher = ThreadUtils::createUIThreadDispatcher();
};

Queue& queue() {
  // Never destroyed, because engine threads may still post while the process exits.
  static auto* const instance = new Queue();
  return *instance;
}

void flush() {
  std::vector<std::function<void()>> tasks;
  {
    const std::lock_guard lock(queue().mutex);
    tasks.swap(queue().tasks);
  }
  for (const std::function<void()>& task : tasks) {
    try {
      task();
    } catch (...) {
      GlobalErrorHandler::reportError(ErrorSource::NativeCallback, std::current_exception());
    }
  }
}

} // namespace

void post(std::function<void()> task) {
  bool isFirst = false;
  {
    const std::lock_guard lock(queue().mutex);
    isFirst = queue().tasks.empty();
    queue().tasks.push_back(std::move(task));
  }
  // One dispatch runs every task queued until then, for example the many lines of a verbose log.
  if (isFirst) {
    queue().dispatcher->runAsync(flush);
  }
}

} // namespace margelo::nitro::nitrouigodot::MainQueue
