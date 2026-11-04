#include "battle_script_targets.h"
#include "battle_script_runtime.h"
#include "oracle_data.h"
#include <iostream>
using namespace seraph;
namespace {
void check(bool value,const std::string& message){if(!value)throw std::runtime_error(message);}
int n(const oracle::Node& a,const char* k){return int(a.at(k).number());}
void replay(const oracle::Node& c){
 const auto& in=c.at("input");const auto& want=c.at("expect");BattleState b;BattlePersistentState g;auto v=b.view();
 const unsigned pass=unsigned(n(in,"profile")%2);unsigned k=0;g.items.emplace(1,BattleItemImage{});g.items.at(1).view().put16(0x26,0x4000);
 for(const auto& row:in.at("actors").array){auto a=b.actor(k);a.put32(4,k);a.put32(0x10,k);a.put64(8,k+1);g.members.emplace(int(k),MemberStatusImage{});
  a.put8(0,row.at(0).number());a.put32(0x14,row.at(1).number());a.put32(0xa0,row.at(2).number());a.put32(0xb4,row.at(3).number());a.put32(0xb8,row.at(4).number());
  a.put32(0x41c,pass);a.put32(0x434+4*pass,n(in,"profile")%13);a.put64(0x448+8*pass,battleActorHandle(int(row.at(5).number())));
  a.put64(0x618,battleActorHandle(int((k+3)%13)));a.put64(0x4f0,battleActorHandle(int((k+7)%13)));++k;
  if(row.at(6).number())g.members.at(int(k-1)).view().put16(0x4e,1);
 }
 std::vector<std::uint32_t> random;for(const auto& r:in.at("rand").array)random.push_back(std::uint32_t(r.number()));g.random.inject(random);
 v.put32(0x81c0,0);v.put32(0x81dc,n(in,"selected"));v.put32(0x81f0,77);v.put32(0x81f4,11);
 v.put32(0x6d78,3);v.put64(0x6d80,4);v.put64(0x6d88,0);v.put64(0x6d90,8);
 v.put32(0x7f08,1);v.put64(0x7f10,9);v.put32(0x7e9c,1);v.put64(0x7ea0,10);v.put64(0x7f80,11);v.put32(0x7f78,9);v.put32(0x7e98,123);
 const auto before=b;const int cursor=n(in,"cursor");
 const bool result=setBattleScriptTarget(b,g,unsigned(n(in,"party")),unsigned(n(in,"mode")),[&]()->std::optional<unsigned>{return cursor>=0?std::optional<unsigned>(unsigned(cursor)):std::nullopt;});
 check(int(result)==n(want,"ret"),"return");check(g.random.used()==std::size_t(n(want,"rng")),"RNG");
 check(v.i32(0x81f0)==n(want,"frame_mode")&&v.i32(0x81f4)==n(want,"frame_slot"),"frame mode/slot got "+std::to_string(v.i32(0x81f0))+","+std::to_string(v.i32(0x81f4))+" wanted "+std::to_string(n(want,"frame_mode"))+","+std::to_string(n(want,"frame_slot")));
 check(v.i32(0x7f78)==n(want,"cover")&&v.i32(0x7e98)==n(want,"mask"),"Cover count/mask");
 for(const auto& list:{std::pair<const char*,unsigned>{"targets",0x7f10},{"resolved",0x7ea0}}){const auto& ids=want.at(list.first).array;check(v.u32(list.second==0x7f10?0x7f08:0x7e9c)==ids.size(),"list count");for(unsigned i=0;i<ids.size();++i)check(v.u64(list.second+8*i)==battleActorHandle(int(ids[i].number())),"list slot");}
 const auto& alt=want.at("alternate").array;for(unsigned i=0;i<13;++i)check(v.u64(0x7f80+8*i)==(i<alt.size()?battleActorHandle(int(alt[i].number())):0),"alternate list");
 for(unsigned i=0;i<13;++i)check(b.actor(i).bytes().data==before.actor(i).bytes().data,"target build mutated actor");
}
void savedLists(){
 BattleState b;auto v=b.view();v.put32(0x7e9c,3);v.put64(0x7ea0,1);v.put64(0x7ea8,0);v.put64(0x7eb0,13);
 for(unsigned slot=0;slot<9;++slot){saveBattleScriptTargets(b,slot);check(v.i32(0x8b6c+4*slot)==3,"saved count");
  v.put32(0x7e9c,1);v.put64(0x7ea0,8);loadBattleScriptTargets(b,slot);check(v.u32(0x7e9c)==3&&v.u64(0x7ea0)==1&&v.u64(0x7ea8)==0&&v.u64(0x7eb0)==13,"saved list/null reconstruction");}
 const auto old=b.words;saveBattleScriptTargets(b,9);loadBattleScriptTargets(b,255);check(b.words==old,"invalid saved-list index mutated state");
 v.put32(0x8b6c,0);v.put64(0x7ea0,7);loadBattleScriptTargets(b,0);check(v.u32(0x7e9c)==0&&v.u64(0x7ea0)==7,"shrink must retain stale tail");
 v.put32(0x8b6c,14);bool bounded=false;try{loadBattleScriptTargets(b,0);}catch(const Unsupported&){bounded=true;}check(bounded,"corrupt saved count not bounded");
}
void vmOwner(){
 BattleState b;BattlePersistentState g;BattleScriptBuffer script;script.references=1;script.bytes.data.resize(128);
 auto le=[&](unsigned p,unsigned x){for(unsigned i=0;i<4;++i)script.bytes.data[p+i]=std::uint8_t(x>>(8*i));};
 le(0,2);le(4,16);le(8,80);le(12,128);
 // Each synthetic bank has one record; hook0 points to its main entry.
 for(unsigned base:{16U,80U}){script.bytes.data[base+3]=4;script.bytes.data[base+5]=8;
  const std::vector<std::uint8_t> code={0x0a,8,0x47,0,0x0a,0xff,0x48,0,0xff};std::copy(code.begin(),code.end(),script.bytes.data.begin()+base+12);}
 b.view().put32(0x81c0,UINT32_MAX);for(unsigned k:{0U,1U,5U}){auto a=b.actor(k);a.put8(0,1);a.put32(4,k);a.put32(0x14,k>=5);}
 check(startNativeBattleScript(b,script,1,0,0,0),"synthetic target frame start");
 BattleScriptVisualServices services;services.genericTargets=true;services.actorFields=true;BattleScriptRuntimeWork work;
 check(!execNativeBattleScript(work,b,script,g,2,{},{},{},services),"target-only frame did not retire");
 check(work.instructions==5&&work.completedFrames==1,"target/save/self/load/END packet trace");
 check(b.view().u32(0x7e9c)==3&&b.view().u64(0x7ea0)==1&&b.view().u64(0x7ea8)==2&&b.view().u64(0x7eb0)==6,"VM saved-list owner/resolved copy");
 check(work.state.targetSlots==std::optional<std::vector<int>>({0,1,5}),"VM state lost restored targets");
}
}
int main(int argc,char** argv){try{
 check(argc==2,"Expected pinned targeting model fixture");const auto doc=oracle::load(argv[1]);unsigned count=0;
 for(const auto& c:doc.at("cases").array){try{replay(c);}catch(const std::exception& e){throw std::runtime_error("profile "+std::to_string(n(c.at("input"),"profile"))+" mode "+std::to_string(n(c.at("input"),"mode"))+": "+e.what());}++count;}
 savedLists();vmOwner();check(count==1008,"Incomplete model matrix");std::cout<<count<<" pinned Oracle model target cases + saved-list boundaries and native VM owner passed; no new ARM-call claim\n";return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
