//
// The GDExtension functions this module calls, resolved by name when LibGodot loads the module as an extension.
//

#pragma once

#include "GDExtensionHeaders.hpp"
#include "VariantTypes.hpp"
#include <array>

namespace margelo::nitro::nitrouigodot {

// X(member, type, name)
#define NITRO_UI_GODOT_API(X)                                                                                                              \
  X(getGodotVersion, GDExtensionInterfaceGetGodotVersion2, "get_godot_version2")                                                           \
  X(variantNewCopy, GDExtensionInterfaceVariantNewCopy, "variant_new_copy")                                                                \
  X(variantNewNil, GDExtensionInterfaceVariantNewNil, "variant_new_nil")                                                                   \
  X(variantDestroy, GDExtensionInterfaceVariantDestroy, "variant_destroy")                                                                 \
  X(variantCall, GDExtensionInterfaceVariantCall, "variant_call")                                                                          \
  X(variantConstruct, GDExtensionInterfaceVariantConstruct, "variant_construct")                                                           \
  X(variantGetNamed, GDExtensionInterfaceVariantGetNamed, "variant_get_named")                                                             \
  X(variantSetNamed, GDExtensionInterfaceVariantSetNamed, "variant_set_named")                                                             \
  X(variantGetKeyed, GDExtensionInterfaceVariantGetKeyed, "variant_get_keyed")                                                             \
  X(variantSetKeyed, GDExtensionInterfaceVariantSetKeyed, "variant_set_keyed")                                                             \
  X(variantGetType, GDExtensionInterfaceVariantGetType, "variant_get_type")                                                                \
  X(variantStringify, GDExtensionInterfaceVariantStringify, "variant_stringify")                                                           \
  X(variantHasMethod, GDExtensionInterfaceVariantHasMethod, "variant_has_method")                                                          \
  X(variantGetObjectInstanceId, GDExtensionInterfaceVariantGetObjectInstanceId, "variant_get_object_instance_id")                          \
  X(getVariantFromTypeConstructor, GDExtensionInterfaceGetVariantFromTypeConstructor, "get_variant_from_type_constructor")                 \
  X(getVariantToTypeConstructor, GDExtensionInterfaceGetVariantToTypeConstructor, "get_variant_to_type_constructor")                       \
  X(variantGetPtrInternalGetter, GDExtensionInterfaceVariantGetPtrInternalGetter, "variant_get_ptr_internal_getter")                       \
  X(variantGetPtrDestructor, GDExtensionInterfaceVariantGetPtrDestructor, "variant_get_ptr_destructor")                                    \
  X(stringNew, GDExtensionInterfaceStringNewWithUtf8CharsAndLen2, "string_new_with_utf8_chars_and_len2")                                   \
  X(stringToUtf8, GDExtensionInterfaceStringToUtf8Chars, "string_to_utf8_chars")                                                           \
  X(stringNameNew, GDExtensionInterfaceStringNameNewWithUtf8CharsAndLen, "string_name_new_with_utf8_chars_and_len")                        \
  X(packedByteAt, GDExtensionInterfacePackedByteArrayOperatorIndex, "packed_byte_array_operator_index")                                    \
  X(packedByteAtConst, GDExtensionInterfacePackedByteArrayOperatorIndexConst, "packed_byte_array_operator_index_const")                    \
  X(packedInt32At, GDExtensionInterfacePackedInt32ArrayOperatorIndex, "packed_int32_array_operator_index")                                 \
  X(packedInt32AtConst, GDExtensionInterfacePackedInt32ArrayOperatorIndexConst, "packed_int32_array_operator_index_const")                 \
  X(packedInt64At, GDExtensionInterfacePackedInt64ArrayOperatorIndex, "packed_int64_array_operator_index")                                 \
  X(packedInt64AtConst, GDExtensionInterfacePackedInt64ArrayOperatorIndexConst, "packed_int64_array_operator_index_const")                 \
  X(packedFloat32At, GDExtensionInterfacePackedFloat32ArrayOperatorIndex, "packed_float32_array_operator_index")                           \
  X(packedFloat32AtConst, GDExtensionInterfacePackedFloat32ArrayOperatorIndexConst, "packed_float32_array_operator_index_const")           \
  X(packedFloat64At, GDExtensionInterfacePackedFloat64ArrayOperatorIndex, "packed_float64_array_operator_index")                           \
  X(packedFloat64AtConst, GDExtensionInterfacePackedFloat64ArrayOperatorIndexConst, "packed_float64_array_operator_index_const")           \
  X(packedStringAt, GDExtensionInterfacePackedStringArrayOperatorIndex, "packed_string_array_operator_index")                              \
  X(packedStringAtConst, GDExtensionInterfacePackedStringArrayOperatorIndexConst, "packed_string_array_operator_index_const")              \
  X(packedVector2At, GDExtensionInterfacePackedVector2ArrayOperatorIndex, "packed_vector2_array_operator_index")                           \
  X(packedVector2AtConst, GDExtensionInterfacePackedVector2ArrayOperatorIndexConst, "packed_vector2_array_operator_index_const")           \
  X(packedVector3At, GDExtensionInterfacePackedVector3ArrayOperatorIndex, "packed_vector3_array_operator_index")                           \
  X(packedVector3AtConst, GDExtensionInterfacePackedVector3ArrayOperatorIndexConst, "packed_vector3_array_operator_index_const")           \
  X(packedVector4At, GDExtensionInterfacePackedVector4ArrayOperatorIndex, "packed_vector4_array_operator_index")                           \
  X(packedVector4AtConst, GDExtensionInterfacePackedVector4ArrayOperatorIndexConst, "packed_vector4_array_operator_index_const")           \
  X(packedColorAt, GDExtensionInterfacePackedColorArrayOperatorIndex, "packed_color_array_operator_index")                                 \
  X(packedColorAtConst, GDExtensionInterfacePackedColorArrayOperatorIndexConst, "packed_color_array_operator_index_const")                 \
  X(arrayAt, GDExtensionInterfaceArrayOperatorIndex, "array_operator_index")                                                               \
  X(arrayAtConst, GDExtensionInterfaceArrayOperatorIndexConst, "array_operator_index_const")                                               \
  X(globalGetSingleton, GDExtensionInterfaceGlobalGetSingleton, "global_get_singleton")                                                    \
  X(objectGetInstanceFromId, GDExtensionInterfaceObjectGetInstanceFromId, "object_get_instance_from_id")                                   \
  X(objectCastTo, GDExtensionInterfaceObjectCastTo, "object_cast_to")                                                                      \
  X(classdbGetClassTag, GDExtensionInterfaceClassdbGetClassTag, "classdb_get_class_tag")                                                   \
  X(callableCustomCreate, GDExtensionInterfaceCallableCustomCreate2, "callable_custom_create2")                                            \
  X(callableCustomGetUserdata, GDExtensionInterfaceCallableCustomGetUserdata, "callable_custom_get_userdata")

struct GodotApi final {
#define DECLARE_FUNCTION(member, type, name) type member = nullptr;
  NITRO_UI_GODOT_API(DECLARE_FUNCTION)
#undef DECLARE_FUNCTION

  // Per Variant type. Entries are null for types without such a function.
  std::array<GDExtensionVariantFromTypeConstructorFunc, kVariantTypeCount> variantFromType{};
  std::array<GDExtensionTypeFromVariantConstructorFunc, kVariantTypeCount> typeFromVariant{};
  std::array<GDExtensionVariantGetInternalPtrFunc, kVariantTypeCount> internalPointer{};
  std::array<GDExtensionPtrDestructor, kVariantTypeCount> destructor{};

  GDExtensionClassLibraryPtr library = nullptr;
  /** Whether vectors store 64-bit floats, as in an engine built with `precision=double`. */
  bool hasDoublePrecision = false;

  /**
   * The extension entry point passed to LibGodot. Returns 0, which fails the start, if a function is missing.
   */
  static GDExtensionBool initialize(GDExtensionInterfaceGetProcAddress getProcAddress, GDExtensionClassLibraryPtr library,
                                    GDExtensionInitialization* initialization);
};

/**
 * Returns the loaded functions. They stay callable after the engine stopped, because LibGodot stays linked, but
 * only the ones that release plain memory may be called then.
 */
const GodotApi& godot();

} // namespace margelo::nitro::nitrouigodot
