#pragma once
// The neutral core in the game program (docs/MODULES.md): the one thing the
// game shell asks. An empty answer means the arguments are not the neutral
// core's and the shell goes on as it always did.
//
//   (no arguments)          with modules in modules/ beside the program: the
//                           list of them, to choose one (shelf.h); without
//                           any, no answer
//   --modules FOLDER        the same list of another folder
//   --module FOLDER         play a game module: walk its maps, through the ways
//                           between them (travel.h); Tab opens its menu (menu.h)
//   --list-providers        (command_line.h)
//   --check-module FOLDER   (command_line.h)
#include <optional>

namespace seraph::neutral {
std::optional<int> shellCommandLine(int argc,char** argv);
}
