# Godot engine build

Builds Godot 4.8-stable as an embeddable library (LibGodot) for iOS and Android, from upstream source plus the patches in `patches/4.8-stable/`. `engine.json` pins the upstream commit, the patched tree, the toolchain and the SCons flags.

## Build

```sh
uv tool install --python 3.12 --with zstandard scons   # Godot 4.8's build needs zstandard
sdkmanager 'ndk;29.0.14206865' 'build-tools;36.1.0' 'platforms;android-36'

godot/scripts/fetch-engine.sh
godot/scripts/build-ios.sh --simulator --debug
godot/scripts/build-android.sh --abi arm64-v8a --debug
godot/scripts/package.sh --local
```

| Script             | Options                                                                                                                                                         |
| ------------------ | --------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| `fetch-engine.sh`  | `--force` resets a modified engine tree                                                                                                                         |
| `build-ios.sh`     | `--simulator`, `--device`, `--debug`, `--release`                                                                                                               |
| `build-android.sh` | `--abi arm64-v8a`, `--abi x86_64` (repeatable), `--debug`, `--release`                                                                                          |
| `package.sh`       | `--local` fills `packages/nitro-ui-godot/vendor/`, `--dist` writes archives and SHA-256 sums to `godot/dist/`; `--debug` or `--release` picks the configuration |

Sources, objects, the SCons cache and Gradle's home stay in `godot/.work/`. Set `GODOT_WORK_DIR` to move them, `GODOT_JOBS` to limit parallel compiles and `GODOT_CACHE_LIMIT_GB` to resize the cache. Run one build at a time on machines with 16 GB of memory.

## Patches

The series comes from [`migeran/godot`](https://github.com/migeran/godot/tree/migeran_libgodot_master) (MIT, by Migeran), replayed onto the `4.8-stable` tag with the original authors kept. It adds embedding into native surfaces, instance callbacks, log hooks and engine restarts.

- 0004, 0010 and 0013 are the commits merged upstream for 4.9 (#123552, #124001, #124011), unchanged. Drop them when moving to 4.9.
- 0031 is ours. Migeran's branch joins its topics with merge commits, which a patch series can't hold, so the resolutions live there together with the fixes for 4.8-stable. Some patches before it don't build on their own.
- 0032 is ours. It fixes the Android build, which doesn't compile on Migeran's branch tip either.
- 0033 is ours. It flips OpenGL frames on iOS, where the series drew them upside down.

To change the series, commit in `godot/.work/godot`, export it with `git format-patch --zero-commit --no-signature --binary --full-index`, and set `patches.tree` and `patches.count` in `engine.json` (`git rev-parse 'HEAD^{tree}'`). `fetch-engine.sh` fails if the patched tree doesn't match.

## Using the artifacts

`vendor/headers/` has the C API: `libgodot.h`, `libgodot_android.h`, `gdextension_interface.h` and `gdextension_interface.json`. It has no `extension_api.json`, because only an editor build can dump one. Put that file at `godot/.work/out/extension_api.json` and `package.sh` picks it up.

- **iOS:** link `GameController.framework` and `libc++` explicitly. The library autolinks the other frameworks it uses. Its headers are in a `LibGodot/` folder with a module map, so use `import LibGodot` or `#include <LibGodot/libgodot.h>`.
- **iOS simulator:** only OpenGL ES (`opengl3`) works there. Device builds also get Metal.
- **Android:** `libgodot_create_godot_instance` isn't defined. Call `libgodot_create_godot_instance_android` from `libgodot_android.h` instead.
- **Android:** use either `godot-lib.aar`, or `jniLibs/` with `libs/godot-lib-classes.jar`. Using both packages the libraries twice. The JAR has no resources or manifest. React Native ships `libc++_shared.so` too, so the app needs a `pickFirst` rule for it.
- **Both:** the log callback only runs if `p_log_data` isn't null. Only one instance can exist at a time.
- **Static library:** Godot's copies of zlib, libpng, FreeType, HarfBuzz, mbedTLS, zstd, SDL and others are global symbols in `libgodot.a`. They can clash with the same libraries in the host app.
