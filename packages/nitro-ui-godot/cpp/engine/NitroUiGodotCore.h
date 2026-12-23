/*
 * NitroUiGodotCore.h
 * The C API between the engine core and its platform hosts: Swift on iOS, and Kotlin through JNI on Android.
 *
 * The core is one process-wide engine. It is started and stopped by JavaScript's `GodotEngine`, survives
 * JavaScript reloads, and does nothing before it is started, so hosts can call everything at any time.
 *
 * Unless noted otherwise, call functions on the main thread. Callbacks run on the main thread. Text is UTF-8.
 * Functions never throw. Invalid calls are reported to Nitro's `GlobalErrorHandler` and return `false` or 0.
 *
 * A window is named by the `windowName` of a `GodotView`. NULL and "main" name the main window.
 * A view is identified by any stable, unique, non-null pointer, such as the address of its native object.
 */

#ifndef NITRO_UI_GODOT_CORE_H
#define NITRO_UI_GODOT_CORE_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __ANDROID__
#include <jni.h>
#endif

#if defined(__clang__) || defined(__GNUC__)
#define NITRO_GODOT_EXPORT __attribute__((visibility("default")))
#else
#define NITRO_GODOT_EXPORT
#endif

#ifdef __clang__
#pragma clang assume_nonnull begin
#define NITRO_GODOT_NULLABLE _Nullable
#else
#define NITRO_GODOT_NULLABLE
#endif

