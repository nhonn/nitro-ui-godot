package com.margelo.nitro.nitrouigodot

import android.annotation.SuppressLint
import android.content.Context
import android.graphics.PixelFormat
import android.view.SurfaceHolder
import android.view.SurfaceView

/**
 * Shows opaque content, which is the fastest way to show it.
 *
 * Its surface is a layer behind the app's window, and the view cuts a hole into the window. Views on top of it are
 * drawn as usual, but it cannot show the views behind it. [GodotTextureView] can.
 */
@SuppressLint("ViewConstructor")
internal class GodotSurfaceView(context: Context, private val listener: GodotSurfaceListener) :
  SurfaceView(context), SurfaceHolder.Callback, GodotSurface {
  override val view get() = this

  init {
    // Godot also writes alpha, which must not blend with what is behind the window.
    holder.setFormat(PixelFormat.RGBX_8888)
    holder.addCallback(this)
  }

  override fun setSurfaceSize(width: Int, height: Int, followsView: Boolean) {
    if (followsView) holder.setSizeFromLayout() else holder.setFixedSize(width, height)
  }

  // Always followed by `surfaceChanged`, which has the size.
  override fun surfaceCreated(holder: SurfaceHolder) {}

  override fun surfaceChanged(holder: SurfaceHolder, format: Int, width: Int, height: Int) =
    listener.onSurfaceChanged(holder.surface, width, height)

  override fun surfaceDestroyed(holder: SurfaceHolder) = listener.onSurfaceDestroyed()
}
