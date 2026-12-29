#pragma once
// The neutral core's part of the command line (docs/MODULES.md). The game
// shell asks here first; an empty answer means the arguments are not ours.
//
//   --list-providers        slots, doors and providers of this FFSeraph
//   --check-module FOLDER   read a module and say what it is, or what is wrong
#include <optional>

namespace seraph::neutral {
std::optional<int> commandLine(int argc,char** argv);
}
