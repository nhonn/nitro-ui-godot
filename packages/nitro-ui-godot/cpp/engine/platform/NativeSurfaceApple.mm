#include <TargetConditionals.h>

#if TARGET_OS_IPHONE

#include "NativeSurface.hpp"
#import <Metal/Metal.h>
#import <QuartzCore/QuartzCore.h>
#include <stdexcept>

// Godot's compatibility renderer still uses OpenGL ES, which Apple deprecated.
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-declarations"
#import <OpenGLES/EAGLDrawable.h>

namespace margelo::nitro::nitrouigodot {

namespace {

class AppleSurface final : public NativeSurface {
public:
  AppleSurface(CALayer* layer, CALayer* parent, const SurfaceSize& size, bool isTransparent) : _layer(layer), _parent(parent) {
    if ([layer isKindOfClass:[CAEAGLLayer class]]) {
      ((CAEAGLLayer*)layer).drawableProperties = @{
        kEAGLDrawablePropertyRetainedBacking : @NO,
        kEAGLDrawablePropertyColorFormat : kEAGLColorFormatRGBA8,
      };
    }
    AppleSurface::resize(size);
    AppleSurface::setTransparent(isTransparent);
    if (parent != nil) {
      [parent insertSublayer:layer atIndex:0];
    }
  }

  ~AppleSurface() override {
    if (_parent != nil) {
      [_layer removeFromSuperlayer];
    }
  }

  Variant createGodotSurface() override {
    return getSingleton("ClassDB").call("class_call_static", {"RenderingNativeSurfaceApple", "create",
                                                              static_cast<int64_t>(reinterpret_cast<intptr_t>((__bridge void*)_layer))});
  }

  void resize(const SurfaceSize& size) override {
    [CATransaction begin];
    [CATransaction setDisableActions:YES];
    _layer.contentsScale = size.scale;
    // OpenGL sizes its buffers by the layer's bounds in points.
    const CGRect bounds = CGRectMake(0, 0, size.width / size.scale, size.height / size.scale);
    if (_parent != nil) {
      _layer.frame = bounds;
    } else if (_layer.superlayer == nil) {
      _layer.bounds = bounds;
    }
    if ([_layer isKindOfClass:[CAMetalLayer class]]) {
      ((CAMetalLayer*)_layer).drawableSize = CGSizeMake(size.width, size.height);
    }
    [CATransaction commit];
  }

  void setTransparent(bool isTransparent) override {
    _layer.opaque = isTransparent ? NO : YES;
  }

private:
  CALayer* _layer;
  /** The host's layer if `_layer` was added to it, and nil if the host's layer is used directly. */
  CALayer* _parent;
};

Class layerClass(GraphicsApi api) {
  return api == GraphicsApi::OPENGL ? [CAEAGLLayer class] : [CAMetalLayer class];
}

} // namespace

std::unique_ptr<NativeSurface> NativeSurface::createForHost(void* hostSurface, GraphicsApi api, const SurfaceSize& size,
                                                            bool isTransparent) {
  CALayer* host = (__bridge CALayer*)hostSurface;
  if ([host isKindOfClass:layerClass(api)]) {
    return std::make_unique<AppleSurface>(host, nil, size, isTransparent);
  }
  return std::make_unique<AppleSurface>([layerClass(api) layer], host, size, isTransparent);
}

std::unique_ptr<NativeSurface> NativeSurface::createOffscreen(GraphicsApi api, const SurfaceSize& size) {
  return std::make_unique<AppleSurface>([layerClass(api) layer], nil, size, false);
}

std::shared_ptr<void> retainHostSurface(void* hostSurface) {
  if (hostSurface == nullptr || ![(__bridge id)hostSurface isKindOfClass:[CALayer class]]) {
    throw std::invalid_argument("A surface must be a CALayer.");
  }
  return std::shared_ptr<void>(const_cast<void*>(CFRetain(hostSurface)), [](void* layer) { CFRelease(layer); });
}

} // namespace margelo::nitro::nitrouigodot

#pragma clang diagnostic pop

#endif
