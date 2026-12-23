# Contributing

Thanks for helping improve `nitro-ui-godot`. Bug reports, fixes and documentation improvements are welcome. Report a bug with the [bug template](https://github.com/nhonn/nitro-ui-godot/issues/new/choose).

## Set up

You need [Bun](https://bun.sh) 1.5 or newer. iOS work needs Xcode 27; Android work needs the Android SDK and NDK that NitroUI requires.

```sh
bun install          # links the workspace, generates bindings and prepares the example
```

| Path                                              | Contents                                                |
| ------------------------------------------------- | ------------------------------------------------------- |
| `packages/nitro-ui-godot/src`                     | The TypeScript API and the `Godot.nitro.ts` Nitro spec. |
| `packages/nitro-ui-godot/ios`                     | The Swift implementation.                               |
| `packages/nitro-ui-godot/android/src/main/java/…` | The Kotlin implementation.                              |
| `example`                                         | A NitroUI app that calls the API, and the native tests. |
| `website`                                         | The documentation site.                                 |

After changing `Godot.nitro.ts` or a type it imports, regenerate the bindings with `bun run specs`. Never edit `nitrogen/generated`.

## Checks

CI runs lint and typecheck on every pull request. Run all of these before you push:

```sh
bun run lint
bun run format:check   # `bun run format` fixes formatting
bun run typecheck
bun run test
```

`bun install` sets up a pre-commit hook (`.githooks/pre-commit`) that runs the lint, format and typecheck checks.

`bun run test` runs the TypeScript unit tests, `src/**/*.test.ts`. Native behaviour is covered by [nitro-ui-harness](https://www.npmjs.com/package/nitro-ui-harness) tests in `example/__tests__`, which run inside the example app:

```sh
bun run test:ios --device "<simulator name or UDID>"
bun run test:android --device <adb-serial>
```

CI doesn't run the harness tests, so run them locally when you change native code. Name tests that only apply to one platform `*.ios.harness.ts` or `*.android.harness.ts`.

## Documentation site

```sh
cd website
bun install
bun run dev     # dev server with hot reload
bun run build   # static site in website/dist
```

## Pull requests

- Keep the Swift and Kotlin implementations in step. If a behaviour differs between platforms, document it in the package README.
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
