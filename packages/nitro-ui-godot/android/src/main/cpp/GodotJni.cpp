// The JNI functions of `GodotNative.kt`. Kotlin looks them up by name.

#include <NitroUiGodot/NitroUiGodotCore.h>
#include <android/native_window_jni.h>
#include <array>
#include <fbjni/fbjni.h>
#include <jni.h>
#include <memory>
#include <optional>
#include <string>

namespace {

namespace jni = facebook::jni;

/** Text from Java as standard UTF-8. JNI's own functions use another encoding for emojis. */
class NativeText final {
public:
  explicit NativeText(jstring text) {
    if (text != nullptr) {
      _text = jni::wrap_alias(text)->toStdString();
    }
  }
  /** NULL if the Java string was null. */
  const char* get() const {
    return _text.has_value() ? _text->c_str() : nullptr;
  }

private:
  std::optional<std::string> _text;
};

/** Throws an exception that a Kotlin callback left behind, for the core's main queue to report. */
void rethrowJavaException() {
  jni::throwPendingJniExceptionAsCppException();
}

// Host

struct HostCallbacks final {
  jclass nativeClass = nullptr;
  jmethodID onEngineStateChanged = nullptr;
};
HostCallbacks hostCallbacks;

void onEngineStateChanged(void*) {
  JNIEnv* env = jni::Environment::current();
  env->CallStaticVoidMethod(hostCallbacks.nativeClass, hostCallbacks.onEngineStateChanged);
  rethrowJavaException();
}

// Views

/** A `GodotHostView` while it is in a window. Its address identifies the view in the core. */
class NativeView final {
public:
  NativeView(JNIEnv* env, jobject events) : _events(env->NewGlobalRef(events)) {
    const jni::local_ref<jclass> type = jni::adopt_local(env->GetObjectClass(events));
    _onReady = env->GetMethodID(type.get(), "onNativeReady", "()V");
    _onResize = env->GetMethodID(type.get(), "onNativeResize", "(IID)V");
    _onSurfaceLost = env->GetMethodID(type.get(), "onNativeSurfaceLost", "()V");
    _onError = env->GetMethodID(type.get(), "onNativeError", "(Ljava/lang/String;)V");
  }
  ~NativeView() {
    jni::Environment::current()->DeleteGlobalRef(_events);
  }
  NativeView(const NativeView&) = delete;
  NativeView& operator=(const NativeView&) = delete;

  nitro_godot_view_callbacks callbacks() {
    return {
        .on_ready = [](void* view) { call(view, &NativeView::_onReady); },
        .on_resize =
            [](void* view, nitro_godot_surface_size size) {
              call(view, &NativeView::_onResize, static_cast<jint>(size.width), static_cast<jint>(size.height),
                   static_cast<jdouble>(size.scale));
            },
        .on_surface_lost = [](void* view) { call(view, &NativeView::_onSurfaceLost); },
        .on_error =
            [](void* view, const char* message) {
              const jni::local_ref<jstring> text = jni::make_jstring(message);
              call(view, &NativeView::_onError, text.get());
            },
        .context = this,
    };
  }

private:
  template <typename... Arguments>
  static void call(void* context, jmethodID NativeView::* method, Arguments... arguments) {
    const auto* view = static_cast<const NativeView*>(context);
    JNIEnv* env = jni::Environment::current();
    // The callback can destroy the view, so keep the receiver alive separately and don't use `view` afterwards.
    const jni::local_ref<jobject> events = jni::adopt_local(env->NewLocalRef(view->_events));
    env->CallVoidMethod(events.get(), view->*method, arguments...);
    rethrowJavaException();
  }

