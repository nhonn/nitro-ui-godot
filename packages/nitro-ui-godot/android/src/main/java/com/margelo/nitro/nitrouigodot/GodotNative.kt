package com.margelo.nitro.nitrouigodot

import android.content.res.AssetManager
import android.view.Surface
import androidx.annotation.Keep
import com.facebook.proguard.annotations.DoNotStrip
import com.margelo.nitroui.runtime.NitroRuntimeLibrary
import org.godotengine.godot.io.directory.DirectoryAccessHandler
import org.godotengine.godot.io.file.FileAccessHandler
import org.godotengine.godot.utils.GodotNetUtils

/**
 * The engine core's C API, `NitroUiGodotCore.h`, which documents these functions. `GodotJni.cpp` implements them.
 *
 * Call them on the main thread. A `windowName` of `null` is the main window, and a `view` comes from [createView].
 */
@Keep
@DoNotStrip
internal object GodotNative {
  const val TOUCH_BEGAN = 0
  const val TOUCH_MOVED = 1
  const val TOUCH_ENDED = 2
  const val TOUCH_CANCELLED = 3

  const val MODIFIER_SHIFT = 1 shl 0
  const val MODIFIER_CTRL = 1 shl 1
  const val MODIFIER_ALT = 1 shl 2
  const val MODIFIER_META = 1 shl 3

  init {
    NitroRuntimeLibrary.ensureLoaded()
  }

  // Host

  /** The core keeps the objects. Returns whether it accepted them. */
  @JvmStatic
  external fun setHost(
    assetManager: AssetManager,
    netUtils: GodotNetUtils,
    directoryAccessHandler: DirectoryAccessHandler,
    fileAccessHandler: FileAccessHandler,
    godotIO: GodotPlatformIO,
  ): Boolean

  /** The directory JavaScript chose for `user://`, or `null` for the default. Can be called on any thread. */
  @JvmStatic
  external fun getUserDataDir(): String?

  /** Starts calling [onEngineStateChanged]. */
  @JvmStatic
  external fun observeEngineState()

  /** Called from C++ when [shouldTick] or [getTargetMaxFps] may have changed. */
  @JvmStatic
  fun onEngineStateChanged() = GodotFrameDriver.update()

  // Frames and lifecycle

  @JvmStatic
  external fun shouldTick(): Boolean

  /** 0 without a limit. */
  @JvmStatic
  external fun getTargetMaxFps(): Double

  @JvmStatic
  external fun stepFrame(deltaSeconds: Double): Boolean

  @JvmStatic
  external fun setDisplayRefreshRate(framesPerSecond: Double)

  @JvmStatic
  external fun onAppPause()

  @JvmStatic
  external fun onAppResume()

  @JvmStatic
  external fun onLowMemory()

  /** Fills [out] with the 10 fields of [GodotFrameStats]. Returns `false` if the engine is not running. */
  @JvmStatic
  external fun getFrameStats(out: DoubleArray): Boolean

  // Views

  /** Keeps [events] until [destroyView]. */
  @JvmStatic
  external fun createView(events: GodotNativeViewEvents): Long

  @JvmStatic
  external fun destroyView(view: Long)

  @JvmStatic
  external fun attachSurface(
    view: Long,
    windowName: String?,
    surface: Surface,
    width: Int,
    height: Int,
    scale: Double,
    isTransparent: Boolean,
  ): Boolean

  @JvmStatic
  external fun resizeSurface(view: Long, width: Int, height: Int, scale: Double)

  /** Godot does not use the surface once this returns. */
  @JvmStatic
  external fun detachSurface(view: Long, isLost: Boolean)

  @JvmStatic
  external fun setViewPaused(view: Long, isPaused: Boolean)

  /** 0 follows the engine. */
  @JvmStatic
  external fun setViewMaxFps(view: Long, maxFps: Double)

  @JvmStatic
  external fun captureFrame(view: Long, capture: GodotFrameCapture)

  // Input

  @JvmStatic
  external fun inputTouch(
    windowName: String?,
    id: Int,
    phase: Int,
    x: Double,
    y: Double,
    pressure: Double,
    isDoubleTap: Boolean,
  )

  @JvmStatic
  external fun inputKey(
    windowName: String?,
    keycode: Int,
    physicalKeycode: Int,
    unicode: Int,
    isPressed: Boolean,
    isEcho: Boolean,
    modifiers: Int,
  )

  @JvmStatic
  external fun inputText(windowName: String?, text: String)

  @JvmStatic
  external fun releaseAllInput(windowName: String?)
}

/** The callbacks of one view, called from C++ on the main thread and never inside a call to [GodotNative]. */
@Keep
@DoNotStrip
internal interface GodotNativeViewEvents {
  /** The first frame of a newly attached surface is visible. */
  fun onNativeReady()

  fun onNativeResize(width: Int, height: Int, scale: Double)

  fun onNativeSurfaceLost()

  fun onNativeError(message: String)
}
