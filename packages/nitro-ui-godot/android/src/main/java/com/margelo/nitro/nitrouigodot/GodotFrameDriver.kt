package com.margelo.nitro.nitrouigodot

import android.app.Application
import android.hardware.display.DisplayManager
import android.os.Handler
import android.os.Looper
import android.os.SystemClock
import android.view.Choreographer
import android.view.Display

/** Gets the engine's stats about once per second while frames run. */
internal interface GodotFrameStatsListener {
  /** Whether to include the listener now. Reading the stats is skipped if nobody wants them. */
  val wantsFrameStats: Boolean

  fun onFrameStats(stats: GodotFrameStats)
}

/** Runs Godot's frames on the main thread, in sync with the display, while the engine needs them. */
internal object GodotFrameDriver : Choreographer.FrameCallback, DisplayManager.DisplayListener {
  private const val NANOS_PER_SECOND = 1_000_000_000.0
  private const val NANOS_PER_MILLI = 1_000_000.0

  private val statsListeners = LinkedHashSet<GodotFrameStatsListener>()
  private val statsValues = DoubleArray(10)
  private lateinit var displays: DisplayManager
  private var refreshRate = 60.0

  /** Whether a frame runs right now. It decides about the next one when it ends. */
  private var isStepping = false

  /** The time of the previous frame callback, or 0 after a break. */
  private var lastFrameNanos = 0L

  /** When the last scheduled frame is due with a frame rate limit, or 0 after a break. */
  private var dueNanos = 0.0
  private var lastStatsNanos = 0L

  fun install(application: Application) {
    displays = application.getSystemService(DisplayManager::class.java)
    displays.registerDisplayListener(this, Handler(Looper.getMainLooper()))
    updateRefreshRate()
    GodotNative.observeEngineState()
    update()
  }

  fun addStatsListener(listener: GodotFrameStatsListener) {
    statsListeners.add(listener)
  }

  fun removeStatsListener(listener: GodotFrameStatsListener) {
    statsListeners.remove(listener)
  }

  /** Starts, stops or reschedules frames after the engine's state changed. */
  fun update() {
    if (isStepping) return
    val choreographer = Choreographer.getInstance()
    choreographer.removeFrameCallback(this)
    if (GodotNative.shouldTick()) {
      dueNanos = 0.0
      choreographer.postFrameCallback(this)
    } else {
      stop()
    }
  }

  private fun stop() {
    lastFrameNanos = 0
    lastStatsNanos = 0
    dueNanos = 0.0
  }

  override fun doFrame(frameTimeNanos: Long) {
    val deltaSeconds = if (lastFrameNanos == 0L) 0.0 else (frameTimeNanos - lastFrameNanos) / NANOS_PER_SECOND
    lastFrameNanos = frameTimeNanos
    isStepping = true
    try {
      if (GodotNative.stepFrame(deltaSeconds)) reportStats(frameTimeNanos)
    } finally {
      isStepping = false
      // The frame or a listener may have paused or stopped the engine.
      if (GodotNative.shouldTick()) schedule(frameTimeNanos) else stop()
    }
  }

  /**
   * The core skips display refreshes that come too early for the frame rate limit. This also avoids waking up for them:
   * it waits until half a refresh before the next frame is due, so the closest refresh runs it.
   */
  private fun schedule(frameTimeNanos: Long) {
    val choreographer = Choreographer.getInstance()
    val maxFps = GodotNative.getTargetMaxFps()
    if (maxFps <= 0 || maxFps >= refreshRate) {
      dueNanos = 0.0
      choreographer.postFrameCallback(this)
      return
    }
    val interval = NANOS_PER_SECOND / maxFps
    // Counting from the due time keeps the average rate exact. After a slow frame it starts over.
    dueNanos += interval
    if (dueNanos <= frameTimeNanos) dueNanos = frameTimeNanos + interval
    val halfRefresh = NANOS_PER_SECOND / refreshRate / 2
    val delayMillis = ((dueNanos - halfRefresh) / NANOS_PER_MILLI).toLong() - SystemClock.uptimeMillis()
    choreographer.postFrameCallbackDelayed(this, delayMillis.coerceAtLeast(0))
  }

  private fun reportStats(frameTimeNanos: Long) {
    if (lastStatsNanos == 0L) lastStatsNanos = frameTimeNanos
    if (frameTimeNanos - lastStatsNanos < NANOS_PER_SECOND) return
    lastStatsNanos = frameTimeNanos
    // A listener can remove itself.
    val listeners = statsListeners.filter { it.wantsFrameStats }
    if (listeners.isEmpty() || !GodotNative.getFrameStats(statsValues)) return
    val (fps, processTimeMs, physicsTimeMs, framesDrawn, drawCallCount) = statsValues
    val stats =
      GodotFrameStats(
        fps = fps,
        processTimeMs = processTimeMs,
        physicsTimeMs = physicsTimeMs,
        framesDrawn = framesDrawn,
        drawCallCount = drawCallCount,
        primitiveCount = statsValues[5],
        objectCount = statsValues[6],
        nodeCount = statsValues[7],
        staticMemoryBytes = statsValues[8],
        videoMemoryBytes = statsValues[9],
      )
    for (listener in listeners) listener.onFrameStats(stats)
  }

  private fun updateRefreshRate() {
    val display = displays.getDisplay(Display.DEFAULT_DISPLAY) ?: return
    refreshRate = display.refreshRate.toDouble()
    GodotNative.setDisplayRefreshRate(refreshRate)
  }

  override fun onDisplayChanged(displayId: Int) {
    if (displayId == Display.DEFAULT_DISPLAY) updateRefreshRate()
  }

  override fun onDisplayAdded(displayId: Int) {}

  override fun onDisplayRemoved(displayId: Int) {}
}
