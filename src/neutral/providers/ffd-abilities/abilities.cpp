// Final Fantasy Dimensions: the abilities a character uses.
//
// A job brings some by itself and a number of cells; the player sets others
// in the cells, each over as many as it costs. All of those in use together
// give the commands of battle and lift HP, MP and the five values. The rules
// are in rules.h and equal the original's; here they are put on the core's
// characters and the module's tables. The job itself is asked through the
// door `jobs`.
//
// What is worn can bring an ability (door `equipment`), and those in use say
// what else may be worn: kinds of things, one weapon in both hands, a weapon
// in each (`lets`), and which families and levels of spells they open
// (`schools`).
//
// Not here: what abilities say to a battle (more AP, counters ...). The
// numbers Recollect remembers are a new game's (ten each); battles will
// change them.
#include "abilities.h"
#include "rules.h"
#include <algorithm>
#include <stdexcept>
#include <string>

namespace seraph::neutral {
namespace {
constexpr std::string_view me="ffd-abilities";
constexpr std::array<std::string_view,7> names{"hp","mp","strength","speed","vitality","intellect","mind"};
constexpr int attack=1,remembered=10,mostValue=255;

class FfdAbilities final:public Provider,public CellsDoor {
public:
    explicit FfdAbilities(const Tables& t):set_(reads(t,me,"characters","slot_abilities")){
        all_.resize(t.table("abilities").rows);
        const auto fill=[&](std::string_view column,int ffdset::Ability::* at){
            const auto& c=reads(t,me,"abilities",column);
            for(std::size_t i=0;i<all_.size();++i)all_[i].*at=int(c.number(i));
        };
        fill("cost",&ffdset::Ability::cost);fill("category",&ffdset::Ability::family);fill("priority",&ffdset::Ability::step);fill("command",&ffdset::Ability::command);
        fill("rank",&ffdset::Ability::ranks);fill("flags130",&ffdset::Ability::flags);fill("stat_mask",&ffdset::Ability::lifts);fill("stat_flat",&ffdset::Ability::plain);
        fill("stat_pct",&ffdset::Ability::hundredths);fill("flags12c",&ffdset::Ability::marks);fill("sort_group",&ffdset::Ability::group);fill("sort_flags",&ffdset::Ability::kind);
        const auto &wears=reads(t,me,"abilities","equip_types"),&keeps=reads(t,me,"abilities","flags124");
        for(std::size_t i=0;i<all_.size();++i){all_[i].wears=std::uint32_t(wears.number(i));all_[i].keepsOut=std::uint32_t(std::int32_t(keeps.number(i)));}
        for(const auto v:reads(t,me,"commands","category_mask").numbers)families_.push_back(std::uint32_t(v));
        for(const auto v:reads(t,me,"magic","school").numbers)school_.push_back(int(v));
        if(all_.size()<=std::size_t(attack))throw std::runtime_error("The module's table \"abilities\" has no attack.");
        for(const auto& a:all_)if(a.command<0||std::size_t(a.command)>=families_.size())throw std::runtime_error("The module's table \"abilities\" names a command that is not there.");
        for(std::size_t row=0;row<t.table("characters").rows;++row)for(std::size_t i=0;i<set_.listSize(row);++i)
            if(const auto v=set_.listValue(row,i);v<0||std::size_t(v)>=all_.size())throw std::runtime_error("The module's table \"characters\" sets an ability that is not there in row "+std::to_string(row)+".");
    }
    void bind(const ValueList& values) override {for(std::size_t i=0;i<names.size();++i)at_[i]=values.find(names[i]);}
    void meet(const Doors& doors) override {
        jobs_=doors.jobs;equipment_=doors.equipment;
        if(!jobs_)throw std::runtime_error("This game's rules do not fit together: ffd-abilities needs the door jobs, which no provider of the ruleset offers.");
        const auto* table=jobs_;
        taught_.clear();
        for(int job=0;job<int(table->many());++job){
            std::vector<int> by;
            for(const auto& lesson:table->lessons(job))by.push_back(lesson.kind==Lesson::Kind::ability&&lesson.row>=0&&std::size_t(lesson.row)<all_.size()?lesson.row:-1);
            taught_.push_back(std::move(by));
        }
    }
    void begin(Character& c) const override {
        clear(c);
        const auto row=std::size_t(c.row);
        for(std::size_t i=0;i<set_.listSize(row);++i)ffdset::add(c.cells,count(c),int(set_.listValue(row,i)),all_);
    }
    void stage(const Character& c,Stage& s) const override {
        const auto used=selection(c);
        s.abilities.commands="commands";
        s.abilities.menu.clear();
        for(const int number:ffdset::commands(used,all_))s.abilities.menu.push_back(Command{number,0,0});
        std::array<int,7> values{};
        const bool recollects=used.marks&ffdset::recollects;
        s.keepsOut|=used.keepsOut;
        for(std::size_t i=0;i<values.size();++i)if(at_[i]>=0){
            auto& base=s.base[std::size_t(at_[i])];
            if(recollects&&i>1)base=std::min(remembered,mostValue); // in the place of what level and job give, not on top of it
            values[i]=base;
        }
        const auto more=ffdset::gains(values,used.chosen,all_);
        for(std::size_t i=0;i<more.size();++i)if(at_[i]>=0)s.plain[std::size_t(at_[i])]+=more[i];
    }
    const CellsDoor* cells() const override {return this;}

