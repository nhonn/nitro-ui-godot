//
// Connects native views to Godot's windows.
//

#pragma once

#include "../gdextension/Variant.hpp"
#include "../perf/FramePacer.hpp"
#include "NitroUiGodotCore.h"
#include "platform/NativeSurface.hpp"
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace margelo::nitro::nitrouigodot {

inline constexpr const char* kMainWindowName = "main";

/**
 * Remembers the surfaces of views, and shows them once the engine and their window exist. Main thread only.
 *
 * A window without a view renders into an offscreen surface, because Godot cannot run a window without one.
 * Methods that touch Godot must be called inside an EngineScope while the engine runs.
 */
class WindowManager final {
public:
  // Views. These work without a running engine.
  void attach(const std::string& windowName, void* view, void* hostSurface, const SurfaceSize& size, bool isTransparent);
  void resize(void* view, const SurfaceSize& size);
  void detach(void* view, nitro_godot_detach_reason reason);
  void setPaused(void* view, bool isPaused);
  void setMaxFps(void* view, double maxFps);
  void setTransparent(void* view, bool isTransparent);
  void setCallbacks(void* view, const nitro_godot_view_callbacks& callbacks);
  void destroyView(void* view);
  void capture(void* view, nitro_godot_capture_callback callback, void* context);

  // Engine lifecycle, in this order.
  /** Gives Godot its initial surface, after the engine was created and before it starts. */
  void prepareStart(GraphicsApi api, bool allowsTransparency);
  /** Shows the waiting views, after the engine started. */
  void finishStart();
  /** Drops every reference to Godot's objects, before the engine is destroyed. */
  void prepareStop();
  /** Releases the surfaces, after the engine was destroyed. The views wait for the next start. */
  void finishStop();

  // Frames
  /** Picks the windows that draw this frame. Returns whether there are any. */
  bool beforeFrame(double deltaSeconds);
  /** Reports what became visible, and takes the requested captures. */
  void afterFrame();

  // Windows
  std::vector<std::string> windowNames();
  int64_t createWindow(const std::string& name);
  void destroyWindow(const std::string& name);
  /** Returns Godot's ID of a window, or nothing if it does not exist. */
  std::optional<int64_t> findWindowId(const std::string& name);
  /** Whether a window is being changed. JavaScript must not run then, because it could mount or unmount views. */
  bool isChanging() const {
    return _changes > 0;
  }

private:
  class Change final {
  public:
    explicit Change(WindowManager& manager) : _manager(manager) {
      _manager._changes++;
    }
    ~Change() {
      _manager._changes--;
    }
    Change(const Change&) = delete;
    Change& operator=(const Change&) = delete;

  private:
    WindowManager& _manager;
  };
  struct Capture final {
    nitro_godot_capture_callback callback;
    void* context;
  };
  struct View final {
    /** Distinguishes views that got the same address one after the other. */
    uint64_t id;
    nitro_godot_view_callbacks callbacks{};
    bool isPaused = false;
    bool isTransparent = false;
    double maxFps = 0;
    FramePacer pacer{};
    // The attached surface.
    std::string windowName{};
    std::shared_ptr<void> hostSurface{};
    SurfaceSize size{};
    /** Set while Godot renders into the host's surface. */
    std::unique_ptr<NativeSurface> surface{};
    bool isReady = false;
    bool drawsFrame = false;
    std::vector<Capture> captures{};
  };
  struct Window final {
    /** Godot's `Window` node. */
    Variant node;
    std::unique_ptr<NativeSurface> offscreenSurface;
    /** The `RenderingNativeSurface` of the offscreen surface. */
    Variant offscreenGodotSurface;
  };

  View& getView(void* view);
  View* findShownView(const std::string& windowName);
  Window* findWindow(const std::string& name);
  void showIfPossible(View& view);
  void hide(View& view);
  void failCaptures(View& view, const std::string& message);
  int64_t setSurface(const Window& window, const Variant& godotSurface, const SurfaceSize& size);
  Window createWindowRecord(Variant node, const SurfaceSize& size) const;
  void captureFrame(const Window& window, View& view);

  /** Calls a view's callback later, if the view still exists then. */
  template <typename Notify>
  void notify(const View& view, Notify&& notify);

private:
  std::map<void*, View> _views;
  uint64_t _nextViewId = 1;
  int _changes = 0;
  std::map<std::string, Window> _windows;
  bool _isEngineStarted = false;
  GraphicsApi _api = GraphicsApi::RENDERING_DEVICE;
  bool _allowsTransparency = false;
  /** The surface of Godot's window 0, which its graphics context needs until the engine is destroyed. */
  std::unique_ptr<NativeSurface> _contextSurface;
  /** Surfaces of windows that Godot frees at the end of a frame. */
  std::vector<std::pair<Variant, std::unique_ptr<NativeSurface>>> _retiredSurfaces;
};

} // namespace margelo::nitro::nitrouigodot
