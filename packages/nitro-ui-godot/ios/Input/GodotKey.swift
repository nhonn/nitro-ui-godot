internal import UIKit

/// Values of Godot's `Key`. Printable keys use the code point of their uppercase character.
enum GodotKey {
  private static let special: Int32 = 1 << 22

  static let none: Int32 = 0
  static let tab = special | 0x02
  static let backspace = special | 0x04
  static let enter = special | 0x05

  /// Returns the key for the character it has in the user's keyboard layout.
  static func keycode(for key: UIKey, physicalKeycode: Int32) -> Int32 {
    let scalars = key.charactersIgnoringModifiers.uppercased().unicodeScalars
    guard physicalKeycode & special == 0, scalars.count == 1, let scalar = scalars.first,
      scalar.properties.generalCategory != .control
    else { return physicalKeycode }
    return Int32(scalar.value)
  }

  /// Returns the key at the same position of a US keyboard, or ``none``.
  static func physicalKeycode(for usage: UIKeyboardHIDUsage) -> Int32 {
    let offset = Int32(truncatingIfNeeded: usage.rawValue)
    switch usage.rawValue {
    case UIKeyboardHIDUsage.keyboardA.rawValue...UIKeyboardHIDUsage.keyboardZ.rawValue:
      return 0x41 + offset - Int32(UIKeyboardHIDUsage.keyboardA.rawValue)
    case UIKeyboardHIDUsage.keyboard1.rawValue...UIKeyboardHIDUsage.keyboard9.rawValue:
      return 0x31 + offset - Int32(UIKeyboardHIDUsage.keyboard1.rawValue)
    case UIKeyboardHIDUsage.keyboardF1.rawValue...UIKeyboardHIDUsage.keyboardF12.rawValue:
      return special | (0x1C + offset - Int32(UIKeyboardHIDUsage.keyboardF1.rawValue))
    case UIKeyboardHIDUsage.keyboardF13.rawValue...UIKeyboardHIDUsage.keyboardF24.rawValue:
      return special | (0x28 + offset - Int32(UIKeyboardHIDUsage.keyboardF13.rawValue))
    case UIKeyboardHIDUsage.keypad1.rawValue...UIKeyboardHIDUsage.keypad9.rawValue:
      return special | (0x87 + offset - Int32(UIKeyboardHIDUsage.keypad1.rawValue))
    default:
      return otherKeys[usage] ?? none
    }
  }

  private static let otherKeys: [UIKeyboardHIDUsage: Int32] = [
    .keyboard0: 0x30,
    .keyboardSpacebar: 0x20,
    .keyboardHyphen: 0x2D,
    .keyboardEqualSign: 0x3D,
    .keyboardOpenBracket: 0x5B,
    .keyboardCloseBracket: 0x5D,
    .keyboardBackslash: 0x5C,
    .keyboardNonUSPound: 0x5C,
    .keyboardNonUSBackslash: 0xA7,
    .keyboardSemicolon: 0x3B,
    .keyboardQuote: 0x27,
    .keyboardGraveAccentAndTilde: 0x60,
    .keyboardComma: 0x2C,
    .keyboardPeriod: 0x2E,
    .keyboardSlash: 0x2F,

    .keyboardEscape: special | 0x01,
    .keyboardTab: tab,
    .keyboardDeleteOrBackspace: backspace,
    .keyboardReturnOrEnter: enter,
    .keypadEnter: special | 0x06,
    .keyboardInsert: special | 0x07,
    .keyboardDeleteForward: special | 0x08,
    .keyboardPause: special | 0x09,
    .keyboardPrintScreen: special | 0x0A,
    .keypadNumLock: special | 0x1A,
    .keyboardHome: special | 0x0D,
    .keyboardEnd: special | 0x0E,
    .keyboardLeftArrow: special | 0x0F,
    .keyboardUpArrow: special | 0x10,
    .keyboardRightArrow: special | 0x11,
    .keyboardDownArrow: special | 0x12,
    .keyboardPageUp: special | 0x13,
    .keyboardPageDown: special | 0x14,
    .keyboardLeftShift: special | 0x15,
    .keyboardRightShift: special | 0x15,
    .keyboardLeftControl: special | 0x16,
    .keyboardRightControl: special | 0x16,
    .keyboardLeftGUI: special | 0x17,
    .keyboardRightGUI: special | 0x17,
    .keyboardLeftAlt: special | 0x18,
    .keyboardRightAlt: special | 0x18,
    .keyboardCapsLock: special | 0x19,
    .keyboardScrollLock: special | 0x1B,
    .keyboardApplication: special | 0x42,
    .keyboardHelp: special | 0x45,

    .keypadAsterisk: special | 0x81,
    .keypadSlash: special | 0x82,
    .keypadHyphen: special | 0x83,
    .keypadPeriod: special | 0x84,
    .keypadPlus: special | 0x85,
    .keypad0: special | 0x86,
  ]
}
