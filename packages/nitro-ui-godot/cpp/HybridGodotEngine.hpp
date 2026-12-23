//
// HybridGodotEngine.hpp
// The static entry point that starts and finds the engine.
//

#pragma once

#include <NitroUiGodot/HybridGodotEngineSpec.hpp>
#include <NitroUiGodot/HybridGodotInstanceSpec.hpp>
#include <NitroUiGodot/GodotCapabilities.hpp>
#include <NitroUiGodot/GodotEngineOptions.hpp>
#include <NitroUiGodot/GodotVersionInfo.hpp>
#include <memory>
#include <optional>

namespace margelo::nitro::nitrouigodot {

class HybridGodotEngine final : public HybridGodotEngineSpec {
public:
  static std::shared_ptr<HybridGodotInstanceSpec> start(const GodotEngineOptions& options);
  static void stop();
  static bool isRunning();
  static std::optional<std::shared_ptr<HybridGodotInstanceSpec>> getInstance();
  static GodotVersionInfo getVersion();
  static GodotCapabilities getPlatformCapabilities();
};

} // namespace margelo::nitro::nitrouigodot
