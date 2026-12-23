package com.margelo.nitro.nitrouigodot.input

import android.graphics.PointF
import android.view.MotionEvent
import android.view.ViewConfiguration
import com.margelo.nitro.nitrouigodot.GodotGesturePolicy
import com.margelo.nitro.nitrouigodot.GodotHostView
import com.margelo.nitro.nitrouigodot.GodotNative
import com.margelo.nitro.renderer.AndroidGesture
import com.margelo.nitro.renderer.GestureRecognizerState
import com.margelo.nitro.renderer.GestureRelation
import com.margelo.nitro.renderer.HybridGestureRecognizerSpec
import com.margelo.nitro.renderer.HybridViewSpec
import com.margelo.nitro.renderer.TouchArbiter
import com.margelo.nitro.renderer.ViewState
import kotlin.math.hypot

/**
 * Sends the touches on Godot's surface to the engine.
 *
 * It is a gesture recognizer, so NitroUI's `TouchArbiter` settles which of it and the app's recognizers and scroll
 * views get a touch. The [policy] decides how it takes part:
 * - `godot-first` recognizes as soon as the touch begins, and the others require it to fail.
 * - `ui-first` never recognizes. Another gesture that does prevents this one, which cancels Godot's touches.
 * - `simultaneous` never recognizes either, and runs together with every other gesture.
 */
internal class GodotTouchRecognizer(private val host: GodotHostView) : HybridGestureRecognizerSpec(), AndroidGesture {
  var policy = GodotGesturePolicy.GODOT_FIRST
    set(value) {
      if (field == value) return
      field = value
      cancelTouches()
    }

  override var isEnabled = true
  override var arbiter: TouchArbiter? = null
  override val recognizer get() = this
  override val numberOfTouches get() = touches.size.toDouble()

  override var state = GestureRecognizerState.POSSIBLE
    private set(value) {
      val previous = field
      field = value
      arbiter?.stateChanged(this, previous, value)
    }

  /** The last position of each finger that Godot knows about. */
  private val touches = LinkedHashMap<Int, PointF>()

  // The last tap, to detect a double tap.
  private var downTime = 0L
  private var tapTime = 0L
  private var tapX = 0f
  private var tapY = 0f

  /** Whether the last finger was lifted, but a recognizer may still claim the touch. */
  private var isEnding = false
  private val endTouches = Runnable { finishEnding() }

  override fun onTouch(host: ViewState, event: MotionEvent) {
    if (!isEnabled) {
      cancelTouches()
      return
    }
    val index = event.actionIndex
    when (event.actionMasked) {
      MotionEvent.ACTION_DOWN -> {
        finishEnding()
        // Android dropped the end of an earlier touch.
        cancelTouches()
        state = GestureRecognizerState.POSSIBLE
        begin(event, index, isDoubleTap(event))
        if (policy == GodotGesturePolicy.GODOT_FIRST) state = GestureRecognizerState.BEGAN
      }
      MotionEvent.ACTION_POINTER_DOWN -> if (state.isRunning) begin(event, index, isDoubleTap = false)
      MotionEvent.ACTION_MOVE -> move(event)
      MotionEvent.ACTION_POINTER_UP -> {
        val isCancelled = event.flags and MotionEvent.FLAG_CANCELED != 0
        end(event.getPointerId(index), if (isCancelled) GodotNative.TOUCH_CANCELLED else GodotNative.TOUCH_ENDED)
      }
      MotionEvent.ACTION_UP -> {
        move(event)
        rememberTap(event)
        // Recognizers of the surrounding views get this event after this one, and a tap claims the touch only then.
        if (policy == GodotGesturePolicy.UI_FIRST && touches.isNotEmpty()) {
          isEnding = true
          this.host.post(endTouches)
        } else {
          endAll(GodotNative.TOUCH_ENDED)
        }
      }
      MotionEvent.ACTION_CANCEL -> cancelTouches()
    }
  }

  private val GestureRecognizerState.isRunning
    get() =
      this == GestureRecognizerState.POSSIBLE ||
        this == GestureRecognizerState.BEGAN ||
        this == GestureRecognizerState.CHANGED

  private fun begin(event: MotionEvent, index: Int, isDoubleTap: Boolean) {
    val id = event.getPointerId(index)
    val position = PointF(event.getX(index), event.getY(index))
    touches[id] = position
    host.sendTouch(id, GodotNative.TOUCH_BEGAN, position.x, position.y, event.pressureOf(index), isDoubleTap)
  }

  private fun move(event: MotionEvent) {
    for (index in 0 until event.pointerCount) {
      val id = event.getPointerId(index)
      // Another gesture may have claimed the touch.
      val position = touches[id] ?: continue
      val x = event.getX(index)
      val y = event.getY(index)
      // A move event contains every finger, also those that rest.
      if (position.x == x && position.y == y) continue
      position.set(x, y)
      host.sendTouch(id, GodotNative.TOUCH_MOVED, x, y, event.pressureOf(index), isDoubleTap = false)
    }
  }

  private fun end(id: Int, phase: Int) {
    val position = touches.remove(id) ?: return
    host.sendTouch(id, phase, position.x, position.y, pressure = 0f, isDoubleTap = false)
  }

  private fun endAll(phase: Int) {
    isEnding = false
    host.removeCallbacks(endTouches)
    for (id in touches.keys.toList()) end(id, phase)
    state =
      when {
        state == GestureRecognizerState.POSSIBLE -> GestureRecognizerState.FAILED
        !state.isRunning -> return
        phase == GodotNative.TOUCH_CANCELLED -> GestureRecognizerState.CANCELLED
        else -> GestureRecognizerState.ENDED
      }
  }

  private fun finishEnding() {
    if (isEnding) endAll(GodotNative.TOUCH_ENDED)
  }

  /** Cancels every touch that Godot knows about. The fingers that are down are ignored until all are lifted. */
  fun cancelTouches() {
    if (touches.isNotEmpty()) endAll(GodotNative.TOUCH_CANCELLED)
  }

  private fun MotionEvent.pressureOf(index: Int) = getPressure(index).coerceIn(0f, 1f)

  // Double taps

  private fun isDoubleTap(event: MotionEvent): Boolean {
    downTime = event.eventTime
    val slop = ViewConfiguration.get(host.context).scaledDoubleTapSlop
    val isNear = hypot(event.x - tapX, event.y - tapY) <= slop
    val isDoubleTap = tapTime != 0L && isNear && event.eventTime - tapTime <= ViewConfiguration.getDoubleTapTimeout()
    // A third tap starts over.
    tapTime = 0
    isSecondTap = isDoubleTap
    return isDoubleTap
  }

  private var isSecondTap = false

  private fun rememberTap(event: MotionEvent) {
    if (isSecondTap || event.eventTime - downTime > ViewConfiguration.getTapTimeout()) return
    tapTime = event.eventTime
    tapX = event.x
    tapY = event.y
  }

  // Arbitration

  override fun relates(relation: GestureRelation, other: HybridGestureRecognizerSpec): Boolean =
    when (relation) {
      GestureRelation.RECOGNIZE_SIMULTANEOUSLY -> policy == GodotGesturePolicy.SIMULTANEOUS
      GestureRelation.REQUIRE_FAILURE_OF -> false
      GestureRelation.BE_REQUIRED_TO_FAIL_BY -> policy == GodotGesturePolicy.GODOT_FIRST
    }

  override fun prevent() = cancelTouches()

  override fun cancel(view: HybridViewSpec) = cancelTouches()

  override fun dispose() {
    cancelTouches()
    arbiter?.remove(this)
    super.dispose()
  }
}
