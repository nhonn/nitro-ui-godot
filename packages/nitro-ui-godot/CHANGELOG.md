# Changelog

All notable changes to `nitro-ui-godot` are documented here. The format follows [Keep a Changelog](https://keepachangelog.com/en/1.1.0/), and versions follow [Semantic Versioning](https://semver.org/spec/v2.0.0.html). Until 1.0, minor versions may contain breaking changes.

## [Unreleased]

### Fixed

- On iOS, a project that uses the compatibility renderer (OpenGL ES) was drawn upside down. This includes every project on the simulator. The fix is in the Godot engine, so it needs the next engine release.

## [0.1.1] - 2026-12-23

### Fixed

- Native builds failed without a local engine build, because the prebuilt Godot engine that `godot.json` pins was not published. The release `godot-v4.8.0-nitro.1` now exists, and `godot.json` has its checksums.

## [0.1.0] - 2026-12-23

The first release.

### Added

- Godot 4.8 embedded as a library on iOS and Android, with scripts in `godot/scripts/` that build it from source.
- `GodotView`, which shows a window of the running engine and lays out its children on top. It has a frame rate limit, a render scale, transparency, gesture policies and PNG capture.
- `GodotEngine` and `GodotInstance` to start, pause, step, stop and restart the engine, load packs and scenes, send input, observe frames, logs and errors, and show several windows.
- `GodotObject` and `wrapGodotObject` to read properties, call methods and observe signals of any Godot object, including script members.
- `getGodotSingleton` and `wrapGodotClass` for engine singletons and static methods.
- Conversions for every Godot `Variant` type, with helpers such as `vec2` and `color`, and type guards. Packed number arrays read from Godot share its memory instead of being copied.
- Generated types for the most used Godot 4.8 classes, enums and signals, exported as `Godot`.
- The hooks `useGodotEngine`, `useGodotSignal`, `useGodotSingleton` and `useGodotFrameStats`.

[Unreleased]: https://github.com/nhonn/nitro-ui-godot/compare/v0.1.1...HEAD
[0.1.1]: https://github.com/nhonn/nitro-ui-godot/releases/tag/v0.1.1
[0.1.0]: https://github.com/nhonn/nitro-ui-godot/releases/tag/v0.1.0
