internal import UIKit

/// Shows the software keyboard while the view is focused.
extension GodotSurfaceView: UIKeyInput {
  // The view does not know the text of Godot's focused control. `false` would disable the delete key.
  var hasText: Bool { true }

  func insertText(_ text: String) {
    keyboardForwarder.insertText(text)
  }

  func deleteBackward() {
    keyboardForwarder.tap(GodotKey.backspace)
  }

  // Godot gets single keys, so the keyboard cannot replace text that was already typed.
  var autocorrectionType: UITextAutocorrectionType {
    get { .no }
    set {}
  }

  var autocapitalizationType: UITextAutocapitalizationType {
    get { .none }
    set {}
  }

  var spellCheckingType: UITextSpellCheckingType {
    get { .no }
    set {}
  }

  var smartQuotesType: UITextSmartQuotesType {
    get { .no }
    set {}
  }

  var smartDashesType: UITextSmartDashesType {
    get { .no }
    set {}
  }

  var smartInsertDeleteType: UITextSmartInsertDeleteType {
    get { .no }
    set {}
  }
}
