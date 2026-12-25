#!/usr/bin/env bash
# Build the native Linux game and bundle the launcher and its pinned converter.
set -euo pipefail

repo=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)
python=${PYTHON:-python3}
oracle=${FFORACLE_ROOT:-"$repo/../FFOracle"}
# The checkout was named Python before 2026-12-22.
[[ -d "$oracle" || -n "${FFORACLE_ROOT:-}" || ! -d "$repo/../Python/ffd" ]] || oracle="$repo/../Python"
build=${BUILD_DIR:-"$repo/build/linux-desktop"}
output=${OUTPUT_DIR:-"$repo/build/portable-launcher-linux"}
jobs=${BUILD_JOBS:-4}

"$python" -c 'import sys, tkinter, PIL, numpy, PyInstaller; sys.exit(not (sys.version_info >= (3, 11) and PyInstaller.__version__ == "6.16.0"))' ||
    { echo "Use Python 3.11 or newer with Tk, Pillow, NumPy, and PyInstaller 6.16.0." >&2; exit 1; }
recipe="$repo/launcher/recipe-source.json"
pin=$("$python" -c 'import json, sys; print(json.load(open(sys.argv[1]))["commit"])' "$recipe")
work=$(mktemp -d "${TMPDIR:-/tmp}/ffseraph-linux-package.XXXXXXXX")
trap 'rm -rf -- "$work"' EXIT
mkdir -p -- "$work/oracle" "$work/dist"
git -C "$oracle" archive "$pin" ffd data | tar -x -C "$work/oracle"

cmake -S "$repo" -B "$build" -DCMAKE_BUILD_TYPE=Release -DSERAPH_SDL_FRONTEND=ON
cmake --build "$build" --target ffseraph_desktop --parallel "$jobs"

bundle=(--noconfirm --onefile --distpath "$work/dist" --workpath "$work/build" --specpath "$work")
"$python" -m PyInstaller "${bundle[@]}" --name FFSeraphLauncher "$repo/launcher/ffseraph_launcher.py"
"$python" -m PyInstaller "${bundle[@]}" --name FFOracleConverter --paths "$work/oracle" --collect-all PIL \
    --add-data "$recipe:." --add-data "$work/oracle/data:data" \
    --add-data "$work/oracle/ffd/sprites/mappings:ffd/sprites/mappings" "$repo/launcher/asset_converter.py"

mkdir -p -- "$output"
install -m 755 -- "$build/ffseraph_desktop" "$output/FFSeraphGame"
install -m 755 -- "$work/dist/FFSeraphLauncher" "$work/dist/FFOracleConverter" "$output"
install -m 644 -- "$repo/third_party/pixelmplus/PixelMplus12-Regular.ttf" "$repo/third_party/pressstart2p/PressStart2P-Regular.ttf" "$repo/third_party/fusionpixel/FusionPixel12-Subset.ttf" \
    "$repo/README.md" "$repo/CHANGELOG.md" "$output"
mkdir -p -- "$output/Licenses"
install -m 644 -- "$repo/LICENSE" "$repo/NOTICE.md" "$output"
mkdir -p -- "$output/lib"
dependencies=$(ldd "$build/ffseraph_desktop")
for soname in libSDL2-2.0.so.0 libSDL2_ttf-2.0.so.0; do
    library=$(awk -v name="$soname" '$1==name && $2=="=>" { print $3; exit }' <<< "$dependencies")
    if [[ ! -f "$library" ]]; then
        echo "Could not find the linked SDL runtime $soname." >&2
        exit 1
    fi
    install -m 644 -- "$library" "$output/lib/$soname"
done
install -m 644 -- "$repo/third_party/pixelmplus/LICENSE_E" "$output/Licenses/PixelMplus.txt"
install -m 644 -- "$repo/third_party/pressstart2p/OFL.txt" "$output/Licenses/PressStart2P.txt"
install -m 644 -- "$repo/third_party/fusionpixel/OFL.txt" "$output/Licenses/FusionPixel.txt"
for file in stb_image.h stb_vorbis.c; do
    sed -n '/This software is available under 2 licenses/,$p' "$repo/third_party/stb/$file" > "$output/Licenses/$file.txt"
done
python_version=$("$python" -c 'import sys; print(f"python{sys.version_info.major}.{sys.version_info.minor}")')
for component in "$python_version" libtcl8.6 libtk8.6 libsdl2-2.0-0 libsdl2-ttf-2.0-0; do
    license="/usr/share/doc/$component/copyright"
    if [[ -f "$license" ]]; then install -m 644 -- "$license" "$output/Licenses/$component.txt"; fi
done
"$python" - "$output/Licenses" <<'PY'
from importlib.metadata import distribution
from pathlib import Path
import shutil
import sys

destination = Path(sys.argv[1])
for name in ("numpy", "Pillow"):
    package = distribution(name)
    for file in package.files or ():
        if len(file.parts) < 2 or not file.parts[0].endswith(".dist-info"):
            continue
        if file.parts[1] != "licenses" and not file.name.upper().startswith("LICENSE"):
            continue
        target = destination / file
        target.parent.mkdir(parents=True, exist_ok=True)
        shutil.copyfile(package.locate_file(file), target)
PY
echo "Open $output/FFSeraphLauncher to play."
