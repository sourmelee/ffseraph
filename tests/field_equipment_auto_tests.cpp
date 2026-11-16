#include "field_equipment_auto.h"
#include <fstream>
#include <iostream>
using namespace seraph;
namespace {
void check(bool ok,const std::string& why){if(!ok)throw std::runtime_error(why);}
std::uint64_t hash(const Bytes& b){std::uint64_t n=14695981039346656037ULL;for(auto v:b.data)n=(n^v)*1099511628211ULL;return n;}
std::uint64_t membersHash(const BattlePersistentState& g){Bytes b;for(int id=0;id<2;++id){const auto raw=g.members.at(id).view().bytes();b.data.insert(b.data.end(),raw.data.begin(),raw.data.end());}return hash(b);}
std::uint64_t bagHash(const FieldItemInventory& bag){BattleImage<0x3c00> b;unsigned off=0;for(const auto* a:{&bag.counts,&bag.slots})for(const auto& row:*a)for(auto v:row){b.view().put32(off,v);off+=4;}return hash(b.view().bytes());}
struct Case {
 BattlePersistentState game;FieldItemInventory bag;BattleMemberTables tables;std::array<int,8> party;unsigned side=0;int position=0;
 std::array<std::array<std::uint32_t,15>,2> input{};std::array<unsigned,17> grants{};std::array<std::array<std::uint32_t,13>,2> responses{};
 explicit Case(std::istream& in){in>>bag.activeBag>>side>>position;party.fill(-1);party.at(position)=0;tables.jobs.resize(2);game.items[0];
  for(int id=0;id<2;++id){auto& a=input[id];for(auto& v:a)in>>v;auto m=game.members[id].view();m.put8(0x30,a[0]);m.put8(0x33,a[1]);m.put32(0x58,a[2]);m.put8(0x12c,a[3]);m.put32(0x128,a[4]);m.put8(0x34,id);tables.jobs[id].equipClass=a[5];m.put32(0x118,a[6]);m.put32(0x11c,a[7]);m.put32(0x1f0,a[8]);m.put32(0x1f4,a[9]);for(unsigned p=0;p<5;++p)m.put16(0x4e +2*p,a[10+p]);}
  for(int id=1;id<=16;++id){unsigned t,f,j;in>>t>>f>>j;auto it=game.items[id].view();it.put8(0x10,t);it.put16(0x26,f);it.put32(0x5c,j);for(unsigned k=0;k<4;++k){int v;in>>v;it.put16(0x38+2*k,v);}in>>grants[id];}
  for(auto& q:bag.counts)for(int id=1;id<=16;++id)in>>q[id];for(auto& s:bag.slots)for(int i=0;i<32;++i)in>>s[i];for(auto& r:responses)for(auto& v:r)in>>v;
 }
};
}
int main(int argc,char** argv){try{
 check(argc==2,"Expected native auto-equipment fixture");std::ifstream in(argv[1]);std::string header;std::getline(in,header);check(header=="SERAPH_FIELD_EQUIPMENT_AUTO_ARM_V1","Fixture header");char tag;unsigned removes=0,optimizes=0;
 while(in>>tag){Case c(in);std::vector<std::array<std::int64_t,9>> events;unsigned refreshes=0;const auto label=" profile "+std::to_string(tag=='R'?removes:optimizes);
  FieldItemServices services{c.game,c.bag,c.party,[&](int id){check(id>=0&&id<2&&refreshes<2,"Native refresh owner/count");auto m=c.game.members.at(id).view();std::array<std::int64_t,9> event{1,id,m.i32(0x118),m.i32(0x11c)};unsigned flags=c.input[id][3];for(unsigned k=0;k<5;++k){const int item=m.i16(0x4e +2*k);event[4+k]=item;if(item)flags|=c.grants.at(item);}events.push_back(event);const auto& response=c.responses[refreshes++];for(unsigned k=0;k<13;++k)m.put32(0x1f0+4*k,response[k]);m.put8(0x12c,flags);m.put32(0x128,c.input[id][4]);for(auto p:{std::pair{0x118,0x1f0},std::pair{0x11c,0x1f4}})if(m.i32(p.first)>m.i32(p.second))m.put32(p.first,m.u32(p.second));},{},[&](int id,bool secondary){check(!secondary,"Original primary sound reservation");events.push_back({2,id,0,0,0,0,0,0,0});},{}};
  unsigned ret=0,can=0;std::uint64_t members,bag;
  if(tag=='R'){in>>can>>ret>>members>>bag;check(canRemoveAllFieldEquipment(c.game,c.bag,c.game.members[0].view().i8(0x30))==bool(can),"Native Remove All capacity predicate"+label);check(removeAllFieldEquipment(services,c.position)==!bool(ret),"Native Remove All result"+label);++removes;}
  else if(tag=='O'){in>>ret>>members>>bag;check(optimizeFieldEquipment(services,c.tables,0)==bool(ret),"Native Optimize result"+label);++optimizes;}
  else throw std::runtime_error("Unknown auto-equipment fixture tag");
  unsigned n;in>>n;std::vector<std::array<std::int64_t,9>> expected(n);for(auto& e:expected)for(auto& v:e)in>>v;
  if(membersHash(c.game)!=members)for(int id=0;id<2;++id){auto m=c.game.members[id].view();std::cerr<<"MEMBER "<<id<<" HP "<<m.i32(0x118)<<" MP "<<m.i32(0x11c)<<" gear";for(unsigned p=0;p<5;++p)std::cerr<<' '<<m.i16(0x4e +2*p);std::cerr<<'\n';}
  check(membersHash(c.game)==members&&bagHash(c.bag)==bag,"Native complete two-member and all-three-bag images"+label);check(events==expected,"Native ordered refresh/sound inputs"+label);check(bool(in),"Truncated fixture");
 }
 check(in.eof()&&removes==512&&optimizes==512,"Fixture inventory");
 {BattlePersistentState game;FieldItemInventory bag;BattleMemberTables tables;std::array<int,8> party;party.fill(-1);FieldItemServices s{game,bag,party,[](int){},{},{},{}};const auto before=bagHash(bag);bool guarded=false;try{removeAllFieldEquipment(s,0);}catch(const Unsupported&){guarded=true;}check(guarded&&bagHash(bag)==before,"Native empty-party dereference must retain a PC guard");game.members[0].view().put16(0x4e,-1);guarded=false;try{optimizeFieldEquipment(s,tables,0);}catch(const Unsupported&){guarded=true;}check(guarded&&bagHash(bag)==before,"Native negative-slot lookup must retain a PC guard");}
 std::cout<<"512 original Remove All predicates/operations and512 Optimize profiles:1536 ARM calls, complete member/bag images and ordered refresh/sound inputs; zero failures\n";return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
