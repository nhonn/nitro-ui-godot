# LibGodot looks up these classes and their members by name from native code.
-keep class org.godotengine.godot.** { *; }
# Only Godot's own activity, dialogs and services use its resources, which godot-lib-classes.jar does not contain.
-dontwarn org.godotengine.godot.R
-dontwarn org.godotengine.godot.R$*
