#pragma once
// The jobs of Final Fantasy Dimensions as plain functions, equal to the
// original's own (FFOracle docs/formats/job_progression.md): AddAp,
// IsMemberAddApEnable, SetJobStatus, InitMemberAbilitySlot,
// SetMemberPassiveAbility with SetMemberCommandAbility, CreateJobList and
// IsJobAllMaster. FFOracle's vectors are the program's own answers on made-up
// tables; tests/neutral_ffd_tests.cpp asks these functions the same.
#include <array>
#include <cstdint>
#include <functional>
#include <utility>
#include <vector>

namespace seraph::neutral::ffd {
constexpr int topJobLevel=20; // and as many lessons
constexpr int heldJobs=20;    // the jobs a character can have levels of
constexpr int freelancer=1;   // Jobless: what a character without a job has
constexpr int mostSlots=6;
struct Teaches {int cost=0,kind=0,what=0;};
enum {teachesAbility=1,teachesSpell=2,teachesOther=3,oneSlot=1};
struct Job {
    int side=0,slots=0,order=0,flags=0; // bits of the sides it is for; slots at its beginning; its place in the menu; bit 0: it has levels
    std::array<int,7> share{};          // hundredths of HP, MP and the five values
    std::array<int,6> innate{};         // abilities, 0 none
    std::array<Teaches,topJobLevel> lessons{};
    bool levels() const {return flags&1;}
    // What it takes to leave a level. Past the last lesson the original reads on into the next numbers of its record.
    int cost(int level) const {return level<topJobLevel?lessons[std::size_t(level)].cost:std::int16_t(lessons[0].kind|lessons[1].kind<<8);}
};
struct Ability {int cost=0,family=0,step=0,command=0,ranks=0,flags=0;}; // `step`: its place within the family (White Magic Lv3); `ranks`: a bit for each level of spells it opens
enum {fromSpells=1,upgrades=4}; // of an ability's flags: it comes with a spell; it takes the place of one the job has

struct Learned { // what the character knows, and how it is told that they know more
    std::function<bool(int)> ability,spell;
    std::function<void(int)> learnAbility,learnSpell;
};
struct Progress {int level=0,most=0,points=0;};
bool canGain(const Job&,const Progress&);
struct Gained {bool rose=false;int levels=0;std::vector<std::pair<int,int>> learned;}; // kind and what
Gained gain(const Job&,Progress&,int points,const Learned&);
// The slots for abilities; `job` is its number.
int slotsOf(const Job&,int job,int level);
// A value of a character: of the level's row the job's share, one hundredth more of that for each level of the job, and
// what is the character's own; reckoned in 256ths, kept between 1 and the most there is.
int worth(int row,int share,int jobLevel,int own,int most);
// The abilities a job has by itself; a better one of the same family that was learned takes the place.
std::vector<int> innate(const Job&,const std::vector<Ability>&,const std::function<bool(int)>& learned);
// The abilities in use, in the order they are taken up, and the levels of spells they open, by family of spells.
struct Selection {std::vector<int> chosen;std::array<int,20> opens{};};
void take(Selection&,int ability,const std::vector<Ability>&,const std::vector<std::uint32_t>& families,const std::function<bool(int)>& learned);
std::vector<int> commands(const Selection&,const std::vector<Ability>&);
// The jobs of the menu: known, for the character's side, in the order the original's exchange sort leaves them.
std::vector<int> menu(const std::vector<Job>&,const std::function<bool(int)>& known,int side);
bool allMastered(const std::vector<Job>&,const std::function<int(int)>& level,int side);
}
