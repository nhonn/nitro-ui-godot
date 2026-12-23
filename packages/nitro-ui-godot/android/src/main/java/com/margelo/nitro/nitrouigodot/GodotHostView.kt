package com.margelo.nitro.nitrouigodot

import android.annotation.SuppressLint
import android.content.Context
import android.graphics.Rect
import android.view.KeyEvent
import android.view.Surface
import android.view.inputmethod.EditorInfo
import android.view.inputmethod.InputConnection
import android.view.inputmethod.InputMethodManager
import com.margelo.nitro.core.ArrayBuffer
import com.margelo.nitro.core.Promise
import com.margelo.nitro.nitrouigodot.input.GodotInputConnection
import com.margelo.nitro.nitrouigodot.input.GodotKeyboard
import com.margelo.nitro.nitrouigodot.input.GodotTouchRecognizer
import com.margelo.nitro.renderer.Frame
import com.margelo.nitro.renderer.HybridViewSpec
import com.margelo.nitro.renderer.NitroViewGroup
import com.margelo.nitro.renderer.ViewState
import java.lang.ref.WeakReference
import kotlin.math.roundToInt

/** What a [GodotHostView] tells its owner while it is in a window. */
internal interface GodotHostViewEvents : GodotNativeViewEvents, GodotFrameStatsListener

/**
 * Shows a window of the engine below the view's React children, and sends it touches and keys.
 *
 * The view is registered in the engine core only while it is in a window. The renderer never tells a view that it was
 * deleted, so this leaves nothing behind in the core.
 */
@SuppressLint("ViewConstructor")
internal class GodotHostView(context: Context) : NitroViewGroup(context), GodotSurfaceListener {
  private lateinit var owner: HybridViewSpec
  private lateinit var events: GodotHostViewEvents

  /** The view in the core, or 0 outside of a window. */
  private var nativeView = 0L
  private var isDisposed = false

  /** The first child, and its state in the renderer. */
  private var content: GodotSurface? = null
  private var contentState: ViewState? = null

  /** The surface Godot renders into, or `null` if there is none. */
  private var surface: Surface? = null
  private var isAttached = false
  private var surfaceWidth = 0
  private var surfaceHeight = 0

  private val keyboard = GodotKeyboard()
  private val touches = GodotTouchRecognizer(this)

  init {
    defaultFocusHighlightEnabled = false
    setCanFocus(false)
  }

  fun bind(owner: HybridViewSpec, events: GodotHostViewEvents) {
    this.owner = owner
    this.events = events
  }

  /** Removes the view from the engine for good. */
  fun dispose() {
    if (isDisposed) return
    isDisposed = true
    clearFocus()
    removeContent()
    destroyNativeView()
  }

  // Properties

  /** The window to show, or `null` for the main window. */
  var windowName: String? = null
    set(value) {
      if (field == value) return
      // Input that started in the previous window also ends there.
      touches.cancelTouches()
      keyboard.releaseAll()
      field = value
      keyboard.windowName = value
      if (isAttached) {
        isAttached = false
        updateSurface()
      }
    }

  var isPaused = false
    set(value) {
      if (field == value) return
      field = value
      if (nativeView != 0L) GodotNative.setViewPaused(nativeView, value)
    }

  var isTransparent = false
    set(value) {
      if (field == value) return
      field = value
      if (content == null) return
      removeContent()
      addContent()
    }

  var maxFps: Double? = null
    set(value) {
      if (field == value) return
      field = value
      if (nativeView != 0L) GodotNative.setViewMaxFps(nativeView, value ?: 0.0)
    }

  /** Pixels rendered per point, or `null` for the screen's scale. */
  var renderScale: Double? = null
    set(value) {
      if (field == value) return
      field = value
      if (width > 0 && height > 0) updateSurfaceSize(width, height)
    }

  var isTouchEnabled = true
    set(value) {
      if (field == value) return
      field = value
      updateTouchHandling()
    }

  var gesturePolicy: GodotGesturePolicy by touches::policy

  var isKeyboardEnabled = true
    set(value) {
      if (field == value) return
      field = value
      if (!value) blur()
    }

  // Lifecycle

