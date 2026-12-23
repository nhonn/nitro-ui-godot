package com.margelo.nitro.nitrouigodot.input

import android.text.InputType
import android.view.View
import android.view.inputmethod.BaseInputConnection
import android.view.inputmethod.EditorInfo

/**
 * Turns the edits of a software keyboard into keys and typed text.
 *
 * Godot gets single keys and does not tell which text it shows, so the keyboard cannot see or change earlier text.
 * Text that is still being composed is typed immediately, and replaced with backspaces when it changes.
 */
internal class GodotInputConnection(view: View, private val keyboard: GodotKeyboard) :
  BaseInputConnection(view, false) {
  private var composingText = ""

  override fun setComposingText(text: CharSequence, newCursorPosition: Int): Boolean {
    replaceComposingText(text.toString())
    composingText = text.toString()
    return true
  }

  override fun commitText(text: CharSequence, newCursorPosition: Int): Boolean {
    replaceComposingText(text.toString())
    composingText = ""
    return true
  }

  override fun finishComposingText(): Boolean {
    composingText = ""
    return true
  }

  private fun replaceComposingText(text: String) {
    val common = composingText.commonPrefixWith(text).length
    val removedCount = composingText.codePointCount(common, composingText.length)
    repeat(removedCount) { keyboard.tap(GodotKey.BACKSPACE) }
    keyboard.type(text.substring(common))
  }

  override fun deleteSurroundingText(beforeLength: Int, afterLength: Int): Boolean {
    repeat(beforeLength) { keyboard.tap(GodotKey.BACKSPACE) }
    repeat(afterLength) { keyboard.tap(GodotKey.DELETE) }
    return true
  }

  override fun deleteSurroundingTextInCodePoints(beforeLength: Int, afterLength: Int): Boolean =
    deleteSurroundingText(beforeLength, afterLength)

  override fun performEditorAction(actionCode: Int): Boolean {
    keyboard.tap(GodotKey.ENTER)
    return true
  }

  companion object {
    fun configure(info: EditorInfo) {
      // Most keyboards only turn off suggestions and autocorrection for this variation.
      info.inputType =
        InputType.TYPE_CLASS_TEXT or
          InputType.TYPE_TEXT_FLAG_NO_SUGGESTIONS or
          InputType.TYPE_TEXT_VARIATION_VISIBLE_PASSWORD
      info.imeOptions =
        EditorInfo.IME_ACTION_NONE or EditorInfo.IME_FLAG_NO_EXTRACT_UI or EditorInfo.IME_FLAG_NO_FULLSCREEN
    }
  }
}
