#include "CallableBridge.hpp"
#include "../engine/GodotCore.hpp"
#include "../engine/JsCall.hpp"
#include "../engine/MainQueue.hpp"
#include "VariantConversion.hpp"
#include <NitroModules/ThreadUtils.hpp>
#include <NitroUiGodot/HybridGodotObjectSpec.hpp>

namespace margelo::nitro::nitrouigodot {

namespace {

/** What a custom Callable's userdata points to. Godot owns one per Callable. */
using Target = std::shared_ptr<JsCallable>;

JsCallable& target(void* userdata) {
  return **static_cast<Target*>(userdata);
}

void callTarget(void* userdata, const GDExtensionConstVariantPtr* arguments, GDExtensionInt count, GDExtensionVariantPtr result,
                GDExtensionCallError* error) {
  // Disconnecting inside the call can free the Callable.
  const Target function = *static_cast<Target*>(userdata);
  error->error = GDEXTENSION_CALL_OK;
  try {
    Variant value = function->invoke(arguments, static_cast<size_t>(count));
    godot().variantDestroy(result);
    godot().variantNewCopy(result, value.ptr());
  } catch (...) {
    GlobalErrorHandler::reportError(ErrorSource::NativeCallback, std::current_exception());
  }
}

GDExtensionBool isTargetValid(void* userdata) {
  return target(userdata).isActive() ? 1 : 0;
}

void freeTarget(void* userdata) {
  delete static_cast<Target*>(userdata);
}

uint32_t hashTarget(void* userdata) {
  return static_cast<uint32_t>(std::hash<JsCallable*>()(&target(userdata)));
}

GDExtensionBool areTargetsEqual(void* a, void* b) {
  return &target(a) == &target(b) ? 1 : 0;
}

GDExtensionBool isTargetLess(void* a, void* b) {
  return std::less<JsCallable*>()(&target(a), &target(b)) ? 1 : 0;
}

void describeTarget(void*, GDExtensionBool* isValid, GDExtensionStringPtr output) {
  static constexpr std::string_view kDescription = "JavaScript function";
  godot().stringNew(output, kDescription.data(), static_cast<GDExtensionInt>(kDescription.size()));
  *isValid = 1;
}

} // namespace

JsCallable::JsCallable(GodotFunction function)
    : _function(std::make_shared<const GodotFunction>(std::move(function))), _epoch(GodotCore::shared().epoch()),
      _jsGeneration(GodotCore::shared().jsGeneration()) {}

std::shared_ptr<JsCallable> JsCallable::create(const GodotFunction& function) {
  return std::shared_ptr<JsCallable>(new JsCallable(function));
}

std::shared_ptr<JsCallable> JsCallable::create(const Callback<void(const std::vector<GodotValue>&)>& listener) {
  auto function = [listener](const std::vector<GodotValue>& arguments) -> std::optional<GodotValue> {
    listener.callSync(arguments);
    return std::nullopt;
  };
  return std::shared_ptr<JsCallable>(new JsCallable({Callback<std::optional<GodotValue>(const std::vector<GodotValue>&)>::make(function)}));
}

bool JsCallable::isActive() const {
  const GodotCore& core = GodotCore::shared();
  return _enabled && core.isRunning(_epoch) && core.jsGeneration() == _jsGeneration;
}

void JsCallable::disable() {
  _enabled = false;
}

std::optional<GodotValue> JsCallable::callJs(const std::vector<GodotValue>& arguments) {
  std::optional<GodotValue> result;
  const bool isAlive = callJavaScript([&]() { result = _function->callback.callSync(arguments); });
  if (!isAlive) {
    disable();
  }
  return result;
}

Variant JsCallable::invoke(const GDExtensionConstVariantPtr* arguments, size_t count) {
  if (!isActive()) {
    return Variant();
  }
  std::vector<GodotValue> values = toGodotValues(arguments, count);
  if (ThreadUtils::isUIThread() && !GodotCore::shared().windows().isChanging()) {
    const EngineScope scope(_epoch);
    const std::optional<GodotValue> result = callJs(values);
    return result.has_value() ? toGodotVariant(*result) : Variant();
  }
  MainQueue::post([self = shared_from_this(), values = std::move(values)]() {
    if (self->isActive()) {
      self->callJs(values);
    }
  });
  return Variant();
}

Variant createCallable(const std::shared_ptr<JsCallable>& function) {
  GDExtensionCallableCustomInfo2 info{};
  info.callable_userdata = new Target(function);
  info.token = godot().library;
  info.call_func = callTarget;
  info.is_valid_func = isTargetValid;
  info.free_func = freeTarget;
  info.hash_func = hashTarget;
  info.equal_func = areTargetsEqual;
  info.less_than_func = isTargetLess;
  info.to_string_func = describeTarget;

  alignas(8) std::array<std::byte, 16> callable{};
  godot().callableCustomCreate(callable.data(), &info);
  Variant variant = Variant::fromType(GDEXTENSION_VARIANT_TYPE_CALLABLE, callable.data());
  godot().destructor[GDEXTENSION_VARIANT_TYPE_CALLABLE](callable.data());
  return variant;
}

std::shared_ptr<JsCallable> findJsCallable(const Variant& callable) {
  const BuiltinValue value(callable);
  void* userdata = godot().callableCustomGetUserdata(value.ptr(), godot().library);
  return userdata == nullptr ? nullptr : *static_cast<Target*>(userdata);
}

} // namespace margelo::nitro::nitrouigodot
