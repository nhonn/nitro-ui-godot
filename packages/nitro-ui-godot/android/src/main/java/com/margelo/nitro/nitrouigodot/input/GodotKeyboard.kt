package com.margelo.nitro.nitrouigodot.input

import android.util.SparseIntArray
import android.view.KeyCharacterMap
import android.view.KeyEvent
import com.margelo.nitro.nitrouigodot.GodotNative

/** Sends keys and typed text to a window of the engine. */
internal class GodotKeyboard {
  /** The window that gets the keys, or `null` for the main window. */
  var windowName: String? = null

  /** The Godot key of each Android key that is down. Its label can change before it is released, such as with shift. */
  private val pressedKeys = SparseIntArray()

  /** Returns whether Godot got the key. The system keeps its own keys, such as back and volume. */
  fun press(keyCode: Int, event: KeyEvent): Boolean {
    if (event.isSystem) return false
    val physicalKey = GodotKey.fromKeyCode(keyCode)
    val codePoint = event.typedCodePoint
    if (physicalKey == GodotKey.NONE && codePoint == 0) return false
    val key = GodotKey.fromCodePoint(codePoint) ?: physicalKey
    // A repeated key keeps its first label, so that releasing it matches.
    val index = pressedKeys.indexOfKey(keyCode)
    val pressedKey = if (index >= 0) pressedKeys.valueAt(index) else key
    pressedKeys.put(keyCode, pressedKey)
    send(pressedKey, physicalKey, codePoint, isPressed = true, isEcho = event.repeatCount > 0, event.godotModifiers)
    return true
  }

  fun release(keyCode: Int, event: KeyEvent): Boolean {
    val index = pressedKeys.indexOfKey(keyCode)
    if (index < 0) return false
    val key = pressedKeys.valueAt(index)
    pressedKeys.removeAt(index)
    send(key, GodotKey.fromKeyCode(keyCode), codePoint = 0, isPressed = false, isEcho = false, event.godotModifiers)
    return true
  }

  /** Presses and releases a value of [GodotKey]. */
  fun tap(key: Int) {
    for (isPressed in arrayOf(true, false)) send(key, key, codePoint = 0, isPressed, isEcho = false, modifiers = 0)
  }

  fun type(text: String) {
    // Godot's text fields only react to the key.
    text.split('\n').forEachIndexed { index, line ->
      if (index > 0) tap(GodotKey.ENTER)
      if (line.isNotEmpty()) GodotNative.inputText(windowName, line)
    }
  }

  /** Releases every key that is down. */
  fun releaseAll() {
    for (index in 0 until pressedKeys.size()) {
      val physicalKey = GodotKey.fromKeyCode(pressedKeys.keyAt(index))
      send(pressedKeys.valueAt(index), physicalKey, codePoint = 0, isPressed = false, isEcho = false, modifiers = 0)
    }
    pressedKeys.clear()
  }

  private fun send(key: Int, physicalKey: Int, codePoint: Int, isPressed: Boolean, isEcho: Boolean, modifiers: Int) =
    GodotNative.inputKey(windowName, key, physicalKey, codePoint, isPressed, isEcho, modifiers)

  /** The character the key types, or 0. */
  private val KeyEvent.typedCodePoint: Int
    get() {
      val codePoint = unicodeChar
      val isDeadKey = codePoint and KeyCharacterMap.COMBINING_ACCENT != 0
      return if (isDeadKey || Character.isISOControl(codePoint)) 0 else codePoint
    }

  private val KeyEvent.godotModifiers: Int
    get() {
      var modifiers = 0
      if (isShiftPressed) modifiers = modifiers or GodotNative.MODIFIER_SHIFT
      if (isCtrlPressed) modifiers = modifiers or GodotNative.MODIFIER_CTRL
      if (isAltPressed) modifiers = modifiers or GodotNative.MODIFIER_ALT
      if (isMetaPressed) modifiers = modifiers or GodotNative.MODIFIER_META
      return modifiers
    }
}
