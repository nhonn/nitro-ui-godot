internal import NitroUiGodotCore
internal import UIKit

/// Runs the engine's frames on every display refresh, for as long as the engine needs them. Main thread only.
final class GodotDisplayLink: NSObject {
  static let shared = GodotDisplayLink()

  private var link: CADisplayLink?
  private var previousTimestamp: CFTimeInterval?
  private var refreshRate: Double = 0
  private var secondsUntilReport: CFTimeInterval = 1
  private let listeners = NSHashTable<AnyObject>.weakObjects()

  private override init() {
    super.init()
    var callbacks = nitro_godot_host_callbacks(
      on_state_changed: { _ in GodotDisplayLink.shared.update() },
      context: nil)
    nitro_godot_set_host_callbacks(&callbacks)
  }

  /// Starts, stops or configures the display link for the engine's current state.
  func update() {
    guard nitro_godot_should_tick() else {
      link?.isPaused = true
      previousTimestamp = nil
      return
    }
    let link = self.link ?? makeLink()
    let range = Self.frameRateRange(maxFps: nitro_godot_target_max_fps())
    if link.preferredFrameRateRange != range { link.preferredFrameRateRange = range }
    link.isPaused = false
  }

  func addListener(_ listener: any GodotDisplayLinkListener) {
    listeners.add(listener)
  }

  func removeListener(_ listener: any GodotDisplayLinkListener) {
    listeners.remove(listener)
  }

  private func makeLink() -> CADisplayLink {
    let link = CADisplayLink(target: self, selector: #selector(tick(_:)))
    // The common modes include the one that is active while the user scrolls.
    link.add(to: .main, forMode: .common)
    self.link = link
    return link
  }

  @objc private func tick(_ link: CADisplayLink) {
    let delta = previousTimestamp.map { link.timestamp - $0 } ?? 0
    previousTimestamp = link.timestamp
    updateRefreshRate(link)
    guard nitro_godot_step_frame(delta) else {
      update()
      return
    }
    secondsUntilReport -= delta
    if secondsUntilReport <= 0 {
      secondsUntilReport = 1
      for case let listener as any GodotDisplayLinkListener in listeners.allObjects {
        listener.displayLinkDidRunForOneSecond()
      }
    }
  }

  /// The system changes the rate at any time, for example in Low Power Mode.
  private func updateRefreshRate(_ link: CADisplayLink) {
    let interval = link.targetTimestamp - link.timestamp
    guard interval > 0 else { return }
    let rate = (1 / interval).rounded()
    if rate != refreshRate {
      refreshRate = rate
      nitro_godot_set_display_refresh_rate(rate)
    }
  }

  /// The lowest rate the screen can keep that is not below `maxFps`. The core skips the remaining ticks.
  private static func frameRateRange(maxFps: Double) -> CAFrameRateRange {
    let scenes = UIApplication.shared.connectedScenes.compactMap { $0 as? UIWindowScene }
    let screenRate = Double(scenes.map(\.screen.maximumFramesPerSecond).max() ?? 60)
    let rate = maxFps > 0 && maxFps < screenRate ? screenRate / (screenRate / maxFps).rounded(.down) : screenRate
    return CAFrameRateRange(minimum: Float(min(rate, 30)), maximum: Float(rate), preferred: Float(rate))
  }
}
