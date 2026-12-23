package com.margelo.nitro.nitrouigodot

import android.annotation.SuppressLint
import android.content.Context
import android.content.Intent
import android.content.res.Configuration
import android.hardware.display.DisplayManager
import android.net.Uri
import android.os.Build
import android.os.Environment
import android.provider.Settings
import android.util.DisplayMetrics
import android.util.Log
import android.view.Display
import android.view.Surface
import androidx.annotation.Keep
import androidx.core.content.FileProvider
import com.facebook.proguard.annotations.DoNotStrip
import java.io.File
import java.util.Locale

/**
 * Replaces `org.godotengine.godot.GodotIO`. Godot looks up these functions by name and signature, on any class.
 *
 * Godot's own class only works with its `Godot` singleton, which expects to own the Activity, and ignores
 * `GodotEngineOptions.userDataDir`. Every function must exist, or Godot crashes when it looks them up.
 * It calls them on any of its threads.
 */
@Keep
@DoNotStrip
@Suppress("unused")
internal class GodotPlatformIO(private val context: Context) {
  // Files

  /** The directory behind `user://`. */
  fun getDataDir(): String {
    val directory = GodotNative.getUserDataDir() ?: return context.filesDir.absolutePath
    return createDirectory(File(directory))
  }

  fun getCacheDir(): String = context.cacheDir.absolutePath

  fun getTempDir(): String = createDirectory(File(context.cacheDir, "tmp"))

  /** [index] is a value of Godot's `OS.SystemDir`. */
  fun getSystemDir(index: Int, isShared: Boolean): String {
    // `null` is the root of the storage.
    val type =
      when (index) {
        1 -> Environment.DIRECTORY_DCIM
        2 -> Environment.DIRECTORY_DOCUMENTS
        3 -> Environment.DIRECTORY_DOWNLOADS
        4 -> Environment.DIRECTORY_MOVIES
        5 -> Environment.DIRECTORY_MUSIC
        6 -> Environment.DIRECTORY_PICTURES
        7 -> Environment.DIRECTORY_RINGTONES
        else -> null
      }
    @Suppress("DEPRECATION")
    val directory =
      when {
        !isShared -> context.getExternalFilesDir(type) ?: context.filesDir
        type == null -> Environment.getExternalStorageDirectory()
        else -> Environment.getExternalStoragePublicDirectory(type)
      }
    return directory.absolutePath
  }

  private fun createDirectory(directory: File): String {
    if (!directory.isDirectory && !directory.mkdirs()) Log.e(TAG, "Cannot create the directory $directory.")
    return directory.absolutePath
  }

  /** Returns a value of Godot's `Error`. */
  fun openURI(uri: String): Int {
    try {
      val intent = Intent(Intent.ACTION_VIEW).addFlags(Intent.FLAG_ACTIVITY_NEW_TASK)
      if (uri.startsWith("/") || uri.startsWith("file://")) {
        // Other apps cannot open this app's files by path.
        val file = File(uri.removePrefix("file://"))
        val shared = FileProvider.getUriForFile(context, "${context.packageName}.fileprovider", file)
        intent.setDataAndType(shared, context.contentResolver.getType(shared))
        intent.addFlags(Intent.FLAG_GRANT_READ_URI_PERMISSION)
      } else {
        intent.setData(Uri.parse(uri))
      }
      context.startActivity(intent)
      return ERROR_OK
    } catch (error: Exception) {
      Log.e(TAG, "Cannot open $uri.", error)
      return ERROR_FAILED
    }
  }

  // Device

  fun getLocale(): String = Locale.getDefault().toString()

  fun getModel(): String = Build.MODEL

  @SuppressLint("HardwareIds")
  fun getUniqueID(): String =
    Settings.Secure.getString(context.contentResolver, Settings.Secure.ANDROID_ID).orEmpty()

  fun hasHardwareKeyboard(): Boolean =
    context.resources.configuration.keyboard == Configuration.KEYBOARD_QWERTY

  // Display

  private val display: Display?
    get() = context.getSystemService(DisplayManager::class.java).getDisplay(Display.DEFAULT_DISPLAY)

  fun getScreenDPI(): Int = context.resources.displayMetrics.densityDpi

  /** The density, rounded down to one of Android's density buckets. */
  fun getScaledDensity(): Float {
    val dpi = getScreenDPI()
    return when {
      dpi >= DisplayMetrics.DENSITY_XXXHIGH -> 4f
      dpi >= DisplayMetrics.DENSITY_XXHIGH -> 3f
      dpi >= DisplayMetrics.DENSITY_XHIGH -> 2f
      dpi >= DisplayMetrics.DENSITY_HIGH -> 1.5f
      dpi >= DisplayMetrics.DENSITY_MEDIUM -> 1f
      else -> 0.75f
    }
  }

  fun getScreenRefreshRate(fallback: Double): Double = display?.refreshRate?.toDouble() ?: fallback

  /** In degrees. */
  fun getDisplayRotation(): Int =
    when (display?.rotation) {
      Surface.ROTATION_90 -> 90
      Surface.ROTATION_180 -> 180
      Surface.ROTATION_270 -> 270
      else -> 0
    }

  // Only Godot's own Activity uses the rest. In a view, the app owns the orientation, the insets and the keyboard.

  fun getDisplaySafeArea(): IntArray = IntArray(4)

  fun getDisplayCutouts(): IntArray = IntArray(0)

  fun getScreenOrientation(): Int = -1

  fun setScreenOrientation(orientation: Int) {}

  fun showKeyboard(text: String?, type: Int, maxLength: Int, cursorStart: Int, cursorEnd: Int) {}

  fun hideKeyboard() {}

  private companion object {
    const val TAG = "NitroUiGodot"
    const val ERROR_OK = 0
    const val ERROR_FAILED = 1
  }
}
