#include "LaunchArguments.hpp"
#include "../gdextension/LibGodot.hpp"
#include <NitroUiGodot/GodotRenderer.hpp>
#include <algorithm>
#include <stdexcept>
#include <string_view>

#ifdef __APPLE__
#include <CoreFoundation/CoreFoundation.h>
#include <TargetConditionals.h>
#include <climits>
#endif
#ifdef __ANDROID__
#include <dlfcn.h>
#endif

namespace margelo::nitro::nitrouigodot {

namespace {

constexpr std::string_view kBundleScheme = "bundle://";
constexpr std::string_view kFileScheme = "file://";

bool isPack(std::string_view path) {
  return path.ends_with(".pck") || path.ends_with(".zip") || path.ends_with(".PCK") || path.ends_with(".ZIP");
}

#ifdef __APPLE__
std::string getBundleDirectory() {
  CFURLRef url = CFBundleCopyResourcesDirectoryURL(CFBundleGetMainBundle());
  UInt8 path[PATH_MAX];
  const bool isValid = url != nullptr && CFURLGetFileSystemRepresentation(url, true, path, sizeof(path));
  if (url != nullptr) {
    CFRelease(url);
  }
  if (!isValid) {
    throw std::runtime_error("The app has no resource directory.");
  }
  return reinterpret_cast<const char*>(path);
}
#endif

std::string decodePercent(std::string_view text) {
  const auto hexValue = [](char digit) -> int {
    if (digit >= '0' && digit <= '9')
      return digit - '0';
    if (digit >= 'a' && digit <= 'f')
      return digit - 'a' + 10;
    if (digit >= 'A' && digit <= 'F')
      return digit - 'A' + 10;
    return -1;
  };
  std::string decoded;
  decoded.reserve(text.size());
  for (size_t i = 0; i < text.size(); i++) {
    if (text[i] == '%' && i + 2 < text.size() && hexValue(text[i + 1]) >= 0 && hexValue(text[i + 2]) >= 0) {
      decoded.push_back(static_cast<char>(hexValue(text[i + 1]) * 16 + hexValue(text[i + 2])));
      i += 2;
    } else {
      decoded.push_back(text[i]);
    }
  }
  return decoded;
}

void appendRenderer(std::vector<std::string>& arguments, GodotRenderer renderer) {
  const auto method = [&](const char* name) { arguments.insert(arguments.end(), {"--rendering-method", name}); };
  const auto driver = [&](const char* name) { arguments.insert(arguments.end(), {"--rendering-driver", name}); };
  switch (renderer) {
    case GodotRenderer::GL_COMPATIBILITY:
      return method("gl_compatibility");
    case GodotRenderer::MOBILE:
      return method("mobile");
    case GodotRenderer::FORWARD_PLUS:
      return method("forward_plus");
    // Godot falls back to Forward+ if only the driver is set. The method can't be read from the project here, so use
    // the one that mobile projects default to.
    case GodotRenderer::VULKAN:
      driver("vulkan");
      return method("mobile");
    case GodotRenderer::METAL:
      driver("metal");
      return method("mobile");
    case GodotRenderer::OPENGL3:
      driver("opengl3");
      return method("gl_compatibility");
  }
}

} // namespace

std::vector<GodotRenderer> getAvailableRenderers() {
  if (!hasLibGodot()) {
    return {};
  }
#if defined(__APPLE__) && TARGET_OS_SIMULATOR
  // Godot's simulator builds have neither Metal nor Vulkan.
  return {GodotRenderer::GL_COMPATIBILITY, GodotRenderer::OPENGL3};
#elif defined(__APPLE__) && TARGET_OS_IPHONE
  return {GodotRenderer::GL_COMPATIBILITY, GodotRenderer::MOBILE, GodotRenderer::FORWARD_PLUS, GodotRenderer::METAL,
          GodotRenderer::OPENGL3};
#elif defined(__ANDROID__)
  static const bool hasVulkan = dlopen("libvulkan.so", RTLD_NOW | RTLD_LOCAL) != nullptr;
  if (hasVulkan) {
    return {GodotRenderer::GL_COMPATIBILITY, GodotRenderer::MOBILE, GodotRenderer::FORWARD_PLUS, GodotRenderer::VULKAN,
            GodotRenderer::OPENGL3};
  }
  return {GodotRenderer::GL_COMPATIBILITY, GodotRenderer::OPENGL3};
#else
  return {};
#endif
}

std::string resolvePath(const std::string& path) {
  if (path.starts_with(kBundleScheme)) {
    const std::string relativePath = path.substr(kBundleScheme.size());
#ifdef __APPLE__
    return getBundleDirectory() + "/" + relativePath;
#else
    return "res://" + relativePath;
#endif
  }
  if (path.starts_with(kFileScheme)) {
    return decodePercent(std::string_view(path).substr(kFileScheme.size()));
  }
  return path;
}

std::vector<std::string> createLaunchArguments(const GodotEngineOptions& options) {
  if (options.projectPath.empty()) {
    throw std::invalid_argument("`projectPath` must not be empty.");
  }
  std::vector<std::string> arguments = {"godot", "--display-driver", "embedded"};

  const std::string projectPath = resolvePath(options.projectPath);
  const bool isProjectPack = isPack(projectPath);
  if (options.mainPack.has_value()) {
    arguments.insert(arguments.end(), {"--main-pack", resolvePath(*options.mainPack)});
  } else if (isProjectPack) {
    arguments.insert(arguments.end(), {"--main-pack", projectPath});
  }
#ifdef __ANDROID__
  if (!isProjectPack && !options.mainPack.has_value()) {
    throw std::invalid_argument("Godot cannot run a project directory on Android. Export the project as a `.pck` or `.zip`.");
  }
#else
  if (!isProjectPack) {
    arguments.insert(arguments.end(), {"--path", projectPath});
  }
#ifdef __APPLE__
  if (options.userDataDir.has_value()) {
    throw std::invalid_argument("`userDataDir` is not supported on iOS, where `user://` is always the app's Documents directory.");
  }
#endif
#endif

  if (options.renderer.has_value()) {
    const std::vector<GodotRenderer> available = getAvailableRenderers();
    if (std::find(available.begin(), available.end(), *options.renderer) == available.end()) {
      throw std::invalid_argument("This device or build of Godot does not support the renderer. See `availableRenderers`.");
    }
    appendRenderer(arguments, *options.renderer);
  }
#if defined(__APPLE__) && TARGET_OS_SIMULATOR
  else {
    // The project's own renderer usually needs Metal.
    appendRenderer(arguments, GodotRenderer::GL_COMPATIBILITY);
  }
#endif

  if (options.enableAudio == false) {
    arguments.insert(arguments.end(), {"--audio-driver", "Dummy"});
  }
  if (options.logLevel == GodotLogLevel::VERBOSE) {
    arguments.push_back("--verbose");
  } else if (options.logLevel == GodotLogLevel::SILENT) {
    arguments.push_back("--quiet");
  }
  if (options.args.has_value()) {
    arguments.insert(arguments.end(), options.args->begin(), options.args->end());
  }
  return arguments;
}

std::optional<GraphicsApi> findGraphicsApi(const std::vector<std::string>& arguments) {
  std::optional<GraphicsApi> api;
  for (size_t i = 0; i + 1 < arguments.size(); i++) {
    if (arguments[i] == "--rendering-method" || arguments[i] == "--rendering-driver") {
      const std::string& value = arguments[i + 1];
      const bool isOpenGL = value == "gl_compatibility" || value.starts_with("opengl3");
      api = isOpenGL ? GraphicsApi::OPENGL : GraphicsApi::RENDERING_DEVICE;
    }
  }
  return api;
}

} // namespace margelo::nitro::nitrouigodot
