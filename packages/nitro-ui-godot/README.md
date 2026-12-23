# nitro-ui-godot

[Godot Engine](https://godotengine.org) 4.8 for [NitroUI](https://nitro-ui.com) apps on iOS and Android. It shows a Godot project in a native view, and reads and controls its nodes from TypeScript with synchronous, typed calls.

> **Status:** early development. There is no release yet, and the API can still change. Until the first release, build the engine from source as described in [Build the engine](#build-the-engine).

## Install

```sh
bun add nitro-ui-godot
bun run nitro-ui prepare
```

The NitroUI CLI finds the package through its `nitro.json`, generates its bindings and links its native code.

You need iOS 16 or Android 8.0 (API level 26), `nitro-ui-renderer` 0.6.1 and React 19.2, or newer versions of these.

Then add a Godot project to your app. Export it with the Godot 4.8 editor:

```sh
godot --headless --path my-game --export-pack "Android" game.pck
```

- **iOS:** add `game.pck` to the app target in Xcode, so it is copied into the bundle.
- **Android:** put `game.pck` into `android/app/src/main/assets/`.

<details>
<summary>If your NitroUI release pins another <code>nitro-core</code></summary>

The package depends on `nitro-core` `1.0.0-alpha.nightly.137.gd4793c40b8b8` exactly, which matches NitroUI 0.6.1 and 0.7.0. The NitroUI CLI requires every module to resolve the same `nitro-core` as the SDK. An app on another nightly must override both packages in its `package.json`:

```json
"overrides": {
  "nitro-core": "<the nightly your NitroUI release pins>",
  "nitrogen": "<the nightly your NitroUI release pins>"
}
```

</details>

## Quick start

```tsx
import { GodotView, resolveBundledPath, useGodotEngine } from 'nitro-ui-godot'
import { Text } from 'nitro-ui-renderer'

export function Game() {
  const { error } = useGodotEngine({ projectPath: resolveBundledPath('game.pck') })

  if (error !== undefined) return <Text>{error.message}</Text>
  return (
    <GodotView layout={{ flex: 1 }}>
      <Text>Drawn by NitroUI, on top of the game</Text>
    </GodotView>
  )
}
```

A process runs one engine, which every component shares. It runs on the main thread, like NitroUI's JavaScript, and keeps running when a view unmounts or JavaScript reloads. Call `stop()` when the app is done with it.

## Talk to Godot

`wrapGodotObject` gives any Godot object camelCase members. Extend a generated type to describe your own script:

```ts
import { vec2, wrapGodotObject, type Godot, type GodotInstance } from 'nitro-ui-godot'

interface Player extends Godot.CharacterBody2D {
  health: number
  takeDamage(amount: number): void
}

export function hurtPlayer(godot: GodotInstance) {
  const root = godot.getRoot()
  if (root === undefined) return
  const node = wrapGodotObject(root, 'Window').getNodeOrNull('Main/Player')
  if (node === null) return

  const player = wrapGodotObject<Player>(node)
  player.position = vec2(10, 20)
  player.once('health_changed', () => console.log(player.health))
  player.takeDamage(5)
}
```

`useGodotEngine` returns the `GodotInstance` as `instance`. In components, observe signals with `useGodotSignal`.

The bridge uses Godot's GDExtension interface, so it needs no code in your project:

- Structured values are tagged copies, such as `{ $type: 'Vector2', x, y }`. Assign a new `position` instead of changing `position.x`.
- References keep resources alive, but not nodes. Once Godot frees a node, `isValid()` returns `false` and other calls throw.
- Script errors don't throw in JavaScript. Observe them with `godot.onError(...)`.

## Share bytes without copying

A `PackedByteArray` read from Godot is an `ArrayBuffer` that shares its memory:

```ts
import type { GodotObject } from 'nitro-ui-godot'

export function sumHeights(terrain: GodotObject): number {
  const heights = new Uint8Array(terrain.getPackedByteArray('get_height_map'))
  return heights.reduce((sum, height) => sum + height, 0)
}
```

Treat the buffer as read-only, and copy it before you change it. Writing to Godot with `setPackedByteArray` copies the bytes once.

## API

| Export                                                                           | Description                                                                              |
| -------------------------------------------------------------------------------- | ---------------------------------------------------------------------------------------- |
| `GodotView`                                                                      | Shows a window of the engine. Handles touches, the keyboard, resizing and PNG capture.   |
| `useGodotEngine(options)`                                                        | Starts the engine and returns `instance`, `isRunning`, `isPaused`, `error` and controls. |
| `useGodotSignal(object, name, handler)`                                          | Observes a signal while the component is mounted.                                        |
| `useGodotSingleton(instance, name)`, `useGodotFrameStats(instance, intervalMs?)` | A typed singleton such as `Input`, and live frame stats.                                 |
| `GodotEngine`                                                                    | Starts and stops the engine, and reports its version and capabilities.                   |
| `GodotInstance`                                                                  | Pausing, frames, scenes, packs, input, logs, errors, frame stats and windows.            |
| `GodotObject`, `wrapGodotObject`, `getGodotSingleton`, `wrapGodotClass`          | Properties, methods, signals and static methods.                                         |
| `vec2`, `color`, `transform3D`, `packedByteArray`, …                             | Helpers and type guards for Godot values.                                                |
| `Godot`                                                                          | Generated types and enums, such as `Godot.Node2D` and `Godot.Key`.                       |
| `resolveBundledPath`, `resourcePath`, `userPath`                                 | Paths to bundled files, `res://` and `user://`.                                          |

The [documentation](https://nitro-ui-godot.otterspark.xyz) covers each of them.

## Platform notes

|               | iOS                                                         | Android                                           |
| ------------- | ----------------------------------------------------------- | ------------------------------------------------- |
| Renderers     | Metal and OpenGL ES. Only OpenGL ES works on the simulator. | Vulkan if the device has it, and OpenGL ES.       |
| Project       | A directory, `.pck` or `.zip`.                              | A `.pck` or `.zip`.                               |
| `userDataDir` | Not supported: `user://` is the Documents directory.        | Supported. Defaults to the app's private storage. |

- `GodotEngine.getPlatformCapabilities()` tells you what the current device supports.
- `enableThreading` has no effect yet.
- If the Android build reports a duplicate `libc++_shared.so`, add `packaging { jniLibs { pickFirsts += "**/libc++_shared.so" } }` to the app's `android` block.

## Build the engine

The native builds use the libraries in this package's `vendor/` directory if there are any, and otherwise download the release pinned in `godot.json`, which isn't published yet. To build them from a clone of the repository:

```sh
uv tool install --python 3.12 --with zstandard scons
sdkmanager 'ndk;29.0.14206865' 'build-tools;36.1.0' 'platforms;android-36' # Android only

godot/scripts/fetch-engine.sh
godot/scripts/build-ios.sh --simulator --debug
godot/scripts/build-android.sh --abi arm64-v8a --debug
godot/scripts/package.sh --local
```

See the [engine README](https://github.com/nhonn/nitro-ui-godot/blob/master/godot/README.md) for release builds, devices and the patches.

## License

MIT. Godot Engine and the LibGodot patches are also under the MIT license.