  override fun onAttachedToWindow() {
    super.onAttachedToWindow()
    if (isDisposed) return
    // Android attaches the children after this, and creates their surfaces later.
    nativeView = GodotNative.createView(events)
    if (isPaused) GodotNative.setViewPaused(nativeView, true)
    maxFps?.let { GodotNative.setViewMaxFps(nativeView, it) }
    GodotFrameDriver.addStatsListener(events)
    if (content == null) addContent()
  }

  override fun onDetachedFromWindow() {
    lastRoot = WeakReference(findRoot())
    // The children were detached before this, so the surface is already gone.
    destroyNativeView()
    super.onDetachedFromWindow()
  }

  /** The topmost view above this one when it last left a window. */
  private var lastRoot: WeakReference<HybridViewSpec>? = null

  /**
   * Whether React deleted the view after it was in a window. It takes a view out of the window before it separates it
   * from its parent, so [lastRoot] is still the root of the screen. A view on a hidden screen still has that root.
   */
  val isDeleted: Boolean
    get() {
      val root = lastRoot ?: return false
      return !isAttachedToWindow && root.get() !== findRoot()
    }

  private fun findRoot(): HybridViewSpec {
    var root = owner
    while (true) root = ViewState.of(root).parent ?: return root
  }

  private fun destroyNativeView() {
    if (nativeView == 0L) return
    detachSurface(isLost = false)
    GodotFrameDriver.removeStatsListener(events)
    GodotNative.destroyView(nativeView)
    nativeView = 0L
  }

  private fun addContent() {
    if (isDisposed) return
    val next = if (isTransparent) GodotTextureView(context, this) else GodotSurfaceView(context, this)
    // The renderer's layout and gestures need a state on each child.
    val state = ViewState(next.view)
    state.bind(owner)
    // The host shows the background, which would cover the surface here.
    if (!isTransparent) next.view.background = null
    content = next
    contentState = state
    updateTouchHandling()
    addView(next.view, 0)
  }

  private fun removeContent() {
    val current = content ?: return
    // Before the view loses its surface, or the core would report it as lost.
    detachSurface(isLost = false)
    contentState?.setGestureRecognizers(null)
    content = null
    contentState = null
    removeView(current.view)
  }

  // Layout

  override fun onMeasure(widthMeasureSpec: Int, heightMeasureSpec: Int) {
    val state = contentState
    val surfaceView = content?.view
    if (state == null || surfaceView == null) {
      super.onMeasure(widthMeasureSpec, heightMeasureSpec)
      return
    }
    val frame = (tag as ViewState).layoutFrame
    val width = resolvePixels(widthMeasureSpec, frame.width)
    val height = resolvePixels(heightMeasureSpec, frame.height)
    state.layoutFrame = Frame(0.0, 0.0, width / state.density.toDouble(), height / state.density.toDouble())
    if (width > 0 && height > 0) updateSurfaceSize(width, height)
    super.onMeasure(widthMeasureSpec, heightMeasureSpec)
    // While the renderer applies its own layout, the call above skips the children. It never lays out this one.
    surfaceView.measure(
      MeasureSpec.makeMeasureSpec(width, MeasureSpec.EXACTLY),
      MeasureSpec.makeMeasureSpec(height, MeasureSpec.EXACTLY),
    )
  }

  private fun resolvePixels(measureSpec: Int, points: Double): Int {
    if (MeasureSpec.getMode(measureSpec) != MeasureSpec.UNSPECIFIED) return MeasureSpec.getSize(measureSpec)
    return (points * resources.displayMetrics.density).roundToInt().coerceAtLeast(0)
  }

  // Surface

  /** Pixels rendered per point. */
  private val scale: Double
    get() = renderScale?.takeIf { it.isFinite() && it > 0 } ?: resources.displayMetrics.density.toDouble()

  /** Sets the size of the surface for a view of [width] x [height] pixels. */
  private fun updateSurfaceSize(width: Int, height: Int) {
    val ratio = scale / resources.displayMetrics.density
    val scaledWidth = (width * ratio).roundToInt().coerceIn(1, MAX_PIXEL_LENGTH)
    val scaledHeight = (height * ratio).roundToInt().coerceIn(1, MAX_PIXEL_LENGTH)
    val followsView = scaledWidth == width && scaledHeight == height
    content?.setSurfaceSize(scaledWidth, scaledHeight, followsView)
  }

  override fun onSurfaceChanged(surface: Surface, width: Int, height: Int) {
    this.surface = surface
    surfaceWidth = width
    surfaceHeight = height
    updateSurface()
  }

