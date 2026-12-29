#pragma once
// The neutral core in the game program (docs/MODULES.md): the one thing the
// game shell asks. An empty answer means the arguments are not the neutral
// core's and the shell goes on as it always did.
//
//   --module FOLDER         play a game module: walk its first map; Tab opens
//                           the test bench of its rules (bench.h)
//   --list-providers        (command_line.h)
//   --check-module FOLDER   (command_line.h)
#include <optional>

namespace seraph::neutral {
std::optional<int> shellCommandLine(int argc,char** argv);
}
