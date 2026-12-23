#!/usr/bin/env bash
# Clone the pinned Godot ref into godot/.work/godot and apply the patch series.
# Usage: fetch-engine.sh [--force]
#   --force  discard local changes and commits in the engine tree
source "$(dirname "${BASH_SOURCE[0]}")/common.sh"

force=0
for arg in "$@"; do
  case "$arg" in
    --force) force=1 ;;
    *) die "unknown argument: $arg" ;;
  esac
done

url="$(engine upstream.url)"; tag="$(engine upstream.tag)"; commit="$(engine upstream.commit)"
patch_dir="$GODOT_DIR/$(engine patches.dir)"
branch="nitro/$ENGINE_VERSION"
patches=("$patch_dir"/*.patch)
[ -f "${patches[0]}" ] || die "no patches in $patch_dir"
expected_tree="$(engine patches.tree)"

git_src() { git -C "$SRC_DIR" "$@"; }

if [ -d "$SRC_DIR/.git" ] && git_src rev-parse -q --verify HEAD >/dev/null; then
  if [ "$force" = 0 ]; then
    [ -z "$(git_src status --porcelain)" ] || die "$SRC_DIR has local changes, commit them or pass --force"
    if [ "$(git_src rev-parse 'HEAD^{tree}')" = "$expected_tree" ]; then
      log "Godot $ENGINE_VERSION with ${#patches[@]} patches is already checked out"
      exit 0
    fi
    [ "$(git_src rev-parse HEAD)" = "$commit" ] || die "$SRC_DIR is at an unexpected commit, pass --force to reset it"
  fi
else
  mkdir -p "$SRC_DIR"
  git init -q "$SRC_DIR"
fi

if ! git_src cat-file -e "$commit^{commit}" 2>/dev/null; then
  log "Fetching $tag from $url"
  git_src fetch -q --depth 1 "$url" "refs/tags/$tag"
  [ "$(git_src rev-parse 'FETCH_HEAD^{commit}')" = "$commit" ] || die "tag $tag does not point at the pinned commit $commit"
fi

log "Applying ${#patches[@]} patches"
[ ! -d "$SRC_DIR/.git/rebase-apply" ] || git_src am --abort
git_src checkout -q -f -B "$branch" "$commit"
# Fixed identity and dates, so CI needs no git config and the commits are reproducible.
git_src -c user.name=nitro-ui-godot -c user.email=noreply@localhost -c commit.gpgsign=false \
  am -q --committer-date-is-author-date --whitespace=nowarn "${patches[@]}"

tree="$(git_src rev-parse 'HEAD^{tree}')"
[ "$tree" = "$expected_tree" ] || die "patched tree is $tree, engine.json expects $expected_tree"
log "Godot $ENGINE_VERSION ready in $SRC_DIR"
