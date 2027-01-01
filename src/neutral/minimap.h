#pragma once
// Field minimap for game modules: renders a semi-transparent tile overview of
// the current ModuleMap centered on the party, showing walkable vs blocked
// squares, exits/doors, NPCs, unopened chests, and the player position.
// Pure pixel output (no SDL), so it is shared by the window and unit tests.
#include "../image_assets.h"
#include "travel.h"

namespace seraph::neutral {
// Renders the minimap overlay image in RGBA. Returns empty image if the map has no tiles.
// `opacity` is 0..255 (default 210); `maxTiles` is the window size in tiles (default 48).
ImagePixels renderMinimap(const Traveller& traveller,const Game* game=nullptr,int maxTiles=48,int opacity=210);
}
