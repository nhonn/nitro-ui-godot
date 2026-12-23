#!/usr/bin/env bash
# Build libgodot_android.so and the Godot Android Java library (AAR).
# Usage: build-android.sh [--abi arm64-v8a]... [--abi x86_64] [--debug | --release]
# The AAR holds every ABI built so far for that configuration.
source "$(dirname "${BASH_SOURCE[0]}")/common.sh"

abis=(); config=debug
while [ $# -gt 0 ]; do
  case "$1" in
    --abi) [ $# -gt 1 ] || die "--abi needs a value"; abis+=("$2"); shift ;;
    --debug) config=debug ;;
    --release) config=release ;;
    *) die "unknown argument: $1" ;;
  esac
  shift
done
[ ${#abis[@]} -gt 0 ] || abis=(arm64-v8a)
require_source

export ANDROID_HOME="${ANDROID_HOME:-${ANDROID_SDK_ROOT:-}}"
[ -d "$ANDROID_HOME" ] || die "ANDROID_HOME is not set"
ndk="$(engine toolchain.androidNdk)"; build_tools="$(engine toolchain.androidBuildTools)"
[ -d "$ANDROID_HOME/ndk/$ndk" ] || die "missing NDK: sdkmanager 'ndk;$ndk'"
[ -d "$ANDROID_HOME/build-tools/$build_tools" ] || die "missing build-tools: sdkmanager 'build-tools;$build_tools'"

out="$OUT_DIR/android/$config"
java_dir="$SRC_DIR/platform/android/java"
mkdir -p "$out"

for abi in "${abis[@]}"; do
  case "$abi" in
    arm64-v8a) arch=arm64 ;;
    x86_64) arch=x86_64 ;;
    *) die "unsupported ABI: $abi (use arm64-v8a or x86_64)" ;;
  esac
  log "Building Android $abi ($config)"
  flags="$(engine flags.android.common)"
  # shellcheck disable=SC2086
  run_scons platform=android arch="$arch" target="template_$config" $flags
  [ -f "$java_dir/lib/libs/$config/$abi/libgodot_android.so" ] || die "SCons did not produce libgodot_android.so for $abi"
done

log "Building the Godot Android library ($config)"
# Gradle picks up lib/libs/<config>/<abi>. Its native tasks are excluded unless -PgenerateNativeLibs is set.
variant="$(echo "${config:0:1}" | tr '[:lower:]' '[:upper:]')${config:1}"
(cd "$java_dir" && GRADLE_USER_HOME="${GRADLE_USER_HOME:-$WORK_DIR/gradle-home}" \
  ./gradlew --no-daemon --console=plain -Dorg.gradle.jvmargs=-Xmx2g ":lib:assembleTemplate$variant")

rm -rf "$out"; mkdir -p "$out"
cp "$java_dir/lib/build/outputs/aar/godot-lib.template_$config.aar" "$out/godot-lib.aar"
mkdir -p "$out/libs"
unzip -p "$out/godot-lib.aar" classes.jar > "$out/libs/godot-lib-classes.jar"
unzip -q "$out/godot-lib.aar" 'jni/*' -d "$out"
mv "$out/jni" "$out/jniLibs"
export_headers "$out/include"
cp "$SRC_DIR/platform/android/libgodot_android.h" "$out/include/"
log "Built $out"
