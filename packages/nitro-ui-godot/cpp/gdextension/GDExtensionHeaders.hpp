//
// Selects the GDExtension and LibGodot C declarations. Internal: never include this from a public header.
//
// NITRO_UI_GODOT_HAS_LIBGODOT is 1 when the real LibGodot headers were found. Define it as 0 to force the
// bundled declarations, which type check but cannot start an engine.
//

#pragma once

#if defined(NITRO_UI_GODOT_HAS_LIBGODOT) && !NITRO_UI_GODOT_HAS_LIBGODOT
#include "GDExtensionFallback.h"
#else
#undef NITRO_UI_GODOT_HAS_LIBGODOT
#define NITRO_UI_GODOT_HAS_LIBGODOT 1

#if __has_include(<libgodot/libgodot.h>)
#include <libgodot/libgodot.h>
#elif __has_include(<LibGodot/libgodot.h>)
#include <LibGodot/libgodot.h>
#elif __has_include(<libgodot.h>)
#include <libgodot.h>
#elif __has_include("../../vendor/headers/libgodot.h")
#include "../../vendor/headers/libgodot.h"
#else
#undef NITRO_UI_GODOT_HAS_LIBGODOT
#define NITRO_UI_GODOT_HAS_LIBGODOT 0
#include "GDExtensionFallback.h"
#endif

#endif
