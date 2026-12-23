# nitro-ui-godot

[Godot Engine](https://godotengine.org) for [NitroUI](https://nitro-ui.com) apps, built on Nitro 1.0 (`nitro-core`) with Swift and Kotlin implementations.

> **Status:** early development. The API is still the sample `add` and `greet` methods; the Godot Engine integration is not implemented yet.

## Install

```sh
bun add nitro-ui-godot
bun run nitro-ui prepare
```

The NitroUI CLI finds the package through its `nitro.json`, generates its bindings with the app's Nitrogen, links its Swift package into the iOS build and its Kotlin sources and Gradle dependencies into the Android runtime library.

The package depends on `nitro-core` `1.0.0-alpha.nightly.137.gd4793c40b8b8` exactly. The NitroUI CLI requires every module to resolve the same `nitro-core` as the SDK, which matches NitroUI 0.6.1 and 0.7.0. An app whose NitroUI release pins another nightly must override both packages in its `package.json`:

```json
"overrides": {
  "nitro-core": "1.0.0-alpha.nightly.137.gd4793c40b8b8",
  "nitrogen": "1.0.0-alpha.nightly.137.gd4793c40b8b8"
}
```

## Usage

```ts
import { Godot } from 'nitro-ui-godot'

Godot.add(2, 3) // 5
await Godot.greet('Ada') // 'Hi, Ada!'
```

## API

| Method              | Returns           | Description                                        |
| ------------------- | ----------------- | -------------------------------------------------- |
| `Godot.add(a, b)`   | `number`          | `a + b`, computed synchronously.                   |
| `Godot.greet(name)` | `Promise<string>` | A greeting for `name`, computed off the JS thread. |

## License

MIT
