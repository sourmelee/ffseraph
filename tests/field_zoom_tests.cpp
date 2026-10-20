#include "field_story_render.h"
#include "oracle_data.h"
#include <fstream>
#include <iostream>
#include <sstream>
using namespace seraph;
namespace {
void require(bool b,const char* s){if(!b) throw std::runtime_error(s);}
int word(std::uint32_t u){return u<=INT32_MAX?int(u):int(std::int64_t(u)-0x100000000LL);}
void arm(const std::string& line) {
    std::istringstream in(line);int kind,lo,hi,target,frames,count;std::array<std::uint32_t,22> work,expected;
    in>>kind;for(auto& n:work)in>>n;in>>lo>>hi>>target>>frames>>count;for(auto& n:expected)in>>n;
    int expectedCount,prints,active;in>>expectedCount>>prints>>active;std::vector<FieldTrigger> want;
    for(int i=0;i<expectedCount;++i){std::uint32_t t,p;in>>t>>p;want.push_back({word(t),word(p)});}
    require(bool(in),"Truncated zoom ARM record");std::string extra;require(!(in>>extra),"Extra zoom ARM data");
    Bytes c;c.data.resize(0x100);c.data[0x9f]=std::uint16_t(lo)>>8;c.data[0xa0]=std::uint8_t(lo);c.data[0xa1]=std::uint16_t(hi)>>8;c.data[0xa2]=std::uint8_t(hi);
    std::vector<FieldTrigger> queue;for(int i=0;i<count;++i)queue.push_back({1+i%7,i-16});unsigned diagnostic=0;
    if(kind==0)fieldSetMapZoom(work,target,frames,c);else fieldMoveMapZoom(work,queue,&diagnostic);
    require(work==expected,"Complete selection image differs from original zoom ARM");
    require(queue.size()==want.size() && diagnostic==unsigned(prints) && fieldMapZoomActive(work)==bool(active),"Zoom trigger capacity/diagnostics/active query differ from ARM");
    for(unsigned i=0;i<want.size();++i)require(queue[i].type==want[i].type && queue[i].parameter==want[i].parameter,"Zoom changed trigger queue/order");
}
void projections(const std::filesystem::path& path) {
    const auto bytes=Bytes::load(path);const auto doc=oracle::Reader(bytes).read();int records=0,frames=0;
    for(const auto& v:doc.at("document").at("vectors").array) {
        std::array<std::uint32_t,22> work{};for(unsigned i=0;i<5;++i)work[17+i]=std::uint32_t(v.at("state").at("zoom").at(i).number());
        for(const auto& expected:v.at("expect").at("frames").array) {
            std::vector<FieldTrigger> q;fieldMoveMapZoom(work,q);
            for(unsigned i=0;i<5;++i)require(word(work[17+i])==expected.at("zoom").at(i).number(),"Existing producer zoom-word projection differs");++frames;
        }++records;
    }
    require(records==300,"Frozen producer projection inventory");
    std::cout<<records<<" existing producer zoom-word projections / "<<frames<<" frames (full family pending)\n";
}
FieldEvent event(std::vector<std::uint8_t> bytes) {FieldEvent e{};e.header[1]=10;e.header[7]=1;e.header[8]=4;e.commands={{2646,bytes},{2652,{0xff}}};return e;}
void ownership(const std::filesystem::path& root) {
    const auto c=Bytes::load(root/"field_constant.dat");
    for(int duration:{-1,0,3})for(bool wait:{false,true}) {
        FieldMachine vm({event({0x72,0x40,std::uint8_t(unsigned(duration)>>8),std::uint8_t(duration),std::uint8_t(wait)})},10);FieldBanks banks(0);
        std::array<std::uint32_t,22> work;work.fill(0x31323334);work[17]=2048;const auto before=work;
        require(vm.step(banks)==FieldOutcome::service && vm.service()->arguments==std::vector<int>{3072,duration,int(wait)},"Zoom packet signed decode");
        bool refused=false;try{vm.completeService();}catch(const Unsupported&){refused=true;}require(refused && vm.location().block==0,"Generic zoom acknowledgement");
        vm.applyMapZoomService(work,c);require(vm.location().block==1 && vm.waiting()==(wait&&duration>0),"Zoom service wait and PC ownership");
        for(unsigned i=0;i<17;++i)require(work[i]==before[i],"Zoom changed unrelated selection words");
        require(work[18]==2048 && work[19]==3072 && work[20]==0 && word(work[21])==duration && work[17]==unsigned(duration==0?3072:2048),"Zoom setter immediate/negative-duration behavior");
        if(wait&&duration>0) {
            std::vector<FieldTrigger> queue;require(vm.tickWait(nullptr,&queue),"Zoom wait released without completion");
            for(int i=0;i<3;++i)fieldMoveMapZoom(work,queue);
            require(work[17]==3072 && queue.size()==1 && queue[0].type==0x21 && !vm.tickWait(nullptr,&queue) && queue.size()==1,"Zoom completion wait must observe, never consume trigger");
        }
    }
    for(unsigned n=1;n<5;++n){auto e=event({0x72,0x40,0,0,1});e.commands[0].bytes.resize(n);FieldMachine vm({e},10);FieldBanks b(0);bool refused=false;try{vm.step(b);}catch(const std::exception&){refused=true;}require(refused && vm.location().block==0,"Truncated zoom packet advanced");}
    FieldSceneServices absent(c);FieldBanks b(0);FieldEventLoop unowned({event({0x72,0x40,0,0,0})});require(unowned.tick(b,{},absent).service.has_value(),"Missing zoom owner was acknowledged");
    FieldStoryRuntime s(root);s.loop->release();for(unsigned i=0;i<64;++i)s.actors->at(i)[FieldActor::flags]&=~0x800;
    s.work.miniMapMode=s.work.nextMiniMapMode=0;fieldSetMapZoom(s.work.selection,4096,3,c);s.tick();require(s.work.selection[20]==0,"2D mode must suspend zoom producer");
    s.work.miniMapMode=s.work.nextMiniMapMode=1;s.tick();require(s.work.selection[20]==1,"3D field tail must advance zoom exactly once");
    s.scene.helpInput.set(0,0,false,s.scene.helpCatalog);s.scene.helpInput.open();s.tick();require(s.work.selection[20]==1,"Game-level Help must pause zoom producer");
}
void raster() {
    ImagePixels image{4,4,std::vector<std::uint8_t>(64)};for(unsigned i=0;i<16;++i){image.rgba[i*4]=std::uint8_t(i);image.rgba[i*4+3]=255;}
    const auto original=image.rgba;require(fieldZoomPixels(image,4096).rgba==original,"Unit zoom must preserve every pixel");
    const auto zoomed=fieldZoomPixels(image,2048);for(unsigned y=0;y<4;++y)for(unsigned x=0;x<4;++x)require(zoomed.rgba[(y*4+x)*4]==original[((1+y/2)*4+1+x/2)*4],"Inverse zoom scale/viewport center/pixel-center sampling");
    bool refused=false;try{fieldZoomPixels(image,0);}catch(const Unsupported&){refused=true;}require(refused && image.rgba==original,"Invalid zoom raster mutated source");
}
}
int main(int argc,char** argv){try {
    require(argc==4,"Expected zoom ARM, frozen producer transport and retail assets");std::ifstream in(argv[1]);std::string line;std::getline(in,line);require(line=="SERAPH_FIELD_ZOOM_ARM_V1","Zoom ARM fixture version");int n=0;
    while(std::getline(in,line))if(!line.empty()){try{arm(line);}catch(const std::exception& e){throw std::runtime_error("ARM row "+std::to_string(n)+": "+e.what());}++n;}
    require(n==512,"Zoom ARM inventory");projections(argv[2]);ownership(argv[3]);raster();
    std::cout<<n<<" original zoom records, native ownership/wait/gating and PC raster groups; 0 failures\n";return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
