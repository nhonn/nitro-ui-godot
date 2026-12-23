//
// HybridGodotObject.hpp
// A handle to a Godot object.
//

#pragma once

#include "GodotVariant.hpp"
#include "gdextension/Variant.hpp"
#include <NitroUiGodot/HybridGodotObjectSpec.hpp>
#include <cstdint>
#include <memory>

namespace margelo::nitro::nitrouigodot {

/**
 * Refers to an object by its instance ID and the epoch of its engine, so it can never reach a freed object or another
 * engine. A `RefCounted` object is kept alive by the core's ReferencePool until this handle is destroyed.
 */
class HybridGodotObject final : public HybridGodotObjectSpec {
public:
  /** Creates a handle, or returns null if the Variant does not reference a live object. Thread-safe. */
  static std::shared_ptr<HybridGodotObject> wrap(const Variant& object);
  /** Returns a reference to a handle's object. Throws if it no longer exists. */
  static Variant toVariant(const std::shared_ptr<HybridGodotObjectSpec>& object);

  /** Use `wrap`. */
  HybridGodotObject(uint64_t instanceId, uint64_t epoch, uint64_t referenceToken);
  ~HybridGodotObject() override;

public:
  bool isValid() override;
  std::string getClassName() override;
  int64_t getInstanceId() override;
  bool isClass(const std::string& className) override;
  void free() override;

  GodotValue getProperty(const std::string& name) override;
  void setProperty(const std::string& name, const GodotValue& value) override;
  bool hasProperty(const std::string& name) override;
  std::vector<GodotPropertyInfo> getPropertyList() override;

  GodotValue callMethod(const std::string& name, const std::vector<GodotValue>& args) override;
  void callDeferred(const std::string& name, const std::vector<GodotValue>& args) override;
  bool hasMethod(const std::string& name) override;
  std::vector<GodotMethodInfo> getMethodList() override;

  Callback<void()> connectSignal(const std::string& signalName, const Callback<void(const std::vector<GodotValue>&)>& callback) override;
  double emitSignal(const std::string& signalName, const std::vector<GodotValue>& args) override;
  bool hasSignal(const std::string& signalName) override;
  std::vector<std::string> getSignalList() override;

  ArrayBuffer getPackedByteArray(const std::string& propertyOrMethod) override;
  void setPackedByteArray(const std::string& property, const ArrayBuffer& data) override;

  /** Two handles are equal if they refer to the same object. */
  bool equals(const std::shared_ptr<HybridObject>& other) override;
  std::string toString() override;

private:
  /** Returns the object. Throws if it was freed. Requires an EngineScope of this object's epoch. */
  Variant object() const;

private:
  const uint64_t _instanceId;
  const uint64_t _epoch;
  /** 0 for objects that are not `RefCounted`. */
  const uint64_t _referenceToken;
};

} // namespace margelo::nitro::nitrouigodot
