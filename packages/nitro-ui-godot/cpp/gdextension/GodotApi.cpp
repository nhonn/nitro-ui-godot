#include "GodotApi.hpp"
#include <cstring>

namespace margelo::nitro::nitrouigodot {

namespace {

GodotApi sharedApi;

bool detectDoublePrecision(const GodotApi& api) {
  // Vector2.ONE is two 1.0f, or two 1.0 whose first four bytes are zero.
  const double one = 1.0;
  alignas(8) std::array<std::array<std::byte, 40>, 2> components{};
  alignas(8) std::array<std::byte, 40> vector{};
  std::array<GDExtensionConstVariantPtr, 2> arguments{};
  for (size_t i = 0; i < 2; i++) {
    api.variantFromType[GDEXTENSION_VARIANT_TYPE_FLOAT](components[i].data(), const_cast<double*>(&one));
    arguments[i] = components[i].data();
  }
  GDExtensionCallError error{};
  api.variantConstruct(GDEXTENSION_VARIANT_TYPE_VECTOR2, vector.data(), arguments.data(), 2, &error);
  std::array<float, 4> value{};
  api.typeFromVariant[GDEXTENSION_VARIANT_TYPE_VECTOR2](value.data(), vector.data());
  api.variantDestroy(vector.data());
  return value[0] != 1.0f;
}

void ignoreLevel(void*, GDExtensionInitializationLevel) {}

} // namespace

GDExtensionBool GodotApi::initialize(GDExtensionInterfaceGetProcAddress getProcAddress, GDExtensionClassLibraryPtr library,
                                     GDExtensionInitialization* initialization) {
  GodotApi api;
#define LOAD_FUNCTION(member, type, name)                                                                                                  \
  api.member = reinterpret_cast<type>(getProcAddress(name));                                                                               \
  if (api.member == nullptr) {                                                                                                             \
    return 0;                                                                                                                              \
  }
  NITRO_UI_GODOT_API(LOAD_FUNCTION)
#undef LOAD_FUNCTION

  for (size_t i = 1; i < kVariantTypeCount; i++) {
    const auto type = static_cast<GDExtensionVariantType>(i);
    api.variantFromType[i] = api.getVariantFromTypeConstructor(type);
    api.typeFromVariant[i] = api.getVariantToTypeConstructor(type);
    api.internalPointer[i] = api.variantGetPtrInternalGetter(type);
    api.destructor[i] = api.variantGetPtrDestructor(type);
  }
  api.library = library;
  api.hasDoublePrecision = detectDoublePrecision(api);
  sharedApi = api;

  initialization->minimum_initialization_level = GDEXTENSION_INITIALIZATION_CORE;
  initialization->userdata = nullptr;
  initialization->initialize = ignoreLevel;
  initialization->deinitialize = ignoreLevel;
  return 1;
}

const GodotApi& godot() {
  return sharedApi;
}

} // namespace margelo::nitro::nitrouigodot
