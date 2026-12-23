internal import NitroModules
internal import NitroUiGodotCore
internal import UIKit

/// Shows a window of the engine, and sends it touches and keys.
///
/// The view hands its plain layer to the engine core, which inserts the rendering layer below the layers of the
/// view's children. The surface is attached while the view is in a window.
final class GodotSurfaceView: UIView {
  /// The largest texture that every supported GPU can render into.
  private static let maxPixelLength: CGFloat = 16384

  private var core: GodotCoreView? = GodotCoreView()
  private var attachedSize: nitro_godot_surface_size?
  private lazy var touchForwarder = GodotTouchForwarder(view: self)
  private lazy var touchRecognizer = GodotTouchRecognizer(forwarder: touchForwarder)
  let keyboardForwarder = GodotKeyboardForwarder()

  override init(frame: CGRect) {
    super.init(frame: frame)
    isMultipleTouchEnabled = true
    // Content behind the view shows until the first frame is drawn.
    isOpaque = false
    addGestureRecognizer(touchRecognizer)
    updateTouchHandling()
  }

  @available(*, unavailable)
  required init?(coder: NSCoder) {
    fatalError("GodotSurfaceView cannot be created from a nib.")
  }

  /// Removes the view from the engine for good.
  func destroy() {
    resignFirstResponder()
    detach()
    core = nil
  }

  // MARK: Properties

  var delegate: (any GodotCoreViewDelegate)? {
    get { core?.delegate }
    set { core?.delegate = newValue }
  }

  /// The window to show, or `nil` for the main window.
  var windowName: String? {
    didSet {
      guard windowName != oldValue else { return }
      // Input that started in the previous window also ends there.
      touchForwarder.cancelAll()
      keyboardForwarder.releaseAll()
      touchForwarder.windowName = windowName
      keyboardForwarder.windowName = windowName
      if attachedSize != nil {
        attachedSize = nil
        updateSurface()
      }
    }
  }

  var isPaused = false {
    didSet {
      guard isPaused != oldValue, let core else { return }
      nitro_godot_view_set_paused(core.pointer, isPaused)
    }
  }

  var isTransparent = false {
    didSet {
      guard isTransparent != oldValue, let core else { return }
      nitro_godot_view_set_transparent(core.pointer, isTransparent)
    }
  }

  var maxFps: Double? {
    didSet {
      guard maxFps != oldValue, let core else { return }
      nitro_godot_view_set_max_fps(core.pointer, maxFps ?? 0)
    }
  }

  /// Pixels rendered per point, or `nil` for the screen's scale.
  var renderScale: Double? {
    didSet {
      if renderScale != oldValue { updateSurface() }
    }
  }

  var isTouchEnabled = true {
    didSet {
      if isTouchEnabled != oldValue { updateTouchHandling() }
    }
  }

  var isKeyboardEnabled = true {
    didSet {
      if !isKeyboardEnabled { resignFirstResponder() }
    }
  }

  var gesturePolicy = GodotGesturePolicy.godotFirst {
    didSet {
      if gesturePolicy != oldValue { updateTouchHandling() }
    }
  }

  func captureFrame() -> any Promise<ArrayBuffer> {
    guard let core else {
      return Promise_ArrayBuffer.rejected(with: RuntimeError("The view is disposed."))
    }
    return core.captureFrame()
  }

  // MARK: Surface

  var isAttached: Bool { attachedSize != nil }

  /// Pixels of the surface per point of the view.
  var surfaceScale: Double { attachedSize?.scale ?? 1 }

  override func didMoveToWindow() {
    super.didMoveToWindow()
    if window == nil {
      detach()
    } else {
      updateSurface()
      // The new screen can have another refresh rate.
      GodotDisplayLink.shared.update()
    }
  }

  override func layoutSubviews() {
    super.layoutSubviews()
    updateSurface()
  }

  override func traitCollectionDidChange(_ previousTraitCollection: UITraitCollection?) {
    super.traitCollectionDidChange(previousTraitCollection)
    if previousTraitCollection?.displayScale != traitCollection.displayScale { updateSurface() }
  }

