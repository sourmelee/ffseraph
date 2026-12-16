#!/usr/bin/env bash
# Build the SDL game frontend natively on macOS (Intel or Apple silicon).
# Needs Xcode Command Line Tools and Homebrew. Written for the bash 3.2
# that ships with macOS. See docs/MACOS_BUILD.md.
set -euo pipefail

repo=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)
build=${BUILD_DIR:-"$repo/build/macos"}
jobs=${BUILD_JOBS:-2}            # 4 GB Macs: keep this at 2
targets=${TARGETS:-ffseraph_desktop}

[[ "$(uname -s)" == Darwin ]] || { echo "This script is for macOS." >&2; exit 1; }
xcode-select -p >/dev/null 2>&1 || { echo "Install the Command Line Tools: xcode-select --install" >&2; exit 1; }
command -v brew >/dev/null 2>&1 || { echo "Install Homebrew from https://brew.sh first." >&2; exit 1; }
missing=""
for formula in cmake ninja pkg-config sdl2 sdl2_ttf; do
    brew list --versions "$formula" >/dev/null 2>&1 || missing="$missing $formula"
done
if [[ -n "$missing" ]]; then echo "Missing Homebrew packages. Run: brew install$missing" >&2; exit 1; fi

configure=(-S "$repo" -B "$build" -G Ninja -DCMAKE_BUILD_TYPE=Release -DSERAPH_SDL_FRONTEND=ON
    "-DSERAPH_ORACLE_TESTS=${ORACLE_TESTS:-OFF}")
if [[ -n "${ASSETS:-}" ]]; then configure+=("-DSERAPH_ANDROID_ASSETS=$ASSETS"); fi
cmake "${configure[@]}"
# shellcheck disable=SC2086
cmake --build "$build" --target $targets --parallel "$jobs"
echo "Built $build/ffseraph_desktop"
