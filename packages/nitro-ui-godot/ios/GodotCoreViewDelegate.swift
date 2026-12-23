internal import NitroModules

/// Receives a view's events from the engine core, on the main thread.
protocol GodotCoreViewDelegate: AnyObject {
  func godotViewDidBecomeReady()
  func godotViewDidResize(to size: GodotSurfaceSize)
  func godotViewDidLoseSurface()
  func godotViewDidFail(with error: RuntimeError)
}
