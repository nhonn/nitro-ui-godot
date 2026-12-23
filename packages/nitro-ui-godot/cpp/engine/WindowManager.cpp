#include "WindowManager.hpp"
#include "../gdextension/PackedArrays.hpp"
#include "GodotCore.hpp"
#include "MainQueue.hpp"
#include <algorithm>
#include <stdexcept>

namespace margelo::nitro::nitrouigodot {

namespace {

/** `RenderingServer.ViewportUpdateMode`. */
enum class UpdateMode : int64_t { DISABLED = 0, ONCE = 1, WHEN_VISIBLE = 2 };

void setUpdateMode(const Variant& window, UpdateMode mode) {
  getSingleton("RenderingServer").call("viewport_set_update_mode", {window.call("get_viewport_rid"), static_cast<int64_t>(mode)});
}

Variant findRootWindow() {
  const Variant mainLoop = getSingleton("Engine").call("get_main_loop");
  return isInstanceOf(mainLoop.object(), "SceneTree") ? mainLoop.call("get_root") : Variant();
}

SurfaceSize getProjectWindowSize() {
  const Variant settings = getSingleton("ProjectSettings");
  const auto read = [&](const char* name) {
    return static_cast<int32_t>(std::clamp<int64_t>(settings.call("get_setting", {name, 1}).toInt(), 1, 8192));
  };
  return {read("display/window/size/viewport_width"), read("display/window/size/viewport_height"), 1};
}

} // namespace

// Views

template <typename Notify>
void WindowManager::notify(const View& view, Notify&& notify) {
  MainQueue::post([this, id = view.id, notify = std::forward<Notify>(notify)]() {
    const auto entry = std::find_if(_views.begin(), _views.end(), [&](const auto& candidate) { return candidate.second.id == id; });
    if (entry != _views.end()) {
      // The callback may destroy the view.
      const nitro_godot_view_callbacks callbacks = entry->second.callbacks;
      notify(callbacks);
    }
  });
}

WindowManager::View& WindowManager::getView(void* view) {
  const auto [entry, isNew] = _views.try_emplace(view, View{.id = _nextViewId});
  if (isNew) {
    _nextViewId++;
  }
  return entry->second;
}

WindowManager::View* WindowManager::findShownView(const std::string& windowName) {
  for (auto& [key, view] : _views) {
    if (view.surface != nullptr && view.windowName == windowName) {
      return &view;
    }
  }
  return nullptr;
}

void WindowManager::attach(const std::string& windowName, void* key, void* hostSurface, const SurfaceSize& size, bool isTransparent) {
  std::shared_ptr<void> retainedSurface = retainHostSurface(hostSurface);
  View& view = getView(key);
  if (view.hostSurface == retainedSurface && view.windowName == windowName) {
    setTransparent(key, isTransparent);
    resize(key, size);
    return;
  }
  detach(key, NITRO_GODOT_DETACH_UNMOUNTED);

  for (auto& [otherKey, other] : _views) {
    if (otherKey != key && other.hostSurface != nullptr && other.windowName == windowName) {
      detach(otherKey, NITRO_GODOT_DETACH_UNMOUNTED);
      notify(other, [windowName](const nitro_godot_view_callbacks& callbacks) {
        if (callbacks.on_error != nullptr) {
          callbacks.on_error(callbacks.context, ("Another view shows the window \"" + windowName + "\" now.").c_str());
        }
      });
    }
  }

  view.windowName = windowName;
  view.hostSurface = std::move(retainedSurface);
  view.size = size;
  view.isTransparent = isTransparent;
  showIfPossible(view);
}

void WindowManager::showIfPossible(View& view) {
  if (!_isEngineStarted || view.hostSurface == nullptr || view.surface != nullptr) {
    return;
  }
  Window* window = findWindow(view.windowName);
  if (window == nullptr) {
    // The project may create the window later.
    return;
  }
  try {
    const bool isTransparent = _allowsTransparency && view.isTransparent;
    std::unique_ptr<NativeSurface> surface = NativeSurface::createForHost(view.hostSurface.get(), _api, view.size, isTransparent);
    try {
      setSurface(*window, surface->createGodotSurface(), view.size);
    } catch (...) {
      setSurface(*window, window->offscreenGodotSurface, view.size);
      throw;
    }
    window->node.set("transparent_bg", isTransparent);
    view.surface = std::move(surface);
    view.isReady = false;
    view.pacer.reset();
  } catch (const std::exception& error) {
    notify(view, [message = std::string("Cannot show the Godot window: ") + error.what()](const nitro_godot_view_callbacks& callbacks) {
      if (callbacks.on_error != nullptr) {
        callbacks.on_error(callbacks.context, message.c_str());
      }
    });
  }
}

void WindowManager::hide(View& view) {
  if (view.surface == nullptr) {
    return;
  }
  // Godot must stop using the surface before it is released.
  if (Window* window = findWindow(view.windowName)) {
    setSurface(*window, window->offscreenGodotSurface, view.size);
    setUpdateMode(window->node, UpdateMode::DISABLED);
  }
  view.surface.reset();
  view.isReady = false;
  view.drawsFrame = false;
}

void WindowManager::resize(void* key, const SurfaceSize& size) {
  const auto entry = _views.find(key);
  if (entry == _views.end() || entry->second.hostSurface == nullptr || entry->second.size == size) {
    return;
  }
  View& view = entry->second;
  view.size = size;
  if (view.surface != nullptr) {
    const Change change(*this);
    view.surface->resize(size);
    if (const std::optional<int64_t> id = findWindowId(view.windowName)) {
      getSingleton("DisplayServer").call("resize_window", {Variant::vector2i(size.width, size.height), *id});
    }
  }
  notify(view, [size](const nitro_godot_view_callbacks& callbacks) {
    if (callbacks.on_resize != nullptr) {
      callbacks.on_resize(callbacks.context, {size.width, size.height, size.scale});
    }
  });
}

void WindowManager::detach(void* key, nitro_godot_detach_reason reason) {
  const auto entry = _views.find(key);
  if (entry == _views.end() || entry->second.hostSurface == nullptr) {
    return;
  }
  View& view = entry->second;
  failCaptures(view, "The view lost its surface before the frame was drawn.");
  hide(view);
  view.hostSurface.reset();
  if (reason == NITRO_GODOT_DETACH_SURFACE_LOST) {
    notify(view, [](const nitro_godot_view_callbacks& callbacks) {
      if (callbacks.on_surface_lost != nullptr) {
        callbacks.on_surface_lost(callbacks.context);
      }
    });
  }
}

void WindowManager::setPaused(void* view, bool isPaused) {
  getView(view).isPaused = isPaused;
}

void WindowManager::setMaxFps(void* view, double maxFps) {
  getView(view).maxFps = maxFps;
}

void WindowManager::setTransparent(void* key, bool isTransparent) {
  View& view = getView(key);
  view.isTransparent = isTransparent;
  if (view.surface != nullptr) {
    const bool shows = _allowsTransparency && isTransparent;
    view.surface->setTransparent(shows);
    if (Window* window = findWindow(view.windowName)) {
      window->node.set("transparent_bg", shows);
    }
  }
}

void WindowManager::setCallbacks(void* view, const nitro_godot_view_callbacks& callbacks) {
  getView(view).callbacks = callbacks;
}

void WindowManager::destroyView(void* view) {
  detach(view, NITRO_GODOT_DETACH_UNMOUNTED);
  _views.erase(view);
}

void WindowManager::capture(void* key, nitro_godot_capture_callback callback, void* context) {
  View& view = getView(key);
  view.captures.push_back({callback, context});
  if (view.hostSurface == nullptr) {
    failCaptures(view, "The view has no surface.");
  }
}

void WindowManager::failCaptures(View& view, const std::string& message) {
  for (const Capture& capture : view.captures) {
    MainQueue::post([capture, message]() { capture.callback(capture.context, nullptr, 0, message.c_str()); });
  }
  view.captures.clear();
}

// Engine lifecycle

void WindowManager::prepareStart(GraphicsApi api, bool allowsTransparency) {
  _api = api;
  _allowsTransparency = allowsTransparency;
  // The project's first scripts already see the main view's size.
  SurfaceSize size = getProjectWindowSize();
  for (const auto& [key, view] : _views) {
    if (view.hostSurface != nullptr && view.windowName == kMainWindowName) {
      size = view.size;
    }
  }
  _contextSurface = NativeSurface::createOffscreen(api, size);
  getSingleton("ClassDB").call("class_call_static", {"DisplayServerEmbedded", "set_native_surface", _contextSurface->createGodotSurface()});
}

void WindowManager::finishStart() {
  _isEngineStarted = true;
  Variant root = findRootWindow();
  if (root.object() == nullptr) {
    // The project runs its own main loop and has no windows.
    return;
  }
  const Variant size = root.get("size");
  SurfaceSize rootSize = getProjectWindowSize();
  rootSize.width = std::max<int32_t>(static_cast<int32_t>(size.get("x").toInt()), 1);
  rootSize.height = std::max<int32_t>(static_cast<int32_t>(size.get("y").toInt()), 1);
  Window window = createWindowRecord(std::move(root), rootSize);
  // Window 0 stays reserved for the graphics context, so surfaces can come and go.
  setSurface(window, window.offscreenGodotSurface, rootSize);
  setUpdateMode(window.node, UpdateMode::DISABLED);
  _windows.emplace(kMainWindowName, std::move(window));

  // The root window registered itself for window 0 too, and would get events without a window twice.
  const Variant displayServer = getSingleton("DisplayServer");
  const Variant noCallback = Variant::construct(GDEXTENSION_VARIANT_TYPE_CALLABLE);
  for (const char* method : {"window_set_rect_changed_callback", "window_set_window_event_callback", "window_set_input_event_callback",
                             "window_set_input_text_callback"}) {
    displayServer.call(method, {noCallback, 0});
  }

  for (auto& [key, view] : _views) {
    showIfPossible(view);
  }
}

void WindowManager::prepareStop() {
  _isEngineStarted = false;
  // Godot keeps this in a static variable, which must not outlive the engine if it failed to start.
  getSingleton("ClassDB").call("class_call_static", {"DisplayServerEmbedded", "set_native_surface", Variant()});
  for (auto& [name, window] : _windows) {
    _retiredSurfaces.emplace_back(Variant(), std::move(window.offscreenSurface));
  }
  _windows.clear();
  for (auto& [node, surface] : _retiredSurfaces) {
    node = Variant();
  }
}

void WindowManager::finishStop() {
  _retiredSurfaces.clear();
  _contextSurface.reset();
  for (auto& [key, view] : _views) {
    failCaptures(view, "The engine stopped before the frame was drawn.");
    view.surface.reset();
    view.isReady = false;
    view.drawsFrame = false;
  }
}

// Frames

bool WindowManager::beforeFrame(double deltaSeconds) {
  std::erase_if(_retiredSurfaces, [](const auto& retired) { return retired.first.object() == nullptr; });
  bool drawsAny = false;
  for (auto& [key, view] : _views) {
    view.drawsFrame = false;
    if (view.surface == nullptr) {
      continue;
    }
    const Window* window = findWindow(view.windowName);
    if (window == nullptr) {
      // The project freed the window. The view waits for a new one with the same name.
      view.surface.reset();
      continue;
    }
    view.drawsFrame = !view.isPaused && view.pacer.advance(deltaSeconds, view.maxFps);
    setUpdateMode(window->node, view.drawsFrame ? (view.maxFps > 0 ? UpdateMode::ONCE : UpdateMode::WHEN_VISIBLE) : UpdateMode::DISABLED);
    drawsAny = drawsAny || view.drawsFrame;
  }
  return drawsAny;
}

void WindowManager::afterFrame() {
  for (auto& [key, view] : _views) {
    if (!view.drawsFrame) {
      continue;
    }
    view.drawsFrame = false;
    if (!view.isReady) {
      view.isReady = true;
      notify(view, [](const nitro_godot_view_callbacks& callbacks) {
        if (callbacks.on_ready != nullptr) {
          callbacks.on_ready(callbacks.context);
        }
      });
    }
    if (const Window* window = view.captures.empty() ? nullptr : findWindow(view.windowName)) {
      captureFrame(*window, view);
    }
  }
}

void WindowManager::captureFrame(const Window& window, View& view) {
  try {
    const Variant image = window.node.call("get_texture").call("get_image");
    if (image.object() == nullptr) {
      throw std::runtime_error("Godot returned no image.");
    }
    const ArrayBuffer png = sharePackedArray(image.call("save_png_to_buffer"));
    if (png.size() == 0) {
      throw std::runtime_error("Godot could not encode the image.");
    }
    for (const Capture& capture : view.captures) {
      MainQueue::post([capture, png]() { capture.callback(capture.context, png.data(), png.size(), nullptr); });
    }
    view.captures.clear();
  } catch (const std::exception& error) {
    failCaptures(view, std::string("Cannot capture the frame: ") + error.what());
  }
}

// Windows

WindowManager::Window* WindowManager::findWindow(const std::string& name) {
  const auto entry = _windows.find(name);
  if (entry == _windows.end()) {
    return nullptr;
  }
  if (entry->second.node.object() == nullptr) {
    // The project freed it.
    _windows.erase(entry);
    return nullptr;
  }
  return &entry->second;
}

int64_t WindowManager::setSurface(const Window& window, const Variant& godotSurface, const SurfaceSize& size) {
  const Change change(*this);
  // The window gets a new ID, and Godot crashes on buffered events for the old one.
  GodotCore::shared().input().releaseAll(window.node.call("get_window_id").toInt());
  getSingleton("Input").call("flush_buffered_events");
  window.node.call("set_native_surface", {godotSurface});
  const int64_t id = window.node.call("get_window_id").toInt();
  if (id < 0) {
    throw std::runtime_error("Godot cannot render into the surface.");
  }
  getSingleton("DisplayServer").call("resize_window", {Variant::vector2i(size.width, size.height), id});
  return id;
}

WindowManager::Window WindowManager::createWindowRecord(Variant node, const SurfaceSize& size) const {
  std::unique_ptr<NativeSurface> surface = NativeSurface::createOffscreen(_api, size);
  Variant godotSurface = surface->createGodotSurface();
  return Window{std::move(node), std::move(surface), std::move(godotSurface)};
}

std::vector<std::string> WindowManager::windowNames() {
  std::vector<std::string> names;
  for (const auto& [name, window] : _windows) {
    if (window.node.object() != nullptr) {
      names.push_back(name);
    }
  }
  // The main window comes first.
  std::stable_partition(names.begin(), names.end(), [](const std::string& name) { return name == kMainWindowName; });
  return names;
}

int64_t WindowManager::createWindow(const std::string& name) {
  const Change change(*this);
  if (name.empty()) {
    throw std::invalid_argument("A window name must not be empty.");
  }
  if (name == kMainWindowName || findWindow(name) != nullptr) {
    throw std::invalid_argument("There already is a window named \"" + name + "\".");
  }
  Window* main = findWindow(kMainWindowName);
  if (main == nullptr) {
    throw std::runtime_error("The project has no scene tree that could contain a window.");
  }

  const Variant rootSize = main->node.get("size");
  SurfaceSize size{static_cast<int32_t>(rootSize.get("x").toInt()), static_cast<int32_t>(rootSize.get("y").toInt()), 1};
  for (const auto& [key, view] : _views) {
    if (view.hostSurface != nullptr && view.windowName == name) {
      size = view.size;
    }
  }
  Window window = createWindowRecord(getSingleton("ClassDB").call("instantiate", {"Window"}), size);
  int64_t id = -1;
  try {
    window.node.set("name", name);
    // Set before the window enters the tree, or Godot would embed it into the main window.
    window.node.call("set_native_surface", {window.offscreenGodotSurface});
    main->node.call("add_child", {window.node});
    if (!window.node.call("is_inside_tree").toBool()) {
      throw std::runtime_error("The scene tree is changing right now. Create the window after the current callback.");
    }
    id = window.node.call("get_window_id").toInt();
    if (id < 0) {
      throw std::runtime_error("Godot could not create the window.");
    }
    getSingleton("DisplayServer").call("resize_window", {Variant::vector2i(size.width, size.height), id});
    setUpdateMode(window.node, UpdateMode::DISABLED);
  } catch (...) {
    window.node.call("free");
    throw;
  }
  _windows.emplace(name, std::move(window));

  for (auto& [key, view] : _views) {
    if (view.windowName == name) {
      showIfPossible(view);
    }
  }
  // Showing a view gives the window a new ID.
  return findWindowId(name).value_or(id);
}

void WindowManager::destroyWindow(const std::string& name) {
  const Change change(*this);
  if (name == kMainWindowName) {
    throw std::invalid_argument("The main window cannot be destroyed.");
  }
  Window* window = findWindow(name);
  if (window == nullptr) {
    throw std::invalid_argument("There is no window named \"" + name + "\".");
  }
  if (View* view = findShownView(name)) {
    failCaptures(*view, "The window was destroyed before the frame was drawn.");
    hide(*view);
  }
  // One of the window's own nodes may be calling this.
  window->node.call("queue_free");
  _retiredSurfaces.emplace_back(std::move(window->node), std::move(window->offscreenSurface));
  _windows.erase(name);
}

std::optional<int64_t> WindowManager::findWindowId(const std::string& name) {
  const Window* window = findWindow(name);
  if (window == nullptr) {
    return std::nullopt;
  }
  const int64_t id = window->node.call("get_window_id").toInt();
  return id < 0 ? std::nullopt : std::optional(id);
}

} // namespace margelo::nitro::nitrouigodot
