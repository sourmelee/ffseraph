#include "field_ability.h"
#include "battle_commands.h"
#include "oracle_data.h"
#include <algorithm>
#include <iostream>

using namespace seraph;
using oracle::Node;
namespace {
void check(bool ok,const std::string& message){if(!ok)throw std::runtime_error(message);}
int number(const Node& n,const char* key){return int(n.at(key).number());}
void loadMenu(BattleImageView menu,const Node& words){
    for(const auto& word:words.array)menu.put32(unsigned(word.at(0).number()),std::uint32_t(word.at(1).number()));
}
void checkMenu(ConstBattleImageView menu,const Node& words,bool onlyList){
    for(const auto& word:words.array){
        const auto offset=unsigned(word.at(0).number());
        if(onlyList&&offset!=0x2c&&offset!=0x3d0&&offset!=0xbe8)continue;
        check(menu.i32(offset)==word.at(1).number(),"Menu word "+std::to_string(offset));
    }
}
void loadMember(MemberStatusImage& member,int id,const Node& record){
    auto m=member.view();
    m.put8(0x30,id);
    m.put8(0x34,number(record,"job"));
    m.put8(0x12c,number(record,"equip"));
    m.put16(0x302,number(record,"capacity"));
    for(unsigned i=0;i<6;++i)m.put16(0x304+2*i,int(record.at("cells").at(i).number()));
    const auto& innate=record.at("innate").array;
    m.put16(0x2f4,innate.size());
    for(unsigned i=0;i<innate.size();++i)m.put16(0x2f6+2*i,int(innate[i].number()));
    const auto& bits=record.at("personal").string();
    for(unsigned i=0;i<16;++i)m.put8(0x9c+i,std::stoi(bits.substr(2*i,2),nullptr,16));
    for(unsigned i=0;i<5;++i)m.put16(0x4e +2*i,int(record.at("gear").at(i).number()));
}
void checkSlots(const AbilitySlots& slots,const Node& record){
    check(int(slots.capacity)==number(record,"capacity"),"Capacity");
    for(unsigned i=0;i<6;++i)check(slots.cells[i]==record.at("cells").at(i).number(),"Cell "+std::to_string(i));
}
void checkMember(ConstBattleImageView member,const Node& record){
    checkSlots(readAbilitySlots(member),record);
    const auto& innate=record.at("innate").array;
    check(member.u16(0x2f4)==innate.size(),"Innate count");
    for(unsigned i=0;i<innate.size();++i)check(member.i16(0x2f6+2*i)==innate[i].number(),"Innate ability");
}

void run(const Node& fixture){
    const auto kind=fixture.at("kind").string();
    const auto& args=fixture.at("args");
    const auto& before=fixture.at("before");
    const auto& after=fixture.at("after");
    BattleMemberTables tables;
    for(const auto& entry:fixture.at("defs").array){
        auto& body=tables.initial.passives.emplace_back().body;
        const std::array<unsigned,8> offsets{0,4,5,6,16,17,22,23};
        for(unsigned i=0;i<offsets.size();++i)body[offsets[i]]=std::uint8_t(entry.at(i).number());
    }
    for(const auto& entry:fixture.at("jobs").array){
        auto& job=tables.jobs.emplace_back();
        for(unsigned i=0;i<6;++i)job.base.innateAbilities[i]=std::uint8_t(entry.at(i).number());
        for(unsigned i=0;i<20;++i)job.learn[i]={0,int(entry.at(6+2*i).number()),int(entry.at(7+2*i).number())};
    }
    auto& defs=tables.initial.passives;
    BattlePersistentState game;
    FieldItemInventory bag;
    const auto& shared=fixture.at("shared").string();
    for(unsigned i=0;i<16;++i)game.sharedAbilities[0][i]=std::uint8_t(std::stoi(shared.substr(2*i,2),nullptr,16));
    for(const auto& id:fixture.at("selected").array)game.selectAbilities.at(game.selectAbilityCount++)=int(id.number());
    FieldAbilityList list;
    for(unsigned i=0;i<list.equipped.size();++i)list.equipped[i]=std::uint32_t(fixture.at("checks").at(i).number());
    BattleImage<0xc70> menu;
    auto v=menu.view();
    std::array<int,8> party;
    party.fill(-1);
    std::vector<int> sounds;
    FieldItemServices services{game,bag,party,[](int){},[](int){},[&](int id,bool){sounds.push_back(id);},{}};
    int ret=0;
    if(kind=="abilityfunc"||kind=="open"){
        loadMenu(v,before.at("menu"));
        for(unsigned i=0;i<party.size();++i){
            party[i]=int(before.at("party").at(i).number());
            if(party[i]>=0)loadMember(game.members[party[i]],party[i],before.at("members").at(i));
        }
        for(const auto& entry:before.at("bag").array){
            const auto item=int(entry.at(0).number());
            game.items[item]={};
            bag.counts[0].at(item)=int(entry.at(1).number());
        }
        const int position=v.i32(0x38);
        bool jobRefreshed=false;
        services.job=[&](int id){
            check(id==party.at(position)&&!jobRefreshed,"Unexpected job refresh");
            jobRefreshed=true;
            // This projection isolates the caller. SetJobStatus can replace the
            // capacity without touching the equipped cells.
            game.members.at(id).view().put16(0x302,number(after.at("members").at(position),"capacity"));
        };
        std::string notice;
        if(kind=="open"){openFieldAbility(v,list,services,tables);ret=1;}
        else stepFieldAbility(v,list,services,tables,number(args,"trigger"),number(args,"repeat"),notice);
        checkMenu(v,after.at("menu"),false);
        check(jobRefreshed==(kind=="abilityfunc"&&v.i32(0x14)==0),"Ability exit job refresh");
        for(unsigned i=0;i<party.size();++i)if(party[i]>=0)checkMember(game.members.at(party[i]).view(),after.at("members").at(i));
        const auto& expected=fixture.at("se").array;
        check(sounds.size()==expected.size(),"Sound hook count");
        for(unsigned i=0;i<sounds.size();++i)check(sounds[i]==expected[i].number(),"Sound hook order");
    }else{
        const int id=number(args,"chara");
        auto& member=game.members[id];
        loadMember(member,id,before);
        auto slots=readAbilitySlots(member.view());
        if(kind=="setslot")ret=setAbilitySlot(slots,number(args,"cell"),number(args,"aid"),defs);
        else if(kind=="addslot")ret=addAbilitySlot(slots,number(args,"aid"),defs);
        else if(kind=="release"){releaseAbilitySlot(slots,number(args,"cell"));ret=1;}
        else if(kind=="fits")ret=abilitySlotFits(slots,number(args,"cell"),number(args,"aid"),defs);
        else if(kind=="upper")ret=findUpperAbilitySlot(slots,number(args,"cell"),number(args,"aid"),defs);
        else if(kind=="initslot"){initMemberAbilitySlots(member,tables,game.sharedAbilities[0],number(args,"reset")!=0);checkMember(member.view(),after);}
        else if(kind=="sellist")ret=createMemberSelectAbilityList(game,defs,member,number(args,"commands")!=0);
        else if(kind=="sortlist")sortFieldAbilities(game,tables,number(args,"mode"));
        else if(kind=="setcheck")markFieldAbilities(list,game,member.view(),defs);
        else if(kind=="menulist"){
            loadMenu(v,fixture.at("menu"));
            party.at(v.i32(0x38))=id;
            openFieldAbility(v,list,services,tables);
            checkMenu(v,fixture.at("expected_menu"),true);
        }else throw std::runtime_error("Unexpected case");
        if(kind!="initslot")checkSlots(slots,after);
    }
    check(ret==number(fixture,"ret"),"Return value");
    const auto& expected=fixture.at("expected_selected").array;
    check(game.selectAbilityCount==int(expected.size()),"Learned list length");
    for(unsigned i=0;i<expected.size();++i)check(game.selectAbilities[i]==expected[i].number(),"Learned list order");
    for(unsigned i=0;i<list.equipped.size();++i)check(list.equipped[i]==fixture.at("expected_checks").at(i).number(),"Set-check word");
}

void optimizeRefusalAfterRemoval(){
    BattlePersistentState game;
    FieldItemInventory bag;
    const std::array<int,8> party{0,-1,-1,-1,-1,-1,-1,-1};
    BattleMemberTables tables;
    game.items[1].view().put8(0x10,0x17);
    auto m=game.members[0].view();
    // An event-supplied loadout with an identical item in a locked slot.
    m.put16(0x52,1);
    m.put16(0x56,1);
    m.put32(0x58,1U<<4);
    m.put32(0x12c,4);
    bag.counts[0][1]=98;
    bag.slots[0][0]=1;
    int jobRefreshes=0,equipRefreshes=0;
    FieldItemServices s{game,bag,party,[&](int){++equipRefreshes;},[&](int){++jobRefreshes;},{},{}};
    BattleImage<0xc70> menu;
    auto v=menu.view();
    v.put32(0x14,2);
    FieldAbilityList list;
    std::string notice;
    stepFieldAbility(v,list,s,tables,0x400000,0,notice);
    check(v.i32(0x14)==5&&jobRefreshes==1&&equipRefreshes==3,"Successful Remove All still hands off when Optimize refuses");
    check(m.i16(0x52)==0&&m.i16(0x56)==1&&bag.counts[0][1]==99,"Locked gear or returned inventory changed");
}
}

int main(int argc,char** argv){
    try{
        check(argc==2,"Expected ability fixture path");
        const auto fixture=oracle::load(argv[1]);
        unsigned failures=0;
        for(const auto& c:fixture.array){
            try{run(c);}catch(const std::exception& e){
                std::cerr<<"Original case "<<number(c,"index")<<' '<<c.at("kind").string()<<": "<<e.what()<<'\n';
                ++failures;
            }
        }
        if(failures)return 1;
        optimizeRefusalAfterRemoval();
        std::cout<<fixture.array.size()<<" original Ability owner projections and the locked-gear handoff passed\n";
        return 0;
    }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}
