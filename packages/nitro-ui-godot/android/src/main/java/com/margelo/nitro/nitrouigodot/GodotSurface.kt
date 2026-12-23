package com.margelo.nitro.nitrouigodot

import android.view.Surface
import android.view.View

/** A native view with a surface that Godot renders into. */
internal interface GodotSurface {
  val view: View

  /**
   * Sets the size of the surface in pixels. If it differs from the size of the view, Android scales the content.
   * [followsView] is whether it is the size that the view is about to get.
   */
  fun setSurfaceSize(width: Int, height: Int, followsView: Boolean)
}

/** Follows the surface of a [GodotSurface]. */
internal interface GodotSurfaceListener {
  /** The surface was created or resized. */
  fun onSurfaceChanged(surface: Surface, width: Int, height: Int)

  /** The surface is invalid once this returns. */
  fun onSurfaceDestroyed()
}
