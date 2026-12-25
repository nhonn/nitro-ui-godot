# nitro-ui-godot

[![CI](https://github.com/nhonn/nitro-ui-godot/actions/workflows/ci.yml/badge.svg)](https://github.com/nhonn/nitro-ui-godot/actions/workflows/ci.yml)
[![npm](https://img.shields.io/npm/v/nitro-ui-godot)](https://www.npmjs.com/package/nitro-ui-godot)

[Godot Engine](https://godotengine.org) 4.8 for [NitroUI](https://nitro-ui.com) apps on iOS and Android. It shows a Godot project in a native view, and reads and controls its nodes from TypeScript with synchronous, typed calls.

> **Status:** early development. The API can still change before 1.0.

```tsx
import { GodotView, resolveBundledPath, useGodotEngine } from 'nitro-ui-godot'
import { Text } from 'nitro-ui-renderer'

export function Game() {
  const { error } = useGodotEngine({ projectPath: resolveBundledPath('game.pck') })

  if (error !== undefined) return <Text>{error.message}</Text>
  return <GodotView layout={{ flex: 1 }} />
}
```

- **`<GodotView />`** shows a Godot window with your NitroUI components on top.
- **A GDExtension bridge** reads properties, calls methods and observes signals of any Godot object, including your scripts.
- **Generated types** cover the most used Godot 4.8 classes, signals and enums.
- **Shared memory:** a `PackedByteArray` read from Godot is an `ArrayBuffer` that isn't copied.
- **One C++ core** drives both platforms, with thin hosts in Swift and Kotlin.

Install it with `bun add nitro-ui-godot`. The [package README](packages/nitro-ui-godot/README.md) covers setup, the API and platform differences, and the [documentation](https://nitro-ui-godot.otterspark.xyz) has the full guides.

## Repository

| Path                                                 | Contents                                                                                                                                                                                                                                               |
| ---------------------------------------------------- | ------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------ |
| [`packages/nitro-ui-godot`](packages/nitro-ui-godot) | The published package: the TypeScript API, the C++ core, and the Swift and Kotlin hosts.                                                                                                                                                               |
| [`godot`](godot)                                     | Scripts and patches that build Godot 4.8 as a library.                                                                                                                                                                                                 |
| [`example`](example)                                 | A NitroUI app with a Godot showcase project, and the native harness tests.                                                                                                                                                                             |
| [`website`](website)                                 | The documentation site, built with [Nimbus](https://nimbus-docs.com): `cd website && bun install && bun run dev`.                                                                                                                                      |
| [`.agents/skills`](.agents/skills)                   | Nitro and NitroUI agent skills from [margelo/react-native-skills](https://github.com/margelo/react-native-skills/tree/main/skills) and [margelo/nitro-ui](https://github.com/margelo/nitro-ui/tree/main/.agents/skills), pinned in `skills-lock.json`. |

## Build the engine

The Godot libraries aren't in git. Without a local build, the native builds download the prebuilt engine pinned in `godot.json`. To build them yourself, for example to change the engine:

```sh
uv tool install --python 3.12 --with zstandard scons
sdkmanager 'ndk;29.0.14206865' 'build-tools;36.1.0' 'platforms;android-36' # Android only

godot/scripts/fetch-engine.sh                          # Godot 4.8-stable plus the patches
godot/scripts/build-ios.sh --simulator --debug         # or --device
godot/scripts/build-android.sh --abi arm64-v8a --debug # or --abi x86_64
godot/scripts/package.sh --local                       # copies them into packages/nitro-ui-godot/vendor/
```

Leave out the platform you don't need. The [engine README](godot/README.md) lists every option.

## Develop

```sh
bun install          # links the workspace and prepares the example
bun run specs        # regenerates nitrogen/generated after a spec change
bun run lint
bun run format       # or format:check in CI
bun run typecheck
bun run test         # TypeScript unit tests
bun run test:ios     # native harness tests in the example app, on a booted simulator
bun run test:android # native harness tests in the example app, on a running emulator or device
```

See [CONTRIBUTING.md](CONTRIBUTING.md) for the native tests and pull request checklist, and the [changelog](packages/nitro-ui-godot/CHANGELOG.md) for releases.

The root `overrides` pin `nitro-core` and `nitrogen` to the same nightly for the whole workspace, including the NitroUI CLI that prepares the example.

## Run the example

[Build the engine](#build-the-engine) for your target first.

```sh
cd example
bun run nitro-ui prepare
bun run ios --device <simulator-UDID>
bun run android --device <adb-serial>
```

Restore the skills on a fresh clone with `bunx skills install`.

Part of [OtterSpark OSS](https://oss.otterspark.xyz/).

## License

[MIT](LICENSE). Godot Engine and the LibGodot patches are also under the MIT license.
