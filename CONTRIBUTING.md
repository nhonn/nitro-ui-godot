# Contributing

Thanks for helping improve `nitro-ui-godot`. Bug reports, fixes and documentation improvements are welcome. Report a bug with the [bug template](https://github.com/nhonn/nitro-ui-godot/issues/new/choose).

## Set up

You need [Bun](https://bun.sh) 1.5 or newer. iOS work needs Xcode 27; Android work needs the Android SDK and NDK that NitroUI requires.

```sh
bun install          # links the workspace, generates bindings and prepares the example
```

That is enough for the TypeScript API and the website. Native work also needs [the engine](#build-the-engine).

| Path                                       | Contents                                                                                 |
| ------------------------------------------ | ---------------------------------------------------------------------------------------- |
| `packages/nitro-ui-godot/src`              | The TypeScript API, hooks and generated Godot types. The Nitro specs are in `src/specs`. |
| `packages/nitro-ui-godot/cpp`              | The C++ core that both platforms share.                                                  |
| `packages/nitro-ui-godot/ios`              | The Swift view and host.                                                                 |
| `packages/nitro-ui-godot/android/src/main` | The Kotlin view and host.                                                                |
| `packages/nitro-ui-godot/scripts`          | The generator of the Godot types.                                                        |
| `packages/nitro-ui-godot/vendor`           | Your local engine build. Ignored by git.                                                 |
| `godot`                                    | The engine's build scripts, patches and pinned versions.                                 |
| `example`                                  | A NitroUI app, its Godot project in `example/godot`, and the native tests.               |
| `website`                                  | The documentation site.                                                                  |

After changing a `*.nitro.ts` spec or a type it imports, regenerate the bindings with `bun run specs`. Never edit `nitrogen/generated`.

`src/generated/godot-api.ts` is generated too. To add classes, edit `coreClasses` in `scripts/generate-godot-types.ts` and run `bun run generate:types` in `packages/nitro-ui-godot`.

## Build the engine

The native code links Godot 4.8, which isn't in git. Install the build tools once:

```sh
uv tool install --python 3.12 --with zstandard scons   # Godot 4.8 needs zstandard
sdkmanager 'ndk;29.0.14206865' 'build-tools;36.1.0' 'platforms;android-36'
```

Android builds also need JDK 17 and `ANDROID_HOME`. The versions are pinned in [`godot/engine.json`](godot/engine.json).

Then build the targets you need and copy them into `vendor/`:

```sh
godot/scripts/fetch-engine.sh
godot/scripts/build-ios.sh --simulator --debug
godot/scripts/build-android.sh --abi arm64-v8a --debug
godot/scripts/package.sh --local
```

- Native builds prefer `packages/nitro-ui-godot/vendor/` to the engine release pinned in `godot.json`. Delete `vendor/ios` or `vendor/android` to go back to the release.
- Xcode caches that choice. After adding or removing `vendor/ios`, run `bun run nitro-ui prepare` in `example`, then **File > Packages > Reset Package Caches**.
- Run `package.sh --local` again after every engine build. It copies one configuration, `debug` by default.
- Everything else stays in `godot/.work/`, including a compiler cache. Set `GODOT_JOBS` to limit parallel compiles, and run one build at a time on a machine with 16 GB of memory.

[`godot/README.md`](godot/README.md) lists the options and explains how to change the patches.

## Checks

Run these before you push. CI checks pull requests too:

```sh
bun run lint
bun run format:check   # `bun run format` fixes formatting
bun run typecheck
bun run test
```

`bun install` sets up a pre-commit hook (`.githooks/pre-commit`) that runs the lint, format and typecheck checks.

`bun run test` runs the TypeScript unit tests, `src/**/*.test.ts`. Native behaviour is covered by [nitro-ui-harness](https://www.npmjs.com/package/nitro-ui-harness) tests in `example/__tests__`, which run inside the example app and need [the engine](#build-the-engine) for your target:

```sh
bun run test:ios --device "<simulator name or UDID>"
bun run test:android --device <adb-serial>
```

The tests drive the `bridge_test` demo of [`example/godot`](example/godot/README.md), a fixture with every value type, methods and signals. Start each test from its `reset()` method, so the order of the tests doesn't matter.

CI doesn't run the harness tests, so run them on both platforms when you change `cpp/`, and on the affected one when you change `ios/` or `android/`. Name tests that only apply to one platform `*.ios.harness.ts` or `*.android.harness.ts`.

## Documentation site

```sh
cd website
bun install
bun run dev     # dev server with hot reload
bun run build   # static site in website/dist
```

## Pull requests

- Put behaviour that both platforms share into the C++ core, and keep the Swift and Kotlin hosts in step. If a behaviour differs between platforms, document it in the package README.
- Add an entry under `## [Unreleased]` in [`packages/nitro-ui-godot/CHANGELOG.md`](packages/nitro-ui-godot/CHANGELOG.md) for user-visible changes.
- Add or update harness tests for native behaviour.
- Update the docs in `website/src/content/docs` when the API changes.

## Releasing

Maintainers release from `master`:

1. Move the `[Unreleased]` entries in the changelog under a new version heading and update the compare links.
2. Bump `version` in `packages/nitro-ui-godot/package.json`.
3. Tag the commit `vX.Y.Z` and push the tag. The [Release workflow](.github/workflows/release.yml) checks that the tag matches the version, runs the checks, publishes to npm with provenance (a `-beta.1`-style version goes to the `next` dist-tag), creates the GitHub Release from the changelog section, and mirrors the package to GitHub Packages as `@nhonn/nitro-ui-godot`.

## License

By contributing, you agree that your contributions are licensed under the [MIT License](LICENSE).
