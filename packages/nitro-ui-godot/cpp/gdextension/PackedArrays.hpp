//
// Element access for packed arrays.
//

#pragma once

#include "Variant.hpp"
#include <NitroModules/ArrayBuffer.hpp>
#include <string>
#include <vector>

namespace margelo::nitro::nitrouigodot {

/** Shares the memory of a packed array of bytes, numbers, vectors or colors. */
ArrayBuffer sharePackedArray(const Variant& variant);

/** Copies bytes into a new packed array. Throws if the size is not a multiple of the element size. */
Variant createPackedArray(GDExtensionVariantType type, const ArrayBuffer& buffer);

std::vector<std::string> readPackedStrings(const Variant& variant);
Variant createPackedStrings(const std::vector<std::string>& strings);

} // namespace margelo::nitro::nitrouigodot
