#include "VariantTypes.hpp"
#include "GDExtensionHeaders.hpp"
#include <array>

namespace margelo::nitro::nitrouigodot {

using T = GodotVariantTypeName;

// The bridge casts between the two enums, so a reordered type must fail to compile.
#define ASSERT_SAME_TYPE(name, godotName)                                                                                                  \
  static_assert(static_cast<int>(T::name) == static_cast<int>(GDEXTENSION_VARIANT_TYPE_##godotName),                                       \
                "GodotVariantTypeName." #name " does not match GDExtensionVariantType")
ASSERT_SAME_TYPE(NIL, NIL);
ASSERT_SAME_TYPE(BOOL, BOOL);
ASSERT_SAME_TYPE(INT, INT);
ASSERT_SAME_TYPE(FLOAT, FLOAT);
ASSERT_SAME_TYPE(STRING, STRING);
ASSERT_SAME_TYPE(VECTOR2, VECTOR2);
ASSERT_SAME_TYPE(VECTOR2I, VECTOR2I);
ASSERT_SAME_TYPE(RECT2, RECT2);
ASSERT_SAME_TYPE(RECT2I, RECT2I);
ASSERT_SAME_TYPE(VECTOR3, VECTOR3);
ASSERT_SAME_TYPE(VECTOR3I, VECTOR3I);
ASSERT_SAME_TYPE(TRANSFORM2D, TRANSFORM2D);
ASSERT_SAME_TYPE(VECTOR4, VECTOR4);
ASSERT_SAME_TYPE(VECTOR4I, VECTOR4I);
ASSERT_SAME_TYPE(PLANE, PLANE);
ASSERT_SAME_TYPE(QUATERNION, QUATERNION);
ASSERT_SAME_TYPE(AABB, AABB);
ASSERT_SAME_TYPE(BASIS, BASIS);
ASSERT_SAME_TYPE(TRANSFORM3D, TRANSFORM3D);
ASSERT_SAME_TYPE(PROJECTION, PROJECTION);
ASSERT_SAME_TYPE(COLOR, COLOR);
ASSERT_SAME_TYPE(STRINGNAME, STRING_NAME);
ASSERT_SAME_TYPE(NODEPATH, NODE_PATH);
ASSERT_SAME_TYPE(RID, RID);
ASSERT_SAME_TYPE(OBJECT, OBJECT);
ASSERT_SAME_TYPE(CALLABLE, CALLABLE);
ASSERT_SAME_TYPE(SIGNAL, SIGNAL);
ASSERT_SAME_TYPE(DICTIONARY, DICTIONARY);
ASSERT_SAME_TYPE(ARRAY, ARRAY);
ASSERT_SAME_TYPE(PACKEDBYTEARRAY, PACKED_BYTE_ARRAY);
ASSERT_SAME_TYPE(PACKEDINT32ARRAY, PACKED_INT32_ARRAY);
ASSERT_SAME_TYPE(PACKEDINT64ARRAY, PACKED_INT64_ARRAY);
ASSERT_SAME_TYPE(PACKEDFLOAT32ARRAY, PACKED_FLOAT32_ARRAY);
ASSERT_SAME_TYPE(PACKEDFLOAT64ARRAY, PACKED_FLOAT64_ARRAY);
ASSERT_SAME_TYPE(PACKEDSTRINGARRAY, PACKED_STRING_ARRAY);
ASSERT_SAME_TYPE(PACKEDVECTOR2ARRAY, PACKED_VECTOR2_ARRAY);
ASSERT_SAME_TYPE(PACKEDVECTOR3ARRAY, PACKED_VECTOR3_ARRAY);
ASSERT_SAME_TYPE(PACKEDCOLORARRAY, PACKED_COLOR_ARRAY);
ASSERT_SAME_TYPE(PACKEDVECTOR4ARRAY, PACKED_VECTOR4_ARRAY);
static_assert(GDEXTENSION_VARIANT_TYPE_VARIANT_MAX == kVariantTypeCount, "Godot added a Variant type");
#undef ASSERT_SAME_TYPE

const char* variantTypeName(T type) {
  static constexpr std::array<const char*, kVariantTypeCount> kNames = {
      "Nil",
      "bool",
      "int",
      "float",
      "String",
      "Vector2",
      "Vector2i",
      "Rect2",
      "Rect2i",
      "Vector3",
      "Vector3i",
      "Transform2D",
      "Vector4",
      "Vector4i",
      "Plane",
      "Quaternion",
      "AABB",
      "Basis",
      "Transform3D",
      "Projection",
      "Color",
      "StringName",
      "NodePath",
      "RID",
      "Object",
      "Callable",
      "Signal",
      "Dictionary",
      "Array",
      "PackedByteArray",
      "PackedInt32Array",
      "PackedInt64Array",
      "PackedFloat32Array",
      "PackedFloat64Array",
      "PackedStringArray",
      "PackedVector2Array",
      "PackedVector3Array",
      "PackedColorArray",
      "PackedVector4Array",
  };
  const auto index = static_cast<size_t>(type);
  return index < kNames.size() ? kNames[index] : "unknown";
}

std::span<const VariantField> variantFields(T type) {
  static constexpr VariantField kVector2[] = {{"x", T::FLOAT}, {"y", T::FLOAT}};
  static constexpr VariantField kVector3[] = {{"x", T::FLOAT}, {"y", T::FLOAT}, {"z", T::FLOAT}};
  static constexpr VariantField kVector4[] = {{"x", T::FLOAT}, {"y", T::FLOAT}, {"z", T::FLOAT}, {"w", T::FLOAT}};
  static constexpr VariantField kColor[] = {{"r", T::FLOAT}, {"g", T::FLOAT}, {"b", T::FLOAT}, {"a", T::FLOAT}};
  static constexpr VariantField kRect2[] = {{"position", T::VECTOR2}, {"size", T::VECTOR2}};
  static constexpr VariantField kRect2i[] = {{"position", T::VECTOR2I}, {"size", T::VECTOR2I}};
  static constexpr VariantField kAABB[] = {{"position", T::VECTOR3}, {"size", T::VECTOR3}};
  static constexpr VariantField kPlane[] = {{"normal", T::VECTOR3}, {"d", T::FLOAT}};
  static constexpr VariantField kBasis[] = {{"x", T::VECTOR3}, {"y", T::VECTOR3}, {"z", T::VECTOR3}};
  static constexpr VariantField kTransform2D[] = {{"x", T::VECTOR2}, {"y", T::VECTOR2}, {"origin", T::VECTOR2}};
  static constexpr VariantField kTransform3D[] = {{"basis", T::BASIS}, {"origin", T::VECTOR3}};
  static constexpr VariantField kProjection[] = {{"x", T::VECTOR4}, {"y", T::VECTOR4}, {"z", T::VECTOR4}, {"w", T::VECTOR4}};

  switch (type) {
    case T::VECTOR2:
    case T::VECTOR2I:
      return kVector2;
    case T::VECTOR3:
    case T::VECTOR3I:
      return kVector3;
    case T::VECTOR4:
    case T::VECTOR4I:
    case T::QUATERNION:
      return kVector4;
    case T::COLOR:
      return kColor;
    case T::RECT2:
      return kRect2;
    case T::RECT2I:
      return kRect2i;
    case T::AABB:
      return kAABB;
    case T::PLANE:
      return kPlane;
    case T::BASIS:
      return kBasis;
    case T::TRANSFORM2D:
      return kTransform2D;
    case T::TRANSFORM3D:
      return kTransform3D;
    case T::PROJECTION:
      return kProjection;
    default:
      return {};
  }
}

size_t variantComponentCount(T type) {
  size_t count = 0;
  for (const VariantField& field : variantFields(type)) {
    count += field.type == T::FLOAT ? 1 : variantComponentCount(field.type);
  }
  return count;
}

bool hasIntegerComponents(T type) {
  return type == T::VECTOR2I || type == T::VECTOR3I || type == T::VECTOR4I || type == T::RECT2I;
}

bool isPackedNumbers(T type) {
  switch (type) {
    case T::PACKEDINT32ARRAY:
    case T::PACKEDINT64ARRAY:
    case T::PACKEDFLOAT32ARRAY:
    case T::PACKEDFLOAT64ARRAY:
    case T::PACKEDVECTOR2ARRAY:
    case T::PACKEDVECTOR3ARRAY:
    case T::PACKEDCOLORARRAY:
    case T::PACKEDVECTOR4ARRAY:
      return true;
    default:
      return false;
  }
}

} // namespace margelo::nitro::nitrouigodot
