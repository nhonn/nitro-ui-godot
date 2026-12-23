plugins {
  id("com.android.application")
  id("org.jetbrains.kotlin.android")
  id("com.margelo.nitroui")
}

android {
  namespace = "com.example.example"
  compileSdk = 36
  ndkVersion = "29.0.14206865"
  defaultConfig {
    applicationId = "com.example.example"
    minSdk = 26
    targetSdk = 36
    versionCode = 1
    versionName = "1.0"
  }
  androidResources {
    // Godot seeks inside the project archive, which is slow in a compressed asset.
    noCompress += "zip"
  }
  packaging {
    // LibGodot and the NitroUI runtime both ship the C++ runtime.
    jniLibs { pickFirsts += setOf("**/libc++_shared.so") }
  }
  signingConfigs {
    getByName("debug") {
      storeFile = file("debug.keystore")
      storePassword = "android"
      keyAlias = "androiddebugkey"
      keyPassword = "android"
    }
  }
  buildTypes {
    getByName("debug") {
      signingConfig = signingConfigs.getByName("debug")
    }
    getByName("release") {
      isMinifyEnabled = true
      isShrinkResources = true
      proguardFiles(getDefaultProguardFile("proguard-android-optimize.txt"))
      // Caution! In production, you need to generate your own keystore file.
      // See https://developer.android.com/studio/publish/app-signing.
      signingConfig = signingConfigs.getByName("debug")
    }
  }
}

/** Zips the Godot project into an assets directory. Godot cannot run a project directory from Android assets. */
abstract class PackageGodotDemo : Zip() {
  @get:OutputDirectory abstract val assetsDirectory: DirectoryProperty

  init {
    destinationDirectory.set(assetsDirectory)
  }
}

val packageGodotDemo = tasks.register<PackageGodotDemo>("packageGodotDemo") {
  description = "Packages example/godot as the asset godot-demo.zip."
  archiveFileName.set("godot-demo.zip")
  // `project.godot` must be at the root of the archive.
  from(rootProject.layout.projectDirectory.dir("../godot"))
  exclude(".godot/**", "**/.gitignore", "**/.DS_Store", "README.md")
  isPreserveFileTimestamps = false
  isReproducibleFileOrder = true
}

androidComponents {
  onVariants { variant ->
    val assets = checkNotNull(variant.sources.assets) { "The Godot project requires Android assets." }
    assets.addGeneratedSourceDirectory(packageGodotDemo) { it.assetsDirectory }
  }
}

dependencies {
  val runtime = project(":runtime")
  implementation(runtime)
}
