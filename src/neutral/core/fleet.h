#pragma once
// The vehicles of a game that is played: which are there, where each waits,
// and in which the party sits. By name and by the names of the maps, so that
// a module built again in another order still knows them (vehicles.h).
#include <string>
#include <vector>

namespace seraph::neutral {
struct Fleet {
    struct One {
        std::string name;
        bool here=false;          // the party has it, or it waits somewhere
        std::string map;          // where it waits; empty: nowhere, it is with the party or carried along
        int x=0,y=0;
    };
    std::vector<One> all;         // row by row of the table `vehicles`; empty: nobody has asked for them yet
    int in=-1;                    // the one the party sits in; -1: on foot
};
}
