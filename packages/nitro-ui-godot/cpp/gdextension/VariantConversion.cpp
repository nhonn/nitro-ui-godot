#include "VariantConversion.hpp"
#include "../HybridGodotObject.hpp"
#include "CallableBridge.hpp"
#include "PackedArrays.hpp"
#include <algorithm>
#include <cmath>
#include <limits>
#include <stdexcept>

namespace margelo::nitro::nitrouigodot {

namespace {

using T = GodotVariantTypeName;

constexpr double kMaxSafeInteger = 9007199254740991.0;
/** Deeper values are almost certainly cyclic. */
constexpr int kMaxDepth = 128;

GDExtensionVariantType nativeType(T type) {
  return static_cast<GDExtensionVariantType>(type);
}

/** JS sees a basis as column vectors, and Godot stores rows. The conversion is its own inverse. */
void transposeBasis(std::array<double, 16>& values) {
  std::swap(values[1], values[3]);
  std::swap(values[2], values[6]);
  std::swap(values[5], values[7]);
}

int32_t truncateToInt32(double value) {
  if (std::isnan(value)) {
    return 0;
  }
  return static_cast<int32_t>(std::clamp<double>(value, std::numeric_limits<int32_t>::min(), std::numeric_limits<int32_t>::max()));
}

template <typename Native, typename Convert>
Variant writeComponents(const GodotVariant::Components& components, std::array<double, 16> values, Convert convert) {
  std::array<Native, 16> native{};
  std::transform(values.begin(), values.end(), native.begin(), convert);
  return Variant::fromType(nativeType(components.type), native.data());
}

template <typename Native>
void readComponents(const Variant& variant, std::array<double, 16>& values) {
  std::array<Native, 16> native{};
  godot().typeFromVariant[variant.type()](native.data(), const_cast<GDExtensionVariantPtr>(variant.ptr()));
  std::copy(native.begin(), native.end(), values.begin());
}

bool usesDoubles(T type) {
  // Colors have 32-bit components in every build.
  return godot().hasDoublePrecision && type != T::COLOR;
}

/** Creates the Godot counterpart of a structured value. */
struct StructuredWriter final {
  Variant operator()(const GodotVariant::Components& components) const {
    std::array<double, 16> values = components.values;
    if (components.type == T::BASIS || components.type == T::TRANSFORM3D) {
      transposeBasis(values);
    }
    if (hasIntegerComponents(components.type)) {
      return writeComponents<int32_t>(components, values, truncateToInt32);
    }
    if (usesDoubles(components.type)) {
      return writeComponents<double>(components, values, [](double value) { return value; });
    }
    return writeComponents<float>(components, values, [](double value) { return static_cast<float>(value); });
  }
  Variant operator()(const GodotVariant::Name& name) const {
    return name.type == T::STRINGNAME ? Variant::stringName(name.value) : Variant::construct(nativeType(name.type), {name.value});
  }
  Variant operator()(const GodotVariant::ResourceId& resource) const {
    return Variant::fromType(GDEXTENSION_VARIANT_TYPE_RID, &resource.id);
  }
  Variant operator()(const GodotVariant::Member& member) const {
    return Variant::construct(nativeType(member.type), {HybridGodotObject::toVariant(member.object), Variant::stringName(member.name)});
  }
  Variant operator()(const GodotVariant::PackedNumbers& packed) const {
    return createPackedArray(nativeType(packed.type), packed.buffer);
  }
  Variant operator()(const GodotVariant::PackedStrings& packed) const {
    return createPackedStrings(packed.values);
  }
  Variant operator()(const std::shared_ptr<const GodotArray>& array) const {
    Variant result = Variant::construct(GDEXTENSION_VARIANT_TYPE_ARRAY);
    for (const GodotValue& value : array->values) {
      result.call("push_back", {toGodotVariant(value)});
    }
    return result;
  }
  Variant operator()(const std::shared_ptr<const GodotDictionary>& dictionary) const {
    Variant result = Variant::construct(GDEXTENSION_VARIANT_TYPE_DICTIONARY);
    for (const GodotDictionary::Entry& entry : dictionary->entries) {
      result.setKeyed(toGodotVariant(entry.key), toGodotVariant(entry.value));
    }
    return result;
  }
  Variant operator()(const std::shared_ptr<const GodotFunction>& function) const {
    return createCallable(JsCallable::create(*function));
  }
};

struct ValueWriter final {
  Variant operator()(nitro::NullType) const {
    return Variant();
  }
  Variant operator()(bool value) const {
    return Variant(value);
  }
  Variant operator()(int64_t value) const {
    return Variant(value);
  }
  Variant operator()(double value) const {
    if (std::abs(value) <= kMaxSafeInteger && std::trunc(value) == value) {
      return Variant(static_cast<int64_t>(value));
    }
    return Variant(value);
  }
  Variant operator()(const std::string& value) const {
    return Variant(value);
  }
  Variant operator()(const ArrayBuffer& value) const {
    return createPackedArray(GDEXTENSION_VARIANT_TYPE_PACKED_BYTE_ARRAY, value);
  }
  Variant operator()(const std::shared_ptr<HybridGodotObjectSpec>& value) const {
    return HybridGodotObject::toVariant(value);
  }
  Variant operator()(const GodotVariant& value) const {
    return std::visit(StructuredWriter{}, value.storage());
  }
};

GodotValue readValue(const Variant& variant, int depth);

GodotValue readStructured(const Variant& variant) {
  const T type = static_cast<T>(variant.type());
  GodotVariant::Components components{type};
  if (hasIntegerComponents(type)) {
    readComponents<int32_t>(variant, components.values);
  } else if (usesDoubles(type)) {
    readComponents<double>(variant, components.values);
  } else {
    readComponents<float>(variant, components.values);
  }
  if (type == T::BASIS || type == T::TRANSFORM3D) {
    transposeBasis(components.values);
  }
  return GodotVariant(components);
}

GodotValue readMember(const Variant& variant) {
  const bool isCallable = variant.type() == GDEXTENSION_VARIANT_TYPE_CALLABLE;
  if (isCallable) {
    if (const std::shared_ptr<JsCallable> function = findJsCallable(variant)) {
      return GodotVariant(function->function());
    }
  }
  std::shared_ptr<HybridGodotObject> object = HybridGodotObject::wrap(variant.call("get_object"));
  if (object == nullptr) {
    return nitro::null;
  }
  std::string name = variant.call(isCallable ? "get_method" : "get_name").toString();
  return GodotVariant(GodotVariant::Member{isCallable ? T::CALLABLE : T::SIGNAL, std::move(object), std::move(name)});
}

std::shared_ptr<GodotArray> readArray(const Variant& variant, int depth) {
  const std::vector<Variant> elements = variant.elements();
  auto result = std::make_shared<GodotArray>();
  result->values.reserve(elements.size());
  for (const Variant& element : elements) {
    result->values.push_back(readValue(element, depth));
  }
  return result;
}

GodotValue readValue(const Variant& variant, int depth) {
  if (depth > kMaxDepth) [[unlikely]] {
    throw std::runtime_error("The Godot value is nested too deeply. Does it contain itself?");
  }
  const T type = static_cast<T>(variant.type());
  switch (type) {
    case T::NIL:
      return nitro::null;
    case T::BOOL:
      return variant.toBool();
    case T::INT: {
      const int64_t value = variant.toInt();
      constexpr auto limit = static_cast<int64_t>(kMaxSafeInteger);
      return value >= -limit && value <= limit ? GodotValue(static_cast<double>(value)) : GodotValue(value);
    }
    case T::FLOAT:
      return variant.toDouble();
    case T::STRING:
    case T::STRINGNAME:
    case T::NODEPATH:
      return variant.toString();
    case T::RID: {
      uint64_t id = 0;
      godot().typeFromVariant[GDEXTENSION_VARIANT_TYPE_RID](&id, const_cast<GDExtensionVariantPtr>(variant.ptr()));
      return GodotVariant(GodotVariant::ResourceId{id});
    }
    case T::OBJECT: {
      std::shared_ptr<HybridGodotObject> object = HybridGodotObject::wrap(variant);
      return object == nullptr ? GodotValue(nitro::null) : GodotValue(std::shared_ptr<HybridGodotObjectSpec>(std::move(object)));
    }
    case T::CALLABLE:
    case T::SIGNAL:
      return readMember(variant);
    case T::PACKEDBYTEARRAY:
      return sharePackedArray(variant);
    case T::PACKEDSTRINGARRAY:
      return GodotVariant(GodotVariant::PackedStrings{readPackedStrings(variant)});
    case T::ARRAY:
      return GodotVariant(std::shared_ptr<const GodotArray>(readArray(variant, depth + 1)));
    case T::DICTIONARY: {
      std::vector<GodotValue> keys = readArray(variant.call("keys"), depth + 1)->values;
      std::vector<GodotValue> values = readArray(variant.call("values"), depth + 1)->values;
      auto dictionary = std::make_shared<GodotDictionary>();
      dictionary->entries.reserve(keys.size());
      for (size_t i = 0; i < keys.size(); i++) {
        dictionary->entries.push_back({std::move(keys[i]), std::move(values[i])});
      }
      return GodotVariant(std::shared_ptr<const GodotDictionary>(std::move(dictionary)));
    }
    default:
      return isPackedNumbers(type) ? GodotValue(GodotVariant(GodotVariant::PackedNumbers{type, sharePackedArray(variant)}))
                                   : readStructured(variant);
  }
}

} // namespace

Variant toGodotVariant(const GodotValue& value) {
  return std::visit(ValueWriter{}, value);
}

std::vector<Variant> toGodotVariants(const std::vector<GodotValue>& values) {
  std::vector<Variant> variants;
  variants.reserve(values.size());
  for (const GodotValue& value : values) {
    variants.push_back(toGodotVariant(value));
  }
  return variants;
}

GodotValue toGodotValue(const Variant& variant) {
  return readValue(variant, 0);
}

std::vector<GodotValue> toGodotValues(const GDExtensionConstVariantPtr* variants, size_t count) {
  std::vector<GodotValue> values;
  values.reserve(count);
  for (size_t i = 0; i < count; i++) {
    values.push_back(toGodotValue(Variant::copyOf(variants[i])));
  }
  return values;
}

} // namespace margelo::nitro::nitrouigodot
