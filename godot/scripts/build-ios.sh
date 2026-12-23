#!/usr/bin/env bash
# Build the LibGodot static library for iOS and assemble LibGodot.xcframework.
# Usage: build-ios.sh [--simulator] [--device] [--debug | --release]
# The xcframework holds every slice built so far for that configuration.
source "$(dirname "${BASH_SOURCE[0]}")/common.sh"

slices=(); config=debug
for arg in "$@"; do
  case "$arg" in
    --simulator) slices+=(simulator) ;;
    --device) slices+=(device) ;;
    --debug) config=debug ;;
    --release) config=release ;;
    *) die "unknown argument: $arg" ;;
  esac
done
[ ${#slices[@]} -gt 0 ] || die "pass --simulator and/or --device"
require_source

out="$OUT_DIR/ios/$config"
for slice in "${slices[@]}"; do
  log "Building iOS $slice ($config)"
  common_flags="$(engine flags.ios.common)"; slice_flags="$(engine "flags.ios.$slice")"
  # shellcheck disable=SC2086
  run_scons platform=ios target="template_$config" $common_flags $slice_flags
  suffix=""; [ "$slice" = simulator ] && suffix=".simulator"
  lib="$SRC_DIR/bin/libgodot.ios.template_$config.arm64$suffix.a"
  [ -f "$lib" ] || die "SCons did not produce $lib"
  mkdir -p "$out/$slice"
  cp "$lib" "$out/$slice/libgodot.a"
done

# In a LibGodot/ folder, since Xcode copies every xcframework's Headers into one
# include directory and two top-level module maps would collide there.
rm -rf "$out/Headers"
export_headers "$out/Headers/LibGodot"
cat > "$out/Headers/LibGodot/module.modulemap" <<'MAP'
module LibGodot {
  header "libgodot.h"
  header "gdextension_interface.h"
  export *
}
MAP

args=()
for slice in device simulator; do
  [ -f "$out/$slice/libgodot.a" ] && args+=(-library "$out/$slice/libgodot.a" -headers "$out/Headers")
done
rm -rf "$out/LibGodot.xcframework"
xcodebuild -create-xcframework "${args[@]}" -output "$out/LibGodot.xcframework"
log "Built $out/LibGodot.xcframework"
