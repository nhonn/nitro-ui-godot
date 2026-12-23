internal import NitroModules

extension HybridGodotView: GodotDisplayLinkListener {
  func displayLinkDidRunForOneSecond() {
    guard let onFrameStats, view.isAttached, !paused, let stats = GodotFrameStats.current() else { return }
    report { try onFrameStats.callSync(stats) }
  }
}
