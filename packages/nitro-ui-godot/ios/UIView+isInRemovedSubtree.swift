internal import UIKit

extension UIView {
  /// Whether the topmost ancestor belongs to no superview, window or view controller.
  var isInRemovedSubtree: Bool {
    var top = self
    while let superview = top.superview { top = superview }
    return top.next == nil
  }
}
