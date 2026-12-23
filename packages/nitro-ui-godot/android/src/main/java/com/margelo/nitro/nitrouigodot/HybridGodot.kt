package com.margelo.nitro.nitrouigodot

import androidx.annotation.Keep
import com.facebook.proguard.annotations.DoNotStrip
import com.margelo.nitro.core.Promise
import kotlinx.coroutines.CoroutineScope
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.SupervisorJob

@Keep
@DoNotStrip
class HybridGodot : HybridGodotSpec() {
  companion object : HybridGodotSpec.Companion {
    private val scope = CoroutineScope(SupervisorJob() + Dispatchers.Default)

    override fun add(a: Double, b: Double): Double = a + b

    override fun greet(name: String): Promise<String> {
      return Promise.async(scope) { "Hi, $name!" }
    }
  }
}
