#include "field_story_render.h"
#include <fstream>
#include <iostream>
using namespace seraph;
void check(bool v,const char* why){if(!v)throw std::runtime_error(why);}
FieldEvent event(std::vector<std::uint8_t> bytes){FieldEvent e{};e.header[1]=7;e.header[7]=1;e.header[8]=4;e.commands={{100,std::move(bytes)},{200,{0x57}}};return e;}
std::array<std::uint32_t,9> words(const FieldFade& f){return {unsigned(f.state),unsigned(f.nextState),unsigned(f.mode),unsigned(f.type),f.color,unsigned(f.progress),unsigned(f.duration),f.flashColor,unsigned(f.flashCount)};}
void hash(std::uint64_t& h,std::uint32_t n){for(int i=0;i<4;++i){h=(h^(n&255))*1099511628211ULL;n>>=8;}}
int main(int argc,char** argv){try{
 check(argc==2,"Expected immutable model fixture");std::ifstream in(argv[1]);std::string head;std::getline(in,head);check(head=="SERAPH_FIELD_FLASH_MODEL_V1","Fixture version");
 char kind;unsigned original=0,coupled=0,waits=0,draws=0;
 while(in>>kind){
  if(kind=='O'){
   int r,g,b,operand,count;std::uint32_t color;in>>r>>g>>b>>operand>>color>>count;
   FieldBanks banks(0);const auto e=event({0x2b,std::uint8_t(r),std::uint8_t(g),std::uint8_t(b),std::uint8_t(operand)});FieldMachine vm({e},7);
   FieldFade f;f.set(0,0,0x12345678,7);f.flashColor=77;f.flashCount=99;const auto before=words(f);
   check(vm.step(banks)==FieldOutcome::service,"Flash decode");bool rejected=false;try{vm.completeService();}catch(const Unsupported&){rejected=true;}
   check(rejected&&vm.location().block==0&&words(f)==before,"Unowned flash cannot advance");vm.applyFlashService(f);
   auto expected=before;expected[7]=color;expected[8]=unsigned(count);
   check(words(f)==expected&&vm.location().block==1&&vm.waiting()&&vm.flashWaiting(),"Original exact color/count stores and unconditional wait");
   FieldMachine legacy({e},7);rejected=false;try{legacy.step(banks,false,false,true);}catch(const Unsupported&){rejected=true;}
   check(rejected&&!legacy.service()&&legacy.location().block==0,"Archived failure before setup");++original;
  }else if(kind=='L'){
   int operand,fade,size,ticks;std::uint64_t expected;in>>operand>>fade>>size>>ticks>>expected;
   FieldBanks banks(0);FieldMachine vm({event({0x2b,0x67,0x89,0xab,std::uint8_t(operand)})},7);FieldFade f;
   if(fade)f.set(fade==1?1:0,0,fade==1?0x112233ff:0x223344ff,1);
   check(vm.step(banks)==FieldOutcome::service,"Coupled decode");vm.applyFlashService(f);
   std::vector<FieldTrigger> queue(std::size_t(size),{6,7});unsigned prints=0;std::uint64_t h=14695981039346656037ULL;bool waiting=true;
   for(int tick=0;tick<ticks;++tick){
    if(tick){waiting=vm.tickWait(nullptr,&queue);queue.assign(std::size_t(size),{6,7});}f.advance(queue,&prints);
    hash(h,unsigned(waiting));for(auto w:words(f))hash(h,w);hash(h,unsigned(queue.size()));for(const auto& t:queue){hash(h,unsigned(t.type));hash(h,unsigned(t.parameter));}hash(h,prints);
   }
   check(h==expected,"Coupled signed duration/fade interaction/trigger overflow/wait timeline differs from immutable models");++coupled;
  }else if(kind=='W'){
   int trigger,parameter,waiting;in>>trigger>>parameter>>waiting;FieldBanks banks(0);FieldMachine vm({event({0x2b,1,2,3,0})},7);FieldFade f;vm.step(banks);vm.applyFlashService(f);
   std::vector<FieldTrigger> queue{{trigger,parameter}};check(vm.tickWait(nullptr,&queue)==bool(waiting)&&queue.size()==1&&queue[0].parameter==parameter,"Original trigger mapping/ignored parameter and nonconsumption");
   vm.dropTopRecord();check(!vm.waiting()&&vm.finished(),"Discarded root clears flash wait");++waits;
  }else if(kind=='D'){
   int fade,count,mask,n;in>>fade>>count>>mask>>n;std::vector<std::uint32_t> expected;for(int i=0;i<n;++i){std::uint32_t value;in>>value;expected.push_back(value);}
   FieldFade f;if(fade){f.state=f.nextState=2;f.color=0x112233ff;f.progress=2;f.duration=4;}f.flashColor=0x6789abff;f.flashCount=count;Bytes c{std::vector<std::uint8_t>(256)};c.data[0x69]=std::uint8_t(mask);
   check(fieldFadeLayers(f,c)==expected,"Named draw layers/order/blink gates differ from pinned screen_draw");const auto before=words(f);ImagePixels image{1,1,{0,0,0,255}};drawFieldFade(image,f,c);check(words(f)==before,"Read-only raster changed controller");
   if(count>0&&(count&mask))check(image.rgba==std::vector<std::uint8_t>{0x67,0x89,0xab,255},"Opaque flash must cover the prior fade");++draws;
  }else throw std::runtime_error("Unknown row");check(bool(in),"Complete fixture row");
 }
 check(original>0&&coupled==2304&&waits==72&&draws==72,"Complete case inventory");
 Bytes c{std::vector<std::uint8_t>(256)};FieldSceneServices scene(c);scene.eventMode=FieldEventMode{0x20000,0x20000};FieldBanks banks(0);FieldEventLoop loop({event({0x2b,1,2,3,1})});
 check(!loop.tick(banks,{},scene).service&&loop.rootWaiting(0)&&scene.fade.flashCount==2&&scene.eventMode->next==0x20100&&scene.scriptFlashOwned,"Live loop setup and wait-mode handoff");scene.finishFrame();
 check(scene.fade.flashCount==1&&scene.nextFrameTriggers.empty(),"Same-frame decrement");loop.tick(banks,{},scene);check(loop.rootWaiting(0),"Wait cannot finish one frame early");scene.finishFrame();
 check(scene.fade.flashCount==0&&scene.nextFrameTriggers.size()==1&&scene.nextFrameTriggers[0].type==13,"Flash completion is a tail producer");loop.tick(banks,{},scene);check(!loop.rootWaiting(0)&&scene.nextFrameTriggers.empty(),"Completion resumes on following pass");
 // A child script owns the root's wait; the return resumes its parent normally.
 auto parent=event({0x66,0,0,0,8,0,0});auto child=event({0x2b,4,5,6,1});child.header[1]=8;
 FieldMachine nested({parent,child},7);check(nested.step(banks)==FieldOutcome::running&&nested.depth()==2,"Nested flash call");
 check(nested.step(banks)==FieldOutcome::service,"Child flash service");FieldFade childFade;nested.applyFlashService(childFade);
 std::vector<FieldTrigger> childEnd{{13,91}};check(!nested.tickWait(nullptr,&childEnd)&&nested.step(banks)==FieldOutcome::running&&nested.depth()==1,"Shared flash trigger returns from child");check(nested.step(banks)==FieldOutcome::finished,"Parent returns after child wait");
 // Parallel roots share the original global controller and completion trigger.
 auto first=event({0x2b,1,2,3,2}),second=event({0x2b,4,5,6,1});first.header[8]=second.header[8]=5;second.header[1]=8;
 FieldSceneServices parallelScene(c);parallelScene.eventMode=FieldEventMode{0x20000,0x20000};FieldEventLoop parallel({first,second});parallel.tick(banks,{},parallelScene);
 check(parallel.flashWaitingRoots()==std::vector<int>{0,1}&&parallelScene.fade.flashColor==0x040506ff&&parallelScene.fade.flashCount==2&&parallelScene.eventMode->next==0x20000,"Parallel file order and shared controller");
 parallelScene.finishFrame();parallel.tick(banks,{},parallelScene);parallelScene.finishFrame();parallel.tick(banks,{},parallelScene);check(parallel.flashWaitingRoots().empty(),"One completion releases both roots");
 for(std::size_t n=1;n<5;++n){auto e=event({0x2b,1,2,3,4});e.commands[0].bytes.resize(n);FieldMachine vm({e},7);bool rejected=false;try{vm.step(banks);}catch(const std::exception&){rejected=true;}check(rejected&&!vm.service()&&vm.location().block==0,"Truncated packet cannot partially setup flash");}
 std::cout<<original<<" original setup / "<<coupled<<" coupled lifecycles / "<<waits<<" trigger / "<<draws<<" draw cases; event-loop timing, discard and malformed input pass\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
