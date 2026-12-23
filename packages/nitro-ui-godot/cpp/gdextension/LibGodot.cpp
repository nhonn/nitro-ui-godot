#include "LibGodot.hpp"
#include "GodotApi.hpp"
#include <stdexcept>

#if defined(__ANDROID__) && NITRO_UI_GODOT_HAS_LIBGODOT
#if __has_include(<libgodot/libgodot_android.h>)
#include <libgodot/libgodot_android.h>
#elif __has_include(<libgodot_android.h>)
#include <libgodot_android.h>
#else
#include "../../vendor/headers/libgodot_android.h"
#endif
#endif

namespace margelo::nitro::nitrouigodot {

#ifdef __ANDROID__

namespace {

JavaVM* javaVm = nullptr;
/** Global references. */
AndroidHost androidHost{};

void replaceReference(JNIEnv* env, jobject& reference, jobject object) {
  jobject previous = reference;
  reference = env->NewGlobalRef(object);
  if (previous != nullptr) {
    env->DeleteGlobalRef(previous);
  }
}

} // namespace

void setAndroidHost(JNIEnv* env, const AndroidHost& host) {
  if (host.assetManager == nullptr || host.netUtils == nullptr || host.directoryAccessHandler == nullptr ||
      host.fileAccessHandler == nullptr || host.godotIo == nullptr) {
    throw std::invalid_argument("Godot's Android host objects must not be null.");
  }
  env->GetJavaVM(&javaVm);
  replaceReference(env, androidHost.assetManager, host.assetManager);
  replaceReference(env, androidHost.netUtils, host.netUtils);
  replaceReference(env, androidHost.directoryAccessHandler, host.directoryAccessHandler);
  replaceReference(env, androidHost.fileAccessHandler, host.fileAccessHandler);
  replaceReference(env, androidHost.godotIo, host.godotIo);
}

#endif

GDExtensionObjectPtr createGodotInstance([[maybe_unused]] const std::vector<std::string>& arguments,
                                         [[maybe_unused]] LogCallbackFunction logListener, [[maybe_unused]] void* logData) {
#if NITRO_UI_GODOT_HAS_LIBGODOT
  std::vector<std::string> storage = arguments;
  std::vector<char*> argv;
  argv.reserve(storage.size() + 1);
  for (std::string& argument : storage) {
    argv.push_back(argument.data());
  }
  argv.push_back(nullptr);
  const int argc = static_cast<int>(storage.size());

#ifdef __ANDROID__
  JNIEnv* env = nullptr;
  if (javaVm == nullptr || javaVm->GetEnv(reinterpret_cast<void**>(&env), JNI_VERSION_1_6) != JNI_OK) {
    throw std::runtime_error("Godot's Android host is not set up. Call `nitro_godot_android_set_host` before starting the engine.");
  }
  return libgodot_create_godot_instance_android(argc, argv.data(), GodotApi::initialize, logListener, logData, env,
                                                androidHost.assetManager, androidHost.netUtils, androidHost.directoryAccessHandler,
                                                androidHost.fileAccessHandler, androidHost.godotIo);
#elif defined(__APPLE__)
  return libgodot_create_godot_instance(argc, argv.data(), GodotApi::initialize, logListener, logData);
#endif
#else
  throw std::runtime_error("This app was built without LibGodot.");
#endif
}

void destroyGodotInstance([[maybe_unused]] GDExtensionObjectPtr instance) {
#if NITRO_UI_GODOT_HAS_LIBGODOT
  libgodot_destroy_godot_instance(instance);
#endif
}

} // namespace margelo::nitro::nitrouigodot
