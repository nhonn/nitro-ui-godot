//
// GodotVariant.hpp
// The handwritten C++ type behind every structured `GodotValue`, see src/types/GodotValue.ts.
//

#pragma once

#include <NitroModules/ArrayBuffer.hpp>
#include <NitroModules/JSIConverter.hpp>
#include <NitroModules/Null.hpp>
#include <NitroUiGodot/GodotVariantTypeName.hpp>
#include <array>
#include <cstdint>
#include <memory>
#include <string>
#include <variant>
#include <vector>

namespace margelo::nitro::nitrouigodot {

class HybridGodotObjectSpec;

struct GodotArray;
struct GodotDictionary;
struct GodotFunction;

/**
 * A Godot value without a plain JavaScript counterpart.
 *
 * It owns plain C++ data and does not depend on the engine, so it can outlive it. Only `PackedNumbers` may share
 * Godot's memory, which its `ArrayBuffer` keeps alive.
 */
struct GodotVariant final {
public:
  /** A vector, matrix or color. `values` holds the components in the order of the JS shape, unused ones are 0. */
  struct Components final {
    GodotVariantTypeName type;
    std::array<double, 16> values{};
  };
  /** An explicit `StringName` or `NodePath`. */
  struct Name final {
    GodotVariantTypeName type;
    std::string value;
  };
  struct ResourceId final {
    uint64_t id;
  };
  /** A `Callable` or `Signal` of an object. */
  struct Member final {
    GodotVariantTypeName type;
    std::shared_ptr<HybridGodotObjectSpec> object;
    std::string name;
  };
  /** Any packed array except `PackedByteArray`, which is a plain `ArrayBuffer`, and `PackedStringArray`. */
  struct PackedNumbers final {
    GodotVariantTypeName type;
    ArrayBuffer buffer;
  };
  struct PackedStrings final {
    std::vector<std::string> values;
  };

  /** The recursive alternatives are immutable and shared, which breaks the type cycle and makes copies cheap. */
  using Storage = std::variant<Components, Name, ResourceId, Member, PackedNumbers, PackedStrings, std::shared_ptr<const GodotArray>,
                               std::shared_ptr<const GodotDictionary>, std::shared_ptr<const GodotFunction>>;

public:
  explicit GodotVariant(Storage storage) : _storage(std::move(storage)) {}

  const Storage& storage() const {
    return _storage;
  }

private:
  Storage _storage;
};

/** Any value a Godot `Variant` can hold. The same type Nitrogen generates for `GodotValue`. */
using GodotValue =
    std::variant<nitro::NullType, bool, int64_t, ArrayBuffer, std::shared_ptr<HybridGodotObjectSpec>, double, std::string, GodotVariant>;

} // namespace margelo::nitro::nitrouigodot

namespace margelo::nitro {

// C++ GodotVariant <> JS { $type: ... } | GodotValue[] | { [key: string]: GodotValue }
template <>
struct JSIConverter<margelo::nitro::nitrouigodot::GodotVariant> final {
  static margelo::nitro::nitrouigodot::GodotVariant fromJSI(jsi::Runtime& runtime, const jsi::Value& arg);
  static jsi::Value toJSI(jsi::Runtime& runtime, const margelo::nitro::nitrouigodot::GodotVariant& arg);
  static bool canConvert(jsi::Runtime& runtime, const jsi::Value& value);
};

} // namespace margelo::nitro

#include <NitroModules/Callback.hpp>

namespace margelo::nitro::nitrouigodot {

struct GodotArray final {
  std::vector<GodotValue> values;
};

struct GodotDictionary final {
  struct Entry final {
    GodotValue key;
    GodotValue value;
  };
  std::vector<Entry> entries;
};

/** A JavaScript function passed where Godot expects a `Callable`. It gets its arguments as one array, like a signal listener. */
struct GodotFunction final {
  Callback<std::optional<GodotValue>(const std::vector<GodotValue>&)> callback;
};

} // namespace margelo::nitro::nitrouigodot
