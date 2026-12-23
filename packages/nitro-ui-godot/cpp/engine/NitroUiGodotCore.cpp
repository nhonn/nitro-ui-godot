#include "NitroUiGodotCore.h"
#include "../gdextension/LibGodot.hpp"
#include "GodotCore.hpp"
#include <NitroModules/GlobalErrorHandler.hpp>
#include <NitroModules/ThreadUtils.hpp>
#include <optional>
#include <stdexcept>
#include <string>

using namespace margelo::nitro;
using namespace margelo::nitro::nitrouigodot;

namespace {

GodotCore& core() {
  return GodotCore::shared();
}

/** Runs a call of the C API. No C++ exception may reach Swift or JNI. */
template <typename Call>
bool guard(Call&& call) noexcept {
  try {
    if (!ThreadUtils::isUIThread()) {
      throw std::runtime_error("NitroUiGodotCore can only be used on the main thread.");
    }
    call();
    return true;
  } catch (...) {
    GlobalErrorHandler::reportError(ErrorSource::NativeCallback, std::current_exception());
    return false;
  }
}

/** Enters the engine if it runs. Views can also be changed without one. */
class OptionalEngineScope final {
public:
  OptionalEngineScope() {
    if (core().isRunning()) {
      _scope.emplace();
    }
  }

private:
  std::optional<EngineScope> _scope;
};

std::string toWindowName(const char* name) {
  return name == nullptr || *name == '\0' ? kMainWindowName : name;
}

SurfaceSize toSurfaceSize(const nitro_godot_surface_size& size) {
  if (size.width <= 0 || size.height <= 0 || !(size.scale > 0)) {
    throw std::invalid_argument("A surface size must be positive.");
  }
  return {size.width, size.height, size.scale};
}

void requireView(const void* view) {
  if (view == nullptr) {
    throw std::invalid_argument("The view must not be null.");
  }
}

/** Calls `change` for a view, with or without a running engine. */
template <typename Change>
bool changeView(const void* view, Change&& change) noexcept {
  return guard([&]() {
    requireView(view);
    const OptionalEngineScope scope;
    change(core().windows());
  });
}

/** Sends input to a window. Late input for a stopped engine or destroyed window is expected and ignored. */
template <typename Send>
void sendInput(const char* windowName, Send&& send) noexcept {
  guard([&]() {
    if (!core().isRunning()) {
      return;
    }
    const EngineScope scope;
    if (const std::optional<int64_t> id = core().windows().findWindowId(toWindowName(windowName))) {
      send(core().input(), *id);
    }
  });
}

} // namespace

// Engine state

bool nitro_godot_is_available(void) {
  return hasLibGodot();
}

bool nitro_godot_is_running(void) {
  return core().isRunning();
}

bool nitro_godot_is_paused(void) {
  return core().isPaused();
}

bool nitro_godot_should_tick(void) {
  return core().shouldTick();
}

double nitro_godot_target_max_fps(void) {
  return core().maxFps();
}

void nitro_godot_set_host_callbacks(const nitro_godot_host_callbacks* callbacks) {
  guard([&]() { core().setHostCallbacks(callbacks == nullptr ? nitro_godot_host_callbacks{} : *callbacks); });
}

// Frames and lifecycle

bool nitro_godot_step_frame(double delta_seconds) {
  bool shouldContinue = false;
  // A frame that failed does not end the loop.
  return guard([&]() { shouldContinue = core().tick(delta_seconds); }) ? shouldContinue : core().shouldTick();
}

void nitro_godot_set_display_refresh_rate(double frames_per_second) {
  guard([&]() { core().frameMonitor().setRefreshRate(frames_per_second); });
}

void nitro_godot_on_app_pause(void) {
  guard([]() { core().setAppPaused(true); });
}

void nitro_godot_on_app_resume(void) {
  guard([]() { core().setAppPaused(false); });
}

void nitro_godot_on_low_memory(void) {
  guard([]() { core().handleLowMemory(); });
}

void nitro_godot_on_js_reload(void) {
  guard([]() { core().handleJsReload(); });
}

// Surfaces

bool nitro_godot_surface_attach(const char* window_name, void* view, void* native_surface, nitro_godot_surface_size size,
                                bool is_transparent) {
  return changeView(view, [&](WindowManager& windows) {
    windows.attach(toWindowName(window_name), view, native_surface, toSurfaceSize(size), is_transparent);
  });
}

void nitro_godot_surface_resize(void* view, nitro_godot_surface_size size) {
  changeView(view, [&](WindowManager& windows) { windows.resize(view, toSurfaceSize(size)); });
}

void nitro_godot_surface_detach(void* view, nitro_godot_detach_reason reason) {
  changeView(view, [&](WindowManager& windows) { windows.detach(view, reason); });
}

void nitro_godot_view_set_paused(void* view, bool is_paused) {
  changeView(view, [&](WindowManager& windows) { windows.setPaused(view, is_paused); });
}

void nitro_godot_view_set_max_fps(void* view, double max_fps) {
  changeView(view, [&](WindowManager& windows) { windows.setMaxFps(view, max_fps); });
}

