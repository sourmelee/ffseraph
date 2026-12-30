#pragma once
// Several parties and bags of one game (door `parties`, core/provider.h).
//
// The party that is led is Game::party, the bag that is carried is Game::bag
// with Game::gil and Game::together: so nothing that asks for the party or
// the bag has to know that there are others. Those that wait lie in
// Game::parties and Game::packs under their numbers, and change places with
// them here. Which party is led and which bag is carried are two things: a
// story can say one without the other.
#include "game.h"
#include <cstddef>

namespace seraph::neutral {
// Another party is led, another bag is carried. Nothing happens when it is
// so already; throws when there is no such party or bag.
void lead(Game&,std::size_t party);
void carry(Game&,std::size_t bag);
// Everybody knows what those know together who carry the bag in use: to be
// called whenever that has changed. lead() needs none, carry() does it.
void tell(Game&);
// The first who stands there: whom one sees on the map. -1: nobody.
int leader(const Game&);
}
