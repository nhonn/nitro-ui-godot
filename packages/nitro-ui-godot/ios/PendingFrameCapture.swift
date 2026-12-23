internal import Foundation
internal import NitroModules
internal import NitroModulesCxx

/// The promise of a frame that the engine core has not captured yet.
final class PendingFrameCapture {
  private let promise: any Promise<ArrayBuffer>

  init(promise: any Promise<ArrayBuffer>) {
    self.promise = promise
  }

  /// Settles the promise. `png` and `error` are only valid during the call.
  func finish(png: UnsafePointer<UInt8>?, size: Int, error: UnsafePointer<CChar>?) {
    guard let png else {
      let message = error.map { String(cString: $0) } ?? "The frame cannot be captured."
      promise.reject(error: RuntimeError(message))
      return
    }
    promise.resolve(result: ArrayBuffer.copy(png, size))
  }
}
