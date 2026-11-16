#include "field_equipment.h"
#include <fstream>
#include <iostream>
using namespace seraph;
namespace {
void check(bool ok,const std::string& why){if(!ok)throw std::runtime_error(why);}
std::uint64_t hash(const Bytes& b){std::uint64_t n=14695981039346656037ULL;for(auto v:b.data)n=(n^v)*1099511628211ULL;return n;}
std::uint64_t bagHash(const FieldItemInventory& bag){BattleImage<0x3c00> b;unsigned off=0;for(const auto* a:{&bag.counts,&bag.slots})for(const auto& row:*a)for(auto v:row){b.view().put32(off,v);off+=4;}return hash(b.view().bytes());}
struct Case {
 unsigned profile=0,job=0;int part=0;BattlePersistentState game;FieldItemInventory bag;
 explicit Case(std::istream& in){unsigned flags,locks,types;in>>profile>>bag.activeBag>>part>>job>>flags>>locks>>types;auto m=game.members[0].view();m.put8(0x12c,flags);m.put32(0x58,locks);m.put32(0x128,types);for(unsigned k=0;k<5;++k){int n;in>>n;m.put16(0x4e +2*k,n);}game.items[0];
  for(int id=1;id<=16;++id){unsigned t,f,j;in>>t>>f>>j;auto it=game.items[id].view();it.put8(0x10,t);it.put16(0x26,f);it.put32(0x5c,j);for(unsigned k=0;k<4;++k){int v;in>>v;it.put16(0x38+2*k,v);}}
  for(int id=1;id<=16;++id)in>>bag.counts[bag.activeBag][id];for(int k=0;k<32;++k)in>>bag.slots[bag.activeBag][k];
 }
};
}
int main(int argc,char** argv){try{
 check(argc==2,"Expected native equipment fixture");std::ifstream in(argv[1]);std::string header;std::getline(in,header);check(header=="SERAPH_FIELD_EQUIPMENT_ARM_V1","Fixture header");char tag;unsigned lists=0,removes=0,previews=0;
 while(in>>tag){Case c(in);auto m=c.game.members[0].view();const auto label=" profile "+std::to_string(c.profile);
  if(tag=='L'){unsigned remove,flags,n;in>>remove>>flags>>n;std::vector<int> ids(n);std::vector<std::int64_t> keys(n);for(auto& v:ids)in>>v;for(auto& v:keys)in>>v;FieldEquipmentList list;fieldEquipmentList(list,c.game,m,c.job,c.bag,c.part,remove,flags);if(ids!=list.ids||keys!=list.keys){for(unsigned j=0;j<ids.size();++j)std::cerr<<ids[j]<<":"<<keys[j]<<" / "<<list.ids.at(j)<<":"<<list.keys.at(j)<<"\n";}check(ids==list.ids&&keys==list.keys,"Native candidate order and signed keys"+label);++lists;
  }else if(tag=='U'){unsigned result;std::uint64_t member,bag;in>>result>>member>>bag;const auto actual=removeFieldEquipment(c.bag,c.game,c.game.members[0],c.part);check(actual.changed==bool(result)&&hash(m.bytes())==member&&bagHash(c.bag)==bag,"Native remove return and complete member/bag images"+label);++removes;
  }else if(tag=='P'){int candidate,level,hp,mp;in>>candidate>>level>>hp>>mp;m.put8(0x114,level);m.put32(0x118,hp);m.put32(0x11c,mp);std::array<std::array<std::uint32_t,13>,2> responses;for(auto& r:responses)for(auto& v:r){std::int64_t n;in>>n;v=std::uint32_t(n);}std::array<std::int32_t,13> expected;for(auto& v:expected)in>>v;std::uint64_t member,bag;in>>member>>bag;std::vector<std::array<int,5>> calls(2);for(auto& a:calls)for(auto& v:a)in>>v;std::vector<std::array<int,5>> actual;
   BattleImage<0xc70> menu;previewFieldEquipment(menu.view(),c.game,0,c.part,candidate,[&](int id){check(id==0&&actual.size()<2,"Preview service owner/count");std::array<int,5> slots;for(unsigned i=0;i<5;++i)slots[i]=m.i16(0x4e +2*i);const auto& response=responses[actual.size()];actual.push_back(slots);for(unsigned i=0;i<13;++i)m.put32(0x1f0+4*i,response[i]);for(auto p:{std::pair{0x118,0x1f0},std::pair{0x11c,0x1f4}})if(m.i32(p.first)>m.i32(p.second))m.put32(p.first,m.u32(p.second));});
   for(unsigned i=0;i<13;++i)check(menu.view().i32(0x33c+4*i)==expected[i],"Native comparison stat"+label+" stat "+std::to_string(i));check(actual==calls&&hash(m.bytes())==member&&bagHash(c.bag)==bag,"Native preview ordered slot ownership, complete image and persistent clamp"+label);++previews;
  }else throw std::runtime_error("Unknown equipment fixture tag");check(bool(in),"Truncated native fixture");
 }
 check(in.eof()&&lists==512&&removes==512&&previews==512,"Fixture inventory");
 for(int part=0;part<5;++part)for(int mode=0;mode<3;++mode){constexpr unsigned flags[]{0,1,2,0,1,2,1,5,2,1,5,2,1,5,2};check(fieldEquipmentSortFlags(part,mode)==flags[part*3+mode],"Original fixed sort table");}
 std::cout<<"512 native candidate/key profiles,512 complete remove images,512 original previews with explicit refresh responses; zero failures\n";return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
