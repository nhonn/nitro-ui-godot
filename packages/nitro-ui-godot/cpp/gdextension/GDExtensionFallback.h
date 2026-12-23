/*
 * The part of Godot's `gdextension_interface.h` and `libgodot.h` that this module uses, for building without
 * LibGodot. GDExtensionHeaders.hpp prefers the real headers. Declarations are copied from Godot 4.8 verbatim.
 *
 * Copyright (c) 2014-present Godot Engine contributors. MIT license, https://godotengine.org/license
 */

#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
  GDEXTENSION_VARIANT_TYPE_NIL = 0,
  GDEXTENSION_VARIANT_TYPE_BOOL = 1,
  GDEXTENSION_VARIANT_TYPE_INT = 2,
  GDEXTENSION_VARIANT_TYPE_FLOAT = 3,
  GDEXTENSION_VARIANT_TYPE_STRING = 4,
  GDEXTENSION_VARIANT_TYPE_VECTOR2 = 5,
  GDEXTENSION_VARIANT_TYPE_VECTOR2I = 6,
  GDEXTENSION_VARIANT_TYPE_RECT2 = 7,
  GDEXTENSION_VARIANT_TYPE_RECT2I = 8,
  GDEXTENSION_VARIANT_TYPE_VECTOR3 = 9,
  GDEXTENSION_VARIANT_TYPE_VECTOR3I = 10,
  GDEXTENSION_VARIANT_TYPE_TRANSFORM2D = 11,
  GDEXTENSION_VARIANT_TYPE_VECTOR4 = 12,
  GDEXTENSION_VARIANT_TYPE_VECTOR4I = 13,
  GDEXTENSION_VARIANT_TYPE_PLANE = 14,
  GDEXTENSION_VARIANT_TYPE_QUATERNION = 15,
  GDEXTENSION_VARIANT_TYPE_AABB = 16,
  GDEXTENSION_VARIANT_TYPE_BASIS = 17,
  GDEXTENSION_VARIANT_TYPE_TRANSFORM3D = 18,
  GDEXTENSION_VARIANT_TYPE_PROJECTION = 19,
  GDEXTENSION_VARIANT_TYPE_COLOR = 20,
  GDEXTENSION_VARIANT_TYPE_STRING_NAME = 21,
  GDEXTENSION_VARIANT_TYPE_NODE_PATH = 22,
  GDEXTENSION_VARIANT_TYPE_RID = 23,
  GDEXTENSION_VARIANT_TYPE_OBJECT = 24,
  GDEXTENSION_VARIANT_TYPE_CALLABLE = 25,
  GDEXTENSION_VARIANT_TYPE_SIGNAL = 26,
  GDEXTENSION_VARIANT_TYPE_DICTIONARY = 27,
  GDEXTENSION_VARIANT_TYPE_ARRAY = 28,
  GDEXTENSION_VARIANT_TYPE_PACKED_BYTE_ARRAY = 29,
  GDEXTENSION_VARIANT_TYPE_PACKED_INT32_ARRAY = 30,
  GDEXTENSION_VARIANT_TYPE_PACKED_INT64_ARRAY = 31,
  GDEXTENSION_VARIANT_TYPE_PACKED_FLOAT32_ARRAY = 32,
  GDEXTENSION_VARIANT_TYPE_PACKED_FLOAT64_ARRAY = 33,
  GDEXTENSION_VARIANT_TYPE_PACKED_STRING_ARRAY = 34,
  GDEXTENSION_VARIANT_TYPE_PACKED_VECTOR2_ARRAY = 35,
  GDEXTENSION_VARIANT_TYPE_PACKED_VECTOR3_ARRAY = 36,
  GDEXTENSION_VARIANT_TYPE_PACKED_COLOR_ARRAY = 37,
  GDEXTENSION_VARIANT_TYPE_PACKED_VECTOR4_ARRAY = 38,
  GDEXTENSION_VARIANT_TYPE_VARIANT_MAX = 39,
} GDExtensionVariantType;

