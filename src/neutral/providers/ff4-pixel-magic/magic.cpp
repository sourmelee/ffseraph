// Final Fantasy IV, Pixel Remaster: the commands of a character, and a list
// of spells for each command that has one.
//
// Equal, case for case, to FFSentinel tools/pr_rules_learning.py (learns_4),
// which is equal to the Steam program on the bench: a spell is known from the
// start (the character's group in `ability_random_group`) or from the level
// at which the job teaches it. So nothing has to be kept in a save for it.
#include "magic.h"
#include <algorithm>
#include <array>
#include <stdexcept>

namespace seraph::neutral {
namespace {
constexpr std::string_view me="ff4-pixel-magic";
enum {byLevel=1,spellKind=4}; // learning, type_id; content, type_id

class Ff4PixelMagic final:public Provider {
public:
    explicit Ff4PixelMagic(const Tables& t):
        status_(reads(t,me,"characters","status")),level_(reads(t,me,"character_status","lv")),job_(reads(t,me,"character_status","job_id")),
        first_(reads(t,me,"character_status","ability_random_group_id")),name_(reads(t,me,"command","name")),listed_(reads(t,me,"command","ability_group_id")),
        group_(reads(t,me,"ability","ability_group_id")),order_(reads(t,me,"ability","sort_id")),cost_(reads(t,me,"ability","use_value")){
        for(std::size_t i=0;i<commands_.size();++i)commands_[i]=&reads(t,me,"character_status","command_id"+std::to_string(i+1));
        reads(t,me,"ability","name"); // the menu names spells by it
        const auto abilities=group_.numbers.size(),records=level_.numbers.size();
        const auto &type=reads(t,me,"learning","type_id"),&at=reads(t,me,"learning","value1"),&job=reads(t,me,"learning","job_id"),&content=reads(t,me,"learning","content_id");
        const auto &kind=reads(t,me,"content","type_id"),&value=reads(t,me,"content","type_value");
        for(std::size_t row=0;row<type.numbers.size();++row){
            const auto c=std::size_t(content.number(row));
            if(type.number(row)!=byLevel||c>=kind.numbers.size()||kind.number(c)!=spellKind)continue;
            taught_.push_back({int(job.number(row)),int(at.number(row)),spell(value.number(c),abilities)});
        }
        const auto &of=reads(t,me,"ability_random_group","group_id"),&which=reads(t,me,"ability_random_group","ability_id");
        for(std::size_t row=0;row<of.numbers.size();++row)if(of.number(row)>0)begins_.push_back({int(of.number(row)),spell(which.number(row),abilities)});
        for(const auto s:status_.numbers)if(s<0||std::size_t(s)>=records)throw std::runtime_error("The module's table \"characters\" names a row of \"character_status\" that is not there.");
        for(const auto* column:commands_)for(const auto c:column->numbers)if(std::size_t(c)>=name_.texts.size())
            throw std::runtime_error("The module's table \"character_status\" names a command that is not there.");
    }
    void stage(const Character& c,Stage& s) const override {
        const auto record=std::size_t(status_.number(std::size_t(c.row)));
        auto& a=s.abilities;
        a.commands="command";
        std::vector<int> known;
        if(const auto group=int(first_.number(record)))for(const auto& [of,which]:begins_)if(of==group)known.push_back(which);
        for(const auto& lesson:taught_)if(lesson.job==int(job_.number(record))&&lesson.level>int(level_.number(record))&&lesson.level<=c.level)known.push_back(lesson.spell);
        std::sort(known.begin(),known.end(),[&](int x,int y){return std::pair(order_.number(std::size_t(x)),x)<std::pair(order_.number(std::size_t(y)),y);});
        known.erase(std::unique(known.begin(),known.end()),known.end());
        for(const auto* column:commands_){
            const auto command=std::size_t(column->number(record));
            if(!command)continue;
            a.menu.push_back(Command{int(command)});
            const auto of=listed_.number(command);
            if(!of)continue;
            SpellList list;
            list.name=name_.text(command);list.table="ability";
            for(const int which:known)if(group_.number(std::size_t(which))==of){Spell one;one.number=which;one.cost=int(cost_.number(std::size_t(which)));list.places.push_back(one);}
            a.lists.push_back(std::move(list));
        }
    }
private:
    static int spell(std::int64_t which,std::size_t abilities){
        if(which<0||std::size_t(which)>=abilities)throw std::runtime_error("The module's tables teach a spell that is not there ("+std::to_string(which)+").");
        return int(which);
    }
    struct Lesson {int job=0,level=0,spell=0;};
    const Column &status_,&level_,&job_,&first_,&name_,&listed_,&group_,&order_,&cost_;
    std::array<const Column*,6> commands_{};
    std::vector<Lesson> taught_;
    std::vector<std::pair<int,int>> begins_; // group, spell
};
}
std::unique_ptr<Provider> makeFf4PixelMagic(const Tables& tables){return std::make_unique<Ff4PixelMagic>(tables);}
}
