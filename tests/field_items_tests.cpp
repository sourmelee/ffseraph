#include "field_items.h"
#include <fstream>
#include <iostream>
using namespace seraph;
namespace {
void check(bool ok,const std::string& why){if(!ok)throw std::runtime_error(why);}
template<class T>std::uint64_t hash(const T& words){std::uint64_t n=14695981039346656037ULL;for(auto w:words)for(unsigned i=0;i<4;++i)n=(n^((std::uint32_t(w)>>(8*i))&255))*1099511628211ULL;return n;}
}
void sortItems(){
 // SortItem (field_use.md 6): groups rotate with the sort mode; use category orders consumables,
 // stats order equipment; a stocked type >= 0x19 loses its count; slots past the list are 0.
 BattlePersistentState game;FieldItemInventory bag;
 const auto item=[&](int id,int type,int category,int a,int b,int count){auto v=game.items[id].view();v.put8(0x10,type);v.put8(0x18,category);v.put16(0x38,a);v.put16(0x3a,b);bag.counts[0][id]=count;};
 item(2,24,1,0,0,3);item(6,24,2,0,0,1);item(3,1,0,7,0,1);item(7,1,0,9,0,1);item(4,0x10,0,5,0,2);item(5,0x19,0,0,0,1);
 bag.slots[0]={5,4,3,2,6,7};
 BattleImage<0xc70> menu;auto v=menu.view();v.put32(0x28,5);v.put32(0x30,2);
 fieldSortItemScreen(v,bag,game);
 check((std::vector<int>(bag.slots[0].begin(),bag.slots[0].begin()+6)==std::vector<int>{2,6,3,7,4,0}),"Sort mode 0: items, weapons by attack, armour");
 check(bag.counts[0][5]==0&&v.i32(0x28)==0&&v.i32(0x30)==0&&v.i32(0x2cc)==0&&bag.sortMode==1&&v.i32(0x2c8)==6,"Sort resets the cursor and cycles the mode");
 fieldSortItemScreen(v,bag,game);
 check((std::vector<int>(bag.slots[0].begin(),bag.slots[0].begin()+5)==std::vector<int>{3,7,4,2,6}),"Sort mode 1: weapons first");
 fieldSortItemScreen(v,bag,game);
 check((std::vector<int>(bag.slots[0].begin(),bag.slots[0].begin()+5)==std::vector<int>{4,2,6,3,7})&&bag.sortMode==0,"Sort mode 2: armour first");
}
int main(int argc,char** argv){try{
 sortItems();
 check(argc==2,"Expected ARM fixture");std::ifstream in(argv[1]);std::string header;std::getline(in,header);check(header=="SERAPH_FIELD_ITEMS_ARM_V1","Fixture version");char tag;unsigned selects=0,effects=0,lists=0;
 while(in>>tag){
  if(tag=='S'){unsigned type,flags,no,sf,save,result;in>>type>>flags>>no>>sf>>save>>result;BattleItemImage i;i.view().put8(0x10,type);i.view().put16(0x20,flags);check(fieldItemSelectable(i.view(),no,sf,save)==bool(result),"Native eligibility");++selects;}
  else if(tag=='L'){unsigned last,cursor,expected,count,rows;in>>last>>cursor>>expected>>count>>rows;FieldItemInventory bag;bag.slots[0][last]=1;BattleImage<0xc70> menu;menu.view().put32(0x28,cursor);fieldItemListCount(menu.view(),bag);check(menu.view().u32(0x28)==expected&&menu.view().u32(0x2c8)==count&&menu.view().u32(0xbe8)==rows,"Native bag extent");++lists;}
  else if(tag=='E'){
   unsigned profile;int target,all,cat,quantity,uf,bonus,spell,kind,mode,formula,src,power,factor,special,smode,mask,mf;
   in>>profile>>target>>all>>cat>>quantity>>uf>>bonus>>spell>>kind>>mode>>formula>>src>>power>>factor>>special>>smode>>mask>>mf;
   std::array<int,8> party;for(auto& id:party)in>>id;BattlePersistentState game;FieldItemInventory bag;BattleImage<0xc70> menu;auto v=menu.view();v.put32(0x30,target);v.put32(0x2b4,all);v.put32(0x38,0);
   auto item=game.items[1].view();item.put8(0x10,24);item.put8(0x18,cat);item.put16(0x20,uf);item.put16(0x38,bonus);item.put16(0x1c,spell);bag.counts[0][1]=quantity;bag.slots[0][0]=1;
   auto magic=game.magic[1].view();for(const auto& x:std::vector<std::pair<unsigned,int>>{{0x22,kind},{0x24,mode},{0x28,formula},{0x26,src},{0x2a,power},{0x2c,factor},{0x34,special},{0x40,mask}})magic.put16(x.first,x.second);magic.put8(0x3e,smode);magic.put8(0x42,mf);
   for(int p=0;p<8;++p){auto m=game.members[p].view();for(unsigned off:{0x118,0x11c,0x120,0x1f0,0x1f4,0x114,0x208,0x204,0x3c,0x3e}){unsigned val;in>>val;if(off==0x114)m.put8(off,val);else if(off==0x3c||off==0x3e)m.put16(off,val);else m.put32(off,val);}}
   std::vector<std::uint32_t> draws(64);for(auto& n:draws)in>>n;game.random.inject(draws);
   std::vector<std::array<int,2>> sounds,refresh;std::vector<int> models;
   FieldItemServices services{game,bag,party,[&](int id){refresh.push_back({0,id});},[&](int id){refresh.push_back({1,id});},[&](int id,bool second){sounds.push_back({id,int(second)});},[&]{for(int p=0;p<8;++p)if(party[p]!=-1)models.push_back(p);}};
   const auto result=fieldItemEffect(v,services,1,target);in>>tag;check(tag=='e',"Native result row");unsigned ret,used,n;std::uint64_t mh,ch,sh;in>>ret>>used>>mh>>ch>>sh;
   std::vector<std::uint32_t> allMembers;for(int p=0;p<8;++p)allMembers.insert(allMembers.end(),game.members[p].words.begin(),game.members[p].words.end());
   const auto label=" profile "+std::to_string(profile);check(result==bool(ret),"Native return"+label);check(game.random.used()==used,"Native random draws"+label);check(hash(allMembers)==mh,"Native complete members"+label);check(hash(bag.counts[0])==ch&&hash(bag.slots[0])==sh,"Native bag consumption"+label);
   in>>n;std::vector<std::array<int,2>> expectedSounds(n);for(auto& a:expectedSounds)for(auto& x:a)in>>x;in>>n;std::vector<std::array<int,2>> expectedRefresh(n);for(auto& a:expectedRefresh)for(auto& x:a)in>>x;in>>n;std::vector<int> expectedModels(n);for(auto& x:expectedModels)in>>x;
   check(sounds==expectedSounds,"Native sound order"+label);check(refresh==expectedRefresh,"Native refresh order"+label);check(models==expectedModels,"Native model reload order"+label);++effects;
  }else throw std::runtime_error("Unknown fixture tag");
 }
 check(in.eof()&&selects==512&&effects==512&&lists==128,"Fixture inventory");std::cout<<"512 original eligibility profiles;512 complete member/bag effects and ordered services;128 native list extents\n";return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
