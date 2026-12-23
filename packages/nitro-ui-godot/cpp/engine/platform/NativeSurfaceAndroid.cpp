#ifdef __ANDROID__

#include "NativeSurface.hpp"
#include <android/native_window.h>
#include <media/NdkImageReader.h>
#include <stdexcept>

namespace margelo::nitro::nitrouigodot {

namespace {

Variant createWindowSurface(ANativeWindow* window, const SurfaceSize& size) {
  return getSingleton("ClassDB").call("class_call_static",
                                      {"RenderingNativeSurfaceAndroid", "create", static_cast<int64_t>(reinterpret_cast<intptr_t>(window)),
                                       static_cast<int64_t>(size.width), static_cast<int64_t>(size.height)});
}

class WindowSurface final : public NativeSurface {
public:
  WindowSurface(void* window, const SurfaceSize& size) : _window(retainHostSurface(window)), _size(size) {}

  Variant createGodotSurface() override {
    return createWindowSurface(static_cast<ANativeWindow*>(_window.get()), _size);
  }

  void resize(const SurfaceSize& size) override {
    // The window's buffers follow the SurfaceView or TextureView.
    _size = size;
  }

  void setTransparent(bool) override {
    // The view's pixel format decides this. Godot always renders RGBA.
  }

private:
  std::shared_ptr<void> _window;
  SurfaceSize _size;
};

class OffscreenSurface final : public NativeSurface {
public:
  explicit OffscreenSurface(const SurfaceSize& size) : _size(size) {
    AImageReader* reader = nullptr;
    if (AImageReader_new(size.width, size.height, AIMAGE_FORMAT_RGBA_8888, kMaxImages, &reader) != AMEDIA_OK) {
      throw std::runtime_error("Cannot create an offscreen surface of " + std::to_string(size.width) + "x" + std::to_string(size.height) +
                               ".");
    }
    _reader = std::shared_ptr<AImageReader>(reader, AImageReader_delete);
    // Without a consumer, Godot would block once every buffer is filled.
    AImageReader_ImageListener listener{nullptr, [](void*, AImageReader* source) {
                                          AImage* image = nullptr;
                                          if (AImageReader_acquireLatestImage(source, &image) == AMEDIA_OK) {
                                            AImage_delete(image);
                                          }
                                        }};
    AImageReader_setImageListener(reader, &listener);
  }

  Variant createGodotSurface() override {
    ANativeWindow* window = nullptr;
    // The reader owns the window.
    AImageReader_getWindow(_reader.get(), &window);
    return createWindowSurface(window, _size);
  }

  void resize(const SurfaceSize&) override {}
  void setTransparent(bool) override {}

private:
  static constexpr int32_t kMaxImages = 3;
  std::shared_ptr<AImageReader> _reader;
  SurfaceSize _size;
};

} // namespace

std::unique_ptr<NativeSurface> NativeSurface::createForHost(void* hostSurface, GraphicsApi, const SurfaceSize& size, bool) {
  return std::make_unique<WindowSurface>(hostSurface, size);
}

std::unique_ptr<NativeSurface> NativeSurface::createOffscreen(GraphicsApi, const SurfaceSize& size) {
  return std::make_unique<OffscreenSurface>(size);
}

std::shared_ptr<void> retainHostSurface(void* hostSurface) {
  if (hostSurface == nullptr) {
    throw std::invalid_argument("A surface must be an ANativeWindow.");
  }
  auto* window = static_cast<ANativeWindow*>(hostSurface);
  ANativeWindow_acquire(window);
  return std::shared_ptr<void>(window, [](void* released) { ANativeWindow_release(static_cast<ANativeWindow*>(released)); });
}

} // namespace margelo::nitro::nitrouigodot

#endif
