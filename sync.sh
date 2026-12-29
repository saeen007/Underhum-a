#!/usr/bin/env bash
# Keep ~/fm1-base/underhum in step with this repository, build the firmware, and push the build back.
#
#   ./sync.sh            pull the latest code and copy it into ~/fm1-base/underhum
#   ./sync.sh build      the same, then build underhum.fwsc and push it to the repo as builds/underhum-dev.fwsc
#   ./sync.sh watch      check GitHub every minute; when there is new code: sync, build and push the build
#   ./sync.sh host       the same as sync, then build the host simulator and run the tests
#   ./sync.sh release 1.0   build the release package underhum-1.0.fwsc, put it in releases/, push, publish the GitHub
#                        release (tag v1.0, notes from releases/notes-1.0.md)
#
# Settings (environment): FM1=~/fm1-base  JIELI_TOOLCHAIN=~/.jieli/toolchain  AC79_SDK=~/fw-AC79_AIoT_SDK
#                         PUSH=0 builds without pushing   EVERY=60 seconds between checks in watch mode
set -euo pipefail
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
FM1="${FM1:-$HOME/fm1-base}"
APP="$FM1/underhum"
OUT="$APP/build/underhum.fwsc"

check_fm1() {
  [ -d "$FM1/tools" ] || { echo "no fm1-base at $FM1: git clone --recursive https://github.com/charlesvestal/fm1-base $FM1"; exit 1; }
  # both flash chips: fm1-base must know the newer UC25HQ80 (JEDEC B36014), or saves on newer units stay in RAM
  grep -q "0xB36014" "$FM1/device/fm1_flash_ok.h" 2>/dev/null || {
    echo "your fm1-base is too old for newer FM-1 units. Update it first:"
    echo "  git -C $FM1 pull && git -C $FM1 submodule update --init --recursive"; exit 1; }
}

pull() { git -C "$HERE" pull --ff-only -q || echo "(git pull failed: using the code as it is)"; }

copy() {                                   # this repo's underhum/ into fm1-base/underhum, keeping the build output
  mkdir -p "$APP"
  find "$APP" -mindepth 1 -maxdepth 1 ! -name build ! -name web -exec rm -rf {} +
  cp -r "$HERE/underhum/." "$APP/"
  echo "synced: UNDERHUM $(git -C "$HERE" log -1 --format='%h %s')"
}

build() {
  rm -f "$OUT"
  echo "building with JIELI_TOOLCHAIN=${JIELI_TOOLCHAIN:-$HOME/.jieli/toolchain} AC79_SDK=${AC79_SDK:-$HOME/fw-AC79_AIoT_SDK}"
  if ! (cd "$FM1" && JIELI_TOOLCHAIN="${JIELI_TOOLCHAIN:-$HOME/.jieli/toolchain}" \
          AC79_SDK="${AC79_SDK:-$HOME/fw-AC79_AIoT_SDK}" python3 tools/build.py underhum 2>&1 | tee "$FM1/underhum-build.log";
        exit "${PIPESTATUS[0]}"); then
    echo; echo "THE BUILD FAILED. The error is above (the whole output is in $FM1/underhum-build.log)."
    return 1
  fi
  [ -f "$OUT" ] || { echo "the build ended without $OUT (output: $FM1/underhum-build.log)"; return 1; }
  echo "built: $OUT"
}

push_build() {                             # the firmware back into the repo: builds/underhum-dev.fwsc
  [ "${PUSH:-1}" = "1" ] || return 0
  local sha; sha="$(git -C "$HERE" log -1 --format=%h -- . ':!builds')"   # the code's commit, not a build's
  mkdir -p "$HERE/builds"
  if cmp -s "$OUT" "$HERE/builds/underhum-dev.fwsc"; then echo "build unchanged: nothing to push"; return 0; fi
  cp "$OUT" "$HERE/builds/underhum-dev.fwsc"
  echo "$sha $(date -u +%Y-%m-%dT%H:%MZ)" > "$HERE/builds/underhum-dev.txt"
  git -C "$HERE" config user.name  >/dev/null || git -C "$HERE" config user.name  "saeen007"
  git -C "$HERE" config user.email >/dev/null || git -C "$HERE" config user.email "saeen007@users.noreply.github.com"
  git -C "$HERE" add builds/underhum-dev.fwsc builds/underhum-dev.txt
  if git -C "$HERE" diff --cached --quiet; then echo "build unchanged: nothing to push"; return 0; fi
  git -C "$HERE" commit -qm "Dev build of $sha"
  if git -C "$HERE" push -q; then echo "pushed builds/underhum-dev.fwsc (code $sha)"
  else echo "could not push: run 'gh auth login' (or set up a GitHub token) in this terminal, then ./sync.sh build"; fi
}