void nitro_godot_view_set_transparent(void* view, bool is_transparent) {
  changeView(view, [&](WindowManager& windows) { windows.setTransparent(view, is_transparent); });
}

void nitro_godot_view_set_callbacks(void* view, const nitro_godot_view_callbacks* callbacks) {
  changeView(view,
             [&](WindowManager& windows) { windows.setCallbacks(view, callbacks == nullptr ? nitro_godot_view_callbacks{} : *callbacks); });
}

void nitro_godot_view_destroy(void* view) {
  changeView(view, [&](WindowManager& windows) { windows.destroyView(view); });
}

void nitro_godot_view_capture_frame(void* view, nitro_godot_capture_callback callback, void* context) {
  if (!changeView(view, [&](WindowManager& windows) { windows.capture(view, callback, context); })) {
    callback(context, nullptr, 0, "The frame cannot be captured.");
  }
}

// Input

void nitro_godot_input_touch(const char* window_name, int32_t id, nitro_godot_touch_phase phase, double x, double y, double pressure,
                             bool is_double_tap) {
  sendInput(window_name, [&](InputDispatcher& input, int64_t windowId) {
    input.touch(windowId, {.id = id, .phase = phase, .x = x, .y = y, .pressure = pressure, .isDoubleTap = is_double_tap});
  });
}

void nitro_godot_input_key(const char* window_name, int32_t keycode, int32_t physical_keycode, uint32_t unicode, bool is_pressed,
                           bool is_echo, uint32_t modifiers) {
  sendInput(window_name, [&](InputDispatcher& input, int64_t windowId) {
    input.key(windowId, {.keycode = keycode,
                         .physicalKeycode = physical_keycode,
                         .unicode = unicode,
                         .isPressed = is_pressed,
                         .isEcho = is_echo,
                         .modifiers = modifiers});
  });
}

void nitro_godot_input_text(const char* window_name, const char* text) {
  sendInput(window_name, [&](InputDispatcher& input, int64_t windowId) { input.text(windowId, text); });
}

void nitro_godot_input_mouse_button(const char* window_name, nitro_godot_mouse_button button, bool is_pressed, double x, double y,
                                    bool is_double_click, uint32_t modifiers) {
  sendInput(window_name, [&](InputDispatcher& input, int64_t windowId) {
    if (button < NITRO_GODOT_MOUSE_LEFT || button > NITRO_GODOT_MOUSE_FORWARD) {
      throw std::invalid_argument("Unknown mouse button " + std::to_string(button) + ".");
    }
    input.mouseButton(windowId, button, is_pressed, x, y, is_double_click, modifiers);
  });
}

void nitro_godot_input_mouse_move(const char* window_name, double x, double y, uint32_t modifiers) {
  sendInput(window_name, [&](InputDispatcher& input, int64_t windowId) { input.mouseMove(windowId, x, y, modifiers); });
}

void nitro_godot_input_scroll(const char* window_name, double x, double y, double delta_x, double delta_y, uint32_t modifiers) {
  sendInput(window_name, [&](InputDispatcher& input, int64_t windowId) { input.scroll(windowId, x, y, delta_x, delta_y, modifiers); });
}

void nitro_godot_input_release_all(const char* window_name) {
  sendInput(window_name, [](InputDispatcher& input, int64_t windowId) { input.releaseAll(windowId); });
}

// Diagnostics

bool nitro_godot_get_frame_stats(nitro_godot_frame_stats* out) {
  if (!core().isRunning()) {
    return false;
  }
  return guard([&]() {
    const EngineScope scope;
    const GodotFrameStats stats = core().frameStats();
    *out = {.fps = stats.fps,
            .process_time_ms = stats.processTimeMs,
            .physics_time_ms = stats.physicsTimeMs,
            .frames_drawn = stats.framesDrawn,
            .draw_call_count = stats.drawCallCount,
            .primitive_count = stats.primitiveCount,
            .object_count = stats.objectCount,
            .node_count = stats.nodeCount,
            .static_memory_bytes = stats.staticMemoryBytes,
            .video_memory_bytes = stats.videoMemoryBytes};
  });
}

bool nitro_godot_get_frame_timing(nitro_godot_frame_timing* out) {
  if (!core().isRunning()) {
    return false;
  }
  return guard([&]() {
    const FrameTiming& timing = core().frameMonitor().timing();
    *out = {.frame_time_ms = timing.frameTimeMs, .godot_step_ms = timing.stepMs, .fps = timing.fps, .dropped_frames = timing.droppedFrames};
  });
}

#ifdef __ANDROID__

// Android host

bool nitro_godot_android_set_host(JNIEnv* env, jobject asset_manager, jobject net_utils, jobject directory_access_handler,
                                  jobject file_access_handler, jobject godot_io) {
  return guard([&]() {
    setAndroidHost(env, {.assetManager = asset_manager,
                         .netUtils = net_utils,
                         .directoryAccessHandler = directory_access_handler,
                         .fileAccessHandler = file_access_handler,
                         .godotIo = godot_io});
  });
}

const char* nitro_godot_android_get_user_data_dir(void) {
  const std::optional<std::string>& directory = core().userDataDir();
  return directory.has_value() ? directory->c_str() : nullptr;
}

#endif
