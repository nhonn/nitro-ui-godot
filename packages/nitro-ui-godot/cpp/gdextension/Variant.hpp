//
// RAII owners of Godot values.
//

#pragma once

#include "GodotApi.hpp"
#include <cstdint>
#include <initializer_list>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace margelo::nitro::nitrouigodot {

class Variant;

/**
 * Owns a reference-counted built-in value outside of a Variant, such as a `StringName` or a packed array.
 *
 * A packed array owned by this class never changes: Godot copies the shared elements before it writes them.
 * It may outlive the engine and be destroyed on any thread.
 */
class BuiltinValue final {
public:
  /** Copies the value out of the Variant, which must not be Nil. */
  explicit BuiltinValue(const Variant& variant);
  BuiltinValue(BuiltinValue&& other) noexcept;
  BuiltinValue(const BuiltinValue&) = delete;
  BuiltinValue& operator=(const BuiltinValue&) = delete;
  BuiltinValue& operator=(BuiltinValue&&) = delete;
  ~BuiltinValue();

  static BuiltinValue string(std::string_view utf8);
  static BuiltinValue stringName(std::string_view utf8);

  GDExtensionTypePtr ptr() {
    return _storage;
  }
  GDExtensionConstTypePtr ptr() const {
    return _storage;
  }

private:
  explicit BuiltinValue(GDExtensionVariantType type) : _type(type) {}

private:
  // `Callable`, `Signal` and packed arrays are the largest reference-counted values.
  alignas(8) std::byte _storage[16]{};
  GDExtensionVariantType _type;
};

/** Owns a Godot `Variant`. Requires a loaded engine. */
class Variant final {
public:
  Variant();
  Variant(bool value);
  Variant(int64_t value);
  Variant(int value) : Variant(static_cast<int64_t>(value)) {}
  Variant(double value);
  Variant(std::string_view value);
  Variant(const std::string& value) : Variant(std::string_view(value)) {}
  Variant(const char* value) : Variant(std::string_view(value)) {}
  /** Any other pointer would silently become a `bool`. Use `fromObject` for objects. */
  template <typename T>
  Variant(T* pointer) = delete;
  Variant(const Variant& other);
  Variant(Variant&& other) noexcept;
  Variant& operator=(const Variant& other);
  Variant& operator=(Variant&& other) noexcept;
  ~Variant();

  /** Copies a Variant that Godot owns. */
  static Variant copyOf(GDExtensionConstVariantPtr variant);
  /** Creates a Variant from the native memory of a built-in value, which it copies. */
  static Variant fromType(GDExtensionVariantType type, GDExtensionConstTypePtr value);
  /** Creates a reference to an object, which keeps a `RefCounted` alive. A null object becomes a null reference. */
  static Variant fromObject(GDExtensionObjectPtr object);
  /** Calls a constructor of a built-in type. Throws if the arguments don't match one. */
  static Variant construct(GDExtensionVariantType type, std::initializer_list<Variant> arguments = {});
  static Variant vector2(double x, double y);
  static Variant vector2i(int32_t x, int32_t y);
  static Variant stringName(std::string_view value);

  GDExtensionVariantPtr ptr() {
    return _storage;
  }
  GDExtensionConstVariantPtr ptr() const {
    return _storage;
  }

  GDExtensionVariantType type() const;
  /** Returns the native memory of the built-in value inside, which stays owned by this Variant. */
  GDExtensionTypePtr internalPointer();

  bool toBool() const;
  /** Converts an `int` or `float`, and returns 0 for other types. */
  int64_t toInt() const;
  double toDouble() const;
  /** Returns the text of any value, as `str()` does in GDScript. */
  std::string toString() const;

  /** Returns the ID of the referenced object, or 0 if this is not a reference to a live object. */
  uint64_t objectId() const;
  /** Returns the referenced object, or null if it was freed or this is not an object. */
  GDExtensionObjectPtr object() const;

  /** Calls a method of an object or built-in value. Throws if it does not exist or the arguments don't match. */
  Variant call(std::string_view method, std::span<const Variant> arguments) const;
  Variant call(std::string_view method, std::initializer_list<Variant> arguments = {}) const;
  bool hasMethod(std::string_view method) const;

  /** Returns a property. Throws if it does not exist. */
  Variant get(std::string_view property) const;
  /** Sets a property. Throws if it does not exist or has another type. */
  void set(std::string_view property, const Variant& value);
  /** Returns a dictionary's value for a string key, or Nil without one. */
  Variant at(std::string_view key) const;
  /** Returns copies of an `Array`'s elements. */
  std::vector<Variant> elements() const;
  /** Sets the value of an array index or dictionary key. */
  void setKeyed(const Variant& key, const Variant& value);

private:
  // 24 bytes, or 40 with double precision. A Variant can be moved to another address byte by byte.
  alignas(8) std::byte _storage[40]{};
};

/** Returns a Godot `String`'s text. */
std::string toUtf8(GDExtensionConstStringPtr string);

/** Returns an engine singleton, or Nil if there is none. */
Variant getSingleton(std::string_view name);

/** Returns whether an object is an instance of an engine class. */
bool isInstanceOf(GDExtensionObjectPtr object, std::string_view className);

} // namespace margelo::nitro::nitrouigodot
