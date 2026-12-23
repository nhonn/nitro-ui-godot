#include "HybridGodotInstance.hpp"
#include "HybridGodotObject.hpp"
#include "engine/GodotCore.hpp"
#include "engine/LaunchArguments.hpp"
#include <cmath>
#include <stdexcept>

namespace margelo::nitro::nitrouigodot {

namespace {

std::optional<std::shared_ptr<HybridGodotObjectSpec>> wrap(const Variant& object) {
  std::shared_ptr<HybridGodotObject> handle = HybridGodotObject::wrap(object);
  return handle == nullptr ? std::nullopt : std::optional<std::shared_ptr<HybridGodotObjectSpec>>(std::move(handle));
}

Variant findMainLoop() {
  return nitrouigodot::getSingleton("Engine").call("get_main_loop");
}

/** Returns the scene tree, or Nil if the project runs another main loop. */
Variant findSceneTree() {
  Variant mainLoop = findMainLoop();
  return isInstanceOf(mainLoop.object(), "SceneTree") ? mainLoop : Variant();
}

Variant requireSceneTree() {
  Variant tree = findSceneTree();
  if (tree.object() == nullptr) {
    throw std::runtime_error("The project has no scene tree.");
  }
  return tree;
}

int64_t requireWindowId(const std::optional<std::string>& windowName) {
  const std::string name = windowName.value_or(kMainWindowName);
  const std::optional<int64_t> id = GodotCore::shared().windows().findWindowId(name);
  if (!id.has_value()) {
    throw std::invalid_argument("There is no window named \"" + name + "\".");
  }
  return *id;
}

/** Converts a JS number that Godot expects as an integer. */
int64_t toInteger(double value, const char* name) {
  constexpr double kLimit = 9007199254740991.0;
  if (std::trunc(value) != value || std::abs(value) > kLimit) {
    throw std::invalid_argument(std::string("`") + name + "` must be an integer.");
  }
  return static_cast<int64_t>(value);
}

void requireNonNegative(double value, const char* name) {
  if (!std::isfinite(value) || value < 0) {
    throw std::invalid_argument(std::string("`") + name + "` must be a finite number of at least 0.");
  }
}

nitro_godot_touch_phase toTouchPhase(GodotTouchPhase phase) {
  switch (phase) {
    case GodotTouchPhase::BEGAN:
      return NITRO_GODOT_TOUCH_BEGAN;
    case GodotTouchPhase::MOVED:
      return NITRO_GODOT_TOUCH_MOVED;
    case GodotTouchPhase::ENDED:
      return NITRO_GODOT_TOUCH_ENDED;
    case GodotTouchPhase::CANCELLED:
      return NITRO_GODOT_TOUCH_CANCELLED;
  }
}

} // namespace

// Lifecycle

bool HybridGodotInstance::getIsStarted() {
  return GodotCore::shared().isRunning(_epoch);
}

bool HybridGodotInstance::getIsPaused() {
  return getIsStarted() && GodotCore::shared().isPaused();
}

void HybridGodotInstance::pause() {
  const EngineScope scope(_epoch);
  GodotCore::shared().setPaused(true);
}

void HybridGodotInstance::resume() {
  const EngineScope scope(_epoch);
  GodotCore::shared().setPaused(false);
}

bool HybridGodotInstance::step(const std::optional<double>& deltaSeconds) {
  const EngineScope scope(_epoch);
  if (deltaSeconds.has_value()) {
    requireNonNegative(*deltaSeconds, "deltaSeconds");
  }
  return GodotCore::shared().step(deltaSeconds);
}

void HybridGodotInstance::stop() {
  if (getIsStarted()) {
    GodotCore::shared().stop();
  }
}

// Files

bool HybridGodotInstance::loadPack(const std::string& path, const std::optional<bool>& replaceFiles, const std::optional<double>& offset) {
  const EngineScope scope(_epoch);
  return nitrouigodot::getSingleton("ProjectSettings")
      .call("load_resource_pack", {resolvePath(path), replaceFiles.value_or(true), toInteger(offset.value_or(0), "offset")})
      .toBool();
}

std::string HybridGodotInstance::getResourcePath() {
  const EngineScope scope(_epoch);
  return nitrouigodot::getSingleton("ProjectSettings").call("globalize_path", {"res://"}).toString();
}

std::string HybridGodotInstance::getUserDataPath() {
  const EngineScope scope(_epoch);
  return nitrouigodot::getSingleton("OS").call("get_user_data_dir").toString();
}

// Objects

std::optional<std::shared_ptr<HybridGodotObjectSpec>> HybridGodotInstance::getSingleton(const std::string& name) {
  const EngineScope scope(_epoch);
  if (nitrouigodot::getSingleton("Engine").call("has_singleton", {name}).toBool()) {
    return wrap(nitrouigodot::getSingleton(name));
  }
  // Autoloads are children of the root.
  const Variant tree = findSceneTree();
  if (tree.object() == nullptr || !nitrouigodot::getSingleton("ProjectSettings").call("has_setting", {"autoload/" + name}).toBool()) {
    return std::nullopt;
  }
  return wrap(tree.call("get_root").call("get_node_or_null", {name}));
}

std::optional<std::shared_ptr<HybridGodotObjectSpec>> HybridGodotInstance::getMainLoop() {
  const EngineScope scope(_epoch);
  return wrap(findMainLoop());
}

std::optional<std::shared_ptr<HybridGodotObjectSpec>> HybridGodotInstance::getSceneTree() {
  const EngineScope scope(_epoch);
  return wrap(findSceneTree());
}

std::optional<std::shared_ptr<HybridGodotObjectSpec>> HybridGodotInstance::getRoot() {
  const EngineScope scope(_epoch);
  const Variant tree = findSceneTree();
  return tree.object() == nullptr ? std::nullopt : wrap(tree.call("get_root"));
}

std::optional<std::shared_ptr<HybridGodotObjectSpec>> HybridGodotInstance::instantiateClass(const std::string& className) {
  const EngineScope scope(_epoch);
  const Variant classDb = nitrouigodot::getSingleton("ClassDB");
  if (!classDb.call("class_exists", {className}).toBool() || !classDb.call("can_instantiate", {className}).toBool()) {
    return std::nullopt;
  }
  return wrap(classDb.call("instantiate", {className}));
}

std::optional<std::shared_ptr<HybridGodotObjectSpec>> HybridGodotInstance::loadResource(const std::string& path) {
  const EngineScope scope(_epoch);
  return wrap(nitrouigodot::getSingleton("ResourceLoader").call("load", {path}));
}

double HybridGodotInstance::changeSceneToFile(const std::string& path) {
  const EngineScope scope(_epoch);
  return requireSceneTree().call("change_scene_to_file", {path}).toDouble();
}

double HybridGodotInstance::changeSceneToPacked(const std::shared_ptr<HybridGodotObjectSpec>& packedScene) {
  const EngineScope scope(_epoch);
  return requireSceneTree().call("change_scene_to_packed", {HybridGodotObject::toVariant(packedScene)}).toDouble();
}

// Input

void HybridGodotInstance::dispatchTouch(const GodotTouchEvent& event) {
  const EngineScope scope(_epoch);
  GodotCore::shared().input().touch(requireWindowId(event.windowName), {.id = toInteger(event.index, "index"),
                                                                        .phase = toTouchPhase(event.phase),
                                                                        .x = event.x,
                                                                        .y = event.y,
                                                                        .pressure = event.pressure.value_or(1),
                                                                        .isDoubleTap = event.isDoubleTap.value_or(false)});
}

void HybridGodotInstance::dispatchKey(const GodotKeyEvent& event) {
  const EngineScope scope(_epoch);
  const uint32_t modifiers =
      (event.shift.value_or(false) ? NITRO_GODOT_MODIFIER_SHIFT : 0u) | (event.ctrl.value_or(false) ? NITRO_GODOT_MODIFIER_CTRL : 0u) |
      (event.alt.value_or(false) ? NITRO_GODOT_MODIFIER_ALT : 0u) | (event.meta.value_or(false) ? NITRO_GODOT_MODIFIER_META : 0u);
  GodotCore::shared().input().key(requireWindowId(event.windowName),
                                  {.keycode = toInteger(event.keycode, "keycode"),
                                   .physicalKeycode = toInteger(event.physicalKeycode.value_or(event.keycode), "physicalKeycode"),
                                   .unicode = toInteger(event.unicode.value_or(0), "unicode"),
                                   .isPressed = event.pressed,
                                   .isEcho = event.isEcho.value_or(false),
                                   .modifiers = modifiers});
}

void HybridGodotInstance::dispatchAction(const std::string& action, bool pressed, const std::optional<double>& strength) {
  const EngineScope scope(_epoch);
  GodotCore::shared().input().action(action, pressed, strength.value_or(1));
}

void HybridGodotInstance::dispatchJoypadAxis(double device, double axis, double value) {
  const EngineScope scope(_epoch);
  GodotCore::shared().input().joypadAxis(toInteger(device, "device"), toInteger(axis, "axis"), value);
}

void HybridGodotInstance::dispatchJoypadButton(double device, double button, bool pressed, const std::optional<double>& pressure) {
  const EngineScope scope(_epoch);
  GodotCore::shared().input().joypadButton(toInteger(device, "device"), toInteger(button, "button"), pressed,
                                           pressure.value_or(pressed ? 1 : 0));
}

// Performance

GodotFrameStats HybridGodotInstance::getFrameStats() {
  const EngineScope scope(_epoch);
  return GodotCore::shared().frameStats();
}

void HybridGodotInstance::setMaxFps(double fps) {
  const EngineScope scope(_epoch);
  requireNonNegative(fps, "fps");
  GodotCore::shared().setMaxFps(fps);
}

void HybridGodotInstance::setTimeScale(double scale) {
  const EngineScope scope(_epoch);
  requireNonNegative(scale, "scale");
  nitrouigodot::getSingleton("Engine").set("time_scale", scale);
}

// Events

Callback<void()> HybridGodotInstance::onLog(const Callback<void(const GodotLogMessage&)>& listener) {
  const EngineScope scope(_epoch);
  return GodotCore::shared().logListeners.add(listener);
}

Callback<void()> HybridGodotInstance::onFrame(const Callback<void(double)>& listener) {
  const EngineScope scope(_epoch);
  return GodotCore::shared().frameListeners.add(listener);
}

Callback<void()> HybridGodotInstance::onStateChange(const Callback<void(GodotState)>& listener) {
  const EngineScope scope(_epoch);
  return GodotCore::shared().stateListeners.add(listener);
}

Callback<void()> HybridGodotInstance::onError(const Callback<void(const GodotErrorEvent&)>& listener) {
  const EngineScope scope(_epoch);
  return GodotCore::shared().errorListeners.add(listener);
}

// Windows

std::vector<std::string> HybridGodotInstance::listWindows() {
  const EngineScope scope(_epoch);
  return GodotCore::shared().windows().windowNames();
}

double HybridGodotInstance::createEmbeddedWindow(const std::string& name) {
  const EngineScope scope(_epoch);
  return static_cast<double>(GodotCore::shared().windows().createWindow(name));
}

void HybridGodotInstance::destroyEmbeddedWindow(const std::string& name) {
  const EngineScope scope(_epoch);
  GodotCore::shared().windows().destroyWindow(name);
}

} // namespace margelo::nitro::nitrouigodot
