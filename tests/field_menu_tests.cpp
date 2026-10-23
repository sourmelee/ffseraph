#include "field_menu.h"
#include <fstream>
#include <iomanip>
#include <iostream>
using namespace seraph;
void check(bool b,const std::string& why){if(!b)throw std::runtime_error(why);}
std::uint64_t menuHash(FieldMenu menu){auto v=menu.state.view();for(unsigned off:{0,4,8,0x18})v.put32(off,0);
    std::uint64_t h=14695981039346656037ULL;for(unsigned i=0;i<0xc70;++i)h=(h^v.u8(i))*1099511628211ULL;return h;}
int main(int argc,char** argv){try{
    check(argc==3,"Expected fixture and assets");std::ifstream in(argv[1]);std::string header;std::getline(in,header);check(header=="SERAPH_FIELD_MENU_ARM_V1","Menu fixture version");
    const auto layout=Bytes::load(std::filesystem::path(argv[2])/"layout.dat");unsigned menuCases=0,statusCases=0,partyCases=0,layoutCases=0,memberCases=0,textCases=0,iconCases=0,profile=0;
    FieldMenu menu;MemberStatusImage member;BattleMemberTables tables;tables.jobs.resize(1);tables.initial.levels.resize(99);
    for(int i=0;i<99;++i)tables.initial.levels[i].experience=i*i*100;
    std::vector<int> sounds;char tag;
    while(in>>tag){
        if(tag=='M'){
            unsigned focus,selected,slot,mask,key,repeat,nativeReturn,count;std::array<int,8> ids;
            in>>profile>>focus>>selected>>slot>>mask>>key>>repeat;for(auto& id:ids)in>>id;in>>nativeReturn>>count;
            std::vector<int> expectedSounds(count);for(auto& id:expectedSounds)in>>id;
            menu={};auto v=menu.state.view();v.put8(0,1);v.put32(4,1);v.put32(0x1c,mask);v.put32(0x20,selected);v.put32(0x38,slot);v.put32(0x40,focus);
            sounds.clear();
            menu.step(key,repeat,ids,[](int){},[&](int id){sounds.push_back(id);});
            check(sounds==expectedSounds,"Native menu sound order "+std::to_string(profile));check(menu.state.view().i32(4)==(nativeReturn?2:1),"Native menu exit result");++menuCases;
        }else if(tag=='m'){
            for(unsigned off:{0x14,0x20,0x38,0x40}){unsigned expected;in>>expected;check(menu.state.view().u32(off)==expected,"Native menu scalar "+std::to_string(profile)+" offset "+std::to_string(off));}
            std::uint64_t hash;in>>hash;check(menuHash(menu)==hash,"Native whole normalized MenuSelectFunc image");
        }else if(tag=='S'){
            unsigned slot,page,key,repeat,count;std::array<int,8> ids;in>>profile>>slot>>page>>key>>repeat;for(auto& id:ids)in>>id;
            in>>count;std::vector<int> expectedSounds(count);for(auto& n:expectedSounds)in>>n;in>>count;std::vector<int> expectedRefresh(count);for(auto& n:expectedRefresh)in>>n;
            std::array<MemberStatusImage,8> members;for(unsigned i=0;i<8;++i){auto m=members[i].view();m.put8(0x114,i);for(unsigned j=0;j<13;++j)m.put32(0x1f0+4*j,100*i+j);}
            menu={};auto v=menu.state.view();v.put8(0,1);v.put32(4,1);v.put32(0x10,6);v.put32(0x14,6);v.put32(0x38,slot);v.put32(0x3ec,page);
            std::vector<int> refresh;sounds.clear();menu.step(key,repeat,ids,[&](int slot){refresh.push_back(ids.at(slot));},[&](int n){sounds.push_back(n);},[&](int slot)->ConstBattleImageView{return members.at(ids.at(slot)).view();});
            check(sounds==expectedSounds&&refresh==expectedRefresh,"Native Status sounds/refresh order "+std::to_string(profile));++statusCases;
        }else if(tag=='s'){
            for(unsigned off:{0x14,0x38,0x3ec}){unsigned expected;in>>expected;check(menu.state.view().u32(off)==expected,"Native Status scalar "+std::to_string(profile));}
            for(unsigned off=0x308;off<0x370;off+=4){unsigned expected;in>>expected;check(menu.state.view().u32(off)==expected,"Native Status complete stat cache "+std::to_string(profile));}
            std::uint64_t hash;in>>hash;check(menuHash(menu)==hash,"Native whole normalized StatusFunc image");
        }else if(tag=='N'){
            int start,direction,result;std::array<int,8> ids;in>>start>>direction;for(auto& id:ids)in>>id;in>>result;
            check(fieldMenuNextMember(ids,start,direction)==result,"Native party slot");++partyCases;
        }else if(tag=='I'){
            unsigned mask,count;int x,y;in>>mask>>x>>y>>count;std::vector<std::array<int,3>> expected(count);for(auto& icon:expected)for(auto& n:icon)in>>n;
            check(fieldMenuEquipmentIcons(mask,x,y)==expected,"Native equipment icon inventory and placement");++iconCases;
        }else if(tag=='L'){
            unsigned id;in>>id;const auto r=fieldMenuLayout(layout,id);for(int actual:{r.type,r.value,r.x,r.y,r.width,r.height,r.flags}){int expected;in>>expected;check(actual==expected,"Native packed layout");}++layoutCases;
        }else if(tag=='U'){
            int flags,level,jl,cap,ap;in>>profile>>flags>>level>>jl>>cap>>ap;member={};auto v=member.view();v.put8(0x114,level);v.put8(0xc4,jl);v.put8(0xd8,cap);v.put16(0xec,ap);
            const std::string name="NAME";for(unsigned i=0;i<name.size();++i)v.put8(i,name[i]);tables.jobs[0].flags=flags;
            for(int i=0;i<20;++i)tables.jobs[0].learn[i].threshold=100+i;
            for(unsigned off:{0x38,0x118,0x11c,0xc0,0x1f0,0x1f4,0x1f8,0x1fc,0x200,0x204,0x208,0x20c,0x210,0x214,0x218,0x21c,0x220,0x224}){unsigned value;in>>value;v.put32(off,value);}++memberCases;
        }else if(tag=='u'){
            int kind;std::string expected;in>>kind>>std::quoted(expected);const auto before=member.words;
            const auto value=fieldMenuMemberText(member.view(),tables,kind,{{"JOB"}},[](int id){return "MSG"+std::to_string(id);});
            check(value==expected,"Native member text case "+std::to_string(profile)+" kind "+std::to_string(kind)+" got "+value+" expected "+expected);
            check(before==member.words,"Status text mutated member");++textCases;
        }else throw std::runtime_error("Unknown menu fixture record");
    }
    check(in.eof()&&menuCases==256&&statusCases==256&&partyCases==256&&layoutCases==467&&memberCases==256&&textCases==7168&&iconCases==256,"Native menu inventory");
    std::cout<<"256 native menu selections;256 Status/member/cache/sound profiles;256 native party scans;467 native layouts;7168 native read-only member strings\n";
    return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