  /// Attaches the surface, or resizes it. An empty view keeps the surface it has.
  private func updateSurface() {
    guard let core, window != nil, let size = makeSurfaceSize() else { return }
    if let attachedSize {
      let isUnchanged =
        attachedSize.width == size.width && attachedSize.height == size.height && attachedSize.scale == size.scale
      if isUnchanged { return }
      self.attachedSize = size
      nitro_godot_surface_resize(core.pointer, size)
      return
    }
    let surface = Unmanaged.passUnretained(layer).toOpaque()
    if nitro_godot_surface_attach(windowName, core.pointer, surface, size, isTransparent) {
      attachedSize = size
    }
  }

  private func detach() {
    touchForwarder.cancelAll()
    keyboardForwarder.releaseAll()
    guard let core, attachedSize != nil else { return }
    attachedSize = nil
    nitro_godot_surface_detach(core.pointer, NITRO_GODOT_DETACH_UNMOUNTED)
  }

  private func makeSurfaceSize() -> nitro_godot_surface_size? {
    guard bounds.width > 0, bounds.height > 0 else { return nil }
    let screenScale = Double(traitCollection.displayScale)
    let requestedScale = renderScale ?? screenScale
    let scale = requestedScale.isFinite && requestedScale > 0 ? requestedScale : max(screenScale, 1)
    let toPixels = { (length: CGFloat) in
      Int32(min(max((length * CGFloat(scale)).rounded(), 1), Self.maxPixelLength))
    }
    return nitro_godot_surface_size(width: toPixels(bounds.width), height: toPixels(bounds.height), scale: scale)
  }

  // MARK: Touches

  /// With `ui-first` the view handles touches itself, because UIKit cancels a view's touches once a recognizer
  /// claims them. The other policies use a recognizer, whose touches no other recognizer can cancel.
  private var handlesTouches: Bool { isTouchEnabled && gesturePolicy == .uiFirst }

  private func updateTouchHandling() {
    touchForwarder.cancelAll()
    touchRecognizer.isEnabled = isTouchEnabled && gesturePolicy != .uiFirst
    touchRecognizer.delaysSurroundingRecognizers = gesturePolicy == .godotFirst
  }

  override func touchesBegan(_ touches: Set<UITouch>, with event: UIEvent?) {
    guard handlesTouches else { return super.touchesBegan(touches, with: event) }
    touchForwarder.begin(touches.filter { !isTouchOnInteractiveChild($0) })
  }

  override func touchesMoved(_ touches: Set<UITouch>, with event: UIEvent?) {
    guard handlesTouches else { return super.touchesMoved(touches, with: event) }
    touchForwarder.move(touches)
  }

  override func touchesEnded(_ touches: Set<UITouch>, with event: UIEvent?) {
    guard handlesTouches else { return super.touchesEnded(touches, with: event) }
    touchForwarder.end(touches)
  }

  override func touchesCancelled(_ touches: Set<UITouch>, with event: UIEvent?) {
    guard handlesTouches else { return super.touchesCancelled(touches, with: event) }
    touchForwarder.cancel(touches)
  }

  // MARK: Keyboard

  override var canBecomeFirstResponder: Bool {
    return isKeyboardEnabled && window != nil && core != nil
  }

  @discardableResult
  override func resignFirstResponder() -> Bool {
    let didResign = super.resignFirstResponder()
    if didResign { keyboardForwarder.releaseAll() }
    return didResign
  }

  // Keys that are handled here are not passed on, or UIKit would also type them with `insertText`.
  override func pressesBegan(_ presses: Set<UIPress>, with event: UIPressesEvent?) {
    // A focused child, such as a text input, passes on the keys it does not handle.
    guard isFirstResponder else { return super.pressesBegan(presses, with: event) }
    let unhandled = presses.filter { !keyboardForwarder.press($0) }
    if !unhandled.isEmpty { super.pressesBegan(unhandled, with: event) }
  }

  override func pressesEnded(_ presses: Set<UIPress>, with event: UIPressesEvent?) {
    let unhandled = presses.filter { !keyboardForwarder.release($0) }
    if !unhandled.isEmpty { super.pressesEnded(unhandled, with: event) }
  }

  override func pressesCancelled(_ presses: Set<UIPress>, with event: UIPressesEvent?) {
    let unhandled = presses.filter { !keyboardForwarder.release($0) }
    if !unhandled.isEmpty { super.pressesCancelled(unhandled, with: event) }
  }
}
