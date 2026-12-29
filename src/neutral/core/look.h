#pragma once
// A game module's own look of the menus (docs/MODULES.md, rule 3), as the
// neutral core keeps it: nothing here is one game's. A window is filled from
// four colours at its corners and framed by a small picture of the module's
// icons/ whose corners are drawn as they are and whose middle lines run
// along the edges; a picture points at the chosen line.
#include <array>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace seraph::neutral {
using Ink=std::array<std::uint8_t,3>; // red, green, blue
struct Look {
    std::string name;                 // as the list of looks shows it
    std::string frame;                // icons/NAME.png: a square of corner, 1 and corner dots
    int corner=0;                     // dots of a corner of the frame
    int inset=0;                      // the filling begins so many dots inside the window
    std::array<Ink,4> corners{};      // the filling: top left, top right, bottom left, bottom right
    std::string fill;                 // icons/NAME.png laid over the filling again and again, from its corner on; empty: the four colours
    std::string hand;                 // icons/NAME.png: points at the chosen line
    Ink ink{},heading{},dim{};        // plain words, headings, words that are less important
    std::optional<Ink> shadow;        // under every letter, where the look has one
    std::vector<std::pair<std::string,std::string>> sounds; // what a menu says happened (menu.h), and the sounds/NAME.wav heard then
    std::vector<Look> others;         // further looks of the same module the player can choose (another colour of the windows)
};
// A row of the module's table `look` (the first is the one a game begins with), with its table `menu_sounds`, as
// the provider `provider` of the slot `look` reads them. Throws with a
// sentence when something of it cannot be.
class Tables;
Look readLook(const Tables&,std::string_view provider,std::size_t row=0);
}
