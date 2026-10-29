#include "battle_script_revival.h"
#include "battle_spells.h"
#include <fstream>
#include <iostream>
#include <sstream>
using namespace seraph;
namespace {
void check(bool ok,const std::string& why){if(!ok)throw std::runtime_error(why);}
std::uint64_t hash(const Bytes& bytes){std::uint64_t n=14695981039346656037ULL;for(auto c:bytes.data)n=(n^c)*1099511628211ULL;return n;}
void put(BattleImageView v,unsigned off,unsigned width,std::uint64_t value){if(width==1)v.put8(off,value);else if(width==2)v.put16(off,value);else if(width==4)v.put32(off,value);else if(width==8)v.put64(off,value);else throw std::runtime_error("Fixture width");}
}
int main(int argc,char** argv){try{
 check(argc==2,"Expected original scripted-revival fixture");std::ifstream in(argv[1]);std::string line;std::getline(in,line);check(line=="SERAPH_SCRIPTED_REVIVAL_ARM_V1","Fixture header");
 BattleState b;BattlePersistentState game;BattleScriptBuffer script;char kind=0;int selected=0,arg=0;unsigned profile=0;std::array<unsigned,256> counts{};std::vector<std::vector<std::int64_t>> calls;
 while(std::getline(in,line)){std::istringstream row(line);std::string tag;row>>tag;
  if(tag=="C"){int ignored;row>>kind>>selected>>ignored;b={};game={};script={};calls.clear();game.magic[9];game.magic[21];game.members[0];game.items[420];game.commands[2];++profile;++counts[unsigned(kind)];}
  else if(tag=="B"||tag=="M"||tag=="G"||tag=="J"||tag=="D"||tag=="L"){
   unsigned off,width;std::int64_t value;row>>off>>width>>value;auto v=tag=="B"?b.view():tag=="M"?game.members.at(0).view():tag=="J"?game.items.at(420).view():tag=="D"?game.commands.at(2).view():tag=="L"?game.magic.at(21).view():game.magic.at(9).view();put(v,off,width,std::uint64_t(value));
  }else if(tag=="P"){unsigned off,k;row>>off>>k;b.view().put64(off,battleActorHandle(int(k)));}
  else if(tag=="MP"){unsigned k;row>>k;b.actor(k).put64(8,1);}
  else if(tag=="O"){unsigned k;row>>k;b.actor(k).put64(0x648,k+1);}
  else if(tag=="Z"){std::string hex;row>>hex;script.references=1;for(unsigned i=0;i<hex.size();i+=2)script.bytes.data.push_back(std::uint8_t(std::stoul(hex.substr(i,2),nullptr,16)));b.view().put64(0x81b8,nativeBattleScriptBufferHandle);}
  else if(tag=="K"){row>>arg;game.random.inject({11,1234,9000,43,8127,9999,4321,9});}
  else if(tag=="E"){
   int expected;unsigned draws,n;std::uint64_t image;row>>expected>>draws>>image>>n;std::vector<std::vector<std::int64_t>> events(n);for(auto& e:events){unsigned count;row>>count;e.resize(count);for(auto& v:e)row>>v;}check(bool(row),"Truncated native expectation");int actual=0;
   try{
    if(kind=='T'){setBattleRevivalScriptTarget(b,game,5,unsigned(arg));actual=std::uint32_t(selected)<13;}
    else if(kind=='S')saveBattleScriptTargets(b,unsigned(arg));else if(kind=='L')loadBattleScriptTargets(b,unsigned(arg));
    else if(kind=='H')setBattleScriptRevivalHP(b,selected,arg,[&](unsigned k){calls.push_back({3,k});});
    else if(kind=='A')applyBattleScriptRaiseAttack(b,game,unsigned(selected),9,100);
    else{BattleScriptRuntimeWork work;BattleScriptVisualServices services;services.actorFields=true;services.scriptedRevival=true;
     services.waitAnimation=[&](unsigned k){calls.push_back({3,k});};execNativeBattleScript(work,b,script,game,5,{}, {},{},services);}
   }catch(const std::exception& e){throw std::runtime_error("Profile "+std::to_string(profile)+" "+kind+": "+e.what());}
   const auto where=" profile "+std::to_string(profile)+" "+kind;
   check(actual==expected,"Original result"+where);check(game.random.used()==draws,"Original RNG count"+where);
   if(hash(b.view().bytes())!=image){std::cerr<<"IMAGE actual="<<hash(b.view().bytes())<<" expected="<<image<<where<<'\n';throw std::runtime_error("Whole original scripted-revival battle image"+where);}
   check(calls==events,"Original ordered external services"+where);
  }else throw std::runtime_error("Unknown fixture row: "+tag);
 }
 check(counts['T']==192&&counts['S']==256&&counts['L']==256&&counts['H']==256&&counts['M']==256&&counts['C']==128&&counts['D']==128&&counts['F']==128&&counts['A']==256,"Complete independent original script matrix");
 BattleState state;state.actor(0).put32(0x2c,1000);const auto before=state.words;bool refused=false;try{setBattleScriptRevivalHP(state,0,1);}catch(const Unsupported&){refused=true;}check(refused&&state.words==before,"HP wait owner preflights before mutation");
 state.view().put32(0x8b6c,14);const auto malformed=state.words;refused=false;try{loadBattleScriptTargets(state,0);}catch(const Unsupported&){refused=true;}check(refused&&state.words==malformed,"Unowned target overrun remains guarded");
 std::cout<<"1856 original scripted-revival battle images, RNG and ordered callbacks matched\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
