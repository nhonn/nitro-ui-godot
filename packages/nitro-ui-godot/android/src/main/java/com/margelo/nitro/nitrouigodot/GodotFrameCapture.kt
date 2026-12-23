package com.margelo.nitro.nitrouigodot

import androidx.annotation.Keep
import com.facebook.proguard.annotations.DoNotStrip
import com.margelo.nitro.core.ArrayBuffer
import com.margelo.nitro.core.Promise
import java.nio.ByteBuffer

/** Settles [promise] with a captured frame. C++ calls exactly one of the functions, once. */
@Keep
@DoNotStrip
internal class GodotFrameCapture(private val promise: Promise<ArrayBuffer>) {
  /** [png] is only valid during the call. */
  fun onCaptured(png: ByteBuffer) = promise.resolve(ArrayBuffer.copy(png))

  fun onFailed(message: String) = promise.reject(IllegalStateException(message))
}