#ifdef __cplusplus
extern "C" {
#endif

/* Engine state */

/* Returns whether this build contains LibGodot, so the engine can start. */
NITRO_GODOT_EXPORT bool nitro_godot_is_available(void);
/* Returns whether the engine is started, including while it is paused. */
NITRO_GODOT_EXPORT bool nitro_godot_is_running(void);
/* Returns whether JavaScript paused the engine. */
NITRO_GODOT_EXPORT bool nitro_godot_is_paused(void);
/* Returns whether the host should call `nitro_godot_step_frame` on every display refresh. */
NITRO_GODOT_EXPORT bool nitro_godot_should_tick(void);
/* Returns the frame rate limit, or 0 without one. The core skips ticks itself, so using it is only an optimization. */
NITRO_GODOT_EXPORT double nitro_godot_target_max_fps(void);

typedef struct {
  /* Called when a value above changed. Start, stop or configure the display link here. */
  void (*NITRO_GODOT_NULLABLE on_state_changed)(void* NITRO_GODOT_NULLABLE context);
  void* NITRO_GODOT_NULLABLE context;
} nitro_godot_host_callbacks;

/* Sets the process-wide host, and replaces the previous one. NULL removes it. */
NITRO_GODOT_EXPORT void nitro_godot_set_host_callbacks(const nitro_godot_host_callbacks* NITRO_GODOT_NULLABLE callbacks);

/* Frames and lifecycle */

/*
 * Runs one frame if one is due. Call it from the display link (CADisplayLink or Choreographer).
 * `delta_seconds` is the time since the previous call, or 0 if unknown. It only paces frames, Godot measures time itself.
 * Returns whether the engine still needs ticks. If the project quits, this stops the engine and returns `false`.
 */
NITRO_GODOT_EXPORT bool nitro_godot_step_frame(double delta_seconds);
/* Sets the display's refresh rate, used to count dropped frames. Defaults to 60. */
NITRO_GODOT_EXPORT void nitro_godot_set_display_refresh_rate(double frames_per_second);

/* Stops frames, rendering and audio. Call it before the app loses the GPU, in `didEnterBackground` or `onPause`. */
NITRO_GODOT_EXPORT void nitro_godot_on_app_pause(void);
/* Continues after `nitro_godot_on_app_pause`, unless JavaScript paused the engine. */
NITRO_GODOT_EXPORT void nitro_godot_on_app_resume(void);
NITRO_GODOT_EXPORT void nitro_godot_on_low_memory(void);
/*
 * Disconnects every JavaScript listener. The engine keeps running. Call it when the JavaScript runtime is destroyed,
 * before the next one runs. It is optional: otherwise a listener is dropped the next time Godot would call it.
 */
NITRO_GODOT_EXPORT void nitro_godot_on_js_reload(void);

/* Surfaces */

typedef struct {
  /* The size of the surface in pixels. Must be positive. */
  int32_t width;
  int32_t height;
  /* Pixels per point. */
  double scale;
} nitro_godot_surface_size;

typedef enum {
  /* The view is unmounted, or shows another window now. */
  NITRO_GODOT_DETACH_UNMOUNTED = 0,
  /* The system took the surface away. The view gets `on_surface_lost`. */
  NITRO_GODOT_DETACH_SURFACE_LOST = 1,
} nitro_godot_detach_reason;

/*
 * Shows a window in a view. Before the engine starts, or before the window exists, the view waits for it.
 * If another view shows the window, that view becomes empty and gets `on_error`.
 *
 * `native_surface` is a `CALayer *` on iOS and an `ANativeWindow *` on Android. The core retains it.
 * On iOS, pass the view's plain layer: the core adds the `CAMetalLayer` or `CAEAGLLayer` that the renderer needs.
 * A layer of the right class is used directly.
 *
 * Returns `false` if the arguments are invalid. Failures while showing the window are sent to `on_error`.
 */
NITRO_GODOT_EXPORT bool nitro_godot_surface_attach(const char* NITRO_GODOT_NULLABLE window_name, void* view, void* native_surface,
                                                   nitro_godot_surface_size size, bool is_transparent);
/* Resizes the surface a view attached. Ignored if the view has none. */
NITRO_GODOT_EXPORT void nitro_godot_surface_resize(void* view, nitro_godot_surface_size size);
/*
 * Removes the surface a view attached. Ignored if the view has none. Godot does not use the surface once this returns.
 * On Android, call it inside `surfaceDestroyed`.
 */
NITRO_GODOT_EXPORT void nitro_godot_surface_detach(void* view, nitro_godot_detach_reason reason);

/* Properties of a view. They may be set before a surface is attached, and are kept until `nitro_godot_view_destroy`. */
NITRO_GODOT_EXPORT void nitro_godot_view_set_paused(void* view, bool is_paused);
/* 0 follows the engine. */
NITRO_GODOT_EXPORT void nitro_godot_view_set_max_fps(void* view, double max_fps);
NITRO_GODOT_EXPORT void nitro_godot_view_set_transparent(void* view, bool is_transparent);

typedef struct {
  /* The first frame is visible. Called again for each newly attached surface. */
  void (*NITRO_GODOT_NULLABLE on_ready)(void* NITRO_GODOT_NULLABLE context);
  /* The rendering surface changed its size. Not called for the size it was attached with. */
  void (*NITRO_GODOT_NULLABLE on_resize)(void* NITRO_GODOT_NULLABLE context, nitro_godot_surface_size size);
  void (*NITRO_GODOT_NULLABLE on_surface_lost)(void* NITRO_GODOT_NULLABLE context);
  /* The view cannot show its window. `message` is only valid during the call. */
  void (*NITRO_GODOT_NULLABLE on_error)(void* NITRO_GODOT_NULLABLE context, const char* message);
  void* NITRO_GODOT_NULLABLE context;
} nitro_godot_view_callbacks;

/* Sets a view's callbacks. They never run inside a call to this API. NULL removes them. */
NITRO_GODOT_EXPORT void nitro_godot_view_set_callbacks(void* view, const nitro_godot_view_callbacks* NITRO_GODOT_NULLABLE callbacks);
/* Detaches the view's surface, fails its captures and forgets the view. No callback runs afterwards. */
NITRO_GODOT_EXPORT void nitro_godot_view_destroy(void* view);

/*
 * Receives an encoded PNG, or an error message if `png` is NULL. Both are only valid during the call.
 * Always called exactly once.
 */
typedef void (*nitro_godot_capture_callback)(void* NITRO_GODOT_NULLABLE context, const uint8_t* NITRO_GODOT_NULLABLE png, size_t size,
                                             const char* NITRO_GODOT_NULLABLE error);
/* Captures the next frame that the view draws. Fails if it has no surface, or loses it before the frame. */
NITRO_GODOT_EXPORT void nitro_godot_view_capture_frame(void* view, nitro_godot_capture_callback callback,
                                                       void* NITRO_GODOT_NULLABLE context);

/* Input. Positions are in pixels of the window's surface. Ignored while the engine is not running. */

typedef enum {
  NITRO_GODOT_TOUCH_BEGAN = 0,
  NITRO_GODOT_TOUCH_MOVED = 1,
  NITRO_GODOT_TOUCH_ENDED = 2,
  NITRO_GODOT_TOUCH_CANCELLED = 3,
} nitro_godot_touch_phase;

typedef enum {
  NITRO_GODOT_MODIFIER_NONE = 0,
  NITRO_GODOT_MODIFIER_SHIFT = 1 << 0,
  NITRO_GODOT_MODIFIER_CTRL = 1 << 1,
  NITRO_GODOT_MODIFIER_ALT = 1 << 2,
  NITRO_GODOT_MODIFIER_META = 1 << 3,
} nitro_godot_modifiers;

/* The values of Godot's `MouseButton`. */
typedef enum {
  NITRO_GODOT_MOUSE_LEFT = 1,
  NITRO_GODOT_MOUSE_RIGHT = 2,
  NITRO_GODOT_MOUSE_MIDDLE = 3,
  NITRO_GODOT_MOUSE_BACK = 8,
  NITRO_GODOT_MOUSE_FORWARD = 9,
} nitro_godot_mouse_button;

/* `id` identifies the finger, starting at 0. `pressure` is from 0 to 1. */
NITRO_GODOT_EXPORT void nitro_godot_input_touch(const char* NITRO_GODOT_NULLABLE window_name, int32_t id, nitro_godot_touch_phase phase,
                                                double x, double y, double pressure, bool is_double_tap);
/*
 * `keycode` and `physical_keycode` are values of Godot's `Key`, and 0 if unknown. `unicode` is the typed code point, or 0.
 * `modifiers` combines `nitro_godot_modifiers`.
 */
NITRO_GODOT_EXPORT void nitro_godot_input_key(const char* NITRO_GODOT_NULLABLE window_name, int32_t keycode, int32_t physical_keycode,
                                              uint32_t unicode, bool is_pressed, bool is_echo, uint32_t modifiers);
/* Types text from a software keyboard or input method. */
NITRO_GODOT_EXPORT void nitro_godot_input_text(const char* NITRO_GODOT_NULLABLE window_name, const char* text);
NITRO_GODOT_EXPORT void nitro_godot_input_mouse_button(const char* NITRO_GODOT_NULLABLE window_name, nitro_godot_mouse_button button,
                                                       bool is_pressed, double x, double y, bool is_double_click, uint32_t modifiers);
NITRO_GODOT_EXPORT void nitro_godot_input_mouse_move(const char* NITRO_GODOT_NULLABLE window_name, double x, double y, uint32_t modifiers);
/* Scrolls at a position. Deltas are in wheel steps: positive values scroll right and down. */
NITRO_GODOT_EXPORT void nitro_godot_input_scroll(const char* NITRO_GODOT_NULLABLE window_name, double x, double y, double delta_x,
                                                 double delta_y, uint32_t modifiers);
/* Releases every finger, key and mouse button. Call it when a view loses focus or its touches are taken over. */
NITRO_GODOT_EXPORT void nitro_godot_input_release_all(const char* NITRO_GODOT_NULLABLE window_name);

/* Diagnostics */

/* The fields of `GodotFrameStats`. */
typedef struct {
  double fps;
  double process_time_ms;
  double physics_time_ms;
  double frames_drawn;
  double draw_call_count;
  double primitive_count;
  double object_count;
  double node_count;
  double static_memory_bytes;
  double video_memory_bytes;
} nitro_godot_frame_stats;

/* Times measured around Godot's frames. */
typedef struct {
  /* Between the starts of the last two frames. */
  double frame_time_ms;
  /* Spent inside Godot on the main thread for the last frame. */
  double godot_step_ms;
  double fps;
  /* Display refreshes missed since the engine started. */
  uint64_t dropped_frames;
} nitro_godot_frame_timing;

/* Return `false` and leave `out` unchanged if the engine is not running. */
NITRO_GODOT_EXPORT bool nitro_godot_get_frame_stats(nitro_godot_frame_stats* out);
NITRO_GODOT_EXPORT bool nitro_godot_get_frame_timing(nitro_godot_frame_timing* out);

#ifdef __ANDROID__

/* Android host */

/*
 * Sets the Java objects that Godot's Android platform layer calls, before JavaScript starts the engine:
 * the app's `AssetManager`, `GodotNetUtils`, `DirectoryAccessHandler`, `FileAccessHandler` and `GodotIO`.
 * The core keeps global references. Returns `false` if one is null.
 */
NITRO_GODOT_EXPORT bool nitro_godot_android_set_host(JNIEnv* env, jobject asset_manager, jobject net_utils,
                                                     jobject directory_access_handler, jobject file_access_handler, jobject godot_io);
/*
 * Returns `GodotEngineOptions.userDataDir`, or NULL to use the default directory. `GodotIO.getDataDir()` must return it.
 * Valid from the call to `GodotEngine.start` until the engine starts again.
 */
NITRO_GODOT_EXPORT const char* NITRO_GODOT_NULLABLE nitro_godot_android_get_user_data_dir(void);

#endif

#ifdef __cplusplus
}
#endif

#ifdef __clang__
#pragma clang assume_nonnull end
#endif

#endif /* NITRO_UI_GODOT_CORE_H */
