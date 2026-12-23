//
// The process-wide engine.
//

#pragma once

#include "../perf/FrameMonitor.hpp"
#include "../perf/FramePacer.hpp"
#include "InputDispatcher.hpp"
#include "ListenerList.hpp"
#include "NitroUiGodotCore.h"
#include "ReferencePool.hpp"
#include "WindowManager.hpp"
#include <NitroUiGodot/GodotEngineOptions.hpp>
#include <NitroUiGodot/GodotErrorEvent.hpp>
#include <NitroUiGodot/GodotFrameStats.hpp>
#include <NitroUiGodot/GodotLogMessage.hpp>
#include <NitroUiGodot/GodotState.hpp>
#include <atomic>
#include <cstdint>
#include <mutex>
#include <optional>
#include <string>

namespace margelo::nitro::nitrouigodot {

/**
 * Owns the engine, which outlives JavaScript runtimes. Lives until the process exits.
 *
 * JavaScript holds the epoch of the engine it got an object from. Every start and stop begins a new epoch, so handles
 * of a stopped engine can never reach the next one. Main thread only, except where noted.
 */
class GodotCore final {
public:
  static GodotCore& shared();

  GodotCore(const GodotCore&) = delete;
  GodotCore& operator=(const GodotCore&) = delete;

  // State. Thread-safe.
  /** Returns whether the engine of this epoch still runs. */
  bool isRunning(uint64_t epoch) const {
    return _isRunning && epoch == _epoch;
  }
  bool isRunning() const {
    return _isRunning;
  }
  uint64_t epoch() const {
    return _epoch;
  }
  /** Increases when JavaScript reloads, which invalidates the functions of the previous runtime. */
  uint64_t jsGeneration() const {
    return _jsGeneration;
  }

  // Lifecycle
  /** Starts the engine. Throws if it is running or the project cannot be loaded. */
  void start(const GodotEngineOptions& options);
  /** Stops the engine, or schedules that for when the outermost call into Godot returns. */
  void stop();
  bool isPaused() const {
    return _isRunning && _isPaused;
  }
  void setPaused(bool isPaused);
  void setAppPaused(bool isPaused);
  void handleLowMemory();
  void handleJsReload();

  // Frames
  /** Runs a frame if one is due. Returns whether the host should keep calling. */
  bool tick(double deltaSeconds);
  /** Runs a frame now. Returns `false` if the project asked to quit. */
  bool step(std::optional<double> deltaSeconds);
  bool shouldTick() const {
    return _isRunning && !_isPaused && !_isAppPaused;
  }
  double maxFps() const {
    return _maxFps;
  }
  void setMaxFps(double maxFps);
  GodotFrameStats frameStats() const;
  FrameMonitor& frameMonitor() {
    return _frameMonitor;
  }

  // Host
  void setHostCallbacks(const nitro_godot_host_callbacks& callbacks);
  const std::optional<std::string>& userDataDir() const {
    return _userDataDir;
  }

  // Parts
  WindowManager& windows() {
    return _windows;
  }
  InputDispatcher& input() {
    return _input;
  }
  /** `ReferencePool::retain` is thread-safe. */
  ReferencePool& references() {
    return _references;
  }
  ListenerList<const GodotLogMessage&> logListeners;
  ListenerList<const GodotErrorEvent&> errorListeners;
  ListenerList<double> frameListeners;
  ListenerList<GodotState> stateListeners;

private:
  friend class EngineScope;
  GodotCore() = default;

  void createEngine(const GodotEngineOptions& options);
  void destroyEngine();
  void finishStop();
  /** Pauses or resumes Godot if the user's and the app's state together changed. */
  void updateSuspension();
  void muteAudio(bool isMuted);
  /** Takes over the frame limit from Godot, which would sleep on the main thread. */
  void adoptMaxFps();
  void notifyHost() const;
  bool runIteration(std::optional<double> deltaSeconds);

  /** Called by Godot on any thread. */
  static void onGodotLog(void* core, const char* message, bool isError);
  void handleLog(const char* message, bool isError);
  std::string takeStartError();

private:
  std::atomic<bool> _isRunning{false};
  std::atomic<uint64_t> _epoch{1};
  std::atomic<uint64_t> _jsGeneration{1};
  GDExtensionObjectPtr _instance = nullptr;
  bool _isStarting = false;
  /** How many calls into Godot are on the stack. */
  int _scopeDepth = 0;
  bool _isStopRequested = false;
  bool _isIterating = false;

  bool _isPaused = false;
  bool _isAppPaused = false;
  bool _isSuspended = false;
  bool _wasAudioMuted = false;

  double _maxFps = 0;
  FramePacer _pacer;
  FrameMonitor _frameMonitor;
  /** Unlike the monitor's time, this includes pauses. */
  FrameMonitor::Clock::time_point _lastIteration;
  std::optional<std::string> _userDataDir;
  nitro_godot_host_callbacks _hostCallbacks{};

  WindowManager _windows;
  InputDispatcher _input;
  ReferencePool _references;

  std::atomic<GodotLogLevel> _logLevel{GodotLogLevel::INFO};
  std::atomic<bool> _ignoresLogs{false};
  std::mutex _startErrorMutex;
  std::string _startError;
};

/**
 * Must surround every call into Godot. It throws unless the engine of the given epoch runs and the caller is on the main
 * thread, and delays stopping the engine until no Godot code is on the stack.
 */
class EngineScope final {
public:
  explicit EngineScope(uint64_t epoch);
  /** Enters the current engine. */
  EngineScope() : EngineScope(GodotCore::shared().epoch()) {}
  ~EngineScope();
  EngineScope(const EngineScope&) = delete;
  EngineScope& operator=(const EngineScope&) = delete;
};

} // namespace margelo::nitro::nitrouigodot
