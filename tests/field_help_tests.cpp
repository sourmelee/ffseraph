#include "field_runtime.h"
#include "oracle_data.h"
#include <fstream>
#include <iostream>
#include <sstream>
using namespace seraph;
namespace {
void require(bool ok,const char* why){if(!ok) throw std::runtime_error(why);}
void arm(const std::string& row,const FieldHelpCatalog& catalog) {
    std::istringstream in(row);FieldHelpInput h;int kind;in>>kind>>h.current>>h.next>>h.column>>h.page>>h.returnMode>>h.topStart>>h.top>>h.stage>>h.elapsed>>h.frames;
    FieldHelpKeys keys;int col,page,fromTop;in>>keys.trigger>>keys.repeat>>keys.widget>>keys.hover>>col>>page>>fromTop;
    std::array<int,18> expected;for(auto& n:expected) in>>n;require(bool(in),"Truncated Help ARM record");std::string extra;require(!(in>>extra),"Extra Help ARM fields");
    h.active=kind!=0;h.prepared=true;h.soft={99,99};int sound=99,pending=0,reused=0,soundKind=0;
    const auto reserve=[&](int id){sound=id;pending=1;reused=0;soundKind=2;};bool done=false;
    if(kind==0) h.set(col,page,fromTop!=0,catalog);
    else if(kind==1) done=h.action(keys,catalog,reserve);
    else done=h.tick(keys,catalog,reserve);
    const std::array<int,18> actual={h.current,h.next,h.column,h.page,h.returnMode,h.topStart,h.top,h.stage,h.elapsed,h.frames,
        h.soft[0],h.soft[1],sound,pending,reused,soundKind,int(h.widgetResets),int(done)};
    require(actual==expected,"Help scalar state, return, timer, sound, soft or widget-reset count differs from original ARM");
}
void ownership(const std::filesystem::path& root,const FieldHelpCatalog& catalog) {
    require(catalog.columns.size()==15 && catalog.columns[0].title=="How to Play" && catalog.columns[2].title=="Combat","Original localized help headings");
    require(catalog.columns[0].lines.size()==31 && catalog.columns[0].lines[0]=="Character Movement" && catalog.columns[0].lines.back().empty() && catalog.pageCount(0)==2,"Original help trim/sentinel/page count");
    require(catalog.columns[0].lines[29]=="screen." && catalog.pageCount(8)==3,"Help body must survive beyond the first viewport");
    FieldHelpInput h;h.set(0,0,false,catalog);h.open();
    for(int i=0;i<6;++i) require(!h.tick({},catalog,[](int){}),"Help completed during original open delay");
    require(h.stage==1 && h.elapsed==7,"Original MenuFunc double opening increment");
    h.scrollBy(100000,catalog);require(h.scroll==436,"Help scroll must expose all original lines at original 24-pixel spacing");
    h.scrollBy(-100000,catalog);require(h.scroll==0,"Help negative scroll clamp");
    int sound=0;require(!h.tick({0x100000,0x100000},catalog,[&](int id){sound=id;}) && h.page==1 && sound==1,"Help confirm advances page before closing");
    require(!h.tick({0x100000,0x100000},catalog,[&](int){}) && h.stage==2,"Help dialog last-page confirm enters close delay");
    for(int i=0;i<4;++i) require(!h.tick({},catalog,[](int){}),"Help close delay skipped");
    require(h.tick({},catalog,[](int){}) && !h.active,"Help completion timing");
    h.set(0,0,true,catalog);h.open();h.stage=1;h.action({0x100000,0x100000},catalog,[](int){});h.action({},catalog,[](int){});
    require(h.current==2 && h.page==0 && !h.action({0x400000,0},catalog,[](int){}) && h.next==1,"Top-start help returns to column list");
    h.action({},catalog,[](int){});require(h.current==1 && h.action({0x400000,0},catalog,[](int){}),"Dialog column-list Back closes owned menu");
    FieldEvent e{};e.header[1]=10;e.header[7]=1;e.commands={{232,{0x76,0,0,0}},{237,{0xff}}};FieldBanks banks(0);FieldMachine vm({e},10);
    require(vm.step(banks)==FieldOutcome::service,"Help packet must retain an owned service");bool refused=false;try{vm.completeService();}catch(const Unsupported&){refused=true;}
    require(refused && vm.location().block==0,"Generic Help acknowledgement must fail");
    FieldHelpInput input;FieldEventMode mode{0x20000,0x20000};vm.applyHelpService(input,catalog,mode);
    require(vm.waiting() && vm.location().block==1 && mode.next==0x30004 && mode.nextParameter==0 && input.prepared && !input.active,"Help opcode ownership/wait/pause protocol");
    std::vector<FieldTrigger> q;require(vm.tickWait(nullptr,&q),"Help wait released without menu end");q.push_back({0x20,0});require(!vm.tickWait(nullptr,&q) && q.size()==1,"Help wait must observe, never consume menu-end trigger");
    for(unsigned size=1;size<4;++size) {auto bad=e;bad.commands[0].bytes.resize(size);FieldMachine shortVm({bad},10);bool failed=false;try{shortVm.step(banks);}catch(const std::exception&){failed=true;}require(failed && shortVm.location().block==0,"Truncated Help opcode advanced");}
    FieldHelpInput invalid;bool rejected=false;try{invalid.set(255,0,false,catalog);}catch(const Unsupported&){rejected=true;}require(rejected && !invalid.prepared,"Unknown Help column accepted");
    invalid.set(14,0,true,catalog);invalid.column=14;rejected=false;try{invalid.action({0x100000,0},catalog,[](int){});}catch(const Unsupported&){rejected=true;}require(rejected && invalid.next==1,"Privacy provider boundary must remain explicit");
    auto bytes=Bytes::load(root/"system_message.msd");bytes.data[bytes.le32(0x38)+2]=0x7f;rejected=false;try{fieldHelpCatalog(bytes,1);}catch(const Unsupported&){rejected=true;}require(rejected,"Malformed Help range accepted");
}
int projections(const std::filesystem::path& path) {
    const auto b=Bytes::load(path);const auto d=oracle::Reader(b).read();int count=0;
    for(const auto& v:d.at("document").at("vectors").array) {
        const auto& hex=v.at("state").at("op").string();std::vector<std::uint8_t> packet;
        for(std::size_t i=0;i<hex.size();i+=2) packet.push_back(std::uint8_t(std::stoi(hex.substr(i,2),nullptr,16)));
        if(packet.empty() || packet[0]!=0x76) continue;
        FieldEvent e{};e.header[1]=10;e.header[7]=1;e.commands={{232,packet}};FieldMachine vm({e},10);FieldBanks banks(0);
        require(vm.step(banks)==FieldOutcome::service,"Frozen Help packet projection");const auto& hook=v.at("expect").at("hooks").at(0);
        require(hook.at(0).string()=="MenuClass::SetHelpDialog","Frozen Help hook");
        for(unsigned i=0;i<3;++i) require(vm.service()->arguments.at(i)==hook.at(i+1).number(),"Frozen Help operands differ");++count;
    }
    require(count>0,"No frozen Help projections");return count;
}
}
int main(int argc,char** argv) {try {
    require(argc==4,"Expected Help ARM, frozen dialog transport and retail assets");const auto catalog=fieldHelpCatalog(Bytes::load(std::filesystem::path(argv[3])/"system_message.msd"),1);
    std::ifstream file(argv[1]);std::string line;std::getline(file,line);require(line=="SERAPH_FIELD_HELP_ARM_V1","Help ARM fixture version");int rows=0;
    while(std::getline(file,line)) if(!line.empty()) {try{arm(line,catalog);}catch(const std::exception& e){throw std::runtime_error("ARM row "+std::to_string(rows)+": "+e.what());}++rows;}
    require(rows==512,"Help ARM inventory");ownership(argv[3],catalog);
    std::cout<<rows<<" original Help/MenuFunc records, one native ownership/catalog group, "<<projections(argv[2])<<" unchanged Help operand projections; whole field_dialog family pending; 0 failures\n";return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
