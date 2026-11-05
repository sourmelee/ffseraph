#include "battle_item_result.h"
#include "battle_equipment.h"
#include "battle_main.h"
#include "battle_fade.h"
#include "oracle_data.h"
#include <iostream>
#include <sstream>
using namespace seraph;
using oracle::Node;
namespace {
void check(bool yes,const std::string& why){if(!yes)throw std::runtime_error(why);}
Bytes hex(const std::string& s){Bytes b;for(std::size_t k=0;k<s.size();k+=2)b.data.push_back(std::uint8_t(std::stoul(s.substr(k,2),nullptr,16)));return b;}
std::string hexText(const std::string& s){static const char* digits="0123456789abcdef";std::string out;for(unsigned char c:s){out+=digits[c>>4];out+=digits[c&15];}return out;}
int n(const Node& a,const std::string& key){return int(a.at(key).number());}
void vectors(const Node& doc){
 unsigned results=0,scenes=0;
 for(const auto& c:doc.at("cases").array){
  BattleState b;b.view().copy(0,hex(c.at("before").string()));std::vector<std::array<int,2>> grants;unsigned sounds=0;
  auto add=[&](int id,int count){grants.push_back({id,count});};
  if(c.at("scene").type=='t'){
   FieldBattleGame game;beginBattleSceneFrame(b,game);BattleMainInput input;input.up=n(c,"touch")!=0;
   BattleMainGateServices s;s.reserveSE=[&](int id){check(id==1,"Original dismissal SE");++sounds;};s.objectsMoving=[] {return false;};s.effectsPlaying=[] {return false;};
   if(!pollBattleMainWait(b,input,s))stepBattleItemResult(b,add);++scenes;
  }else{stepBattleItemResult(b,add);++results;}
  const auto expected=hex(c.at("after").string());const auto actual=b.view().bytes();
  for(unsigned k=0;k<expected.data.size();++k)check(actual.u8(k)==expected.u8(k),"Oracle case"+std::to_string(n(c,"source_index"))+" byte"+std::to_string(k));
  check(grants.size()==c.at("grants").array.size()&&sounds==n(c,"sounds"),"Original grant/SE counts");
  for(unsigned k=0;k<grants.size();++k)check(grants[k]==std::array<int,2>{int(c.at("grants").at(k).at(0).number()),int(c.at("grants").at(k).at(1).number())},"Ordered original AddItem arguments");
 }
 check(results==16 && scenes==12,"All existing result and state3 vectors consumed");
}
void drawings(const Node& doc){
 unsigned count=0;
 for(const auto& c:doc.at("drawings").array){
  BattleState b;auto v=b.view();v.put32(0x6de8,3);v.put32(0x6df8,n(c,"fade"));
  for(unsigned k=0;k<10;++k){v.put32(0x7e30+4*k,c.at("drops").at(k).at(0).number());v.put32(0x7e58+4*k,c.at("drops").at(k).at(1).number());}
  const auto before=b.words;std::map<int,std::pair<std::string,int>> items;
  for(const auto& it:c.at("items").array){auto bytes=hex(it.at(1).string());items[int(it.at(0).number())]={std::string(bytes.data.begin(),bytes.data.end()),int(it.at(2).number())};}
  auto p=battleItemResultPresentation(b,[](int id){check(id==0x108,"Original title id");return "Title";},[&](int id){return items.at(id);});check(p.has_value(),"State3 result presentation");
  std::vector<std::vector<std::string>> got;
  auto window=[&](unsigned i){const auto r=p->windows[i];got.push_back({"window",std::to_string(r[0]),std::to_string(r[1]),std::to_string(r[2]),std::to_string(r[3]),"160"});};
  window(0);got.push_back({"text",hexText(p->title),"320","16","18"});window(1);
  for(const auto& r:p->rows){if(r.icon>=0)got.push_back({"icon",std::to_string(r.icon),std::to_string(r.x),std::to_string(r.y)});
   got.push_back({"text",hexText(r.name),std::to_string(r.x+16),std::to_string(r.y),"17"});got.push_back({"count",std::to_string(r.count),std::to_string(r.x+224),std::to_string(r.y),"20"});}
  if(p->fade)got.push_back({"fade","0","0","640","384"});
  check(p->fade==(n(c,"fade")>0?std::uint32_t(n(c,"fade")):0),"Raw original final fade");
  std::vector<std::vector<std::string>> expected;for(const auto& row:c.at("draw").array){std::vector<std::string> fields;for(const auto& f:row.array)fields.push_back(f.type=='s'?f.string():std::to_string(f.number()));expected.push_back(fields);}
  check(got==expected,"Original result drawing projection"+std::to_string(n(c,"source_index")));check(b.words==before,"Drawing mutated battle");++count;
 }
 check(count==16,"All result-draw vector worlds consumed");
}
void inventoryAndWait(){
 BattleState b;auto v=b.view();BattlePersistentState g;FieldItemInventory bag;bag.activeBag=1;
 for(int id:{1,2,3,9})g.items.emplace(id,BattleItemImage{});g.items.at(3).view().put8(0x10,25);
 bag.counts[1][1]=98;bag.slots[1][0]=1;bag.slots[1][2]=9;bag.counts[1][9]=1;
 const auto other0=bag.counts[0],other2=bag.counts[2];
 const std::array<std::array<int,2>,10> drops{{{1,5},{2,2},{2,7},{3,4},{0,9},{-1,5},{9,0},{9,-1},{0,0},{9,3}}};
 for(unsigned k=0;k<10;++k){v.put32(0x7e30+4*k,drops[k][0]);v.put32(0x7e58+4*k,drops[k][1]);}
 unsigned calls=0;auto add=[&](int id,int n){++calls;addEquipmentInventoryItem(bag,g,id,n);};stepBattleItemResult(b,add);
 check(calls==5&&bag.counts[1][1]==99&&bag.counts[1][2]==9&&bag.counts[1][3]==0&&bag.counts[1][9]==4,"Stack cap, repeated slots, key items, positive entries and tenth slot");
 check(bag.slots[1][1]==2&&bag.slots[1][2]==9&&bag.counts[0]==other0&&bag.counts[2]==other2,"First free slot and active bag isolation");
 check(v.i32(0x6df4)==2&&v.u32(0x3c)==0x01100020&&v.i32(0x40)==6,"Entry result wait");
 BattleMainInput tap;tap.confirm=true;unsigned sounds=0;BattleMainGateServices gates;gates.reserveSE=[&](int id){check(id==1,"Wait SE1");++sounds;};
 for(int k=0;k<6;++k)check(pollBattleMainWait(b,tap,gates)&&v.i32(0x6df8)==0,"Early confirmation must keep result window");
 check(!pollBattleMainWait(b,tap,gates)&&sounds==1&&!v.u8(0x38),"Confirmation after six counters closes once");
 for(int k=0;k<11;++k)stepBattleItemResult(b,add);
 check(v.i32(0x6df4)==100&&v.i32(0x6df8)==255&&calls==5,"Eleven-frame fade without duplicate rewards");
 stepBattleItemResult(b,add);check(v.i32(0x6dec)==4&&calls==5&&g.random.used()==0,"EndBattle request without extra grant/RNG");
 for(int phase:{201,300})for(int drops:{0,1,10}){BattleState win;win.view().put32(0x6e00,phase);win.view().put32(0x7e2c,drops);stepBattleVictoryContinuation(win,{});check(win.view().i32(0x6dec)==(drops?3:4),"Generic victory handoff for both original phases");}
 BattleState missing;missing.view().put32(0x7e30,1);missing.view().put32(0x7e58,1);const auto old=missing.words;bool stopped=false;try{stepBattleItemResult(missing,{});}catch(const Unsupported&){stopped=true;}check(stopped&&missing.words==old,"Missing bag owner is retained before mutation");
}
}
int main(int argc,char** argv){try{check(argc==2,"Expected Oracle fixture");const auto d=oracle::load(argv[1]);vectors(d);drawings(d);inventoryAndWait();std::cout<<"28 original result/scene cases,16 drawing worlds, inventory/wait/handoff boundaries passed\n";return 0;}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
