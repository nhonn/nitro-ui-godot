// Lets the module compile on hosts without a surface implementation, for example to type check it on macOS.

#ifdef __APPLE__
#include <TargetConditionals.h>
#endif

#if !defined(__ANDROID__) && !(defined(__APPLE__) && TARGET_OS_IPHONE)

#include "NativeSurface.hpp"
#include <stdexcept>

namespace margelo::nitro::nitrouigodot {

namespace {
constexpr const char* kUnsupported = "Godot surfaces are only supported on iOS and Android.";
} // namespace

std::unique_ptr<NativeSurface> NativeSurface::createForHost(void*, GraphicsApi, const SurfaceSize&, bool) {
  throw std::runtime_error(kUnsupported);
}

std::unique_ptr<NativeSurface> NativeSurface::createOffscreen(GraphicsApi, const SurfaceSize&) {
  throw std::runtime_error(kUnsupported);
}

std::shared_ptr<void> retainHostSurface(void*) {
  throw std::runtime_error(kUnsupported);
}

} // namespace margelo::nitro::nitrouigodot

#endif
