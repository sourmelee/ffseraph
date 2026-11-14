// 0.1.210 contracts: field event ops 0x61 SetConnect (chapter-end pause), 0x2e layer scroll speed,
// 0x71 party side / item bag, and unlisted bank-5 specials reading 0.
// Sources: libjniproxy.so_new.c (MoveScript cases 0x61 c:140822, 0x2e c:140398, 0x71; SetConnect
// c:124322; MoveConnect c:113946; ModeConnectPause c:111819; GetVariable c:133735) and FFOracle
// Python/docs/formats/events.md ("Op 0x71", "Waits and the triggers that end them", "Connect pause").
#include "field_modes.h"
#include <iostream>
using namespace seraph;
namespace {
void check(bool ok,const char* why) {if(!ok) throw std::runtime_error(why);}
FieldEvent event(const std::vector<std::uint8_t>& packet) {
    FieldEvent e{};e.header[1]=1;e.header[7]=1;e.header[8]=4;e.commands={{100,packet},{200,{0x57}}};return e;
}
template<class F> std::string stopped(F&& f) {try{f();}catch(const Unsupported& e){return e.what();}return {};}
}
int main() {
    try {
        {   // SetConnect: +0xfbb8 = scenario (byte 1), +0xfbbc = type (byte 2), mode 0 -> next 1; wait kind 0xa; mode 0x50000.
            FieldBanks banks(0);FieldMachine vm({event({0x61,3,1})},1);
            check(vm.step(banks)==FieldOutcome::service && vm.service()->opcode==0x61,"SetConnect raises its service");
            check(vm.service()->arguments==std::vector<std::int32_t>{3,1},"SetConnect operands: scenario, type");
            check(stopped([&]{vm.completeService();})=="Connect pause requires store, menu and mode ownership","An unserviced SetConnect stops");
            FieldConnect connect{9,9,9,9};FieldEventMode mode{0x20000,0x20000};
            vm.applyConnectService(connect,mode);
            check(connect.current==0 && connect.next==1 && connect.scenario==3 && connect.type==1,"SetConnect state words");
            check(mode.next==0x50000 && mode.nextParameter==0 && vm.location().block==1 && vm.waiting(),"SetConnect waits in the connect pause");
            std::vector<FieldTrigger> triggers{{0x20,0},{9,0}};
            check(vm.tickWait(nullptr,&triggers,nullptr,nullptr,nullptr,{}),"Other pause-end triggers do not end the connect wait");
            triggers.push_back({0xb,0});
            check(!vm.tickWait(nullptr,&triggers,nullptr,nullptr,nullptr,{}) && !vm.waiting(),"connect_end ends the connect wait");
        }
        {   // MoveConnect with the store substitute: 1 (menu built) -> 2 (item 0, chapter enabled) -> 0xb.
            FieldConnect c{0,1,0,0};
            check(fieldMoveConnect(c) && c.current==1 && c.next==2,"Connect state 1 builds the menu");
            check(fieldMoveConnect(c) && c.current==2 && c.next==0xb,"Connect state 2 takes Next chapter");
            check(!fieldMoveConnect(c) && c.current==0xb,"Connect state 0xb is done");
            FieldConnect bad{0,6,0,0};
            check(stopped([&]{fieldMoveConnect(bad);})=="Connect certify state requires its native owner","Shop and save states stay guarded");
        }
        {   // The interactive certify menu waits for a selection and returns from Save.
            constexpr unsigned down=0x80000,up=0x20000,confirm=0x100000;
            FieldConnect c{0,1,0,0};
            check(fieldMoveConnect(c,0)&&fieldMoveConnect(c,0)&&c.current==2&&c.next==2,"Chapter choices wait for input");
            check(fieldMoveConnect(c,down)&&c.selection==1,"Highlight Save");
            check(fieldMoveConnect(c,confirm)&&c.next==7,"Save opens the retail notice");
            check(fieldMoveConnect(c,0)&&c.current==7&&c.next==7,"Save notice waits for acknowledgement");
            check(fieldMoveConnect(c,confirm)&&c.current==7&&c.next==2,"Acknowledged notice requests save, then returns to choices");
            check(fieldMoveConnect(c,0)&&c.current==2&&c.selection==1,"Return from save with selection retained");
            check(fieldMoveConnect(c,up)&&fieldMoveConnect(c,confirm)&&c.next==0xb,"Explicitly choose the next chapter");
            check(!fieldMoveConnect(c,0),"Next chapter ends the connect pause");
        }
        {   // ModeConnectPause: 0x50000 -> 0x50001 (MoveConnect until done) -> 0x51000: connect_end, main when +0xfbb0 = 0xb.
            for(const int result:{0xb,10}) {
                Bytes constants{std::vector<std::uint8_t>(512)};FieldBanks banks(0);FieldModeWork work;FieldEventMode mode{0x20000,0x50000};
                std::vector<FieldTrigger> queue;int mini=0;const int nextMini=0;FieldConnect c{0,1,0,0};unsigned moves=0;
                FieldModeServices s;s.main=[]{};
                s.call=[&](const std::string& name,const std::vector<int>&) {
                    if(name!="FieldClass::MoveConnect") return 0;
                    ++moves;const bool busy=fieldMoveConnect(c);work.connectResult=result==0xb?c.current:(busy?c.current:10);return int(busy);
                };
                fieldModeFrame(mode,work,banks,constants,mini,nextMini,queue,s);
                check(mode.current==0x50000 && mode.next==0x50001 && !moves,"Connect pause entry frame");
                for(unsigned frame=0;frame<3;++frame) fieldModeFrame(mode,work,banks,constants,mini,nextMini,queue,s);
                check(moves==3 && mode.current==0x50001 && mode.next==0x51000 && queue.empty(),"MoveConnect runs until it reports done");
                fieldModeFrame(mode,work,banks,constants,mini,nextMini,queue,s);
                check(queue.size()==1 && queue[0].type==0xb && queue[0].parameter==0,"0x51000 queues connect_end");
                check(mode.next==(result==0xb?0x20000:0x100000),"Connect result chooses main or title");
            }
        }
        {   // Layer scroll speed: signed whole pixels << 12 | sixteenths << 4.
            FieldBanks banks(0);FieldMachine vm({event({0x2e,1,0xff,0x80,2,8})},1);
            check(vm.step(banks)==FieldOutcome::service && vm.service()->opcode==0x2e,"Layer scroll raises its service");
            check(vm.service()->arguments==std::vector<std::int32_t>{1,-2048,8320},"Layer scroll operands");
            check(stopped([&]{vm.completeService();})=="Layer scroll speed requires the map scroll owner","An unserviced layer scroll stops");
            std::array<int,3> seen{};vm.applyLayerScrollService([&](unsigned layer,int x,int y){seen={int(layer),x,y};});
            check(seen==std::array<int,3>{1,-2048,8320} && vm.location().block==1 && !vm.waiting(),"Layer scroll continues without a wait");
        }
        {   // Party side / item bag: [0x71, flags, side, bag], all unsigned.
            FieldBanks banks(0);FieldMachine vm({event({0x71,3,1,1})},1);
            check(vm.step(banks)==FieldOutcome::service && vm.service()->opcode==0x71,"Party side raises its service");
            check(vm.service()->arguments==std::vector<std::int32_t>{3,1,1},"Party side operands");
            check(stopped([&]{vm.completeService();})=="Party side and item bag require their persistent owners","An unserviced party side stops");
            unsigned order=0,set=0,after=0;
            vm.applyPartyConfigService([&](unsigned flags,int side,int bag){set=++order;check(flags==3 && side==1 && bag==1,"Party side values");},[&]{after=++order;});
            check(set==1 && after==2 && vm.location().block==1 && !vm.waiting(),"Party side updates appearances after the change");
        }
        {   // Archived stops keep their text.
            for(const auto& [opcode,packet]:std::vector<std::pair<unsigned,std::vector<std::uint8_t>>>{{0x61,{0x61,0,0}},{0x2e,{0x2e,0,0,0,0,0}},{0x71,{0x71,3,1,1}}}) {
                const std::string text="Unimplemented field opcode "+std::to_string(opcode)+" at event 1 block 0";
                check(fieldLegacyUnsupportedOpcode(text+" at event 1 block 0 offset 100")==opcode,"Archived field opcode stop is recognised");
                FieldBanks banks(0);FieldMachine vm({event(packet)},1);
                check(stopped([&]{vm.step(banks,false,false,false,false,false,false,false,false,opcode);})==text,"Archived field opcode stop is retained");
            }
            check(fieldLegacyUnsupportedOpcode("Unimplemented field opcode 98 at event 1 block 0")==0,"Other opcodes are not retained");
        }
        {   // GetVariable bank 5: indices outside 0, 2..8 read 0.
            FieldBanks banks(0);
            check(banks.variable(5,1)==0 && banks.variable(5,9)==0 && banks.variable(5,31)==0,"Unlisted specials read 0");
            check(banks.variable(5,8)==1,"Special 8 reads 1");
            banks.retainSpecialReadBoundary=true;
            check(stopped([&]{banks.variable(5,1);})=="Unspecified field special-variable read","Archived special read stop is retained");
        }
        std::cout<<"chapter gate: SetConnect, connect pause, layer scroll, party side and special reads matched\n";return 0;
    } catch(const std::exception& e) {std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}
}