typedef void *GDExtensionVariantPtr;
typedef const void *GDExtensionConstVariantPtr;
typedef void *GDExtensionUninitializedVariantPtr;
typedef const void *GDExtensionConstStringNamePtr;
typedef void *GDExtensionUninitializedStringNamePtr;
typedef void *GDExtensionStringPtr;
typedef const void *GDExtensionConstStringPtr;
typedef void *GDExtensionUninitializedStringPtr;
typedef void *GDExtensionObjectPtr;
typedef const void *GDExtensionConstObjectPtr;
typedef void *GDExtensionTypePtr;
typedef const void *GDExtensionConstTypePtr;
typedef void *GDExtensionUninitializedTypePtr;
typedef int64_t GDExtensionInt;
typedef uint8_t GDExtensionBool;
typedef uint64_t GDObjectInstanceID;
typedef enum {
  GDEXTENSION_CALL_OK = 0,
  GDEXTENSION_CALL_ERROR_INVALID_METHOD = 1,
  GDEXTENSION_CALL_ERROR_INVALID_ARGUMENT = 2,
  GDEXTENSION_CALL_ERROR_TOO_MANY_ARGUMENTS = 3,
  GDEXTENSION_CALL_ERROR_TOO_FEW_ARGUMENTS = 4,
  GDEXTENSION_CALL_ERROR_INSTANCE_IS_NULL = 5,
  GDEXTENSION_CALL_ERROR_METHOD_NOT_CONST = 6,
} GDExtensionCallErrorType;

typedef struct {
  GDExtensionCallErrorType error;
  int32_t argument;
  int32_t expected;
} GDExtensionCallError;

typedef void (*GDExtensionVariantFromTypeConstructorFunc)(GDExtensionUninitializedVariantPtr, GDExtensionTypePtr);
typedef void (*GDExtensionTypeFromVariantConstructorFunc)(GDExtensionUninitializedTypePtr, GDExtensionVariantPtr);
typedef void *(*GDExtensionVariantGetInternalPtrFunc)(GDExtensionVariantPtr);
typedef void (*GDExtensionPtrDestructor)(GDExtensionTypePtr p_base);
typedef void *GDExtensionClassLibraryPtr;
typedef void (*GDExtensionCallableCustomCall)(void *callable_userdata, const GDExtensionConstVariantPtr *p_args, GDExtensionInt p_argument_count, GDExtensionVariantPtr r_return, GDExtensionCallError *r_error);
typedef GDExtensionBool (*GDExtensionCallableCustomIsValid)(void *callable_userdata);
typedef void (*GDExtensionCallableCustomFree)(void *callable_userdata);
typedef uint32_t (*GDExtensionCallableCustomHash)(void *callable_userdata);
typedef GDExtensionBool (*GDExtensionCallableCustomEqual)(void *callable_userdata_a, void *callable_userdata_b);
typedef GDExtensionBool (*GDExtensionCallableCustomLessThan)(void *callable_userdata_a, void *callable_userdata_b);
typedef void (*GDExtensionCallableCustomToString)(void *callable_userdata, GDExtensionBool *r_is_valid, GDExtensionStringPtr r_out);
typedef GDExtensionInt (*GDExtensionCallableCustomGetArgumentCount)(void *callable_userdata, GDExtensionBool *r_is_valid);
typedef struct {
  void *callable_userdata;
  void *token;
  GDObjectInstanceID object_id;
  GDExtensionCallableCustomCall call_func;
  GDExtensionCallableCustomIsValid is_valid_func;
  GDExtensionCallableCustomFree free_func;
  GDExtensionCallableCustomHash hash_func;
  GDExtensionCallableCustomEqual equal_func;
  GDExtensionCallableCustomLessThan less_than_func;
  GDExtensionCallableCustomToString to_string_func;
  GDExtensionCallableCustomGetArgumentCount get_argument_count_func;
} GDExtensionCallableCustomInfo2;

typedef enum {
  GDEXTENSION_INITIALIZATION_CORE = 0,
  GDEXTENSION_INITIALIZATION_SERVERS = 1,
  GDEXTENSION_INITIALIZATION_SCENE = 2,
  GDEXTENSION_INITIALIZATION_EDITOR = 3,
  GDEXTENSION_MAX_INITIALIZATION_LEVEL = 4,
} GDExtensionInitializationLevel;

typedef void (*GDExtensionInitializeCallback)(void *p_userdata, GDExtensionInitializationLevel p_level);
typedef void (*GDExtensionDeinitializeCallback)(void *p_userdata, GDExtensionInitializationLevel p_level);
typedef struct {
  GDExtensionInitializationLevel minimum_initialization_level;
  void *userdata;
  GDExtensionInitializeCallback initialize;
  GDExtensionDeinitializeCallback deinitialize;
} GDExtensionInitialization;

typedef void (*GDExtensionInterfaceFunctionPtr)();
typedef GDExtensionInterfaceFunctionPtr (*GDExtensionInterfaceGetProcAddress)(const char *p_function_name);
typedef GDExtensionBool (*GDExtensionInitializationFunction)(GDExtensionInterfaceGetProcAddress p_get_proc_address, GDExtensionClassLibraryPtr p_library, GDExtensionInitialization *r_initialization);
typedef struct {
  uint32_t major;
  uint32_t minor;
  uint32_t patch;
  uint32_t hex;
  const char *status;
  const char *build;
  const char *hash;
  uint64_t timestamp;
  const char *string;
} GDExtensionGodotVersion2;

