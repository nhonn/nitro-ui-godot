//
// Names and layouts of Godot's Variant types, without depending on Godot's headers.
//

#pragma once

#include <NitroUiGodot/GodotVariantTypeName.hpp>
#include <cstddef>
#include <span>

namespace margelo::nitro::nitrouigodot {

inline constexpr size_t kVariantTypeCount = 39;

/** One field of a structured value's JS shape. `type` is FLOAT for a number, or the type of a nested value. */
struct VariantField final {
  const char* name;
  GodotVariantTypeName type;
};

/** Returns Godot's name of the type, which is also its `$type` tag. */
const char* variantTypeName(GodotVariantTypeName type);

/** Returns the fields of a vector, matrix or color type, and nothing for other types. */
std::span<const VariantField> variantFields(GodotVariantTypeName type);

/** Returns how many numbers a vector, matrix or color type has, and 0 for other types. */
size_t variantComponentCount(GodotVariantTypeName type);

/** Whether the type's components are 32-bit integers. */
bool hasIntegerComponents(GodotVariantTypeName type);

/** Whether the type is a packed array that JS sees as `{ $type, buffer }`. */
bool isPackedNumbers(GodotVariantTypeName type);

} // namespace margelo::nitro::nitrouigodot
