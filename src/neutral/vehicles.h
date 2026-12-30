#pragma once
// What one rides, sails and flies on a module's maps (docs/MODULES.md,
// "Vehicles"): the tables `vehicles` and `vehicle_squares`, by the columns
// every game's builder writes (FFSentinel docs/modules/format.md). Nothing in
// it belongs to one game, and a module without them is walked as before.
//
// The rule is FFSentinel's tools/module_vehicles.py, which goes the same
// routes (tests/fixtures/module_vehicles_route.txt; a module of the owner in a
// private run). Here is what the tables say; travel.h gets in and out.
#include "core/figure.h"
#include "core/fleet.h"
#include "core/map.h"
#include <array>
#include <cstdint>
#include <string>
#include <vector>

namespace seraph::neutral {
struct Vehicle {
    enum class In {step,carried,asked};       // boarded by a step onto its square; carried along; asked for on its square
    std::string name;
    Figure figure;
    In in=In::step;
    bool leavesByAsking=false;                // else by a step to land
    bool waits=true;                          // stays where one got out; else it is gone then
    bool enters=false;                        // takes the ways of who walks, and waits before them
    bool battles=true;                        // they may come by chance
    int becomes=-1;                           // the vehicle that asking makes of it; -1 none
    int quick=1;                              // times as quick as on foot
    int song=-1;                              // over the song of the map; -1 none
    unsigned looks=1;                         // where it looks while it waits: a direction
    std::string rests;                        // the sheet it has then; what flies stands on the ground
    bool there=false;                         // in a new game, waiting at
    int map=0,x=0,y=0;
};
// What the squares of one map let pass: a bit a vehicle.
class Waters {
public:
    Waters()=default;
    bool crosses(int vehicle,int x,int y) const {return bit(0,vehicle,x,y);}
    bool letsOut(int vehicle,int x,int y) const {return bit(1,vehicle,x,y);}
    int divesTo(int vehicle,int x,int y) const; // the map one comes to by asking, on the same square; -1 none
    bool any() const {return !of_.empty();}
private:
    friend class Vehicles;
    struct Rule {std::array<std::uint16_t,3> bits{};int to=-1;}; // crosses, lets out, dives
    bool bit(std::size_t what,int vehicle,int x,int y) const {
        return vehicle>=0&&x>=0&&y>=0&&x<width_&&y<height_&&!of_.empty()&&(rules_[of_[std::size_t(y)*std::size_t(width_)+std::size_t(x)]].bits[what]>>vehicle&1);
    }
    int width_=0,height_=0;
    std::vector<Rule> rules_;                 // the first lets nothing pass
    std::vector<std::uint16_t> of_;           // of each square its rule; empty: this map has none
};
class Vehicles {
public:
    static constexpr std::size_t most=16;
    Vehicles()=default;
    // Throws with a sentence when a column or a row is not what the format says.
    explicit Vehicles(const Tables&);
    const std::vector<Vehicle>& all() const {return all_;}
    // `row`: of the table `maps`.
    Waters waters(int row,const ModuleMap&) const;
    // The vehicles as a new game has them; `file` names the maps.
    Fleet begun(const std::vector<std::string>& files) const;
    // Those the cheat calls: all but what an earlier one becomes.
    std::vector<std::size_t> called() const;
private:
    struct Square {int map=0;std::uint16_t tile=0;Waters::Rule rule;};
    std::vector<Vehicle> all_;
    std::vector<Square> squares_;
};
}
