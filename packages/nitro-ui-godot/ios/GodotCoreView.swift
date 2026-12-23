internal import Foundation
internal import NitroModules
internal import NitroUiGodotCore

/// A view's registration in the engine core, which ends when this object is released.
final class GodotCoreView {
  /// Identifies the view in the core, and is the context of its callbacks. The core's registration retains it, so
  /// its address stays unique until the core forgot the view.
  private final class Registration {
    weak var delegate: (any GodotCoreViewDelegate)?
  }

  private let registration = Registration()
  let pointer: UnsafeMutableRawPointer

  var delegate: (any GodotCoreViewDelegate)? {
    get { registration.delegate }
    set { registration.delegate = newValue }
  }

  init() {
    pointer = Unmanaged.passRetained(registration).toOpaque()
    var callbacks = nitro_godot_view_callbacks(
      on_ready: { context in
        GodotCoreView.delegate(of: context)?.godotViewDidBecomeReady()
      },
      on_resize: { context, size in
        let size = GodotSurfaceSize(width: Double(size.width), height: Double(size.height), scale: size.scale)
        GodotCoreView.delegate(of: context)?.godotViewDidResize(to: size)
      },
      on_surface_lost: { context in
        GodotCoreView.delegate(of: context)?.godotViewDidLoseSurface()
      },
      on_error: { context, message in
        let error = RuntimeError(String(cString: message))
        GodotCoreView.delegate(of: context)?.godotViewDidFail(with: error)
      },
      context: pointer)
    nitro_godot_view_set_callbacks(pointer, &callbacks)
  }

  // JavaScript's garbage collector can release the last reference on its own thread.
  deinit {
    let pointer = self.pointer
    let destroy = {
      nitro_godot_view_destroy(pointer)
      Unmanaged<Registration>.fromOpaque(pointer).release()
    }
    if Thread.isMainThread {
      destroy()
    } else {
      DispatchQueue.main.async(execute: destroy)
    }
  }

  private static func delegate(of context: UnsafeMutableRawPointer?) -> (any GodotCoreViewDelegate)? {
    guard let context else { return nil }
    return Unmanaged<Registration>.fromOpaque(context).takeUnretainedValue().delegate
  }
}
