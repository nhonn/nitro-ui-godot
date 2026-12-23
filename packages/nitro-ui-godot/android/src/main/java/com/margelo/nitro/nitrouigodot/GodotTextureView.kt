package com.margelo.nitro.nitrouigodot

import android.annotation.SuppressLint
import android.content.Context
import android.graphics.SurfaceTexture
import android.view.Surface
import android.view.TextureView

/** Shows transparent content between the views behind and in front of it. Costs an extra copy per frame. */
@SuppressLint("ViewConstructor")
internal class GodotTextureView(context: Context, private val listener: GodotSurfaceListener) :
  TextureView(context), TextureView.SurfaceTextureListener, GodotSurface {
  override val view get() = this

  private var surface: Surface? = null
  private var surfaceWidth = 0
  private var surfaceHeight = 0

  init {
    isOpaque = false
    surfaceTextureListener = this
  }

  override fun setSurfaceSize(width: Int, height: Int, followsView: Boolean) {
    if (surfaceWidth == width && surfaceHeight == height) return
    surfaceWidth = width
    surfaceHeight = height
    applySurfaceSize()
  }

  private fun applySurfaceSize() {
    val current = surface ?: return
    surfaceTexture?.setDefaultBufferSize(surfaceWidth, surfaceHeight)
    listener.onSurfaceChanged(current, surfaceWidth, surfaceHeight)
  }

  override fun onSurfaceTextureAvailable(texture: SurfaceTexture, width: Int, height: Int) {
    surface = Surface(texture)
    applySurfaceSize()
  }

  // TextureView sets the texture to its own size when that changes.
  override fun onSurfaceTextureSizeChanged(texture: SurfaceTexture, width: Int, height: Int) = applySurfaceSize()

  override fun onSurfaceTextureDestroyed(texture: SurfaceTexture): Boolean {
    listener.onSurfaceDestroyed()
    surface?.release()
    surface = null
    return true
  }

  override fun onSurfaceTextureUpdated(texture: SurfaceTexture) {}
}
