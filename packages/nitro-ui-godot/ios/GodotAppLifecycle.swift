internal import NitroUiGodotCore
internal import UIKit

/// Tells the engine when the app loses the GPU or runs out of memory. Main thread only.
final class GodotAppLifecycle: NSObject {
  static let shared = GodotAppLifecycle()

  private override init() {
    super.init()
    let center = NotificationCenter.default
    center.addObserver(
      self, selector: #selector(didEnterBackground), name: UIApplication.didEnterBackgroundNotification, object: nil)
    center.addObserver(
      self, selector: #selector(willEnterForeground), name: UIApplication.willEnterForegroundNotification, object: nil)
    center.addObserver(
      self, selector: #selector(didBecomeActive), name: UIApplication.didBecomeActiveNotification, object: nil)
    center.addObserver(
      self, selector: #selector(didReceiveMemoryWarning), name: UIApplication.didReceiveMemoryWarningNotification,
      object: nil)
    // The system can launch the app in the background, which posts no notification. An app with scenes is also in this
    // state until its first scene connects.
    if UIApplication.shared.applicationState == .background { nitro_godot_on_app_pause() }
  }

  @objc private func didEnterBackground() {
    nitro_godot_on_app_pause()
  }

  @objc private func willEnterForeground() {
    nitro_godot_on_app_resume()
  }

  /// Covers a launch into the foreground, where the engine was paused above. Resuming twice does nothing.
  @objc private func didBecomeActive() {
    nitro_godot_on_app_resume()
  }

  @objc private func didReceiveMemoryWarning() {
    nitro_godot_on_low_memory()
  }
}
