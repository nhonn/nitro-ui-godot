#include "GodotCore.hpp"
#include "../gdextension/LibGodot.hpp"
#include "../perf/TraceScope.hpp"
#include "LaunchArguments.hpp"
#include "LogRouter.hpp"
#include "MainQueue.hpp"
#include <NitroModules/ThreadUtils.hpp>
#include <algorithm>
#include <stdexcept>

namespace margelo::nitro::nitrouigodot {

namespace {

/** `MainLoop.NOTIFICATION_OS_MEMORY_WARNING`. */
constexpr int64_t kMemoryWarning = 2009;

/** Values of `Performance.Monitor`. */
enum class Monitor : int64_t {
  FPS = 0,
  PROCESS_SECONDS = 1,
  PHYSICS_SECONDS = 2,
  STATIC_MEMORY = 4,
  OBJECT_COUNT = 7,
  NODE_COUNT = 9,
  PRIMITIVE_COUNT = 12,
  DRAW_CALL_COUNT = 13,
  VIDEO_MEMORY = 14,
};

void assertMainThread() {
  if (!ThreadUtils::isUIThread()) [[unlikely]] {
    throw std::runtime_error("Godot can only be used on the main thread.");
  }
}

GraphicsApi findProjectGraphicsApi() {
  const Variant settings = getSingleton("ProjectSettings");
  const std::string method = settings.call("get_setting_with_override", {"rendering/renderer/rendering_method"}).toString();
  return method == "gl_compatibility" ? GraphicsApi::OPENGL : GraphicsApi::RENDERING_DEVICE;
}

/** Applies the options that are project settings. They are read when the engine starts, after it was created. */
void applyProjectSettings(const GodotEngineOptions& options) {
  const Variant settings = getSingleton("ProjectSettings");
  if (options.transparentBackground == true) {
    settings.call("set_setting", {"display/window/per_pixel_transparency/allowed", true});
  }
  if (options.enablePhysics == false) {
    settings.call("set_setting", {"physics/2d/physics_engine", "Dummy"});
    settings.call("set_setting", {"physics/3d/physics_engine", "Dummy"});
  }
}

} // namespace

GodotCore& GodotCore::shared() {
  // Never destroyed, because Godot's threads and JavaScript's garbage collector may use it while the process exits.
  static auto* const core = new GodotCore();
  return *core;
}

// EngineScope

EngineScope::EngineScope(uint64_t epoch) {
  assertMainThread();
  GodotCore& core = GodotCore::shared();
  if (!core.isRunning(epoch)) [[unlikely]] {
    throw std::runtime_error("The Godot engine was stopped.");
  }
  core._scopeDepth++;
}

EngineScope::~EngineScope() {
  GodotCore& core = GodotCore::shared();
  core._scopeDepth--;
  if (core._scopeDepth == 0 && core._isStopRequested) {
    core.finishStop();
  }
}

// Lifecycle

void GodotCore::start(const GodotEngineOptions& options) {
  assertMainThread();
  if (_isStopRequested || _scopeDepth > 0) {
    throw std::runtime_error("The Godot engine is still stopping. Start it after the current callback.");
  }
  if (_isRunning || _isStarting) {
    throw std::runtime_error("The Godot engine is already running. Use `GodotEngine.getInstance()`.");
  }
  NITRO_UI_GODOT_TRACE_SCOPE("Start engine");
  _isStarting = true;
  try {
    createEngine(options);
  } catch (...) {
    _isStarting = false;
    throw;
  }
  _isStarting = false;
  _isRunning = true;
  updateSuspension();
  notifyHost();
}

void GodotCore::createEngine(const GodotEngineOptions& options) {
  const std::vector<std::string> arguments = createLaunchArguments(options);
  _userDataDir = options.userDataDir;
  _logLevel = options.logLevel.value_or(GodotLogLevel::INFO);
  takeStartError();
  _epoch++;
  _isPaused = false;
  _isSuspended = false;
  _frameMonitor.reset();
  _pacer.reset();

  _instance = createGodotInstance(arguments, onGodotLog, this);
  if (_instance == nullptr) {
    throw std::runtime_error("Cannot load the Godot project: " + takeStartError());
  }
  try {
    applyProjectSettings(options);
    const std::optional<GraphicsApi> api = findGraphicsApi(arguments);
    _windows.prepareStart(api.has_value() ? *api : findProjectGraphicsApi(), options.transparentBackground.value_or(false));

    const Variant instance = Variant::fromObject(_instance);
    if (!instance.call("start").toBool() || !instance.call("is_started").toBool()) {
      throw std::runtime_error("Cannot start the Godot project: " + takeStartError());
    }
    // Moving the main window to its own surface logs an error about a missing feature that isn't needed.
    _ignoresLogs = true;
    _windows.finishStart();
    _ignoresLogs = false;

    _lastIteration = FrameMonitor::Clock::now();
    _maxFps = 0;
    adoptMaxFps();
    if (options.maxFps.has_value()) {
      _maxFps = std::max(*options.maxFps, 0.0);
    }
    // The host paces frames. Godot must never sleep on the main thread.
    getSingleton("OS").set("low_processor_usage_mode_sleep_usec", 1);
  } catch (...) {
    _ignoresLogs = false;
    destroyEngine();
    throw;
  }
}

void GodotCore::stop() {
  assertMainThread();
  if (!_isRunning) {
    return;
  }
  // Invalidates every handle and callback now, even if the engine can only be destroyed later.
  _isRunning = false;
  _epoch++;
  _isStopRequested = true;
  if (_scopeDepth == 0) {
    finishStop();
  }
}

void GodotCore::finishStop() {
  NITRO_UI_GODOT_TRACE_SCOPE("Stop engine");
  // A listener may start the engine again, and must not be told about the old engine's end by the new one.
  ListenerList<GodotState> listeners = std::move(stateListeners);
  stateListeners = {};
  logListeners.clear();
  errorListeners.clear();
  frameListeners.clear();
  try {
    destroyEngine();
  } catch (...) {
    GlobalErrorHandler::reportError(ErrorSource::NativeCallback, std::current_exception());
  }
  _isStopRequested = false;
  _isPaused = false;
  _isSuspended = false;
  _maxFps = 0;
  notifyHost();
  listeners.emit(GodotState::STOPPED);
  listeners.clear();
}

void GodotCore::destroyEngine() {
  _references.clear();
  _windows.prepareStop();
  _input.reset();
  destroyGodotInstance(_instance);
  _instance = nullptr;
  _windows.finishStop();
}

void GodotCore::setPaused(bool isPaused) {
  if (_isPaused == isPaused) {
    return;
  }
  _isPaused = isPaused;
  updateSuspension();
  notifyHost();
  stateListeners.emit(isPaused ? GodotState::PAUSED : GodotState::RUNNING);
}

void GodotCore::setAppPaused(bool isPaused) {
  assertMainThread();
  if (_isAppPaused == isPaused) {
    return;
  }
  _isAppPaused = isPaused;
  if (_isRunning) {
    const EngineScope scope;
    updateSuspension();
  }
  notifyHost();
}

void GodotCore::updateSuspension() {
  const bool isSuspended = _isPaused || _isAppPaused;
  if (_isSuspended == isSuspended) {
    return;
  }
  _isSuspended = isSuspended;
  const EngineScope scope;
  const Variant instance = Variant::fromObject(_instance);
  if (isSuspended) {
    instance.call("focus_out");
    instance.call("pause");
    muteAudio(true);
  } else {
    muteAudio(false);
    instance.call("resume");
    instance.call("focus_in");
    _frameMonitor.interrupt();
    _pacer.reset();
  }
}

void GodotCore::muteAudio(bool isMuted) {
  // Godot has no API to stop its audio driver.
  const Variant audio = getSingleton("AudioServer");
  if (isMuted) {
    _wasAudioMuted = audio.call("is_bus_mute", {0}).toBool();
  }
  audio.call("set_bus_mute", {0, isMuted || _wasAudioMuted});
}

void GodotCore::handleLowMemory() {
  if (!_isRunning) {
    return;
  }
  const EngineScope scope;
  const Variant mainLoop = getSingleton("Engine").call("get_main_loop");
  if (mainLoop.object() != nullptr) {
    mainLoop.call("notification", {kMemoryWarning});
  }
}

void GodotCore::handleJsReload() {
  assertMainThread();
  _jsGeneration++;
  logListeners.clear();
  errorListeners.clear();
  frameListeners.clear();
  stateListeners.clear();
}

// Frames

bool GodotCore::tick(double deltaSeconds) {
  assertMainThread();
  if (!shouldTick()) {
    return false;
  }
  if (_isIterating) {
    // The display link fired in a nested run loop. The current frame continues afterwards.
    return true;
  }
  if (_pacer.advance(deltaSeconds, _maxFps) && !step(std::nullopt)) {
    stop();
  }
  return shouldTick();
}

bool GodotCore::step(std::optional<double> deltaSeconds) {
  const EngineScope scope;
  if (_isIterating) {
    throw std::runtime_error("A Godot frame is already running. `step` cannot be called from a callback of that frame.");
  }
  if (_isAppPaused) {
    throw std::runtime_error("Godot cannot run a frame while the app is in the background.");
  }
  NITRO_UI_GODOT_TRACE_SCOPE("Godot frame");
  const double elapsed = _frameMonitor.secondsSinceLastFrame();
  _frameMonitor.beginFrame(_maxFps);

  const bool draws = _windows.beforeFrame(elapsed);
  getSingleton("RenderingServer").set("render_loop_enabled", draws);

  _isIterating = true;
  bool shouldQuit = false;
  try {
    shouldQuit = runIteration(deltaSeconds);
  } catch (...) {
    _isIterating = false;
    throw;
  }
  _isIterating = false;
  _frameMonitor.endFrame();

  if (!_isRunning) {
    // A script or listener stopped the engine during the frame. It is destroyed when `scope` ends.
    return true;
  }
  _windows.afterFrame();
  adoptMaxFps();
  if (!frameListeners.isEmpty()) {
    const Variant mainLoop = getSingleton("Engine").call("get_main_loop");
    const Variant root = isInstanceOf(mainLoop.object(), "SceneTree") ? mainLoop.call("get_root") : Variant();
    frameListeners.emit(root.object() != nullptr ? root.call("get_process_delta_time").toDouble() : deltaSeconds.value_or(elapsed));
  }
  return !shouldQuit;
}

bool GodotCore::runIteration(std::optional<double> deltaSeconds) {
  const FrameMonitor::Clock::time_point now = FrameMonitor::Clock::now();
  const double elapsedSeconds = std::chrono::duration<double>(now - _lastIteration).count();
  _lastIteration = now;
  const Variant instance = Variant::fromObject(_instance);
  if (!deltaSeconds.has_value()) {
    return instance.call("iteration").toBool();
  }
  // Godot has no API for this and measures the time itself, so scale the measured time to the requested one. This is an
  // estimate: Godot limits how much time one frame can catch up on, and smooths small differences.
  Variant engine = getSingleton("Engine");
  const double timeScale = engine.get("time_scale").toDouble();
  const double maxElapsed = engine.get("max_physics_steps_per_frame").toDouble() / engine.get("physics_ticks_per_second").toDouble();
  constexpr double kMinElapsed = 0.0001;
  const double temporaryScale = timeScale * *deltaSeconds / std::clamp(elapsedSeconds, kMinElapsed, std::max(maxElapsed, kMinElapsed));
  engine.set("time_scale", temporaryScale);
  const bool shouldQuit = instance.call("iteration").toBool();
  if (engine.get("time_scale").toDouble() == temporaryScale) {
    engine.set("time_scale", timeScale);
  }
  return shouldQuit;
}

void GodotCore::setMaxFps(double maxFps) {
  if (_maxFps == maxFps) {
    return;
  }
  _maxFps = maxFps;
  _pacer.reset();
  notifyHost();
}

void GodotCore::adoptMaxFps() {
  Variant engine = getSingleton("Engine");
  const int64_t maxFps = engine.get("max_fps").toInt();
  if (maxFps > 0) {
    engine.set("max_fps", 0);
    setMaxFps(static_cast<double>(maxFps));
  }
}

GodotFrameStats GodotCore::frameStats() const {
  const Variant performance = getSingleton("Performance");
  const auto read = [&](Monitor monitor) { return performance.call("get_monitor", {static_cast<int64_t>(monitor)}).toDouble(); };
  return GodotFrameStats(read(Monitor::FPS), read(Monitor::PROCESS_SECONDS) * 1000, read(Monitor::PHYSICS_SECONDS) * 1000,
                         getSingleton("Engine").call("get_frames_drawn").toDouble(), read(Monitor::DRAW_CALL_COUNT),
                         read(Monitor::PRIMITIVE_COUNT), read(Monitor::OBJECT_COUNT), read(Monitor::NODE_COUNT),
                         read(Monitor::STATIC_MEMORY), read(Monitor::VIDEO_MEMORY));
}

// Host

void GodotCore::setHostCallbacks(const nitro_godot_host_callbacks& callbacks) {
  assertMainThread();
  _hostCallbacks = callbacks;
}

void GodotCore::notifyHost() const {
  if (_hostCallbacks.on_state_changed != nullptr) {
    _hostCallbacks.on_state_changed(_hostCallbacks.context);
  }
}

// Logs

void GodotCore::onGodotLog(void* core, const char* message, bool isError) {
  try {
    static_cast<GodotCore*>(core)->handleLog(message, isError);
  } catch (...) {
    GlobalErrorHandler::reportError(ErrorSource::NativeCallback, std::current_exception());
  }
}

void GodotCore::handleLog(const char* message, bool isError) {
  if (_ignoresLogs) {
    return;
  }
  LogEntry entry = parseLog(message, isError);
  if (entry.message.severity == GodotLogSeverity::ERROR && !_isRunning) {
    const std::lock_guard lock(_startErrorMutex);
    // The first error is usually the cause of the others.
    if (_startError.empty()) {
      _startError = entry.error.has_value() ? entry.error->message : entry.message.message;
    }
  }
  if (!isLogged(entry.message.severity, _logLevel) && !entry.error.has_value()) {
    return;
  }
  // Listeners must not run inside Godot's logger, which can be called from any thread and holds locks.
  MainQueue::post([this, entry = std::move(entry), epoch = epoch()]() {
    if (!isRunning(epoch)) {
      return;
    }
    if (isLogged(entry.message.severity, _logLevel)) {
      logListeners.emit(entry.message);
    }
    if (entry.error.has_value()) {
      errorListeners.emit(*entry.error);
    }
  });
}

std::string GodotCore::takeStartError() {
  const std::lock_guard lock(_startErrorMutex);
  std::string error = _startError.empty() ? "Godot reported no reason." : std::move(_startError);
  _startError.clear();
  return error;
}

} // namespace margelo::nitro::nitrouigodot
