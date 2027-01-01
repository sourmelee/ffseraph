#include "story_people.h"
#include "core/parties.h"
#include <algorithm>
#include <stdexcept>

namespace seraph::neutral {
namespace {
// Places in a record of a member [HIGH: src/battle_members.cpp, src/field_member_reference.cpp and src/field_party_ops.cpp read and write them so].
enum:std::size_t {
    number=0x30,jobNow=0x34,experienceNow=0x38,wornAt=0x4e,lockAt=0x58,spellsAt=0x5c,abilitiesAt=0x9c,sheetAt=0xb6,variantAt=0xb8,movesAt=0xb9,
    trainsAt=0xbc,pointsAt=0xc0,jobLevelAt=0xc4,jobMostAt=0xd8,jobPointsAt=0xec,levelAt=0x114,hpAt=0x118,mpAt=0x11c,statesAt=0x120,rowAt=0x134
};
constexpr std::uint32_t down=0x80;
constexpr int machinePeople=24,machineJobs=20,wornPlaces=5;
struct Seen {const char* name;std::size_t at;}; // a value of a character and where the machine reads it
constexpr std::array<Seen,13> seen{{{"hp",0x1f0},{"mp",0x1f4},{"strength",0x1f8},{"speed",0x1fc},{"vitality",0x200},{"intellect",0x204},{"mind",0x208},
    {"attack",0x20c},{"accuracy",0x210},{"defence",0x214},{"evasion",0x218},{"magic_defence",0x21c},{"magic_evasion",0x220}}};

template<class Bits> void bits(Bits&& put,const std::vector<bool>& from,std::size_t bytes){
    for(std::size_t byte=0;byte<bytes;++byte){
        unsigned v=0;
        for(std::size_t i=0;i<8;++i)if(byte*8+i<from.size()&&from[byte*8+i])v|=1U<<i;
        put(byte,std::uint8_t(v));
    }
}
std::int64_t of(const Table& t,const char* column,std::size_t row){const auto* c=t.find(column);return c&&row<c->numbers.size()?c->number(row):0;}
}
StoryPeople::StoryPeople(const Module& module,const Rules& rules,Game& game,FieldMoney& money)
    :bags(std::make_shared<FieldItemInventory>()),module_(module),rules_(rules),game_(game),money_(money) {
    if(!rules.parties()||!rules.bag()||!rules.equipment()||!rules.jobs()||!rules.levels())
        throw std::runtime_error("A module whose story runs on the shared event machine needs the doors levels, jobs, equipment, items and parties.");
    if(game.characters.size()>std::size_t(machinePeople)||rules.parties()->many()>sides.groups.size()||rules.parties()->bags()>bags->counts.size()||rules.equipment()->places().size()>std::size_t(wornPlaces))
        throw std::runtime_error("The module has more characters, parties, bags or places of equipment than the event machine knows.");
    for(const auto& one:seen)values_.push_back(rules.values().find(one.name));
    for(const auto& place:rules.equipment()->places())wornFirst_.push_back(std::max(0,rules.bag()->number(place.table,0)));
    bags->catalog.resize(std::min<std::size_t>(module.tables.table("items").rows,bags->counts[0].size())); // the machine asks only how many things there are
    const auto& people=module.tables.table("characters");
    for(std::size_t who=0;who<game.characters.size();++who){
        auto v=records.members[int(who)].view();
        const auto row=std::size_t(game.characters[who].row);
        v.put8(number,std::uint8_t(who));
        v.put32(lockAt,std::uint32_t(of(people,"equipment_lock",row)));
        v.put16(sheetAt,std::uint16_t(of(people,"sheet",row)));v.put8(variantAt,std::uint8_t(of(people,"sheet_variant",row)));
        v.put8(movesAt,std::uint8_t(of(people,"unknown_37",row)));v.put32(trainsAt,std::uint32_t(of(people,"job_system",row)));
    }
    show();
}
MemberStatusImage* StoryPeople::member(int who) {
    const auto found=records.members.find(who);
    if(found==records.members.end())throw Unsupported("The story asks for character "+std::to_string(who)+", whom the module does not have");
    return &found->second;
}
void StoryPeople::showOne(std::size_t who) {
    const auto& c=game_.characters[who];
    auto v=records.members.at(int(who)).view();
    v.put8(jobNow,std::uint8_t(std::max(0,c.job)));v.put8(levelAt,std::uint8_t(c.level-1));v.put32(experienceNow,c.experience);
    for(std::size_t i=0;i<std::size_t(wornPlaces);++i){
        const int row=i<c.worn.size()?c.worn[i]:-1;
        v.put16(wornAt+2*i,std::uint16_t(row<0?0:rules_.bag()->number(rules_.equipment()->places()[i].table,row)));
    }
    bits([&](std::size_t i,std::uint8_t b){v.put8(spellsAt+i,b);},c.spells,32);
    bits([&](std::size_t i,std::uint8_t b){v.put8(abilitiesAt+i,b);},c.abilities,16);
    v.put32(pointsAt,std::uint32_t(c.jobPoints));
    for(std::size_t job=0;job<std::size_t(machineJobs);++job){
        const JobState state=job<c.jobs.size()?c.jobs[job]:JobState{};
        v.put8(jobLevelAt+job,std::uint8_t(state.level));v.put8(jobMostAt+job,std::uint8_t(state.most));v.put16(jobPointsAt+2*job,std::uint16_t(state.points));
    }
    v.put32(hpAt,std::uint32_t(c.hp));v.put32(mpAt,std::uint32_t(c.mp));
    v.put32(statesAt,(std::uint32_t(c.mood)&~down)|(c.hp?0U:down));v.put32(rowAt,c.back?1U:0U);
    const auto worth=rules_.worth(game_,int(who));
    const auto value=[&](std::size_t i){return values_[i]<0?0:worth.values[std::size_t(values_[i])];};
    for(std::size_t i=0;i<seen.size();++i)v.put32(seen[i].at,std::uint32_t(value(i)));
    // Of the attack the record holds what the weapon brings alone; the rules say it as the menu shows it [HIGH: src/field_equipment.cpp, fieldEquipmentStats].
    const int strength=value(2);
    v.put32(seen[7].at,std::uint32_t(value(7)-c.level/4-(strength>99?100+(strength-100)/2:strength)-3));
}
void StoryPeople::show() {
    for(std::size_t who=0;who<game_.characters.size();++who)showOne(who);
    records.learnedJobs=0;
    for(std::size_t job=0;job<std::size_t(machineJobs)&&job<game_.jobs.size();++job)if(game_.jobs[job])records.learnedJobs|=1U<<job;
    records.bagSide=unsigned(game_.carried);
    sides.active=unsigned(game_.led);
    for(std::size_t side=0;side<sides.groups.size();++side){
        auto& line=sides.groups[side];line.fill(-1);
        const auto& from=int(side)==game_.led?game_.party:side<game_.parties.size()?game_.parties[side]:std::vector<int>{};
        std::copy_n(from.begin(),std::min(from.size(),line.size()),line.begin());
    }
    bags->activeBag=unsigned(game_.carried);money_.side=unsigned(game_.carried);
    for(std::size_t b=0;b<bags->counts.size();++b){
        const bool mine=int(b)==game_.carried;
        if(!mine&&b>=game_.packs.size())continue;
        const auto& places_=mine?game_.bag:game_.packs[b].bag;
        const auto& known=mine?game_.together:game_.packs[b].together;
        bags->counts[b].fill(0);bags->slots[b].fill(0);
        for(std::size_t i=0;i<places_.size()&&i<bags->slots[b].size();++i)if(places_[i].number>=0){
            bags->slots[b][i]=places_[i].number;bags->counts[b].at(std::size_t(places_[i].number))=places_[i].count;
        }
        money_.wallets[b]=std::int32_t(mine?game_.gil:game_.packs[b].gil);
        bits([&](std::size_t i,std::uint8_t v){records.sharedAbilities[b][i]=v;},known.abilities,16);
        bits([&](std::size_t i,std::uint8_t v){records.sharedMagic[b][i]=v;},known.spells,32);
    }
    last_=records;lastSides_=sides;lastMoney_=money_;
}
void StoryPeople::take() {
    const auto learned=[](std::uint32_t now,std::uint32_t before,std::size_t first,const std::function<void(std::size_t,bool)>& say){
        for(std::size_t i=0;now!=before&&i<8;++i)if((now^before)>>i&1)say(first+i,(now>>i&1)!=0);
    };
    for(std::size_t job=0;job<std::size_t(machineJobs)&&job<game_.jobs.size();++job)
        if((records.learnedJobs^last_.learnedJobs)>>job&1)game_.jobs[job]=(records.learnedJobs>>job&1)!=0;
    for(std::size_t b=0;b<bags->counts.size();++b){
        const bool mine=int(b)==game_.carried;
        if(!mine&&b>=game_.packs.size())continue;
        auto& known=mine?game_.together:game_.packs[b].together;
        for(std::size_t i=0;i<16;++i)learned(records.sharedAbilities[b][i],last_.sharedAbilities[b][i],8*i,[&](std::size_t row,bool on){
            if(mine)rules_.learnTogether(game_,Lesson::Kind::ability,int(row),on);else if(row<known.abilities.size())known.abilities[row]=on;});
        for(std::size_t i=0;i<32;++i)learned(records.sharedMagic[b][i],last_.sharedMagic[b][i],8*i,[&](std::size_t row,bool on){
            if(mine)rules_.learnTogether(game_,Lesson::Kind::spell,int(row),on);else if(row<known.spells.size())known.spells[row]=on;});
        if(money_.wallets[b]!=lastMoney_.wallets[b])(mine?game_.gil:game_.packs[b].gil)=std::uint32_t(std::max(0,money_.wallets[b]));
    }
    for(std::size_t who=0;who<game_.characters.size();++who){
        const auto now=records.members.at(int(who)).view(),before=last_.members.at(int(who)).view();
        auto& c=game_.characters[who];
        for(std::size_t i=0;i<16;++i)learned(now.u8(abilitiesAt+i),before.u8(abilitiesAt+i),8*i,[&](std::size_t row,bool on){if(row<c.abilities.size())c.abilities[row]=on;});
        for(std::size_t i=0;i<32;++i)learned(now.u8(spellsAt+i),before.u8(spellsAt+i),8*i,[&](std::size_t row,bool on){if(row<c.spells.size())c.spells[row]=on;});
        if(now.u32(pointsAt)!=before.u32(pointsAt))c.jobPoints=now.i32(pointsAt);
        if(now.u32(hpAt)!=before.u32(hpAt)||now.u32(mpAt)!=before.u32(mpAt)||now.u32(statesAt)!=before.u32(statesAt)){
            c.hp=now.u32(statesAt)&down?0:now.i32(hpAt);c.mp=now.i32(mpAt);c.mood=int(now.u32(statesAt)&~down);
        }
        if(now.u32(rowAt)!=before.u32(rowAt))c.back=now.u32(rowAt)!=0;
    }
    if(sides.groups!=lastSides_.groups)for(std::size_t side=0;side<sides.groups.size();++side){
        const bool mine=int(side)==game_.led;
        if(!mine&&side>=game_.parties.size())continue;
        auto& to=mine?game_.party:game_.parties[side];
        std::copy_n(sides.groups[side].begin(),std::min(to.size(),places),to.begin());
        for(const int who:to)if(who>=0&&std::size_t(who)<game_.known.size())game_.known[std::size_t(who)]=true;
    }
    last_=records;lastSides_=sides;lastMoney_=money_;
}
void StoryPeople::begin(const InitialParty& start,unsigned bag) {
    const auto size=game_.party.size();
    std::fill(game_.known.begin(),game_.known.end(),false);
    for(std::size_t side=0;side<game_.parties.size();++side){
        std::vector<int> line(size,-1);
        for(std::size_t i=0;i<size&&i<places;++i){
            line[i]=start.groups[side][i];
            if(line[i]>=0)game_.known.at(std::size_t(line[i]))=true;
        }
        if(side==start.active){game_.party=std::move(line);game_.parties[side].clear();}else game_.parties[side]=std::move(line);
    }
    game_.led=int(start.active);
    for(auto& c:game_.characters)c.back=false;
    neutral::carry(game_,bag);
    show();
}
void StoryPeople::clamp(int who) {
    auto& c=game_.characters.at(std::size_t(who));
    const auto worth=rules_.worth(game_,who);
    c.hp=std::min(c.hp,worth.hp);c.mp=std::min(c.mp,worth.mp);
}
void StoryPeople::add(int item,int count) {
    if(!item)return; // thing 0 is no thing; scripts that take off nothing put it into the bag
    take();
    if(count>0)rules_.bag()->add(game_,item,count);
    else if(count<0)rules_.bag()->take(game_,item,std::min(-count,rules_.bag()->count(game_,item)));
    show();
}
void StoryPeople::equip(bool force,int place,int who,int item) {
    if(who<0||std::size_t(who)>=game_.characters.size()||place<0||std::size_t(place)>=wornFirst_.size()||item<0)return;
    take();
    auto& worn=game_.characters[std::size_t(who)].worn;
    const auto off=[&](int which){return rules_.wear(game_,who,std::size_t(which),-1).empty();};
    const auto& items=module_.tables.table("items");
    const auto bothHands=[&](int row){return row>=0&&(of(items,"item_flags",std::size_t(row))&1)!=0;};
    const auto at=std::size_t(place);
    if(!item){
        if(worn[at]>=0&&!off(place)&&force)worn[at]=-1;
    }else if(!rules_.wear(game_,who,at,item-wornFirst_[at]).empty()&&force){
        // The story puts it on whatever the rules say: one of it goes from the bag when there is one, and what was worn there is gone.
        if(rules_.bag()->count(game_,item)>0)rules_.bag()->take(game_,item,1);
        worn[at]=item-wornFirst_[at];
        const auto empty=[&](int which){if(worn[std::size_t(which)]>=0&&!off(which))worn[std::size_t(which)]=-1;};
        if(place<2){
            const int other=1-place;
            if(bothHands(worn[at])||bothHands(worn[std::size_t(other)]))empty(other);
        }
    }
    clamp(who);
    show();
}
void StoryPeople::level(int who,int level,bool exactly) {
    if(who<0||std::size_t(who)>=game_.characters.size())return;
    take();
    auto& c=game_.characters[std::size_t(who)];
    const int wanted=std::clamp(exactly?level:c.level+level,1,rules_.levels()->topLevel());
    if(wanted!=c.level){c.level=wanted;c.experience=wanted>1?rules_.levels()->experience(c.row,wanted-1):0;}
    clamp(who);
    show();
}
void StoryPeople::change(int who,int job) {
    if(who<0||std::size_t(who)>=game_.characters.size())return;
    take();
    auto& c=game_.characters[std::size_t(who)];
    // The story asks nobody whether the job can be taken [HIGH: src/field_job.cpp, changeFieldJob].
    for(std::size_t place=0;place<c.worn.size();++place)if(c.worn[place]>=0){
        rules_.bag()->add(game_,rules_.bag()->number(rules_.equipment()->places()[place].table,c.worn[place]),1);
        c.worn[place]=-1;
    }
    if(rules_.cells())rules_.cells()->clear(c);
    rules_.jobs()->take(game_,c,job);
    clamp(who);
    show();
}
void StoryPeople::unite() {take();rules_.unite(game_);show();}
void StoryPeople::lead(int side) {take();neutral::lead(game_,std::size_t(side));show();}
void StoryPeople::carry(int bag) {take();neutral::carry(game_,std::size_t(bag));show();}
void StoryPeople::remember(unsigned flags,int which,int value) {
    auto& kept=records.recollect;
    if(unsigned(which)>=kept.size())throw Unsupported("The story remembers something the machine has no place for");
    const auto set=[&](std::size_t i){kept[i]=std::clamp(flags&2U?value:kept[i]+value,10,255);};
    if(flags&1U)for(std::size_t i=0;i<kept.size();++i)set(i);
    else set(std::size_t(which));
}
std::uint32_t StoryPeople::gil() const {return game_.gil;}
std::vector<StoryPeople::Look> StoryPeople::looks() const {
    std::vector<Look> out;
    const auto& people=module_.tables.table("characters");
    for(const auto& [who,image]:records.members){
        const auto v=image.view();const auto row=std::size_t(game_.characters[std::size_t(who)].row);
        if(v.i16(sheetAt)!=int(of(people,"sheet",row))||v.u8(movesAt)!=int(of(people,"unknown_37",row)))out.push_back({who,v.i16(sheetAt),v.u8(movesAt)});
    }
    return out;
}
void StoryPeople::looks(const std::vector<Look>& all) {
    const auto& people=module_.tables.table("characters");
    for(auto& [who,image]:records.members){
        auto v=image.view();const auto row=std::size_t(game_.characters[std::size_t(who)].row);
        v.put16(sheetAt,std::uint16_t(of(people,"sheet",row)));v.put8(movesAt,std::uint8_t(of(people,"unknown_37",row)));
    }
    for(const auto& one:all){auto v=member(one.who)->view();v.put16(sheetAt,std::uint16_t(one.sheet));v.put8(movesAt,std::uint8_t(one.moves));}
}
}
