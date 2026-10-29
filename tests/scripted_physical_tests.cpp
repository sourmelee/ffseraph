#include "battle_script_revival.h"
#include "battle_script_physical.h"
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
 check(argc==2,"Expected original scripted-revival fixture");std::ifstream in(argv[1]);std::string line;std::getline(in,line);check(line=="SERAPH_SCRIPTED_PHYSICAL_ARM_V1","Fixture header");
 BattleState b;BattlePersistentState game;BattleScriptBuffer script;char kind=0;int selected=0,arg=0;unsigned profile=0;std::array<unsigned,256> counts{};std::vector<std::vector<std::int64_t>> calls;
 while(std::getline(in,line)){std::istringstream row(line);std::string tag;row>>tag;
  if(tag=="C"){int ignored;row>>kind>>selected>>ignored;b={};game={};script={};calls.clear();game.magic[9];game.magic[27];game.magic[21];game.members[0];game.items[420];game.commands[1];++profile;++counts[unsigned(kind)];}
  else if(tag=="B"||tag=="M"||tag=="G"||tag=="J"||tag=="D"||tag=="L"){
   unsigned off,width;std::int64_t value;row>>off>>width>>value;auto v=tag=="B"?b.view():tag=="M"?game.members.at(0).view():tag=="J"?game.items.at(420).view():tag=="D"?game.commands.at(1).view():tag=="L"?game.magic.at(21).view():game.magic.at(kind=='M'?27:9).view();put(v,off,width,std::uint64_t(value));
  }else if(tag=="P"){unsigned off,k;row>>off>>k;b.view().put64(off,battleActorHandle(int(k)));}
  else if(tag=="MP"){unsigned k;row>>k;b.actor(k).put64(8,1);}
  else if(tag=="O"){unsigned k;row>>k;b.actor(k).put64(0x648,k+1);}
  else if(tag=="Z"){std::string hex;row>>hex;script.references=1;for(unsigned i=0;i<hex.size();i+=2)script.bytes.data.push_back(std::uint8_t(std::stoul(hex.substr(i,2),nullptr,16)));b.view().put64(0x81b8,nativeBattleScriptBufferHandle);}
  else if(tag=="K"){row>>arg;game.random.inject({11,1234,9000,43,8127,9999,4321,9});}
  else if(tag=="E"){
   int expected;unsigned draws,n;std::uint64_t image;row>>expected>>draws>>image>>n;std::vector<std::vector<std::int64_t>> events(n);for(auto& e:events){unsigned count;row>>count;e.resize(count);for(auto& v:e)row>>v;}check(bool(row),"Truncated native expectation");int actual=0;
   try{
    if(kind=='Q')actual=requestBattleScriptPartyAttack(b,game,[&]{calls.push_back({10});});
    else{BattleScriptRuntimeWork work;BattleScriptVisualServices services;services.actorFields=true;services.scriptedPhysical=kind=='M'?158:159;execNativeBattleScript(work,b,script,game,5,{}, {},{},services);}
   }catch(const std::exception& e){throw std::runtime_error("Profile "+std::to_string(profile)+" "+kind+": "+e.what());}
   const auto where=" profile "+std::to_string(profile)+" "+kind;
   check(actual==expected,"Original result"+where);check(game.random.used()==draws,"Original RNG count"+where);
   if(hash(b.view().bytes())!=image){std::cerr<<"IMAGE actual="<<hash(b.view().bytes())<<" expected="<<image<<where<<'\n';throw std::runtime_error("Whole original scripted-revival battle image"+where);}
   check(calls==events,"Original ordered external services"+where);
  }else throw std::runtime_error("Unknown fixture row: "+tag);
 }
 check(counts['P']==256&&counts['M']==256&&counts['E']==64&&counts['C']==64&&counts['W']==64&&counts['R']==64&&counts['Q']==128&&counts['G']==128,"Complete original scripted attack matrix");
 BattleState missing;BattlePersistentState persistent;auto v=missing.view();v.put32(0x81c0,0);v.put32(0x81dc,0);for(unsigned k=0;k<13;++k)v.put32(0x8138+4*k,UINT32_MAX);const auto before=missing.words;bool refused=false;
 try{requestBattleScriptPartyAttack(missing,persistent,[]{});}catch(const Unsupported&){refused=true;}check(refused&&missing.words==before,"Missing party parent remains guarded before mutation");
 std::cout<<"1024 original scripted attack packet/callback comparisons matched\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
