package com.margelo.nitro.nitrouigodot

import android.app.Application
import org.godotengine.godot.io.directory.DirectoryAccessHandler
import org.godotengine.godot.io.file.FileAccessHandler
import org.godotengine.godot.utils.GodotNetUtils

/** Gives Godot access to the app's assets, files and network. */
internal object GodotAssets {
  /**
   * Must run before JavaScript starts the engine. The objects only hold the [application], because Godot keeps them
   * for the rest of the process. If the core rejects them it reports why, and starting the engine fails.
   */
  fun install(application: Application) {
    GodotNative.setHost(
      application.assets,
      GodotNetUtils(application),
      DirectoryAccessHandler(application),
      FileAccessHandler(application),
      GodotPlatformIO(application),
    )
  }
}
