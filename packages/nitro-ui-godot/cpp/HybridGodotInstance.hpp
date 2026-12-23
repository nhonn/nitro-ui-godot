//
// HybridGodotInstance.hpp
// JavaScript's handle to the running engine.
//

#pragma once

#include <NitroUiGodot/HybridGodotInstanceSpec.hpp>
#include <cstdint>

namespace margelo::nitro::nitrouigodot {

/**
 * Does not own the engine, so the engine survives JavaScript reloads. After the engine of its epoch stopped, everything
 * except `isStarted`, `isPaused` and `stop` throws.
 */
class HybridGodotInstance final : public HybridGodotInstanceSpec {
public:
  explicit HybridGodotInstance(uint64_t epoch) : _epoch(epoch) {}

public:
  bool getIsStarted() override;
  bool getIsPaused() override;
  void pause() override;
  void resume() override;
  bool step(const std::optional<double>& deltaSeconds) override;
  void stop() override;

  bool loadPack(const std::string& path, const std::optional<bool>& replaceFiles, const std::optional<double>& offset) override;
  std::string getResourcePath() override;
  std::string getUserDataPath() override;

  std::optional<std::shared_ptr<HybridGodotObjectSpec>> getSingleton(const std::string& name) override;
  std::optional<std::shared_ptr<HybridGodotObjectSpec>> getMainLoop() override;
  std::optional<std::shared_ptr<HybridGodotObjectSpec>> getSceneTree() override;
  std::optional<std::shared_ptr<HybridGodotObjectSpec>> getRoot() override;
  std::optional<std::shared_ptr<HybridGodotObjectSpec>> instantiateClass(const std::string& className) override;
  std::optional<std::shared_ptr<HybridGodotObjectSpec>> loadResource(const std::string& path) override;
  double changeSceneToFile(const std::string& path) override;
  double changeSceneToPacked(const std::shared_ptr<HybridGodotObjectSpec>& packedScene) override;

  void dispatchTouch(const GodotTouchEvent& event) override;
  void dispatchKey(const GodotKeyEvent& event) override;
  void dispatchAction(const std::string& action, bool pressed, const std::optional<double>& strength) override;
  void dispatchJoypadAxis(double device, double axis, double value) override;
  void dispatchJoypadButton(double device, double button, bool pressed, const std::optional<double>& pressure) override;

  GodotFrameStats getFrameStats() override;
  void setMaxFps(double fps) override;
  void setTimeScale(double scale) override;

  Callback<void()> onLog(const Callback<void(const GodotLogMessage&)>& listener) override;
  Callback<void()> onFrame(const Callback<void(double)>& listener) override;
  Callback<void()> onStateChange(const Callback<void(GodotState)>& listener) override;
  Callback<void()> onError(const Callback<void(const GodotErrorEvent&)>& listener) override;

  std::vector<std::string> listWindows() override;
  double createEmbeddedWindow(const std::string& name) override;
  void destroyEmbeddedWindow(const std::string& name) override;

private:
  const uint64_t _epoch;
};

} // namespace margelo::nitro::nitrouigodot
