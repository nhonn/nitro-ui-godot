internal import UIKit
internal import UIKit.UIGestureRecognizerSubclass

/// Sends every touch on its view to Godot, no matter what other recognizers do with it.
///
/// It never recognizes a gesture, so it cancels nobody. It stays possible until the last finger is lifted and then
/// fails, which other recognizers can wait for.
final class GodotTouchRecognizer: UIGestureRecognizer, UIGestureRecognizerDelegate {
  private let forwarder: GodotTouchForwarder
  /// Whether recognizers of the surrounding views wait until Godot's touches end.
  var delaysSurroundingRecognizers = true

  init(forwarder: GodotTouchForwarder) {
    self.forwarder = forwarder
    super.init(target: nil, action: nil)
    cancelsTouchesInView = false
    delaysTouchesEnded = false
    delegate = self
  }

  override func touchesBegan(_ touches: Set<UITouch>, with event: UIEvent) {
    forwarder.begin(touches)
  }

  override func touchesMoved(_ touches: Set<UITouch>, with event: UIEvent) {
    forwarder.move(touches)
  }

  override func touchesEnded(_ touches: Set<UITouch>, with event: UIEvent) {
    forwarder.end(touches)
    if forwarder.isIdle { state = .failed }
  }

  override func touchesCancelled(_ touches: Set<UITouch>, with event: UIEvent) {
    forwarder.cancel(touches)
    if forwarder.isIdle { state = .failed }
  }

  override func reset() {
    super.reset()
    forwarder.cancelAll()
  }

  override func canPrevent(_ preventedGestureRecognizer: UIGestureRecognizer) -> Bool {
    return false
  }

  override func canBePrevented(by preventingGestureRecognizer: UIGestureRecognizer) -> Bool {
    return false
  }

  func gestureRecognizer(_ gestureRecognizer: UIGestureRecognizer, shouldReceive touch: UITouch) -> Bool {
    return view?.isTouchOnInteractiveChild(touch) == false
  }

  func gestureRecognizer(
    _ gestureRecognizer: UIGestureRecognizer,
    shouldBeRequiredToFailBy otherGestureRecognizer: UIGestureRecognizer
  ) -> Bool {
    // The window's recognizers belong to the system.
    guard delaysSurroundingRecognizers, let view, let other = otherGestureRecognizer.view, !(other is UIWindow) else {
      return false
    }
    return other !== view && view.isDescendant(of: other)
  }
}
