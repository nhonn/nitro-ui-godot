//
// Turns GodotEngineOptions into Godot's command line.
//

#pragma once

#include "platform/NativeSurface.hpp"
#include <NitroUiGodot/GodotEngineOptions.hpp>
#include <optional>
#include <string>
#include <vector>

namespace margelo::nitro::nitrouigodot {

/** Creates the command line, including the program name. Throws if an option is invalid on this device. */
std::vector<std::string> createLaunchArguments(const GodotEngineOptions& options);

/** Returns the graphics API the command line selects, or nothing if the project decides. */
std::optional<GraphicsApi> findGraphicsApi(const std::vector<std::string>& arguments);

/** Returns the renderers this device and build support. */
std::vector<GodotRenderer> getAvailableRenderers();

/**
 * Resolves a `bundle://` path or `file://` URL into a path Godot can open, and returns other paths unchanged.
 * Files in the bundle are resources on iOS and assets on Android, which Godot opens as `res://`.
 */
std::string resolvePath(const std::string& path);

} // namespace margelo::nitro::nitrouigodot
