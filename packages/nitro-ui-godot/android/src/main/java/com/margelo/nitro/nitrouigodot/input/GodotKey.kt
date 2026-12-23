package com.margelo.nitro.nitrouigodot.input

import android.view.KeyEvent

/** Values of Godot's `Key`. */
internal object GodotKey {
  /** Marks the keys that type no character. The others have the value of their uppercase character. */
  private const val SPECIAL = 1 shl 22

  const val NONE = 0
  const val BACKSPACE = SPECIAL or 0x04
  const val ENTER = SPECIAL or 0x05
  const val DELETE = SPECIAL or 0x08

  /** Returns the key at the position of [keyCode] on a US keyboard, or [NONE] if Godot has no such key. */
  fun fromKeyCode(keyCode: Int): Int =
    when (keyCode) {
      in KeyEvent.KEYCODE_0..KeyEvent.KEYCODE_9 -> '0'.code + (keyCode - KeyEvent.KEYCODE_0)
      in KeyEvent.KEYCODE_A..KeyEvent.KEYCODE_Z -> 'A'.code + (keyCode - KeyEvent.KEYCODE_A)
      in KeyEvent.KEYCODE_F1..KeyEvent.KEYCODE_F12 -> SPECIAL or (0x1C + (keyCode - KeyEvent.KEYCODE_F1))
      in KeyEvent.KEYCODE_NUMPAD_0..KeyEvent.KEYCODE_NUMPAD_9 ->
        SPECIAL or (0x86 + (keyCode - KeyEvent.KEYCODE_NUMPAD_0))
      KeyEvent.KEYCODE_SPACE -> ' '.code
      KeyEvent.KEYCODE_STAR -> '*'.code
      KeyEvent.KEYCODE_POUND -> '#'.code
      KeyEvent.KEYCODE_COMMA -> ','.code
      KeyEvent.KEYCODE_PERIOD -> '.'.code
      KeyEvent.KEYCODE_GRAVE -> '`'.code
      KeyEvent.KEYCODE_MINUS -> '-'.code
      KeyEvent.KEYCODE_EQUALS -> '='.code
      KeyEvent.KEYCODE_LEFT_BRACKET -> '['.code
      KeyEvent.KEYCODE_RIGHT_BRACKET -> ']'.code
      KeyEvent.KEYCODE_BACKSLASH -> '\\'.code
      KeyEvent.KEYCODE_SEMICOLON -> ';'.code
      KeyEvent.KEYCODE_APOSTROPHE -> '\''.code
      KeyEvent.KEYCODE_SLASH -> '/'.code
      KeyEvent.KEYCODE_AT -> '@'.code
      KeyEvent.KEYCODE_PLUS -> '+'.code
      KeyEvent.KEYCODE_YEN -> 0xA5
      KeyEvent.KEYCODE_ESCAPE -> SPECIAL or 0x01
      KeyEvent.KEYCODE_TAB -> SPECIAL or 0x02
      KeyEvent.KEYCODE_DEL -> BACKSPACE
      KeyEvent.KEYCODE_ENTER,
      KeyEvent.KEYCODE_DPAD_CENTER -> ENTER
      KeyEvent.KEYCODE_NUMPAD_ENTER -> SPECIAL or 0x06
      KeyEvent.KEYCODE_INSERT -> SPECIAL or 0x07
      KeyEvent.KEYCODE_FORWARD_DEL -> DELETE
      KeyEvent.KEYCODE_BREAK -> SPECIAL or 0x09
      KeyEvent.KEYCODE_SYSRQ -> SPECIAL or 0x0A
      KeyEvent.KEYCODE_CLEAR -> SPECIAL or 0x0C
      KeyEvent.KEYCODE_MOVE_HOME -> SPECIAL or 0x0D
      KeyEvent.KEYCODE_MOVE_END -> SPECIAL or 0x0E
      KeyEvent.KEYCODE_DPAD_LEFT -> SPECIAL or 0x0F
      KeyEvent.KEYCODE_DPAD_UP -> SPECIAL or 0x10
      KeyEvent.KEYCODE_DPAD_RIGHT -> SPECIAL or 0x11
      KeyEvent.KEYCODE_DPAD_DOWN -> SPECIAL or 0x12
      KeyEvent.KEYCODE_PAGE_UP -> SPECIAL or 0x13
      KeyEvent.KEYCODE_PAGE_DOWN -> SPECIAL or 0x14
      KeyEvent.KEYCODE_SHIFT_LEFT,
      KeyEvent.KEYCODE_SHIFT_RIGHT -> SPECIAL or 0x15
      KeyEvent.KEYCODE_CTRL_LEFT,
      KeyEvent.KEYCODE_CTRL_RIGHT -> SPECIAL or 0x16
      KeyEvent.KEYCODE_META_LEFT,
      KeyEvent.KEYCODE_META_RIGHT -> SPECIAL or 0x17
      KeyEvent.KEYCODE_ALT_LEFT,
      KeyEvent.KEYCODE_ALT_RIGHT -> SPECIAL or 0x18
      KeyEvent.KEYCODE_CAPS_LOCK -> SPECIAL or 0x19
      KeyEvent.KEYCODE_NUM_LOCK -> SPECIAL or 0x1A
      KeyEvent.KEYCODE_SCROLL_LOCK -> SPECIAL or 0x1B
      KeyEvent.KEYCODE_HELP -> SPECIAL or 0x45
      KeyEvent.KEYCODE_FORWARD -> SPECIAL or 0x49
      KeyEvent.KEYCODE_REFRESH -> SPECIAL or 0x4B
      KeyEvent.KEYCODE_EISU -> SPECIAL or 0x72
      KeyEvent.KEYCODE_KANA -> SPECIAL or 0x73
      KeyEvent.KEYCODE_NUMPAD_MULTIPLY -> SPECIAL or 0x81
      KeyEvent.KEYCODE_NUMPAD_DIVIDE -> SPECIAL or 0x82
      KeyEvent.KEYCODE_NUMPAD_SUBTRACT -> SPECIAL or 0x83
      KeyEvent.KEYCODE_NUMPAD_DOT -> SPECIAL or 0x84
      KeyEvent.KEYCODE_NUMPAD_ADD -> SPECIAL or 0x85
      else -> NONE
    }

  /** Returns the key labeled with [codePoint], or `null` if it is not an ASCII character. */
  fun fromCodePoint(codePoint: Int): Int? =
    if (codePoint in 0x20..0x7E) Character.toUpperCase(codePoint) else null
}
