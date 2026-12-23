#include "HybridGodotObject.hpp"
#include "engine/GodotCore.hpp"
#include "engine/MainQueue.hpp"
#include "gdextension/CallableBridge.hpp"
#include "gdextension/PackedArrays.hpp"
#include "gdextension/VariantConversion.hpp"
#include <stdexcept>

namespace margelo::nitro::nitrouigodot {

namespace {

/** Flags of property list entries that only group the ones after them: group, category and subgroup. */
constexpr int64_t kGroupingUsage = 64 | 128 | 256;

/** Reads a property, or returns nothing if there is none. */
std::optional<Variant> findProperty(const Variant& object, const std::string& name) {
  const BuiltinValue nativeName = BuiltinValue::stringName(name);
  GDExtensionBool isValid = 0;
  Variant value;
  godot().variantGetNamed(object.ptr(), nativeName.ptr(), value.ptr(), &isValid);
  if (isValid == 0) {
    return std::nullopt;
  }
  // Godot also finds methods and signals by name.
  if (value.type() == GDEXTENSION_VARIANT_TYPE_CALLABLE && object.hasMethod(name)) {
    return std::nullopt;
  }
  if (value.type() == GDEXTENSION_VARIANT_TYPE_SIGNAL && object.call("has_signal", {name}).toBool()) {
    return std::nullopt;
  }
  return value;
}

std::string describe(const Variant& object) {
  return object.call("get_class").toString();
}

[[noreturn]] void throwMissing(const Variant& object, const char* kind, const std::string& name) {
  throw std::invalid_argument(describe(object) + " has no " + kind + " `" + name + "`.");
}

GodotPropertyInfo readPropertyInfo(const Variant& dictionary) {
  return GodotPropertyInfo(dictionary.at("name").toString(), static_cast<GodotVariantTypeName>(dictionary.at("type").toInt()),
                           dictionary.at("class_name").toString(), dictionary.at("hint").toDouble(),
                           dictionary.at("hint_string").toString(), dictionary.at("usage").toDouble());
}

/** Prepends the name of a method or signal to its arguments, for Godot's variadic methods. */
std::vector<Variant> withName(const std::string& name, const std::vector<GodotValue>& args) {
  std::vector<Variant> variants;
  variants.reserve(args.size() + 1);
  variants.push_back(Variant::stringName(name));
  for (const GodotValue& arg : args) {
    variants.push_back(toGodotVariant(arg));
  }
  return variants;
}

void disconnect(const Variant& callable, uint64_t instanceId, const std::string& signalName) {
  GDExtensionObjectPtr native = godot().objectGetInstanceFromId(instanceId);
  if (native == nullptr) {
    return;
  }
  const Variant object = Variant::fromObject(native);
  if (object.call("is_connected", {signalName, callable}).toBool()) {
    object.call("disconnect", {signalName, callable});
  }
}

} // namespace

HybridGodotObject::HybridGodotObject(uint64_t instanceId, uint64_t epoch, uint64_t referenceToken)
    : _instanceId(instanceId), _epoch(epoch), _referenceToken(referenceToken) {}

HybridGodotObject::~HybridGodotObject() {
  if (_referenceToken == 0) {
    return;
  }
  // Freeing an object can run scripts, which must not happen on the garbage collector's thread or inside of it.
  MainQueue::post([token = _referenceToken, epoch = _epoch]() {
    GodotCore& core = GodotCore::shared();
    if (core.isRunning(epoch)) {
      const EngineScope scope(epoch);
      core.references().release(token);
    }
  });
}

std::shared_ptr<HybridGodotObject> HybridGodotObject::wrap(const Variant& object) {
  const uint64_t id = object.objectId();
  if (id == 0) {
    return nullptr;
  }
  GodotCore& core = GodotCore::shared();
  const bool isRefCounted = isInstanceOf(object.object(), "RefCounted");
  return std::make_shared<HybridGodotObject>(id, core.epoch(), isRefCounted ? core.references().retain(object) : 0);
}

Variant HybridGodotObject::toVariant(const std::shared_ptr<HybridGodotObjectSpec>& object) {
  const auto handle = std::dynamic_pointer_cast<HybridGodotObject>(object);
  if (handle == nullptr) {
    throw std::invalid_argument("Expected a GodotObject.");
  }
  if (!GodotCore::shared().isRunning(handle->_epoch)) {
    throw std::runtime_error("The GodotObject belongs to an engine that was stopped.");
  }
  return handle->object();
}

Variant HybridGodotObject::object() const {
  GDExtensionObjectPtr object = godot().objectGetInstanceFromId(_instanceId);
  if (object == nullptr) [[unlikely]] {
    throw std::runtime_error("The Godot object was freed.");
  }
  return Variant::fromObject(object);
}

// Object

bool HybridGodotObject::isValid() {
  return GodotCore::shared().isRunning(_epoch) && godot().objectGetInstanceFromId(_instanceId) != nullptr;
}

std::string HybridGodotObject::getClassName() {
  const EngineScope scope(_epoch);
  return object().call("get_class").toString();
}

int64_t HybridGodotObject::getInstanceId() {
  const EngineScope scope(_epoch);
  static_cast<void>(object());
  return static_cast<int64_t>(_instanceId);
}

bool HybridGodotObject::isClass(const std::string& className) {
  const EngineScope scope(_epoch);
  return object().call("is_class", {className}).toBool();
}

void HybridGodotObject::free() {
  const EngineScope scope(_epoch);
  const Variant target = object();
  if (isInstanceOf(target.object(), "RefCounted")) {
    throw std::runtime_error("Cannot free a " + describe(target) + ". Godot frees RefCounted objects with their last reference.");
  }
  target.call("free");
  if (target.object() != nullptr) {
    throw std::runtime_error("Cannot free the " + describe(target) + " while it is in use. Call its `queue_free` method instead.");
  }
}

// Properties

GodotValue HybridGodotObject::getProperty(const std::string& name) {
  const EngineScope scope(_epoch);
  const Variant target = object();
  const std::optional<Variant> value = findProperty(target, name);
  if (!value.has_value()) {
    throwMissing(target, "property", name);
  }
  return toGodotValue(*value);
}

void HybridGodotObject::setProperty(const std::string& name, const GodotValue& value) {
  const EngineScope scope(_epoch);
  object().set(name, toGodotVariant(value));
}

bool HybridGodotObject::hasProperty(const std::string& name) {
  const EngineScope scope(_epoch);
  return findProperty(object(), name).has_value();
}

std::vector<GodotPropertyInfo> HybridGodotObject::getPropertyList() {
  const EngineScope scope(_epoch);
  std::vector<GodotPropertyInfo> properties;
  for (const Variant& property : object().call("get_property_list").elements()) {
    if ((property.at("usage").toInt() & kGroupingUsage) == 0) {
      properties.push_back(readPropertyInfo(property));
    }
  }
  return properties;
}

// Methods

GodotValue HybridGodotObject::callMethod(const std::string& name, const std::vector<GodotValue>& args) {
  const EngineScope scope(_epoch);
  const std::vector<Variant> variants = toGodotVariants(args);
  return toGodotValue(object().call(name, variants));
}

void HybridGodotObject::callDeferred(const std::string& name, const std::vector<GodotValue>& args) {
  const EngineScope scope(_epoch);
  const Variant target = object();
  if (!target.hasMethod(name)) {
    throwMissing(target, "method", name);
  }
  target.call("call_deferred", withName(name, args));
}

bool HybridGodotObject::hasMethod(const std::string& name) {
  const EngineScope scope(_epoch);
  return object().hasMethod(name);
}

std::vector<GodotMethodInfo> HybridGodotObject::getMethodList() {
  const EngineScope scope(_epoch);
  std::vector<GodotMethodInfo> methods;
  for (const Variant& method : object().call("get_method_list").elements()) {
    std::vector<GodotPropertyInfo> args;
    for (const Variant& argument : method.at("args").elements()) {
      args.push_back(readPropertyInfo(argument));
    }
    methods.emplace_back(method.at("name").toString(), std::move(args), method.at("default_args").call("size").toDouble(),
                         readPropertyInfo(method.at("return")), method.at("flags").toDouble());
  }
  return methods;
}

// Signals

Callback<void()> HybridGodotObject::connectSignal(const std::string& signalName,
                                                  const Callback<void(const std::vector<GodotValue>&)>& callback) {
  const EngineScope scope(_epoch);
  const Variant source = object();
  if (!source.call("has_signal", {signalName}).toBool()) {
    throwMissing(source, "signal", signalName);
  }
  // The signal owns the target, so freeing the object or stopping the engine releases the JS function.
  const std::shared_ptr<JsCallable> target = JsCallable::create(callback);
  const int64_t error = source.call("connect", {signalName, createCallable(target)}).toInt();
  if (error != 0) {
    throw std::runtime_error("Cannot connect to the signal `" + signalName + "`. Godot returned error " + std::to_string(error) + ".");
  }

  return Callback<void()>::make([weakTarget = std::weak_ptr(target), signalName, id = _instanceId, epoch = _epoch]() {
    const std::shared_ptr<JsCallable> connected = weakTarget.lock();
    if (connected == nullptr) {
      return;
    }
    connected->disable();
    if (GodotCore::shared().isRunning(epoch)) {
      const EngineScope scope(epoch);
      disconnect(createCallable(connected), id, signalName);
    }
  });
}

double HybridGodotObject::emitSignal(const std::string& signalName, const std::vector<GodotValue>& args) {
  const EngineScope scope(_epoch);
  const std::vector<Variant> variants = withName(signalName, args);
  return object().call("emit_signal", variants).toDouble();
}

bool HybridGodotObject::hasSignal(const std::string& signalName) {
  const EngineScope scope(_epoch);
  return object().call("has_signal", {signalName}).toBool();
}

std::vector<std::string> HybridGodotObject::getSignalList() {
  const EngineScope scope(_epoch);
  std::vector<std::string> names;
  for (const Variant& signal : object().call("get_signal_list").elements()) {
    names.push_back(signal.at("name").toString());
  }
  return names;
}

// Packed arrays

ArrayBuffer HybridGodotObject::getPackedByteArray(const std::string& propertyOrMethod) {
  const EngineScope scope(_epoch);
  const Variant target = object();
  std::optional<Variant> value = findProperty(target, propertyOrMethod);
  if (!value.has_value()) {
    if (!target.hasMethod(propertyOrMethod)) {
      throwMissing(target, "property or method", propertyOrMethod);
    }
    value = target.call(propertyOrMethod);
  }
  if (value->type() != GDEXTENSION_VARIANT_TYPE_PACKED_BYTE_ARRAY) {
    throw std::invalid_argument("`" + propertyOrMethod + "` is a " + variantTypeName(static_cast<GodotVariantTypeName>(value->type())) +
                                ", not a PackedByteArray.");
  }
  return sharePackedArray(*value);
}

void HybridGodotObject::setPackedByteArray(const std::string& property, const ArrayBuffer& data) {
  const EngineScope scope(_epoch);
  object().set(property, createPackedArray(GDEXTENSION_VARIANT_TYPE_PACKED_BYTE_ARRAY, data));
}

// HybridObject

bool HybridGodotObject::equals(const std::shared_ptr<HybridObject>& other) {
  const auto handle = std::dynamic_pointer_cast<HybridGodotObject>(other);
  return handle != nullptr && handle->_instanceId == _instanceId && handle->_epoch == _epoch;
}

std::string HybridGodotObject::toString() {
  if (!isValid()) {
    return "[GodotObject (freed)]";
  }
  const EngineScope scope(_epoch);
  return "[GodotObject " + object().toString() + "]";
}

} // namespace margelo::nitro::nitrouigodot