typedef void (*GDExtensionInterfaceGetGodotVersion2)(GDExtensionGodotVersion2 *r_godot_version);
typedef void (*GDExtensionInterfaceVariantNewCopy)(GDExtensionUninitializedVariantPtr r_dest, GDExtensionConstVariantPtr p_src);
typedef void (*GDExtensionInterfaceVariantNewNil)(GDExtensionUninitializedVariantPtr r_dest);
typedef void (*GDExtensionInterfaceVariantDestroy)(GDExtensionVariantPtr p_self);
typedef void (*GDExtensionInterfaceVariantCall)(GDExtensionVariantPtr p_self, GDExtensionConstStringNamePtr p_method, const GDExtensionConstVariantPtr *p_args, GDExtensionInt p_argument_count, GDExtensionUninitializedVariantPtr r_return, GDExtensionCallError *r_error);
typedef void (*GDExtensionInterfaceVariantSetNamed)(GDExtensionVariantPtr p_self, GDExtensionConstStringNamePtr p_key, GDExtensionConstVariantPtr p_value, GDExtensionBool *r_valid);
typedef void (*GDExtensionInterfaceVariantSetKeyed)(GDExtensionVariantPtr p_self, GDExtensionConstVariantPtr p_key, GDExtensionConstVariantPtr p_value, GDExtensionBool *r_valid);
typedef void (*GDExtensionInterfaceVariantGetNamed)(GDExtensionConstVariantPtr p_self, GDExtensionConstStringNamePtr p_key, GDExtensionUninitializedVariantPtr r_ret, GDExtensionBool *r_valid);
typedef void (*GDExtensionInterfaceVariantGetKeyed)(GDExtensionConstVariantPtr p_self, GDExtensionConstVariantPtr p_key, GDExtensionUninitializedVariantPtr r_ret, GDExtensionBool *r_valid);
typedef void (*GDExtensionInterfaceVariantStringify)(GDExtensionConstVariantPtr p_self, GDExtensionStringPtr r_ret);
typedef GDExtensionVariantType (*GDExtensionInterfaceVariantGetType)(GDExtensionConstVariantPtr p_self);
typedef GDExtensionBool (*GDExtensionInterfaceVariantHasMethod)(GDExtensionConstVariantPtr p_self, GDExtensionConstStringNamePtr p_method);
typedef GDObjectInstanceID (*GDExtensionInterfaceVariantGetObjectInstanceId)(GDExtensionConstVariantPtr p_self);
typedef GDExtensionVariantFromTypeConstructorFunc (*GDExtensionInterfaceGetVariantFromTypeConstructor)(GDExtensionVariantType p_type);
typedef GDExtensionTypeFromVariantConstructorFunc (*GDExtensionInterfaceGetVariantToTypeConstructor)(GDExtensionVariantType p_type);
typedef GDExtensionVariantGetInternalPtrFunc (*GDExtensionInterfaceVariantGetPtrInternalGetter)(GDExtensionVariantType p_type);
typedef GDExtensionPtrDestructor (*GDExtensionInterfaceVariantGetPtrDestructor)(GDExtensionVariantType p_type);
typedef void (*GDExtensionInterfaceVariantConstruct)(GDExtensionVariantType p_type, GDExtensionUninitializedVariantPtr r_base, const GDExtensionConstVariantPtr *p_args, int32_t p_argument_count, GDExtensionCallError *r_error);
typedef GDExtensionInt (*GDExtensionInterfaceStringNewWithUtf8CharsAndLen2)(GDExtensionUninitializedStringPtr r_dest, const char *p_contents, GDExtensionInt p_size);
typedef GDExtensionInt (*GDExtensionInterfaceStringToUtf8Chars)(GDExtensionConstStringPtr p_self, char *r_text, GDExtensionInt p_max_write_length);
typedef void (*GDExtensionInterfaceStringNameNewWithUtf8CharsAndLen)(GDExtensionUninitializedStringNamePtr r_dest, const char *p_contents, GDExtensionInt p_size);
typedef uint8_t *(*GDExtensionInterfacePackedByteArrayOperatorIndex)(GDExtensionTypePtr p_self, GDExtensionInt p_index);
typedef const uint8_t *(*GDExtensionInterfacePackedByteArrayOperatorIndexConst)(GDExtensionConstTypePtr p_self, GDExtensionInt p_index);
typedef float *(*GDExtensionInterfacePackedFloat32ArrayOperatorIndex)(GDExtensionTypePtr p_self, GDExtensionInt p_index);
typedef const float *(*GDExtensionInterfacePackedFloat32ArrayOperatorIndexConst)(GDExtensionConstTypePtr p_self, GDExtensionInt p_index);
typedef double *(*GDExtensionInterfacePackedFloat64ArrayOperatorIndex)(GDExtensionTypePtr p_self, GDExtensionInt p_index);
typedef const double *(*GDExtensionInterfacePackedFloat64ArrayOperatorIndexConst)(GDExtensionConstTypePtr p_self, GDExtensionInt p_index);
typedef int32_t *(*GDExtensionInterfacePackedInt32ArrayOperatorIndex)(GDExtensionTypePtr p_self, GDExtensionInt p_index);
typedef const int32_t *(*GDExtensionInterfacePackedInt32ArrayOperatorIndexConst)(GDExtensionConstTypePtr p_self, GDExtensionInt p_index);
typedef int64_t *(*GDExtensionInterfacePackedInt64ArrayOperatorIndex)(GDExtensionTypePtr p_self, GDExtensionInt p_index);
typedef const int64_t *(*GDExtensionInterfacePackedInt64ArrayOperatorIndexConst)(GDExtensionConstTypePtr p_self, GDExtensionInt p_index);
typedef GDExtensionStringPtr (*GDExtensionInterfacePackedStringArrayOperatorIndex)(GDExtensionTypePtr p_self, GDExtensionInt p_index);
typedef GDExtensionStringPtr (*GDExtensionInterfacePackedStringArrayOperatorIndexConst)(GDExtensionConstTypePtr p_self, GDExtensionInt p_index);
typedef GDExtensionTypePtr (*GDExtensionInterfacePackedVector2ArrayOperatorIndex)(GDExtensionTypePtr p_self, GDExtensionInt p_index);
typedef GDExtensionTypePtr (*GDExtensionInterfacePackedVector2ArrayOperatorIndexConst)(GDExtensionConstTypePtr p_self, GDExtensionInt p_index);
typedef GDExtensionTypePtr (*GDExtensionInterfacePackedVector3ArrayOperatorIndex)(GDExtensionTypePtr p_self, GDExtensionInt p_index);
typedef GDExtensionTypePtr (*GDExtensionInterfacePackedVector3ArrayOperatorIndexConst)(GDExtensionConstTypePtr p_self, GDExtensionInt p_index);
typedef GDExtensionTypePtr (*GDExtensionInterfacePackedVector4ArrayOperatorIndex)(GDExtensionTypePtr p_self, GDExtensionInt p_index);
typedef GDExtensionTypePtr (*GDExtensionInterfacePackedVector4ArrayOperatorIndexConst)(GDExtensionConstTypePtr p_self, GDExtensionInt p_index);
typedef GDExtensionTypePtr (*GDExtensionInterfacePackedColorArrayOperatorIndex)(GDExtensionTypePtr p_self, GDExtensionInt p_index);
typedef GDExtensionTypePtr (*GDExtensionInterfacePackedColorArrayOperatorIndexConst)(GDExtensionConstTypePtr p_self, GDExtensionInt p_index);
typedef GDExtensionVariantPtr (*GDExtensionInterfaceArrayOperatorIndex)(GDExtensionTypePtr p_self, GDExtensionInt p_index);
typedef GDExtensionVariantPtr (*GDExtensionInterfaceArrayOperatorIndexConst)(GDExtensionConstTypePtr p_self, GDExtensionInt p_index);
typedef GDExtensionObjectPtr (*GDExtensionInterfaceGlobalGetSingleton)(GDExtensionConstStringNamePtr p_name);
typedef GDExtensionObjectPtr (*GDExtensionInterfaceObjectCastTo)(GDExtensionConstObjectPtr p_object, void *p_class_tag);
typedef GDExtensionObjectPtr (*GDExtensionInterfaceObjectGetInstanceFromId)(GDObjectInstanceID p_instance_id);
typedef void (*GDExtensionInterfaceCallableCustomCreate2)(GDExtensionUninitializedTypePtr r_callable, GDExtensionCallableCustomInfo2 *p_callable_custom_info);
typedef void *(*GDExtensionInterfaceCallableCustomGetUserdata)(GDExtensionConstTypePtr p_callable, void *p_token);
typedef void *(*GDExtensionInterfaceClassdbGetClassTag)(GDExtensionConstStringNamePtr p_classname);

typedef void *LogCallbackData;
typedef void (*LogCallbackFunction)(LogCallbackData p_data, const char *p_log_message, bool p_err);

#ifdef __cplusplus
}
#endif