  jobject _events;
  jmethodID _onReady;
  jmethodID _onResize;
  jmethodID _onSurfaceLost;
  jmethodID _onError;
};

NativeView* toView(jlong view) {
  return reinterpret_cast<NativeView*>(view);
}

/** Receives the frame for a `GodotFrameCapture`. `context` is a global reference to it. */
void onFrameCaptured(void* context, const uint8_t* png, size_t size, const char* error) {
  JNIEnv* env = jni::Environment::current();
  auto* const reference = static_cast<jobject>(context);
  const jni::local_ref<jobject> capture = jni::adopt_local(env->NewLocalRef(reference));
  env->DeleteGlobalRef(reference);
  const jni::local_ref<jclass> type = jni::adopt_local(env->GetObjectClass(capture.get()));
  if (png != nullptr) {
    // Kotlin copies the buffer during the call, and only reads it.
    const jni::local_ref<jobject> buffer =
        jni::adopt_local(env->NewDirectByteBuffer(const_cast<uint8_t*>(png), static_cast<jlong>(size)));
    env->CallVoidMethod(capture.get(), env->GetMethodID(type.get(), "onCaptured", "(Ljava/nio/ByteBuffer;)V"), buffer.get());
  } else {
    const jni::local_ref<jstring> message = jni::make_jstring(error != nullptr ? error : "The frame cannot be captured.");
    env->CallVoidMethod(capture.get(), env->GetMethodID(type.get(), "onFailed", "(Ljava/lang/String;)V"), message.get());
  }
  rethrowJavaException();
}

} // namespace

#define GODOT_JNI(ReturnType, name) extern "C" JNIEXPORT ReturnType JNICALL Java_com_margelo_nitro_nitrouigodot_GodotNative_##name

// Host

GODOT_JNI(jboolean, setHost)
(JNIEnv* env, jclass, jobject assetManager, jobject netUtils, jobject directoryAccessHandler, jobject fileAccessHandler, jobject godotIo) {
  return nitro_godot_android_set_host(env, assetManager, netUtils, directoryAccessHandler, fileAccessHandler, godotIo);
}

GODOT_JNI(jstring, getUserDataDir)(JNIEnv*, jclass) {
  const char* directory = nitro_godot_android_get_user_data_dir();
  return directory == nullptr ? nullptr : jni::make_jstring(directory).release();
}

GODOT_JNI(void, observeEngineState)(JNIEnv* env, jclass nativeClass) {
  if (hostCallbacks.nativeClass == nullptr) {
    hostCallbacks.onEngineStateChanged = env->GetStaticMethodID(nativeClass, "onEngineStateChanged", "()V");
    if (hostCallbacks.onEngineStateChanged == nullptr) {
      // Kotlin gets the pending NoSuchMethodError.
      return;
    }
    hostCallbacks.nativeClass = static_cast<jclass>(env->NewGlobalRef(nativeClass));
  }
  const nitro_godot_host_callbacks callbacks{.on_state_changed = onEngineStateChanged, .context = nullptr};
  nitro_godot_set_host_callbacks(&callbacks);
}

// Frames and lifecycle

GODOT_JNI(jboolean, shouldTick)(JNIEnv*, jclass) {
  return nitro_godot_should_tick();
}

GODOT_JNI(jdouble, getTargetMaxFps)(JNIEnv*, jclass) {
  return nitro_godot_target_max_fps();
}

GODOT_JNI(jboolean, stepFrame)(JNIEnv*, jclass, jdouble deltaSeconds) {
  return nitro_godot_step_frame(deltaSeconds);
}

GODOT_JNI(void, setDisplayRefreshRate)(JNIEnv*, jclass, jdouble framesPerSecond) {
  nitro_godot_set_display_refresh_rate(framesPerSecond);
}

GODOT_JNI(void, onAppPause)(JNIEnv*, jclass) {
  nitro_godot_on_app_pause();
}

GODOT_JNI(void, onAppResume)(JNIEnv*, jclass) {
  nitro_godot_on_app_resume();
}

GODOT_JNI(void, onLowMemory)(JNIEnv*, jclass) {
  nitro_godot_on_low_memory();
}

GODOT_JNI(jboolean, getFrameStats)(JNIEnv* env, jclass, jdoubleArray out) {
  nitro_godot_frame_stats stats;
  if (!nitro_godot_get_frame_stats(&stats)) {
    return JNI_FALSE;
  }
  // The order of `GodotFrameStats`.
  const std::array<jdouble, 10> values = {
      stats.fps,          stats.process_time_ms, stats.physics_time_ms, stats.frames_drawn,        stats.draw_call_count,
      stats.primitive_count, stats.object_count, stats.node_count,      stats.static_memory_bytes, stats.video_memory_bytes,
  };
  env->SetDoubleArrayRegion(out, 0, static_cast<jsize>(values.size()), values.data());
  return JNI_TRUE;
}

