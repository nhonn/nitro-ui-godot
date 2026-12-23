package com.margelo.nitro.nitrouigodot

import androidx.annotation.Keep
import com.facebook.proguard.annotations.DoNotStrip
import com.margelo.nitro.core.ArrayBuffer
import com.margelo.nitro.core.Callback
import com.margelo.nitro.core.ErrorSource
import com.margelo.nitro.core.GlobalErrorHandler
import com.margelo.nitro.core.Promise
import com.margelo.nitro.core.callSync
import com.margelo.nitro.renderer.AndroidHost
import com.margelo.nitro.renderer.HybridGestureRecognizerSpec
import com.margelo.nitro.renderer.NativeView
import com.margelo.nitro.renderer.ViewOperations
import com.margelo.nitro.renderer.ViewState

@Keep
@DoNotStrip
class HybridGodotView
private constructor(private val host: GodotHostView, override val nativeState: ViewState) :
  HybridGodotViewSpec(), NativeView, ViewOperations by nativeState {
  init {
    nativeState.bind(this)
    host.bind(this, Events())
  }

  override var onReady: Callback<() -> Unit>? = null
  override var onResize: Callback<(size: GodotSurfaceSize) -> Unit>? = null
  override var onSurfaceLost: Callback<() -> Unit>? = null
  override var onFrameStats: Callback<(stats: GodotFrameStats) -> Unit>? = null
  override var onError: Callback<(error: Throwable) -> Unit>? = null

  // Props

  override var windowName: String?
    get() = host.windowName
    set(value) {
      host.windowName = value
    }

  override var paused: Boolean
    get() = host.isPaused
    set(value) {
      host.isPaused = value
    }

  override var transparent: Boolean
    get() = host.isTransparent
    set(value) {
      host.isTransparent = value
    }

  override var maxFps: Double?
    get() = host.maxFps
    set(value) {
      host.maxFps = value
    }

  override var contentScaleFactor: Double?
    get() = host.renderScale
    set(value) {
      host.renderScale = value
    }

  override var touchEnabled: Boolean
    get() = host.isTouchEnabled
    set(value) {
      host.isTouchEnabled = value
    }

  override var keyboardEnabled: Boolean
    get() = host.isKeyboardEnabled
    set(value) {
      host.isKeyboardEnabled = value
    }

  override var gesturePolicy: GodotGesturePolicy
    get() = host.gesturePolicy
    set(value) {
      host.gesturePolicy = value
    }

  // Methods

  override fun focus(): Boolean = host.focus()

  override fun blur(): Boolean = host.blur()

  override fun captureFrame(): Promise<ArrayBuffer> = host.captureFrame()

  // Events

  private inner class Events : GodotHostViewEvents {
    override fun onNativeReady() {
      host.isReady = true
      report { onReady?.callSync() }
    }

    override fun onNativeResize(width: Int, height: Int, scale: Double) {
      val size = GodotSurfaceSize(width.toDouble(), height.toDouble(), scale)
      report { onResize?.callSync(size) }
    }

    override fun onNativeSurfaceLost() = report { onSurfaceLost?.callSync() }

    override fun onNativeError(message: String) = report { onError?.callSync(IllegalStateException(message)) }

    override val wantsFrameStats get() = onFrameStats != null && host.isReady && !host.isPaused

    override fun onFrameStats(stats: GodotFrameStats) = report { onFrameStats?.callSync(stats) }
  }

  /** Runs a JavaScript callback. Its errors have no caller to go to. */
  private inline fun report(callback: () -> Unit) {
    try {
      callback()
    } catch (error: Throwable) {
      GlobalErrorHandler.reportError(ErrorSource.UI_CALLBACK, error)
    }
  }

  // Ownership

  /**
   * Also breaks the cycle of a callback that captures this view once React deletes the view.
   *
   * The renderer never disposes a deleted view. Its only signal is that it clears the gestures of every view in the
   * deleted subtree, after removing the subtree from the window.
   */
  override fun setGestureRecognizers(gestureRecognizers: Array<HybridGestureRecognizerSpec>?) {
    nativeState.setGestureRecognizers(gestureRecognizers)
    if (gestureRecognizers.isNullOrEmpty() && host.isDeleted) releaseCallbacks()
  }

  private fun releaseCallbacks() {
    onReady = null
    onResize = null
    onSurfaceLost = null
    onFrameStats = null
    onError = null
  }

  override fun dispose() {
    releaseCallbacks()
    host.dispose()
    super.dispose()
  }

  companion object : HybridGodotViewSpec.Companion {
    override fun constructor(): HybridGodotView {
      val host = GodotHostView(AndroidHost.context)
      return HybridGodotView(host, ViewState(host))
    }
  }
}
