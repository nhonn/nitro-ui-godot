#include "PackedArrays.hpp"
#include <cstring>
#include <memory>
#include <stdexcept>

namespace margelo::nitro::nitrouigodot {

namespace {

size_t elementSize(GDExtensionVariantType type) {
  const size_t real = godot().hasDoublePrecision ? sizeof(double) : sizeof(float);
  switch (type) {
    case GDEXTENSION_VARIANT_TYPE_PACKED_BYTE_ARRAY:
      return 1;
    case GDEXTENSION_VARIANT_TYPE_PACKED_INT32_ARRAY:
    case GDEXTENSION_VARIANT_TYPE_PACKED_FLOAT32_ARRAY:
      return 4;
    case GDEXTENSION_VARIANT_TYPE_PACKED_INT64_ARRAY:
    case GDEXTENSION_VARIANT_TYPE_PACKED_FLOAT64_ARRAY:
      return 8;
    case GDEXTENSION_VARIANT_TYPE_PACKED_VECTOR2_ARRAY:
      return 2 * real;
    case GDEXTENSION_VARIANT_TYPE_PACKED_VECTOR3_ARRAY:
      return 3 * real;
    case GDEXTENSION_VARIANT_TYPE_PACKED_VECTOR4_ARRAY:
      return 4 * real;
    case GDEXTENSION_VARIANT_TYPE_PACKED_COLOR_ARRAY:
      return 4 * sizeof(float);
    default:
      throw std::invalid_argument(std::string("A ") + variantTypeName(static_cast<GodotVariantTypeName>(type)) +
                                  " is not a packed array of numbers.");
  }
}

/** Returns the first element without making the array unique, so the memory stays shared with Godot. */
const void* firstElement(GDExtensionVariantType type, GDExtensionConstTypePtr array) {
  const GodotApi& api = godot();
  switch (type) {
    case GDEXTENSION_VARIANT_TYPE_PACKED_BYTE_ARRAY:
      return api.packedByteAtConst(array, 0);
    case GDEXTENSION_VARIANT_TYPE_PACKED_INT32_ARRAY:
      return api.packedInt32AtConst(array, 0);
    case GDEXTENSION_VARIANT_TYPE_PACKED_INT64_ARRAY:
      return api.packedInt64AtConst(array, 0);
    case GDEXTENSION_VARIANT_TYPE_PACKED_FLOAT32_ARRAY:
      return api.packedFloat32AtConst(array, 0);
    case GDEXTENSION_VARIANT_TYPE_PACKED_FLOAT64_ARRAY:
      return api.packedFloat64AtConst(array, 0);
    case GDEXTENSION_VARIANT_TYPE_PACKED_VECTOR2_ARRAY:
      return api.packedVector2AtConst(array, 0);
    case GDEXTENSION_VARIANT_TYPE_PACKED_VECTOR3_ARRAY:
      return api.packedVector3AtConst(array, 0);
    case GDEXTENSION_VARIANT_TYPE_PACKED_VECTOR4_ARRAY:
      return api.packedVector4AtConst(array, 0);
    case GDEXTENSION_VARIANT_TYPE_PACKED_COLOR_ARRAY:
      return api.packedColorAtConst(array, 0);
    default:
      return nullptr;
  }
}

void* firstWritableElement(GDExtensionVariantType type, GDExtensionTypePtr array) {
  const GodotApi& api = godot();
  switch (type) {
    case GDEXTENSION_VARIANT_TYPE_PACKED_BYTE_ARRAY:
      return api.packedByteAt(array, 0);
    case GDEXTENSION_VARIANT_TYPE_PACKED_INT32_ARRAY:
      return api.packedInt32At(array, 0);
    case GDEXTENSION_VARIANT_TYPE_PACKED_INT64_ARRAY:
      return api.packedInt64At(array, 0);
    case GDEXTENSION_VARIANT_TYPE_PACKED_FLOAT32_ARRAY:
      return api.packedFloat32At(array, 0);
    case GDEXTENSION_VARIANT_TYPE_PACKED_FLOAT64_ARRAY:
      return api.packedFloat64At(array, 0);
    case GDEXTENSION_VARIANT_TYPE_PACKED_VECTOR2_ARRAY:
      return api.packedVector2At(array, 0);
    case GDEXTENSION_VARIANT_TYPE_PACKED_VECTOR3_ARRAY:
      return api.packedVector3At(array, 0);
    case GDEXTENSION_VARIANT_TYPE_PACKED_VECTOR4_ARRAY:
      return api.packedVector4At(array, 0);
    case GDEXTENSION_VARIANT_TYPE_PACKED_COLOR_ARRAY:
      return api.packedColorAt(array, 0);
    default:
      return nullptr;
  }
}

Variant createResized(GDExtensionVariantType type, size_t length) {
  Variant array = Variant::construct(type);
  if (length > 0) {
    array.call("resize", {static_cast<int64_t>(length)});
  }
  return array;
}

} // namespace

ArrayBuffer sharePackedArray(const Variant& variant) {
  const GDExtensionVariantType type = variant.type();
  const size_t size = elementSize(type) * static_cast<size_t>(variant.call("size").toInt());
  if (size == 0) {
    return ArrayBuffer::empty();
  }
  // This is a second owner of the elements. Godot copies them before it changes its own array.
  auto owner = std::make_shared<BuiltinValue>(variant);
  auto* bytes = static_cast<uint8_t*>(const_cast<void*>(firstElement(type, owner->ptr())));
  return ArrayBuffer::wrap(bytes, size, [owner = std::move(owner)]() mutable { owner.reset(); });
}

Variant createPackedArray(GDExtensionVariantType type, const ArrayBuffer& buffer) {
  const size_t stride = elementSize(type);
  const size_t size = buffer.size();
  if (size % stride != 0) [[unlikely]] {
    throw std::invalid_argument(std::string("The buffer of a ") + variantTypeName(static_cast<GodotVariantTypeName>(type)) +
                                " must have a multiple of " + std::to_string(stride) + " bytes, but has " + std::to_string(size) + ".");
  }
  Variant array = createResized(type, size / stride);
  if (size > 0) {
    std::memcpy(firstWritableElement(type, array.internalPointer()), buffer.data(), size);
  }
  return array;
}

std::vector<std::string> readPackedStrings(const Variant& variant) {
  const BuiltinValue array(variant);
  const int64_t length = variant.call("size").toInt();
  std::vector<std::string> strings;
  strings.reserve(static_cast<size_t>(length));
  for (int64_t i = 0; i < length; i++) {
    strings.push_back(toUtf8(godot().packedStringAtConst(array.ptr(), i)));
  }
  return strings;
}

Variant createPackedStrings(const std::vector<std::string>& strings) {
  Variant array = Variant::construct(GDEXTENSION_VARIANT_TYPE_PACKED_STRING_ARRAY);
  for (const std::string& string : strings) {
    array.call("push_back", {string});
  }
  return array;
}

} // namespace margelo::nitro::nitrouigodot