    std::string_view table() const override {return "abilities";}
    std::vector<Place> places(const Character& c) const override {
        std::vector<Place> out;
        for(const int id:jobs_->innate(c))out.push_back({Place::Kind::fixed,id});
        for(int at=0;at<count(c);++at){
            const int there=c.cells[std::size_t(at)];
            out.push_back({there<0?Place::Kind::covered:Place::Kind::open,there>0?there:-1});
        }
        return out;
    }
    std::vector<std::string_view> orders() const override {return {"Job","Type","Cost"};}
    std::vector<int> offers(const Character& c,int order) const override {
        auto out=ffdset::list(all_,[&](int id){return learned(c,id);});
        ffdset::sort(out,order,all_,taught_);
        return out;
    }
    int cost(int ability) const override {return ability>=0&&std::size_t(ability)<all_.size()?all_[std::size_t(ability)].cost:0;}
    bool active(const Character& c,int ability) const override {return ffdset::covered(ability,jobs_->innate(c),c.cells,count(c),all_);}
    int set(Character& c,std::size_t place,int ability) const override {
        const int fixed=int(jobs_->innate(c).size()),many=count(c),at=int(place)-fixed;
        if(at<0||at>=many)return -1;
        if(ability<1){ffdset::release(c.cells,many,at);return int(place);}
        int from=at;
        if(!ffdset::fits(many,at,ability,all_)){
            from=ffdset::above(c.cells,many,at,ability,all_);
            if(from<0)return -1;
        }
        return ffdset::put(c.cells,many,from,ability,all_)?fixed+from:-1;
    }
    void clear(Character& c) const override {c.cells.assign(ffdset::mostCells,0);}
    bool sound(const Character& c) const override {return ffdset::sound(c.cells,count(c),all_);}
    Lets lets(const Character& c) const override {const auto used=selection(c);return {used.wears,(used.marks&ffdset::bothHands)!=0,(used.marks&ffdset::twoWeapons)!=0};}
    Schools schools(const Character& c) const override {
        const auto used=selection(c);
        const auto families=ffdset::families(jobs_->innate(c),c.cells,count(c),all_,families_,[&](int id){return learned(c,id);});
        Schools out;
        for(const int levels:used.opens)out.opens.push_back(std::uint32_t(levels));
        out.set=families.set;out.learned=families.learned;
        return out;
    }
private:
    static bool has(const std::vector<bool>& known,int id){return id>=0&&std::size_t(id)<known.size()&&known[std::size_t(id)];}
    static bool learned(const Character& c,int id){return has(c.abilities,id)||has(c.together.abilities,id);}
    int count(const Character& c) const {return std::clamp(jobs_->slots(c),0,int(std::min(c.cells.size(),ffdset::mostCells)));}
    ffdset::Selection selection(const Character& c) const {
        const auto knows=[&](int id){return learned(c,id);};
        ffdset::Selection s;
        ffdset::take(s,attack,all_,families_,knows);
        for(const int id:jobs_->innate(c))ffdset::take(s,id,all_,families_,knows);
        for(int at=0;at<count(c);++at)ffdset::take(s,c.cells[std::size_t(at)],all_,families_,knows);
        if(equipment_)for(const int id:equipment_->grants(c))ffdset::take(s,id,all_,families_,knows);
        std::uint32_t schools=0; // of the spells that are known
        for(std::size_t i=0;i<school_.size();++i)if(jobs_->knows(c,int(i)))schools|=1U<<(school_[i]&31);
        for(int id=0;id<int(all_.size());++id){
            const auto& a=all_[std::size_t(id)];
            if((a.flags&ffdset::fromSpells)&&a.command&&(families_[std::size_t(a.command)]&schools))ffdset::take(s,id,all_,families_,knows);
        }
        return s;
    }
    const Column& set_;
    ffdset::Abilities all_;
    std::vector<std::uint32_t> families_;
    std::vector<int> school_;
    std::vector<std::vector<int>> taught_;
    std::array<int,7> at_{};
    const JobsDoor* jobs_=nullptr;
    const EquipmentDoor* equipment_=nullptr;
};
}
std::unique_ptr<Provider> makeFfdAbilities(const Tables& tables){return std::make_unique<FfdAbilities>(tables);}
}