  override fun onSurfaceDestroyed() = detachSurface(isLost = true)

  /** Attaches the surface, or resizes it. */
  private fun updateSurface() {
    val current = surface ?: return
    if (nativeView == 0L || surfaceWidth <= 0 || surfaceHeight <= 0) return
    if (isAttached) {
      GodotNative.resizeSurface(nativeView, surfaceWidth, surfaceHeight, scale)
      return
    }
    isReady = false
    isAttached =
      GodotNative.attachSurface(nativeView, windowName, current, surfaceWidth, surfaceHeight, scale, isTransparent)
  }

  private fun detachSurface(isLost: Boolean) {
    surface = null
    isReady = false
    touches.cancelTouches()
    if (!isAttached) return
    isAttached = false
    GodotNative.detachSurface(nativeView, isLost)
  }

  /** Whether the current surface shows a frame. */
  var isReady = false

  fun captureFrame(): Promise<ArrayBuffer> {
    if (nativeView == 0L) return Promise.rejected(IllegalStateException("The view has no surface."))
    val promise = Promise<ArrayBuffer>()
    GodotNative.captureFrame(nativeView, GodotFrameCapture(promise))
    return promise
  }

  // Touches

  /** The surface handles the touches, so those on React children don't reach Godot. */
  private fun updateTouchHandling() {
    contentState?.setGestureRecognizers(if (isTouchEnabled) arrayOf(touches) else null)
  }

  /** [x] and [y] are in pixels of the view. */
  fun sendTouch(id: Int, phase: Int, x: Float, y: Float, pressure: Float, isDoubleTap: Boolean) {
    if (width == 0 || height == 0) return
    val surfaceX = x.toDouble() * surfaceWidth / width
    val surfaceY = y.toDouble() * surfaceHeight / height
    GodotNative.inputTouch(windowName, id, phase, surfaceX, surfaceY, pressure.toDouble(), isDoubleTap)
  }

  // Keyboard

  /**
   * The view can only have focus from [focus] until it loses it. With a hardware keyboard, Android would otherwise
   * focus it as soon as it appears, and again after [blur].
   */
  private fun setCanFocus(canFocus: Boolean) {
    isFocusable = canFocus
    isFocusableInTouchMode = canFocus
  }

  /** Focuses the view and shows the software keyboard. */
  fun focus(): Boolean {
    if (!isKeyboardEnabled || isDisposed || !isAttachedToWindow) return false
    setCanFocus(true)
    if (!requestFocus()) {
      setCanFocus(false)
      return false
    }
    context.getSystemService(InputMethodManager::class.java).showSoftInput(this, InputMethodManager.SHOW_IMPLICIT)
    return true
  }

  fun blur(): Boolean {
    if (isFocused) {
      context.getSystemService(InputMethodManager::class.java).hideSoftInputFromWindow(windowToken, 0)
      clearFocus()
    }
    return !isFocused
  }

  override fun onFocusChanged(gainFocus: Boolean, direction: Int, previouslyFocusedRect: Rect?) {
    super.onFocusChanged(gainFocus, direction, previouslyFocusedRect)
    if (gainFocus) return
    keyboard.releaseAll()
    setCanFocus(false)
  }

  override fun onWindowFocusChanged(hasWindowFocus: Boolean) {
    super.onWindowFocusChanged(hasWindowFocus)
    // Another window gets the end of these key presses.
    if (!hasWindowFocus && isFocused) keyboard.releaseAll()
  }

  override fun onKeyDown(keyCode: Int, event: KeyEvent): Boolean =
    isKeyboardEnabled && keyboard.press(keyCode, event) || super.onKeyDown(keyCode, event)

  override fun onKeyUp(keyCode: Int, event: KeyEvent): Boolean =
    isKeyboardEnabled && keyboard.release(keyCode, event) || super.onKeyUp(keyCode, event)

  override fun onCheckIsTextEditor(): Boolean = isKeyboardEnabled

  override fun onCreateInputConnection(outAttrs: EditorInfo): InputConnection? {
    if (!isKeyboardEnabled) return null
    GodotInputConnection.configure(outAttrs)
    return GodotInputConnection(this, keyboard)
  }

  private companion object {
    /** The largest texture that common GPUs can render into. */
    const val MAX_PIXEL_LENGTH = 16384
  }
}