// Views

GODOT_JNI(jlong, createView)(JNIEnv* env, jclass, jobject events) {
  auto* const view = new NativeView(env, events);
  const nitro_godot_view_callbacks callbacks = view->callbacks();
  nitro_godot_view_set_callbacks(view, &callbacks);
  return reinterpret_cast<jlong>(view);
}

GODOT_JNI(void, destroyView)(JNIEnv*, jclass, jlong view) {
  // No callback runs once this returns, so nothing refers to the view anymore.
  nitro_godot_view_destroy(toView(view));
  delete toView(view);
}

GODOT_JNI(jboolean, attachSurface)
(JNIEnv* env, jclass, jlong view, jstring windowName, jobject surface, jint width, jint height, jdouble scale, jboolean isTransparent) {
  // The core keeps its own reference to the window, so this one only lives during the call.
  const std::unique_ptr<ANativeWindow, decltype(&ANativeWindow_release)> window(ANativeWindow_fromSurface(env, surface),
                                                                                ANativeWindow_release);
  if (window == nullptr) {
    return JNI_FALSE;
  }
  const NativeText name(windowName);
  return nitro_godot_surface_attach(name.get(), toView(view), window.get(), {width, height, scale}, isTransparent == JNI_TRUE);
}

GODOT_JNI(void, resizeSurface)(JNIEnv*, jclass, jlong view, jint width, jint height, jdouble scale) {
  nitro_godot_surface_resize(toView(view), {width, height, scale});
}

GODOT_JNI(void, detachSurface)(JNIEnv*, jclass, jlong view, jboolean isLost) {
  nitro_godot_surface_detach(toView(view), isLost == JNI_TRUE ? NITRO_GODOT_DETACH_SURFACE_LOST : NITRO_GODOT_DETACH_UNMOUNTED);
}

GODOT_JNI(void, setViewPaused)(JNIEnv*, jclass, jlong view, jboolean isPaused) {
  nitro_godot_view_set_paused(toView(view), isPaused == JNI_TRUE);
}

GODOT_JNI(void, setViewMaxFps)(JNIEnv*, jclass, jlong view, jdouble maxFps) {
  nitro_godot_view_set_max_fps(toView(view), maxFps);
}

GODOT_JNI(void, captureFrame)(JNIEnv* env, jclass, jlong view, jobject capture) {
  nitro_godot_view_capture_frame(toView(view), onFrameCaptured, env->NewGlobalRef(capture));
}

// Input

GODOT_JNI(void, inputTouch)
(JNIEnv*, jclass, jstring windowName, jint id, jint phase, jdouble x, jdouble y, jdouble pressure, jboolean isDoubleTap) {
  const NativeText name(windowName);
  nitro_godot_input_touch(name.get(), id, static_cast<nitro_godot_touch_phase>(phase), x, y, pressure, isDoubleTap == JNI_TRUE);
}

GODOT_JNI(void, inputKey)
(JNIEnv*, jclass, jstring windowName, jint keycode, jint physicalKeycode, jint unicode, jboolean isPressed, jboolean isEcho,
 jint modifiers) {
  const NativeText name(windowName);
  nitro_godot_input_key(name.get(), keycode, physicalKeycode, static_cast<uint32_t>(unicode), isPressed == JNI_TRUE, isEcho == JNI_TRUE,
                        static_cast<uint32_t>(modifiers));
}

GODOT_JNI(void, inputText)(JNIEnv*, jclass, jstring windowName, jstring text) {
  const NativeText name(windowName);
  const NativeText typed(text);
  nitro_godot_input_text(name.get(), typed.get());
}

GODOT_JNI(void, releaseAllInput)(JNIEnv*, jclass, jstring windowName) {
  const NativeText name(windowName);
  nitro_godot_input_release_all(name.get());
}
