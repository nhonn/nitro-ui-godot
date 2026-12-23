//
// JavaScript listeners of one event.
//

#pragma once

#include "JsCall.hpp"
#include <NitroModules/Callback.hpp>
#include <algorithm>
#include <memory>
#include <vector>

namespace margelo::nitro::nitrouigodot {

/**
 * Listeners that the engine keeps until they unsubscribe, JavaScript reloads or the engine stops.
 * Main thread only. Listeners may subscribe, unsubscribe and stop the engine while they run.
 */
template <typename... Args>
class ListenerList final {
public:
  using Listener = Callback<void(Args...)>;

  /** Adds a listener and returns a function that removes it. The function may outlive the list. */
  Callback<void()> add(const Listener& listener) {
    auto entry = std::make_shared<Entry>(Entry{listener});
    _entries.push_back(entry);
    return Callback<void()>::make([weakEntry = std::weak_ptr<Entry>(entry)]() {
      if (const std::shared_ptr<Entry> removed = weakEntry.lock()) {
        removed->isActive = false;
      }
    });
  }

  void emit(Args... args) {
    std::erase_if(_entries, [](const auto& entry) { return !entry->isActive; });
    // Listeners can change the list, and a listener that was just removed must not run.
    const std::vector<std::shared_ptr<Entry>> entries = _entries;
    for (const std::shared_ptr<Entry>& entry : entries) {
      if (entry->isActive) {
        entry->isActive = callJavaScript([&]() { entry->listener.callSync(args...); }) && entry->isActive;
      }
    }
  }

  void clear() {
    for (const std::shared_ptr<Entry>& entry : _entries) {
      entry->isActive = false;
    }
    _entries.clear();
  }

  bool isEmpty() const {
    return std::none_of(_entries.begin(), _entries.end(), [](const auto& entry) { return entry->isActive; });
  }

private:
  struct Entry final {
    Listener listener;
    bool isActive = true;
  };
  std::vector<std::shared_ptr<Entry>> _entries;
};

} // namespace margelo::nitro::nitrouigodot
