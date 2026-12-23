/// Connects the engine core to the app.
enum GodotHost {
  /// Starts observing the engine and the app. Call it on the main thread. Later calls do nothing.
  ///
  /// The first view calls this. An engine that was started earlier runs its first frame then.
  static func install() {
    _ = GodotAppLifecycle.shared
    GodotDisplayLink.shared.update()
  }
}
