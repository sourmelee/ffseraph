#include "field_formation.h"
#include "oracle_data.h"
#include <iostream>
using namespace seraph;using oracle::Node;
namespace {
void check(bool yes,const std::string& why){if(!yes)throw std::runtime_error(why);}
int n(const Node& v,const std::string& key){return int(v.at(key).number());}
Bytes hex(const std::string& s){Bytes b;for(std::size_t k=0;k<s.size();k+=2)b.data.push_back(std::uint8_t(std::stoul(s.substr(k,2),nullptr,16)));return b;}
struct World {
 BattleImage<0xc70> menu;BattlePersistentState game;std::array<std::array<int,8>,3> groups;int side=0;
 FieldFormationWidget widget;bool hasWidget=false;std::vector<std::vector<std::string>> hooks;
 void hook(const std::string& name,int a,int b){std::vector<std::string> h{name};if(name=="ReserveSoft"){h.push_back(std::to_string(a));h.push_back(std::to_string(b));}else if(name=="SE"||name=="SetControlMember"||name=="JobModel"||name=="SetAnimeID"||name=="InitMenuItemCtrlSelectParam")h.push_back(std::to_string(a));hooks.push_back(h);}
 FieldPartyTable party(){return {[this]()->std::array<int,8>&{return groups.at(unsigned(side));},[this](int id){return &game.members.at(id);},[this](int slot){hook("SetControlMember",slot,0);}};}
 void load(const Node& s){side=n(s,"side");menu.view().copy(0,hex(s.at("menu").string()));for(unsigned i=0;i<3;++i)for(unsigned k=0;k<8;++k)groups[i][k]=int(s.at("party").at(i).at(k).number());for(int k=0;k<24;++k)game.members[k].view().copy(0,hex(s.at("members").at(unsigned(k)).string()));
  hasWidget=s.at("form").type!='n';if(hasWidget){const auto& f=s.at("form");widget.active=int(f.at(0).number());widget.selected=int(f.at(1).number());widget.dragRow=int(f.at(2).number());widget.dragItem=int(f.at(3).number());for(unsigned k=0;k<8;++k)widget.marks[k]=std::uint8_t(f.at(4).at(k).number());}}
 void compare(const Node& s,const std::string& why){check(menu.view().bytes().data==hex(s.at("menu").string()).data,why+" whole MenuClass");for(unsigned i=0;i<3;++i)for(unsigned k=0;k<8;++k)check(groups[i][k]==s.at("party").at(i).at(k).number(),why+" party/inactive-side table");for(unsigned k=0;k<24;++k)check(game.members.at(int(k)).view().bytes().data==hex(s.at("members").at(k).string()).data,why+" entire member"+std::to_string(k));
  if(hasWidget)for(unsigned k=0;k<8;++k)check(widget.marks[k]==s.at("form").at(4).at(k).number(),why+" widget mark");}
 void compareHooks(const Node& expected){std::vector<std::vector<std::string>> rows;for(const auto& r:expected.array){std::vector<std::string> row;for(const auto& a:r.array)row.push_back(a.type=='s'?a.string():std::to_string(a.number()));rows.push_back(row);}check(rows==hooks,"Ordered native hook trace");}
};
void originals(const Node& d){unsigned funcs=0,opens=0;for(const auto& c:d.at("originals").array){World w;w.load(c.at("before"));auto party=w.party();FieldFormationServices s{party,[&](auto name,int a,int b){w.hook(name,a,b);}};const auto& a=c.at("args");
 if(c.at("kind").string()=="open"){check(openFieldFormation(w.menu.view(),s,n(a,"first")!=0,n(a,"reset")!=0)==1,"Original opening return1");++opens;}
 else{stepFieldFormation(w.menu.view(),s,n(a,"trigger"),n(a,"repeat"),w.hasWidget?&w.widget:nullptr);++funcs;}
 w.compare(c.at("after"),"Original case"+std::to_string(n(c,"source_index")));w.compareHooks(c.at("hooks"));}
 check(funcs==34&&opens==10,"Complete original formation/open inventory");}
void sweep(const Node& d){unsigned count=0;for(const auto& c:d.at("sweep").array){World w;w.load(d.at("sweep_before"));for(auto& g:w.groups)g.fill(-1);w.side=0;const int cursor=n(c,"cursor"),picked=n(c,"picked"),mask=n(c,"mask"),row=n(c,"row");if(mask&1)w.groups[0][cursor]=0;if((mask&2)&&picked!=cursor)w.groups[0][picked]=1;
 auto v=w.menu.view();for(unsigned k=0;k<8;++k)v.put32(0x54+4*k,k);v.put32(0x40,1);v.put32(0x24,cursor);v.put32(0x28,picked);w.game.members[0].view().put32(0x134,row);w.game.members[1].view().put32(0x134,std::uint32_t(row)^1U);
 const auto before=w.game.members;w.widget={1,cursor,-1,-1,{}};auto p=w.party();FieldFormationServices s{p,[&](auto name,int a,int b){w.hook(name,a,b);}};stepFieldFormation(v,s,0,0,&w.widget);
 for(unsigned k=0;k<8;++k)check(w.groups[0][k]==c.at("party").at(k).number(),"Matrix party ordering");for(int k=0;k<2;++k)check(w.game.members[k].view().i32(0x134)==c.at("rows").at(unsigned(k)).number(),"Rows follow members / same-slot toggle");
 for(const auto& pair:c.at("menu").array)check(v.i32(unsigned(pair.at(0).number()))==pair.at(1).number(),"Matrix model binding/menu metadata");
 for(const auto& [id,image]:before){auto expected=image;if(id<2)expected.view().put32(0x134,c.at("rows").at(unsigned(id)).number());check(w.game.members.at(id).words==expected.words,"Formation healed or changed unrelated member data");}w.compareHooks(c.at("hooks"));++count;}
 check(count==1024,"All1024 model contexts consumed");}
void fiveSlots(const Node& d){
 World w;w.load(d.at("sweep_before"));w.side=0;w.groups[0]={0,1,2,3,-1,4,5,6};const auto ids=w.groups;auto p=w.party();FieldFormationServices s{p,{}};auto v=w.menu.view();v.put32(0xc,0);
 openFieldFormation(v,s,false,false,fieldFormationPartySize);check(v.i32(0x24)==0,"First visible formation slot");
 stepFieldFormation(v,s,0,0x20000,nullptr,fieldFormationPartySize);check(v.i32(0x24)==4,"Five-slot wrap up");
 stepFieldFormation(v,s,0,0x80000,nullptr,fieldFormationPartySize);check(v.i32(0x24)==0,"Five-slot wrap down");
 v.put32(0xbac,20005);stepFieldFormation(v,s,0,0,nullptr,fieldFormationPartySize);check(v.i32(0x24)==0,"Hidden storage slot cannot become a playable cursor");
 FieldFormationWidget hidden{1,5,-1,-1,{}};bool refused=false;try{stepFieldFormation(v,s,0,0,&hidden,fieldFormationPartySize);}catch(const Unsupported&){refused=true;}
 check(refused&&w.groups==ids&&v.i32(0x40)==0,"Hidden storage slot cannot be picked or change party data");
}
void reserves(const Node& d){
 World w;w.load(d.at("sweep_before"));w.side=0;
 w.groups[0]={0,1,2,3,4,5,6,7};
 auto party=w.party();FieldFormationServices services{party,{}};
 auto menu=w.menu.view();menu.put32(0xc,0);
 for(unsigned positions:{6U,7U,8U}){
  openFieldFormation(menu,services,false,false,positions);
  stepFieldFormation(menu,services,0,0x20000,nullptr,positions);
  check(menu.i32(0x24)==int(positions)-1,"Row wraps to last available reserve");
  stepFieldFormation(menu,services,0,0x80000,nullptr,positions);
  check(menu.i32(0x24)==0,"Row wraps back to first active member");
 }
 auto before=w.groups[0];auto expected=before;std::swap(expected[0],expected[7]);
 const auto members=w.game.members;
 FieldFormationWidget widget{1,0,-1,-1,{}};
 stepFieldFormation(menu,services,0,0,&widget,8);
 widget.selected=7;
 stepFieldFormation(menu,services,0,0,&widget,8);
 check(w.groups[0]==expected&&menu.i32(0x40)==0,"Reserve swap changes active lineup");
 for(const auto& [id,image]:members)
  check(image.words==w.game.members.at(id).words,"Reserve swap changed member data");
}
}
int main(int argc,char** argv){try{check(argc==2,"Expected formation fixture");const auto d=oracle::load(argv[1]);originals(d);sweep(d);fiveSlots(d);reserves(d);std::cout<<"34 original FormationFunc cases,10 openings,1024 formation contexts and active/reserve boundaries passed\n";return 0;}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
