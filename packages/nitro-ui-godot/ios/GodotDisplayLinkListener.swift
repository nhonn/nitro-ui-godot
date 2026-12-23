/// Observes the frame loop on the main thread.
protocol GodotDisplayLinkListener: AnyObject {
  /// Called after each second in which the engine ran.
  func displayLinkDidRunForOneSecond()
}
