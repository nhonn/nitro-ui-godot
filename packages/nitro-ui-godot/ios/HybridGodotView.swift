internal import NitroModules
internal import NitroUIRenderer
internal import UIKit

final class HybridGodotView: HybridGodotViewSpec {
  typealias AllowedChildrenType = any View

  let view = GodotSurfaceView()
  let layoutNode = LayoutNode()
  var parentReference: (any HybridViewSpec)? {
    didSet { wasMounted = wasMounted || parentReference != nil }
  }
  var gestureRecognizers: [any HybridGestureRecognizerSpec] = [] {
    didSet {
      if gestureRecognizers.isEmpty { releaseCallbacksIfDeleted(hadGestures: !oldValue.isEmpty) }
    }
  }

  private var wasMounted = false

  var onReady: (any Callback<(), Void>)?
  var onResize: (any Callback<GodotSurfaceSize, Void>)?
  var onSurfaceLost: (any Callback<(), Void>)?
  var onFrameStats: (any Callback<GodotFrameStats, Void>)? {
    didSet {
      if onFrameStats != nil { GodotDisplayLink.shared.addListener(self) }
      else { GodotDisplayLink.shared.removeListener(self) }
    }
  }
  var onError: (any Callback<any Error, Void>)?

  override init() throws {
    try super.init()
    GodotHost.install()
    view.delegate = self
  }

  func dispose() {
    releaseCallbacks()
    view.destroy()
  }

  // MARK: Props

  var windowName: String? {
    get { view.windowName }
    set { view.windowName = newValue }
  }

  var paused: Bool {
    get { view.isPaused }
    set { view.isPaused = newValue }
  }

  var transparent: Bool {
    get { view.isTransparent }
    set { view.isTransparent = newValue }
  }

  var maxFps: Double? {
    get { view.maxFps }
    set { view.maxFps = newValue }
  }

  var contentScaleFactor: Double? {
    get { view.renderScale }
    set { view.renderScale = newValue }
  }

  var touchEnabled: Bool {
    get { view.isTouchEnabled }
    set { view.isTouchEnabled = newValue }
  }

  var keyboardEnabled: Bool {
    get { view.isKeyboardEnabled }
    set { view.isKeyboardEnabled = newValue }
  }

  var gesturePolicy: GodotGesturePolicy {
    get { view.gesturePolicy }
    set { view.gesturePolicy = newValue }
  }

  // MARK: Methods

  func focus() throws -> Bool {
    return view.becomeFirstResponder()
  }

  func blur() throws -> Bool {
    view.resignFirstResponder()
    return !view.isFirstResponder
  }

  func captureFrame() throws -> any Promise<ArrayBuffer> {
    return view.captureFrame()
  }

  // MARK: Ownership

  /// Breaks the cycle of a callback that captures this view once React deletes the view.
  ///
  /// The renderer never disposes a deleted view. Its only signal is that it clears the gestures of every view in the
  /// deleted subtree, after removing the subtree from the window. A mounted view on a hidden screen has no window
  /// either, so its callbacks are kept unless there were no gestures to clear, or its subtree has no parent.
  private func releaseCallbacksIfDeleted(hadGestures: Bool) {
    guard wasMounted, view.window == nil else { return }
    if !hadGestures || view.isInRemovedSubtree { releaseCallbacks() }
  }

  private func releaseCallbacks() {
    onReady = nil
    onResize = nil
    onSurfaceLost = nil
    onFrameStats = nil
    onError = nil
  }
}
