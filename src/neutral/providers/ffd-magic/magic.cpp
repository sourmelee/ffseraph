// Final Fantasy Dimensions: the spells a character can call up.
//
// A command of magic belongs to families of spells and is listed when an
// ability the character has learned names it; its list shows the family's
// spells place for place, with a gap for each that is not known. A spell can
// be cast when the abilities in use open its level. The rules are in rules.h
// and equal the original's; which spells are known is asked through the door
// `jobs`, what the abilities open through the door `cells`.
//
// Not here: the lists of a battle, which leave out what cannot be used there,
// and what both parties have learned together (the story and the shops give
// that).
#include "magic.h"
#include "rules.h"
#include <stdexcept>
#include <string>

namespace seraph::neutral {
namespace {
constexpr std::string_view me="ffd-magic";

class FfdMagic final:public Provider {
public:
    explicit FfdMagic(const Tables& t):side_(reads(t,me,"characters","side_mask")),name_(reads(t,me,"commands","name")),cost_(reads(t,me,"magic","mp_cost")),targets_(reads(t,me,"magic","target_class")){
        reads(t,me,"magic","name"); // the menu names spells by it
        const auto count=t.table("commands").rows;
        const auto &families=reads(t,me,"commands","category_mask"),&lists=reads(t,me,"commands","list_flags"),&side=reads(t,me,"commands","side_mask"),
            &order=reads(t,me,"commands","menu_sort"),&menu=reads(t,me,"commands","menu_flags");
        for(std::size_t i=0;i<count;++i)commands_.push_back({std::uint32_t(families.number(i)),int(lists.number(i)),int(side.number(i)),int(order.number(i)),int(menu.number(i))});
        const auto &school=reads(t,me,"magic","school"),&level=reads(t,me,"magic","level");
        for(std::size_t i=0;i<t.table("magic").rows;++i)spells_.push_back({int(school.number(i)),int(level.number(i))});
    }
    void meet(const Doors& doors) override {
        jobs_=doors.jobs;cells_=doors.cells;
        if(!jobs_||!cells_)throw std::runtime_error("This game's rules do not fit together: ffd-magic needs the door "+std::string(jobs_?"cells":"jobs")+", which no provider of the ruleset offers.");
    }
    void stage(const Character& c,Stage& s) const override {
        auto& a=s.abilities;
        a.commands="commands";
        a.listsByCommand=true;
        a.lists.clear();
        std::vector<bool> knows(spells_.size());
        std::uint32_t known=0;
        for(std::size_t i=0;i<spells_.size();++i)if(jobs_->knows(c,int(i))){knows[i]=true;known|=1U<<(spells_[i].family&31);}
        const auto schools=cells_->schools(c);
        for(const auto& [command,on]:ffdcast::commands(commands_,int(side_.number(std::size_t(c.row))),schools.set,schools.learned,known)){
            const auto& of=commands_[std::size_t(command)];
            SpellList list;
            list.name=name_.text(std::size_t(command));list.table="magic";
            list.command=command;list.columns=ffdcast::columns(of);list.on=on;
            for(const int id:ffdcast::list(of,spells_,[&](int i){return bool(knows[std::size_t(i)]);})){
                if(!id){list.places.emplace_back();continue;}
                Spell one;
                one.number=id;one.cost=int(cost_.number(std::size_t(id)));one.targets=int(targets_.number(std::size_t(id)));
                one.all=one.targets&oneOrAll?1:0;
                one.closed=!ffdcast::open(spells_[std::size_t(id)],schools.opens);
                list.places.push_back(one);
            }
            a.lists.push_back(std::move(list));
        }
    }
private:
    static constexpr int oneOrAll=2;
    const Column &side_,&name_,&cost_,&targets_;
    std::vector<ffdcast::Command> commands_;
    std::vector<ffdcast::Spell> spells_;
    const JobsDoor* jobs_=nullptr;
    const CellsDoor* cells_=nullptr;
};
}
std::unique_ptr<Provider> makeFfdMagic(const Tables& tables){return std::make_unique<FfdMagic>(tables);}
}
