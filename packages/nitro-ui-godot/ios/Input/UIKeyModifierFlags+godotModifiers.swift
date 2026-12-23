internal import NitroUiGodotCore
internal import UIKit

extension UIKeyModifierFlags {
  /// The flags as `nitro_godot_modifiers`.
  var godotModifiers: UInt32 {
    var modifiers = NITRO_GODOT_MODIFIER_NONE.rawValue
    if contains(.shift) { modifiers |= NITRO_GODOT_MODIFIER_SHIFT.rawValue }
    if contains(.control) { modifiers |= NITRO_GODOT_MODIFIER_CTRL.rawValue }
    if contains(.alternate) { modifiers |= NITRO_GODOT_MODIFIER_ALT.rawValue }
    if contains(.command) { modifiers |= NITRO_GODOT_MODIFIER_META.rawValue }
    return modifiers
  }
}
