#include "HybridGodotEngine.hpp"
#include "HybridGodotInstance.hpp"
#include "engine/GodotCore.hpp"
#include "engine/LaunchArguments.hpp"
#include "gdextension/GodotApi.hpp"
#include "gdextension/LibGodot.hpp"
#include <string>

namespace margelo::nitro::nitrouigodot {

std::shared_ptr<HybridGodotInstanceSpec> HybridGodotEngine::start(const GodotEngineOptions& options) {
  GodotCore& core = GodotCore::shared();
  core.start(options);
  return std::make_shared<HybridGodotInstance>(core.epoch());
}

void HybridGodotEngine::stop() {
  GodotCore::shared().stop();
}

bool HybridGodotEngine::isRunning() {
  return GodotCore::shared().isRunning();
}

std::optional<std::shared_ptr<HybridGodotInstanceSpec>> HybridGodotEngine::getInstance() {
  const GodotCore& core = GodotCore::shared();
  if (!core.isRunning()) {
    return std::nullopt;
  }
  return std::make_shared<HybridGodotInstance>(core.epoch());
}

GodotVersionInfo HybridGodotEngine::getVersion() {
  // LibGodot can only be asked once it was loaded. Until then, this is the version pinned in godot/engine.json.
  GDExtensionGodotVersion2 version{};
  version.major = 4;
  version.minor = 8;
  version.status = "stable";
  version.build = "custom_build";
  version.hash = "";
  if (godot().getGodotVersion != nullptr) {
    godot().getGodotVersion(&version);
  }
  std::string number = std::to_string(version.major) + "." + std::to_string(version.minor);
  if (version.patch > 0) {
    number += "." + std::to_string(version.patch);
  }
  const std::string displayName = number + "-" + version.status + " (" + version.build + ")";
  return GodotVersionInfo(version.major, version.minor, version.patch, version.status, version.build, version.hash, displayName);
}

GodotCapabilities HybridGodotEngine::getPlatformCapabilities() {
  const bool isAvailable = hasLibGodot();
  return GodotCapabilities(getAvailableRenderers(),
                           /* supportsEmbeddedWindows */ isAvailable,
                           /* supportsTransparentBackground */ isAvailable,
                           // Views destroy their surfaces on the main thread, which would race with a render thread.
                           /* supportsThreading */ false,
                           /* supportsRestart */ isAvailable);
}

} // namespace margelo::nitro::nitrouigodot
