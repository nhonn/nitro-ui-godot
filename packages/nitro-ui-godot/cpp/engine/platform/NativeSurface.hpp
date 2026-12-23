//
// The platform layers and windows Godot renders into.
//

#pragma once

#include "../../gdextension/Variant.hpp"
#include <cstdint>
#include <memory>

namespace margelo::nitro::nitrouigodot {

struct SurfaceSize final {
  int32_t width = 0;
  int32_t height = 0;
  /** Pixels per point. */
  double scale = 1;

  bool operator==(const SurfaceSize&) const = default;
};

enum class GraphicsApi { OPENGL, RENDERING_DEVICE };

/** A rendering target. Main thread only. It must outlive the Godot surface created from it. */
class NativeSurface {
public:
  virtual ~NativeSurface() = default;

  /**
   * Creates a target in a host view's surface: a `CALayer*` on iOS and an `ANativeWindow*` on Android.
   * Throws if the surface cannot show the graphics API.
   */
  static std::unique_ptr<NativeSurface> createForHost(void* hostSurface, GraphicsApi api, const SurfaceSize& size, bool isTransparent);
  /** Creates an invisible target, which windows without a view use. */
  static std::unique_ptr<NativeSurface> createOffscreen(GraphicsApi api, const SurfaceSize& size);

  /** Creates the `RenderingNativeSurface` that Godot's windows take. */
  virtual Variant createGodotSurface() = 0;
  /** Prepares the target for a new size, before Godot's window is resized. */
  virtual void resize(const SurfaceSize& size) = 0;
  virtual void setTransparent(bool isTransparent) = 0;
};

/** Keeps a host's `CALayer*` or `ANativeWindow*` alive. */
std::shared_ptr<void> retainHostSurface(void* hostSurface);

} // namespace margelo::nitro::nitrouigodot