release() {                                # ./sync.sh release X.Y: the package, the GitHub release, Pages
  local v="$1" rel="$APP/build/underhum-$1.fwsc" notes="$HERE/releases/notes-$1.md"
  echo "building the release $v"
  if ! (cd "$FM1" && JIELI_TOOLCHAIN="${JIELI_TOOLCHAIN:-$HOME/.jieli/toolchain}" \
          AC79_SDK="${AC79_SDK:-$HOME/fw-AC79_AIoT_SDK}" python3 tools/build.py underhum --release "$v" 2>&1 | tee "$FM1/underhum-build.log";
        exit "${PIPESTATUS[0]}"); then
    echo; echo "THE RELEASE BUILD FAILED. The error is above (the whole output is in $FM1/underhum-build.log)."; return 1
  fi
  [ -f "$rel" ] || { echo "the build ended without $rel"; return 1; }
  mkdir -p "$HERE/releases"
  cp "$rel" "$HERE/releases/underhum-$v.fwsc"
  git -C "$HERE" add "releases/underhum-$v.fwsc"
  git -C "$HERE" diff --cached --quiet || git -C "$HERE" commit -qm "Release $v package"
  git -C "$HERE" push -q || { echo "could not push: run 'gh auth login', then ./sync.sh release $v again"; return 1; }
  echo "pushed releases/underhum-$v.fwsc"
  if ! command -v gh >/dev/null; then
    echo "no gh here: make the release on GitHub (Releases, Draft a new release, tag v$v), attach releases/underhum-$v.fwsc"; return 0
  fi
  if gh release view "v$v" -R saeen007/Underhum-a >/dev/null 2>&1; then echo "the release v$v exists already"
  else
    gh release create "v$v" "$HERE/releases/underhum-$v.fwsc" -R saeen007/Underhum-a -t "UNDERHUM $v" \
       $( [ -f "$notes" ] && echo -F "$notes" || echo -n "--generate-notes" ) && echo "released v$v"
  fi
  gh api repos/saeen007/Underhum-a/pages >/dev/null 2>&1 \
    || gh api -X POST repos/saeen007/Underhum-a/pages -f 'source[branch]=main' -f 'source[path]=/docs' >/dev/null 2>&1 \
    || echo "switch GitHub Pages on by hand: the repository's Settings, Pages, branch main, folder /docs"
}

case "${1:-}" in
  "")    check_fm1; pull; copy ;;
  build) check_fm1; pull; copy; build && push_build ;;
  host)  check_fm1; pull; copy
         (cd "$FM1" && python3 tools/build.py underhum --host)
         mkdir -p "$APP/build/host/out"
         for t in village reeds mill play hollow canopy court knob moves steps zoom hang lake mirrors workshop; do "$APP/build/host/underhum_host" "$APP/tests/$t.txt" "$APP/build/host/out"; done ;;
  watch) check_fm1
         echo "watching github.com/saeen007/Underhum-a every ${EVERY:-60} s (Ctrl+C to stop)"
         pull; copy; build && push_build || true
         while sleep "${EVERY:-60}"; do
           git -C "$HERE" fetch -q || continue
           # new code only: the builds this script pushes itself don't start another build
           if [ -n "$(git -C "$HERE" log --format=%h HEAD..@{u} -- . ':!builds')" ]; then
             echo; echo "== new code $(date +%H:%M:%S)"
             pull; copy; build && push_build || echo "build failed: waiting for the next change"
           fi
         done ;;
  release) [ -n "${2:-}" ] || { echo "usage: ./sync.sh release X.Y"; exit 1; }
         check_fm1; pull; copy; release "$2" ;;
  *)     echo "usage: ./sync.sh [build|watch|host|release X.Y]"; exit 1 ;;
esac
