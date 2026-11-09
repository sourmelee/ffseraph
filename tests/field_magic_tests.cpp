#include "field_magic.h"
#include "field_menu.h"
#include <fstream>
#include <iostream>
using namespace seraph;
namespace {
void check(bool ok,const std::string& why){if(!ok)throw std::runtime_error(why);}
std::uint64_t hash(const BattlePersistentState& g){std::uint64_t n=14695981039346656037ULL;for(int p=0;p<8;++p)for(auto w:g.members.at(p).words)for(unsigned i=0;i<4;++i)n=(n^((w>>(8*i))&255))*1099511628211ULL;return n;}
void fieldEventCast(){
    for(const auto& scenario:std::array<std::array<int,3>,3>{{{1,15,1},{1,14,0},{0,15,0}}}){
        const auto [allowed,mp,success]=scenario;
        BattlePersistentState game;BattleMemberTables tables;FieldItemInventory bag;
        const std::array<int,8> party{0,-1,-1,-1,-1,-1,-1,-1};
        auto caster=game.members[0].view();caster.put32(0x11c,mp);caster.put32(0x1f4,99);caster.put8(0x2b5,0x10);
        auto spell=game.magic[12].view();spell.put8(0x19,15);spell.put8(0x20,0x33);spell.put16(0x34,7);spell.put8(0x3c,4);
        FieldMenu menu;auto v=menu.state.view();v.put8(0,1);v.put32(4,1);v.put32(0x10,4);v.put32(0x14,4);v.put32(0x40,1);
        menu.magic.spells={12};menu.magic.selectable={0};
        FieldItemServices services{game,bag,party};services.teleportEnabled=allowed!=0;
        std::vector<int> calls;
        services.models=[&]{throw std::runtime_error("Field event must not open the party target picker");};
        services.callItemEvent=[&](int event){check(event==3&&caster.i32(0x11c)==mp,"Original field event index and payment order");calls.push_back(100+event);};
        menu.step(0x100000,0,party,{},[&](int sound){calls.push_back(sound);},{},&services,&tables);
        const std::vector<int> expected=success?std::vector<int>{1,1,103}:std::vector<int>{3};
        check(calls==expected&&caster.i32(0x11c)==mp-success*15&&v.i32(4)==(success?2:1)&&v.i32(0x40)==1,
            "Teleport field-event dispatch, base MP, and close-menu bit");
    }
}
}
int main(int argc,char** argv){try{
 check(argc==2,"Expected native fixture");std::ifstream in(argv[1]);std::string header;std::getline(in,header);check(header=="SERAPH_FIELD_MAGIC_ARM_V1","Fixture header");char tag;unsigned lists=0,effects=0;
 while(in>>tag){
  if(tag=='L'){
   unsigned profile,owner,side,bag,mp,status,cast,own,alias,shared,abown,abalias,abshared,field,teleport,command;int innate,slots;in>>profile>>owner>>side>>bag>>mp>>status>>cast>>own>>alias>>shared>>abown>>abalias>>abshared>>field>>teleport>>command>>innate>>slots;
   BattlePersistentState g;BattleMemberTables t;FieldItemInventory inventory;inventory.activeBag=bag;g.bagSide=bag;g.magicCount=32;auto m=g.members[0].view(),a=g.members[1].view();m.put8(0x30,owner);m.put8(0x32,side);m.put32(0x11c,mp);m.put32(0x120,status);m.put32(0x2b4,cast);m.put32(0x5c,own);a.put32(0x5c,alias);m.put32(0x9c,abown);a.put32(0x9c,abalias);m.put16(0x2f4,innate);m.put16(0x302,slots);
   for(unsigned i=0;i<4;++i){g.sharedMagic[bag][i]=(shared>>(8*i))&255;g.sharedAbilities[bag][i]=(abshared>>(8*i))&255;}
   for(unsigned i=0;i<6;++i){int v;in>>v;m.put16(0x2f6+2*i,v);}for(unsigned i=0;i<6;++i){int v;in>>v;m.put16(0x304+2*i,v);}
   t.initial.passives.resize(32);for(auto& p:t.initial.passives){unsigned cmd,on,hidden;in>>cmd>>on>>hidden;p.body[6]=cmd;p.body[7]=on>>8;p.body[8]=on&255;p.body[17]=hidden;}
   for(int i=0;i<16;++i){unsigned cats,flags,sm,sort,mode;in>>cats>>flags>>sm>>sort>>mode;auto c=g.commands[i].view();c.put32(0x20,cats);c.put8(0x2c,flags);c.put8(0x2a,sm);c.put8(0x2b,sort);c.put16(0x1e,mode);}
   for(int i=0;i<32;++i){unsigned cat,level,cost,use,smode,mask,special;in>>cat>>level>>cost>>use>>smode>>mask>>special;auto s=g.magic[i].view();s.put8(0x10,cat);s.put8(0x11,level);s.put8(0x19,cost);s.put8(0x20,use);s.put8(0x3e,smode);s.put16(0x40,mask);s.put16(0x34,special);t.initial.categories.push_back(cat);}
   FieldMagicList list;fieldMagicCommands(list,g,t,0);in>>tag;check(tag=='l',"List result row");unsigned n;in>>n;std::vector<int> commands(n);for(auto& x:commands)in>>x;std::vector<std::uint8_t> enabled(16);for(auto& x:enabled){unsigned v;in>>v;x=v;}
   const auto label=" profile "+std::to_string(profile);check(list.commands==commands,"Native sorted command order"+label);check(list.commandEnabled==enabled,"Native command enables"+label);
   fieldMagicSpells(list,g,t,0,command,inventory,field,teleport);unsigned cols;in>>n>>cols;check(list.spells.size()==n&&list.columns==int(cols),"Native spell count/columns"+label);
   for(unsigned i=0;i<n;++i){unsigned id,selectable,icon;in>>id>>selectable>>icon;check(list.spells[i]==int(id)&&list.selectable[i]==selectable&&list.icons[i]==int(icon),"Native visible spell cells"+label+" cell "+std::to_string(i));}++lists;
  }else if(tag=='E'){
   unsigned profile;int caster,target,all,kind,formula,src,power,factor,special,smode,mask,flags,cost,from;in>>profile>>caster>>target>>all>>kind>>formula>>src>>power>>factor>>special>>smode>>mask>>flags>>cost>>from;
   std::array<int,8> party;for(auto& id:party)in>>id;BattlePersistentState game;FieldItemInventory bag;BattleImage<0xc70> menu;auto v=menu.view();v.put32(0x38,caster);v.put32(0x30,target);v.put32(0x2b4,all);auto g=game.magic[1].view();
   for(const auto& p:std::vector<std::pair<unsigned,int>>{{0x22,kind},{0x24,2},{0x28,formula},{0x26,src},{0x2a,power},{0x2c,factor},{0x34,special},{0x40,mask}})g.put16(p.first,p.second);g.put8(0x3e,smode);g.put8(0x42,flags);g.put8(0x19,cost);
   for(int p=0;p<8;++p){auto m=game.members[p].view();for(unsigned off:{0x118,0x11c,0x120,0x1f0,0x1f4,0x114,0x208,0x204}){unsigned x;in>>x;if(off==0x114)m.put8(off,x);else m.put32(off,x);}}
   std::vector<std::uint32_t> draws(64);for(auto& x:draws)in>>x;game.random.inject(draws);std::vector<std::array<int,2>> sounds;std::vector<int> refresh,models;
   FieldItemServices s{game,bag,party,[&](int id){refresh.push_back(id);},{},[&](int id,bool secondary){sounds.push_back({id,int(secondary)});},[&]{for(int p=0;p<8;++p)if(party[p]!=-1)models.push_back(p);}};
   const auto result=fieldMagicEffect(v,s,1,from);in>>tag;check(tag=='e',"Effect result row");unsigned ret,used,n;std::uint64_t expected;in>>ret>>used>>expected;const auto label=" profile "+std::to_string(profile);check(result==bool(ret)&&game.random.used()==used,"Native cast return/draws"+label);check(hash(game)==expected,"Native complete cast member images"+label);
   in>>n;std::vector<std::array<int,2>> se(n);for(auto& a:se)for(auto& x:a)in>>x;in>>n;std::vector<int> refs(n);for(auto& x:refs)in>>x;in>>n;std::vector<int> mods(n);for(auto& x:mods)in>>x;check(sounds==se&&refresh==refs&&models==mods,"Native cast ordered services"+label);++effects;
  }else throw std::runtime_error("Unknown fixture row");
 }
 check(in.eof()&&lists==512&&effects==512,"Fixture inventory");
 {BattlePersistentState game;FieldItemInventory bag;std::array<int,8> party{-1,1,-1,-1,-1,-1,-1,-1};auto m=game.members[1].view();m.put32(0x118,1);m.put32(0x1f0,38);auto g=game.magic[1].view();g.put16(0x22,1);g.put16(0x24,2);g.put16(0x28,2);BattleImage<0xc70> menu;menu.view().put32(0x30,1);FieldItemServices s{game,bag,party,{},{},{},{}};const auto before=game.members[1].words;bool stopped=false;try{fieldMagicEffect(menu.view(),s,1,true);}catch(const Unsupported&){stopped=true;}check(stopped&&game.members[1].words==before,"Native missing-caster dereference must retain a guard, not manufacture a caster");}
 fieldEventCast();
 std::cout<<"512 native command/list profiles and512 complete native field casts, ordered services and MP costs; missing-caster hazard guarded\n";return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
