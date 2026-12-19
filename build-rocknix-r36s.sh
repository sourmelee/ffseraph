#!/usr/bin/env bash
# Build the versioned ROCKNIX port and its matching in-game updater payload.
set -euo pipefail

repo=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)
work=${WORK_DIR:-"$repo/build/rocknix-r36s"}
output=${OUTPUT_DIR:-"$work/dist"}
mkdir -p -- "$work" "$output"
work=$(cd -- "$work" && pwd)
output=$(cd -- "$output" && pwd)
version=$(sed -nE 's/^project\(FFSeraph VERSION ([0-9.]+) LANGUAGES CXX\)[[:space:]]*$/\1/p' "$repo/CMakeLists.txt")
[[ -n "$version" ]] || { echo "Could not read the FFSeraph version." >&2; exit 1; }
name="FFSeraph-v$version-ROCKNIX-R36S-arm64"

WORK_DIR="$work/cross" ROCKNIX_R36S=1 bash "$repo/build-linux-device.sh"
stage=$(mktemp -d "$work/port.XXXXXXXX")
trap 'rm -rf -- "$stage"' EXIT

cp -R -- "$work/cross/FFSeraph-linux-arm64" "$stage/ffseraph"
rm -- "$stage/ffseraph/FFSeraph.sh" "$stage/ffseraph/README-DEVICE.txt"
install -m 755 -- "$repo/packaging/rocknix/FFSeraph.sh" "$stage/FFSeraph.sh"
install -m 644 -- "$repo/docs/ROCKNIX_R36S.md" "$stage/ffseraph/README-ROCKNIX.md"
(cd -- "$stage" && zip -q -r "$stage/$name.zip" FFSeraph.sh ffseraph)
install -m 644 -- "$stage/$name.zip" "$output/$name.zip"
install -m 644 -- "$stage/ffseraph/FFSeraphGame" "$output/$name-game-update"
(cd -- "$output" && sha256sum -- "$name.zip" "$name-game-update" > SHA256SUMS.txt)
printf 'ROCKNIX package: %s/%s.zip\n' "$output" "$name"
