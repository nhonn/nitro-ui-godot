internal import NitroModules
internal import NitroModulesCxx

extension HybridGodotView: GodotCoreViewDelegate {
  func godotViewDidBecomeReady() {
    report { try onReady?.callSync() }
  }

  func godotViewDidResize(to size: GodotSurfaceSize) {
    report { try onResize?.callSync(size) }
  }

  func godotViewDidLoseSurface() {
    report { try onSurfaceLost?.callSync() }
  }

  func godotViewDidFail(with error: RuntimeError) {
    report { try onError?.callSync(error) }
  }

  /// Runs a JavaScript callback. Its errors have no caller to go to.
  func report(_ callback: () throws -> Void) {
    do {
      try callback()
    } catch {
      GlobalErrorHandler.reportError(source: .uiCallback, error: error)
    }
  }
}
