internal import NitroUiGodotCore
internal import UIKit

/// Sends the keys of a hardware or software keyboard to a window.
final class GodotKeyboardForwarder {
  private struct PressedKey {
    let keycode: Int32
    let physicalKeycode: Int32
  }

  private var pressedKeys: [UIKeyboardHIDUsage: PressedKey] = [:]
  var windowName: String?

  /// Sends a key of a hardware keyboard. Returns `false` if the press is not a key that Godot knows.
  func press(_ press: UIPress) -> Bool {
    guard let key = press.key else { return false }
    let physicalKeycode = GodotKey.physicalKeycode(for: key.keyCode)
    let keycode = GodotKey.keycode(for: key, physicalKeycode: physicalKeycode)
    let unicode = key.typedCodePoint
    guard keycode != GodotKey.none || unicode != 0 else { return false }
    let pressed = PressedKey(keycode: keycode, physicalKeycode: physicalKeycode)
    pressedKeys[key.keyCode] = pressed
    send(pressed, unicode: unicode, isPressed: true, modifiers: key.modifierFlags.godotModifiers)
    return true
  }

  /// Releases a key of a hardware keyboard. Returns `false` if it was not sent to Godot.
  func release(_ press: UIPress) -> Bool {
    // The layout or modifiers can change while a key is held, so release what was pressed.
    guard let key = press.key, let pressed = pressedKeys.removeValue(forKey: key.keyCode) else { return false }
    send(pressed, isPressed: false, modifiers: key.modifierFlags.godotModifiers)
    return true
  }

  func releaseAll() {
    let keys = pressedKeys.values
    pressedKeys.removeAll()
    for key in keys { send(key, isPressed: false) }
  }

  /// Types text from the software keyboard.
  func insertText(_ text: String) {
    switch text {
    case "\n": tap(GodotKey.enter)
    case "\t": tap(GodotKey.tab)
    default: nitro_godot_input_text(windowName, text)
    }
  }

  /// Presses and releases a key.
  func tap(_ keycode: Int32) {
    let key = PressedKey(keycode: keycode, physicalKeycode: keycode)
    send(key, isPressed: true)
    send(key, isPressed: false)
  }

  private func send(_ key: PressedKey, unicode: UInt32 = 0, isPressed: Bool, modifiers: UInt32 = 0) {
    nitro_godot_input_key(windowName, key.keycode, key.physicalKeycode, unicode, isPressed, false, modifiers)
  }
}
