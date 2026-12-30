#pragma once
// The lists of spells of Final Fantasy Dimensions as plain functions, equal
// to the original's own (FFOracle docs/formats/field_use.md 1 and 5): which
// commands the Magic screen lists and in which order
// (CreateMemberMenuCommand with QuickSort), a command's spells place for
// place (MakeListToCommand), and which of them the abilities in use open (the
// last pass of SetMemberEquipStatus). FFOracle's vectors are the program's
// own answers on made-up tables; tests/neutral_ffd_tests.cpp asks these
// functions the same.
#include <cstdint>
#include <functional>
#include <vector>

namespace seraph::neutral::ffdcast {
struct Command {std::uint32_t families=0;int lists=0,side=0,order=0,menu=0;};
enum {inMenu=1,withAbility=2,withSpell=4,noGaps=8}; // of a command's `menu`: it can be listed; when an ability gives its families; when a spell of them is known; a spell that is not known leaves no gap
enum {threeColumns=4};                              // of its `lists`
struct Spell {int family=0,level=0;};

// `set`: the families of spells that what the job brings and what is set in the cells have a command for; `learned`: those
// and the ones of every learned ability; `known`: those of the spells that are known; one bit each.
struct Listed {int command=0;bool on=false;}; // on: it can be used with what is set now
std::vector<Listed> commands(const std::vector<Command>&,int side,std::uint32_t set,std::uint32_t learned,std::uint32_t known);
int columns(const Command&);
// Place for place, 0 where a spell of the command is not known; as many as fill the last line that has one. The bit of the
// things in the bag (family 0) says nothing here: no command of the Magic screen has it.
std::vector<int> list(const Command&,const std::vector<Spell>&,const std::function<bool(int)>& known);
// Whether a known spell can be cast: a bit for each level of its family.
bool open(const Spell&,const std::vector<std::uint32_t>& opens);
}
