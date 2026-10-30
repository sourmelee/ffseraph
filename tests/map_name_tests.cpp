#include "field_map_name.h"
#include "field_runtime.h"
#include <fstream>
#include <iostream>
using namespace seraph;
void check(bool v,const char* why){if(!v)throw std::runtime_error(why);}
int main(int argc,char** argv){try{
 check(argc==2,"Expected native map-name fixture");std::ifstream in(argv[1]);std::string header;std::getline(in,header);check(header=="SERAPH_MAP_NAME_ARM_V1","Fixture header");char type;unsigned setters=0,movers=0,draws=0;
 while(in>>type){if(type=='S'){int oldShown,oldId,replace,id,shownExpected,idExpected;in>>oldShown>>oldId>>replace>>id>>shownExpected>>idExpected;
   FieldEvent e{};e.header[1]=7;e.commands.push_back({0,{2,std::uint8_t(replace),std::uint8_t(unsigned(id)>>8),std::uint8_t(id)}});FieldMachine vm({e},7);FieldBanks banks(0);check(vm.step(banks)==FieldOutcome::service,"Decoded map-name service");const auto& request=*vm.service();check(request.opcode==2&&request.arguments==std::vector<std::int32_t>{replace,id},"Exact raw Boolean and signed ID decode");
   bool shown=oldShown!=0;int current=oldId;Bytes constants;constants.data.resize(256);FieldSceneServices scene(constants);scene.showMapName=[&](bool flag,int value){fieldShowMapName(shown,current,flag,value);};check(scene.apply(request),"Map-name service owner");vm.completeService();check(vm.location().block==1&&shown==bool(shownExpected)&&current==idExpected,"Original map-name stores/PC advance");check(vm.step(banks)==FieldOutcome::finished&&vm.finished(),"Original event return");++setters;
  }else if(type=='M'){int old,ended,steps,limit,expected,n;unsigned keys;in>>old>>keys>>ended>>steps>>limit>>expected>>n;for(int i=0,x;i<n;++i)in>>x;bool shown=old!=0;fieldMoveMapName(shown,keys,ended!=0,steps,unsigned(limit));check(shown==bool(expected),"Original key/step close predicate");++movers;
  }else if(type=='D'){int shown,id,font,expected;unsigned color;std::string text;in>>shown>>id>>font>>expected>>color>>text;unsigned reads=0;const auto plan=fieldMapNamePresentation(shown!=0,id,[&](int n){++reads;return n>0&&n<8?std::string("First Line\nSecond Line"):std::string{};});check(bool(plan)==bool(expected),"Original draw gates");if(plan){std::string hex;constexpr char digits[]="0123456789abcdef";for(unsigned char c:plan->text){hex+=digits[c>>4];hex+=digits[c&15];}if(hex.empty())hex="-";check(hex==text&&color==plan->color&&plan->window==std::array<int,4>{0,8,640,36}&&plan->alpha==200&&plan->x==320&&plan->y==26&&plan->flags==18&&reads==1,"Original window, first line, colour and centered text plan");}else check(reads==0&&color==0x12345678U,"Inactive draw leaves providers and colour alone");++draws;
  }else throw std::runtime_error("Unknown fixture row");check(bool(in),"Complete native row");}
 check(setters==256&&movers==256&&draws==128,"All 640 original map-name cases");
 FieldEvent e{};e.header[1]=7;e.commands.push_back({0,{2,1,0,55}});FieldMachine legacy({e},7);FieldBanks banks(0);bool refused=false;try{legacy.step(banks,true);}catch(const Unsupported&){refused=true;}check(refused&&!legacy.service()&&legacy.location().block==0,"Historical failure retains before request/advance");
 std::cout<<"640 original map-name event/close/draw plans matched; legacy boundary and exact field owners preserved\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
