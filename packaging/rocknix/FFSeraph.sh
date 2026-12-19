#!/bin/sh
# EmulationStation runs this script from the ROCKNIX Ports system.
set -u
port=$(cd -- "$(dirname -- "$0")" && pwd) || exit 1
game="$port/ffseraph"
cd -- "$game" || exit 1
exec >rocknix.log 2>&1

data=${FFSERAPH_DATA:-"$game/FFSeraph-data/game"}
if [ ! -f "$data/boot_data.dat" ]; then
    printf 'Game data is missing from %s\n' "$data"
    printf 'Use Export for device in the PC launcher and copy the FFSeraph-data folder into %s\n' "$game"
    exit 1
fi

# Prefer the SDL that ROCKNIX uses with its compositor and GPU drivers.
# The port's RUNPATH supplies the packaged libraries if no system copy exists.
if [ -f /usr/lib/libSDL2-2.0.so.0 ]; then
    export LD_LIBRARY_PATH="/usr/lib${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"
fi

if [ -z "${SDL_GAMECONTROLLERCONFIG_FILE:-}" ]; then
    mapping=$(mktemp) || exit 1
    trap 'rm -f -- "$mapping"' EXIT
    for database in /usr/config/SDL-GameControllerDB/gamecontrollerdb.txt \
        /storage/.config/SDL-GameControllerDB/gamecontrollerdb.txt; do
        if [ -r "$database" ]; then
            cat -- "$database" >>"$mapping"
            printf '\n' >>"$mapping"
        fi
    done
    if [ -s "$mapping" ]; then export SDL_GAMECONTROLLERCONFIG_FILE="$mapping"; fi
fi

printf 'FFSeraph on ROCKNIX (%s)\n' "$(uname -m)"
printf 'Game data: %s\n' "$data"
./FFSeraphGame "$data" --save-dir "$game/saves" "$@"
