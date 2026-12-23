//
// Converts between Nitro's GodotValue and Godot's Variant.
//

#pragma once

#include "../GodotVariant.hpp"
#include "Variant.hpp"
#include <vector>

namespace margelo::nitro::nitrouigodot {

/** Copies a value into Godot. Throws if it contains an object that no longer exists. */
Variant toGodotVariant(const GodotValue& value);
std::vector<Variant> toGodotVariants(const std::vector<GodotValue>& values);

/**
 * Converts a Godot value. Packed arrays share Godot's memory, everything else is copied.
 * May be called on any thread while the engine runs.
 */
GodotValue toGodotValue(const Variant& variant);
std::vector<GodotValue> toGodotValues(const GDExtensionConstVariantPtr* variants, size_t count);

} // namespace margelo::nitro::nitrouigodot
