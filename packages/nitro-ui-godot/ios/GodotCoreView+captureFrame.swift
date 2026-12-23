internal import Foundation
internal import NitroModules
internal import NitroUiGodotCore

extension GodotCoreView {
  /// Encodes the next frame that the view draws as a PNG.
  func captureFrame() -> any Promise<ArrayBuffer> {
    let promise = Promise_ArrayBuffer.pending()
    // The core calls back exactly once, which balances this retain.
    let context = Unmanaged.passRetained(PendingFrameCapture(promise: promise)).toOpaque()
    nitro_godot_view_capture_frame(
      pointer,
      { context, png, size, error in
        guard let context else { return }
        let capture = Unmanaged<PendingFrameCapture>.fromOpaque(context).takeRetainedValue()
        capture.finish(png: png, size: size, error: error)
      },
      context)
    return promise
  }
}
