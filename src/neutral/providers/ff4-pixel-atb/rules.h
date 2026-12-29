#pragma once
// Final Fantasy IV, Pixel Remaster: who is caught unawares, whether one who
// runs gets away, how gauges begin and fill, and how many monsters may act
// one after the other. Plain rules, as those of ff4-pixel-battle; the
// provider `ff4-pixel-atb` puts them to work when the core has its part of a
// battle (M5).
#include <array>
#include <functional>
#include <string>
#include <utility>
#include <vector>

namespace seraph::neutral::ff4pixel {
using Throw=std::function<int(int,int)>;
enum class Beginning {plain=0,strikeFirst=1,fromBehind=2,theyStrikeFirst=3};

// The game's numbers of the table `game_constant_int`: both values of a row, asked for by name.
using ConstantPair=std::function<std::pair<int,int>(const std::string&)>;
struct TimeConstants {
    std::array<int,4> quick{},slow{};                          // weights of the beginnings, for a party above the monsters' level and for another
    int away=0,awayLow=0,awayMost=0;                           // running
    int coefficient=1,theirCoefficient=1,haste=0,slowness=0;   // of the gauge
    std::array<std::pair<int,int>,4> starts{},theirStarts{};   // of the gauge, by the beginning
    std::array<int,9> inARow{};                                // by the number of monsters that can act, from 1
    static TimeConstants of(const ConstantPair&);
};
// may: battle_pattern1 to 6 of the formation, 0 where a beginning is not allowed.
Beginning beginning(const TimeConstants&,const std::vector<int>& levels,const std::vector<int>& theirLevels,const std::array<int,6>& may,const Throw&);
bool getsAway(const TimeConstants&,const std::vector<int>& levels,const std::vector<int>& theirLevels,int fear,const Throw&);
// How much a gauge grows in so many seconds; at 100 its owner may act. Single
// reals, as in the program. changes: what Haste and Slow bring, in hundredths.
float grows(const TimeConstants&,int agility,int weight,bool monster,const std::vector<int>& changes,float pace,float seconds);
// Where the gauges stand when a battle begins: the party's, then the
// monsters'; -1 is left as it was, empty. own: by monster, a start of its own.
struct OwnStart {bool there=false;int from=0,to=0;};
std::vector<int> starts(const TimeConstants&,Beginning,std::size_t party,const std::vector<OwnStart>& monsters,const Throw&);
// Acts whose gauges are full at once: which go ahead, which are put off,
// which are lost. row: monsters that acted since somebody of the party was ready.
struct Ready {bool monster=false,spared=false;};
struct Ordered {std::vector<int> go,later,lost;int row=0;};
Ordered ordered(const TimeConstants&,const std::vector<std::pair<int,bool>>& party,int able,const std::vector<Ready>&,int row); // party: gauge, can act
}
