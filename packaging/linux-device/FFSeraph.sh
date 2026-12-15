#!/bin/sh
# Start FFSeraph from this folder. Put the FFSeraph-data folder from the
# launcher's "Export for device..." next to this script. Saves and settings
# stay in saves/ here. FFSERAPH_DATA overrides where the game data is.
here=$(cd -- "$(dirname -- "$0")" && pwd)
data=${FFSERAPH_DATA:-"$here/FFSeraph-data/game"}
if [ ! -d "$data" ]; then
    echo "FFSeraph: no game data at $data." >&2
    echo "Export it with the launcher's Export for device... and copy FFSeraph-data here." >&2
    exit 1
fi
cd -- "$here" || exit 1
exec "$here/FFSeraphGame" "$data" --save-dir "$here/saves" "$@"
