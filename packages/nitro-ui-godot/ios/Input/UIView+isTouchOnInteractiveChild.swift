internal import UIKit

extension UIView {
  /// Whether a control or a view with its own gestures handles the touch, such as a button on top of this view.
  func isTouchOnInteractiveChild(_ touch: UITouch) -> Bool {
    var candidate = touch.view
    while let view = candidate, view !== self {
      if view is UIControl || view.gestureRecognizers?.isEmpty == false { return true }
      candidate = view.superview
    }
    return false
  }
}
