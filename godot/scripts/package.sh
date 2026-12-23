#!/usr/bin/env bash
# Package built artifacts.
# Usage: package.sh (--local | --dist) [--debug | --release]
#   --local  copy one configuration (default: debug) into packages/nitro-ui-godot/vendor/
#   --dist   write release archives and a SHA-256 manifest to godot/dist/ (default: release)
source "$(dirname "${BASH_SOURCE[0]}")/common.sh"

mode=""; config=""
for arg in "$@"; do
  case "$arg" in
    --local) mode=local ;;
    --dist) mode=dist ;;
    --debug) config=debug ;;
    --release) config=release ;;
    *) die "unknown argument: $arg" ;;
  esac
done
[ -n "$mode" ] || die "pass --local or --dist"
if [ -z "$config" ]; then config=debug; [ "$mode" = dist ] && config=release; fi

ios="$OUT_DIR/ios/$config/LibGodot.xcframework"
android="$OUT_DIR/android/$config"
[ -d "$ios" ] || [ -f "$android/godot-lib.aar" ] || die "nothing built for $config"

# collect_headers <dir>: headers shared by both platforms, plus the API descriptions.
collect_headers() {
  export_headers "$1"
  cp "$SRC_DIR/platform/android/libgodot_android.h" "$1/"
  cp "$SRC_DIR/core/extension/gdextension_interface.json" "$1/"
  # Only an editor build can dump this one (godot --dump-extension-api).
  if [ -f "$OUT_DIR/extension_api.json" ]; then
    cp "$OUT_DIR/extension_api.json" "$1/"
  else
    log "No $OUT_DIR/extension_api.json, packaging without it"
  fi
}

if [ "$mode" = local ]; then
  vendor="$PACKAGE_DIR/vendor"
  rm -rf "$vendor/headers"; collect_headers "$vendor/headers"
  if [ -d "$ios" ]; then
    rm -rf "$vendor/ios"; mkdir -p "$vendor/ios"
    cp -R "$ios" "$vendor/ios/"
  fi
  if [ -f "$android/godot-lib.aar" ]; then
    rm -rf "$vendor/android"; mkdir -p "$vendor/android"
    cp -R "$android/." "$vendor/android/"
  fi
  log "Populated $vendor ($config)"
  exit 0
fi

dist="$GODOT_DIR/dist"
prefix="libgodot-$ENGINE_VERSION"
stage="$(mktemp -d "$WORK_DIR/dist.XXXXXX")"
trap 'rm -rf "$stage"' EXIT
mkdir -p "$dist"
# Other configurations already in dist/ stay, so debug and release can ship together.
rm -f "$dist/$prefix"-*-"$config".* "$dist/$prefix-headers.tar.gz"

collect_headers "$stage/headers"
tar -czf "$dist/$prefix-headers.tar.gz" -C "$stage" headers
if [ -d "$ios" ]; then
  (cd "$(dirname "$ios")" && zip -qry "$dist/$prefix-ios-$config.xcframework.zip" LibGodot.xcframework)
fi
if [ -f "$android/godot-lib.aar" ]; then
  tar -czf "$dist/$prefix-android-$config.tar.gz" -C "$android" .
fi

python3 -I - "$ENGINE_JSON" "$dist" "$prefix" <<'PY'
import hashlib, json, pathlib, sys
engine = json.load(open(sys.argv[1])); dist = pathlib.Path(sys.argv[2])
files = {}
for path in sorted(dist.glob(sys.argv[3] + "-*")):
    with path.open("rb") as f:
        digest = hashlib.file_digest(f, "sha256").hexdigest() if hasattr(hashlib, "file_digest") else hashlib.sha256(f.read()).hexdigest()
    files[path.name] = {"sha256": digest, "size": path.stat().st_size}
manifest = {"version": engine["version"], "channel": engine["channel"], "upstream": engine["upstream"],
            "patchedTree": engine["patches"]["tree"], "files": files}
(dist / "manifest.json").write_text(json.dumps(manifest, indent=2) + "\n")
(dist / "SHA256SUMS").write_text("".join(f"{meta['sha256']}  {name}\n" for name, meta in files.items()))
PY
log "Wrote $dist"
