package com.margelo.nitro.nitrouigodot

import android.app.Application
import android.content.ComponentCallbacks2
import android.content.res.Configuration
import androidx.lifecycle.DefaultLifecycleObserver
import androidx.lifecycle.LifecycleOwner
import com.margelo.nitroui.runtime.NitroActivity
import com.margelo.nitroui.runtime.NitroActivityInitializer

/**
 * Prepares Godot's Android host before JavaScript can start the engine, and follows the Activity's lifecycle.
 * `package.json` registers it.
 */
object GodotActivityInitializer : NitroActivityInitializer {
  private var isInstalled = false

  override fun onCreate(activity: NitroActivity) {
    install(activity.application)
    activity.lifecycle.addObserver(ActivityObserver)
  }

  /** Runs once per process. The engine and this setup survive a recreated Activity. */
  private fun install(application: Application) {
    if (isInstalled) return
    isInstalled = true
    GodotAssets.install(application)
    GodotFrameDriver.install(application)
    application.registerComponentCallbacks(MemoryObserver)
  }

  private object ActivityObserver : DefaultLifecycleObserver {
    override fun onResume(owner: LifecycleOwner) = GodotNative.onAppResume()

    override fun onPause(owner: LifecycleOwner) = GodotNative.onAppPause()
  }

  private object MemoryObserver : ComponentCallbacks2 {
    override fun onTrimMemory(level: Int) {
      // Hiding the app is no sign of low memory. The other levels are.
      @Suppress("DEPRECATION")
      val isRunningLow =
        level == ComponentCallbacks2.TRIM_MEMORY_RUNNING_LOW ||
          level == ComponentCallbacks2.TRIM_MEMORY_RUNNING_CRITICAL
      if (isRunningLow || level >= ComponentCallbacks2.TRIM_MEMORY_BACKGROUND) GodotNative.onLowMemory()
    }

    @Deprecated("Android 14 stopped calling this in favor of onTrimMemory.")
    override fun onLowMemory() = GodotNative.onLowMemory()

    override fun onConfigurationChanged(newConfig: Configuration) {}
  }
}
