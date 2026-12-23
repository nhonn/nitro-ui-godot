//
// Lets Godot call JavaScript functions through custom Callables.
//

#pragma once

#include "../GodotVariant.hpp"
#include "Variant.hpp"
#include <atomic>
#include <memory>
#include <vector>

namespace margelo::nitro::nitrouigodot {

/**
 * A JavaScript function that Godot can call from any thread.
 *
 * On the main thread it runs immediately. On other threads, or while the core changes a window, it is posted to the
 * main thread and returns null.
 * It does nothing after the engine it was created for stopped, JavaScript reloaded, or `disable()`.
 */
class JsCallable final : public std::enable_shared_from_this<JsCallable> {
public:
  static std::shared_ptr<JsCallable> create(const GodotFunction& function);
  /** Creates a target for a signal, whose arguments arrive as one array. */
  static std::shared_ptr<JsCallable> create(const Callback<void(const std::vector<GodotValue>&)>& listener);

  Variant invoke(const GDExtensionConstVariantPtr* arguments, size_t count);
  bool isActive() const;
  void disable();

  std::shared_ptr<const GodotFunction> function() const {
    return _function;
  }

private:
  explicit JsCallable(GodotFunction function);
  std::optional<GodotValue> callJs(const std::vector<GodotValue>& arguments);

private:
  std::shared_ptr<const GodotFunction> _function;
  uint64_t _epoch;
  uint64_t _jsGeneration;
  std::atomic<bool> _enabled{true};
};

/** Creates a `Callable` that owns the function. Two Callables of the same function are equal. */
Variant createCallable(const std::shared_ptr<JsCallable>& function);

/** Returns the function behind a `Callable`, or null if it was not created by this module. */
std::shared_ptr<JsCallable> findJsCallable(const Variant& callable);

} // namespace margelo::nitro::nitrouigodot
