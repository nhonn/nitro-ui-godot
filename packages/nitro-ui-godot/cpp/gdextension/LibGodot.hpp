//
// Creates and destroys the engine through LibGodot's C API.
//

#pragma once

#include "GDExtensionHeaders.hpp"
#include <string>
#include <vector>

#ifdef __ANDROID__
#include <jni.h>
#endif

namespace margelo::nitro::nitrouigodot {

/** Whether this build links LibGodot. */
constexpr bool hasLibGodot() {
  return NITRO_UI_GODOT_HAS_LIBGODOT != 0;
}

/**
 * Creates the engine and loads the project's settings. Returns the `GodotInstance` object, or null if it failed.
 * @param logListener Called on any thread. `logData` must not be null, or LibGodot ignores the listener.
 */
GDExtensionObjectPtr createGodotInstance(const std::vector<std::string>& arguments, LogCallbackFunction logListener, void* logData);

/** Stops the engine, frees every object and shuts the engine down. */
void destroyGodotInstance(GDExtensionObjectPtr instance);

#ifdef __ANDROID__
/** The Java objects of Godot's Android platform layer, see `libgodot_android.h`. */
struct AndroidHost final {
  jobject assetManager;
  jobject netUtils;
  jobject directoryAccessHandler;
  jobject fileAccessHandler;
  jobject godotIo;
};

/** Keeps the objects for the next start. Throws if one is null. */
void setAndroidHost(JNIEnv* env, const AndroidHost& host);
#endif

} // namespace margelo::nitro::nitrouigodot
