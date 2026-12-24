#include "field_job.h"
#include "field_menu.h"
#include "oracle_data.h"
#include <algorithm>
#include <iostream>

using namespace seraph;
using oracle::Node;
namespace {
void check(bool pass,const std::string& message){if(!pass)throw std::runtime_error(message);}
void desktopNavigation(){
    constexpr unsigned up=0x20000,down=0x80000,left=0x10000,right=0x40000;
    FieldMenu menu;
    auto v=menu.state.view();
    v.put8(0,1);v.put32(4,1);v.put32(0x20,2);
    std::array<int,8> party{0,-1,-1,-1,-1,-1,-1,-1};
    auto root=[&](unsigned key,int next){
        menu.step(key,key,party,{},{},{},nullptr,nullptr,nullptr,nullptr,true);
        check(v.i32(0x20)==next,"Party menu should follow the two-column layout");
    };
    root(down,4);root(right,5);root(up,3);root(left,2);
    root(up,0);root(up,8);root(left,9);root(right,8);root(down,0); // every edge wraps
    menu.step(down,down,party,{},{});check(v.i32(0x20)==1,"Archived menu keeps native sequential input");

    BattlePersistentState game;
    BattleMemberTables tables;
    FieldItemInventory bag;
    game.members[0];
    FieldItemServices services{game,bag,party,{}, {}, [](int,bool){},{},{}};
    v.put32(0x40,1);v.put32(0x38,0);v.put32(0x3c0,19);v.put32(0x28,3);
    auto job=[&](unsigned key,int next){
        std::string notice;
        stepFieldJob(v,services,tables,key,key,notice,true);
        check(v.i32(0x28)==next,"Job grid should reach its final partial row");
    };
    job(down,7);job(down,11);job(down,15);job(down,18);
    job(down,2);job(up,18);job(right,16);job(left,18);job(left,17);job(up,13); // wraps, short last row included
    int column=-1;
    check(fieldMenuGridCursor(15,19,4,down,&column)==18,"Short row selects its last available job");
    check(fieldMenuGridCursor(18,19,4,up,&column)==15,"Up restores the intended column after a short row");
    check(fieldMenuGridCursor(18,19,4,left,&column)==17&&fieldMenuGridCursor(17,19,4,up,&column)==13,
        "Horizontal movement changes the intended column");
}
int number(const Node& n,const char* key){return int(n.at(key).number());}
int value(const Node& n,std::size_t i){return int(n.at(i).number());}
Bytes unhex(const std::string& text){
    Bytes result;
    for(std::size_t i=0;i<text.size();i+=2)result.data.push_back(std::uint8_t(std::stoul(text.substr(i,2),nullptr,16)));
    return result;
}
MemberStatusImage member(const Node& n){
    MemberStatusImage m;
    auto data=unhex(n.string());
    data.data.resize(m.view().size());
    m.view().copy(0,data);
    return m;
}
void compareJob(ConstBattleImageView actual,const Node& n){
    const auto expected=member(n);
    const auto m=expected.view();
    for(const auto& [start,length]:std::array<std::pair<unsigned,unsigned>,6>{{
        {0x34,1},{0x4e,10},{0x5c,0x50},{0xc0,44},{0x114,1},{0x2f4,28}}})
        for(unsigned k=start;k<start+length;++k)check(actual.u8(k)==m.u8(k),"Member byte "+std::to_string(k));
}
void loadTables(BattleMemberTables& tables,const Node& jobs){
    for(const auto& row:jobs.array){
        auto& job=tables.jobs.emplace_back();
        job.sideMask=value(row,0);
        job.flags=value(row,1);
        job.menuOrder=value(row,2);
        job.base.baseSlotCount=value(row,3);
        for(unsigned i=0;i<7;++i)job.base.growth[i]=std::uint8_t(value(row.at(4),i));
        for(unsigned i=0;i<6;++i)job.base.innateAbilities[i]=std::uint8_t(value(row.at(5),i));
        for(unsigned i=0;i<20;++i){const auto& learn=row.at(6).at(i);job.learn[i]={0,value(learn,0),value(learn,1)};}
    }
}
void native(const Node& fixture,BattlePersistentState& game,BattleMemberTables& tables){
    const auto kind=fixture.at("kind").string();
    const auto& args=fixture.at("args");
    const int id=number(fixture,"id");
    auto m=member(fixture.at("before"));
    for(const auto& row:fixture.at("levels").array)tables.initial.levels.push_back({value(row,0),value(row,1),value(row,2),value(row,3)});
    for(const auto& row:fixture.at("abilities").array){
        auto& d=tables.initial.passives.emplace_back().body;
        d[4]=std::uint8_t(value(row,0));d[5]=std::uint8_t(value(row,1));d[17]=std::uint8_t(value(row,2));
    }
    for(const auto& entry:fixture.at("categories").array)tables.initial.categories.push_back(std::uint8_t(entry.number()));
    for(const auto& pair:fixture.at("links").array)tables.initial.links.push_back({std::uint16_t(value(pair,0)),std::uint16_t(value(pair,1))});
    auto shared=unhex(fixture.at("shared_magic").string());
    std::copy(shared.data.begin(),shared.data.end(),game.sharedMagic[0].begin());
    shared=unhex(fixture.at("shared_abilities").string());
    std::copy(shared.data.begin(),shared.data.end(),game.sharedAbilities[0].begin());
    FieldItemInventory bag;
    for(const auto& row:fixture.at("items").array){
        const int item=value(row,0);
        game.items[item].view().put8(0x10,value(row,1));
        bag.counts[0].at(item)=value(row,2);
    }
    for(unsigned i=0;i<640;++i)bag.slots[0][i]=value(fixture.at("bag_slots"),i);
    unsigned calls=0;
    const auto equip=[&]{
        const auto& values=fixture.at("equip_stats").at(calls);
        const auto& response=fixture.at("equip_after_stats").at(calls++);
        for(unsigned i=0;i<14;++i){
            const unsigned offset=i<7?0x1b8+4*i:0x1d4+4*(i-7);
            check(m.view().i32(offset)==value(values,i),"Pre-equipment stat "+std::to_string(i));
            // Recollect can rewrite derived stats in the downstream call.
            m.view().put32(offset,value(response,i));
        }
    };
    if(kind=="changejob")changeFieldJob(m,bag,game,tables,number(args,"job"),equip);
    else if(number(args,"init"))initializeBattleMemberJob(game,m,tables,equip);
    else setMemberJobStatus(m,tables,equip);
    check(calls==fixture.at("equip_stats").array.size(),"Equipment refresh count");
    compareJob(m.view(),fixture.at("after"));
    for(const auto& row:fixture.at("items").array)check(bag.counts[0].at(value(row,0))==value(row,3),"Returned item quantity");
    for(unsigned i=0;i<640;++i)check(bag.slots[0][i]==value(fixture.at("after_bag_slots"),i),"Inventory slots");
    check(m.view().i8(0x30)==id,"Member alias");
}
void screen(const Node& fixture,BattlePersistentState& game,const BattleMemberTables& tables){
    const auto kind=fixture.at("kind").string();
    const auto& args=fixture.at("args");
    const int id=number(fixture,"id");
    BattleImage<0xc70> menu;
    auto v=menu.view();
    v.put32(0x14,1);
    for(const auto& row:fixture.at("menu").array)v.put32(unsigned(value(row,0)),value(row,1));
    std::array<int,8> party{};
    for(unsigned i=0;i<party.size();++i){
        party[i]=value(fixture.at("party"),i);
        if(party[i]>=0)game.members[party[i]]=member(fixture.at("members").at(i));
    }
    if(kind=="joblist"){
        const auto m=member(fixture.at("before"));
        buildFieldJobList(v,m.view(),game,tables);
    }else{
        FieldItemInventory bag;
        std::vector<int> se;
        const auto jobRefresh=[&](int refreshed){
            check(refreshed==id,"Mastery refreshed the wrong member");
            auto m=game.members.at(refreshed).view();
            const auto expected=member(fixture.at("after"));
            m.put8(0x114,expected.view().u8(0x114));
            m.put16(0x302,expected.view().u16(0x302));
        };
        FieldItemServices s{game,bag,party,[](int){},jobRefresh,[&](int effect,bool){se.push_back(effect);},{},{}};
        const bool dialog=v.i32(0x40)==10;
        if(kind=="open")openFieldJob(v,s,tables);
        else{
            unsigned key=number(args,"trigger"),repeat=number(args,"repeat");
            if(dialog){
                key=repeat=0;
                switch(number(fixture,"dialog")){
                case 100:key=0x100000;v.put32(0x34,0);break;
                case 0x65:key=0x100000;v.put32(0x34,1);break;
                case 0x67:key=0x400000;break;
                }
            }
            std::string notice;
            stepFieldJob(v,s,tables,key,repeat,notice);
        }
        if(!dialog){
            const auto& expected=fixture.at("se").array;
            check(se.size()==expected.size(),"Sound hook count");
            for(unsigned i=0;i<se.size();++i)check(se[i]==expected[i].number(),"Sound hook order");
        }
        for(unsigned i=0;i<party.size();++i)if(party[i]>=0)
            compareJob(game.members.at(party[i]).view(),fixture.at("after_members").at(i));
    }
    for(const auto& row:fixture.at("after_menu").array){
        const int offset=value(row,0);
        check(v.i32(offset)==value(row,1),"Menu word "+std::to_string(offset));
    }
}
}

int main(int argc,char** argv){
    try{
        check(argc==2,"Expected Job oracle fixture path");
        const auto fixture=oracle::load(argv[1]);
        unsigned failures=0;
        for(const auto& c:fixture.array){
            try{
                BattleMemberTables tables;loadTables(tables,c.at("jobs"));
                BattlePersistentState game;game.learnedJobs=std::uint32_t(c.at("learned").number());
                const auto& kind=c.at("kind").string();
                if(kind=="jobstatus"||kind=="changejob")native(c,game,tables);
                else screen(c,game,tables);
            }catch(const std::exception& e){
                std::cerr<<"Original case "<<number(c,"index")<<" "<<c.at("kind").string()<<": "<<e.what()<<'\n';
                ++failures;
            }
        }
        if(failures)return 1;
        desktopNavigation();
        std::cout<<fixture.array.size()<<" original Job owner projections passed\n";
        return 0;
    }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}
