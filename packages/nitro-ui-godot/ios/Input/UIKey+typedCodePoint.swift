internal import UIKit

extension UIKey {
  /// The character that the key types, or 0 for shortcuts and keys without one.
  var typedCodePoint: UInt32 {
    // UIKit names keys such as the arrows with a longer string, and Return and Delete with control characters.
    let scalars = characters.unicodeScalars
    guard scalars.count == 1, let scalar = scalars.first, !modifierFlags.contains(.command),
      scalar.properties.generalCategory != .control
    else { return 0 }
    return scalar.value
  }
}
