#include "battle_init.h"
#include <iostream>
#include <random>
using namespace seraph;
namespace {
void require(bool ok,const char* message) {if(!ok) throw std::runtime_error(message);}
bool color(const PaletteColor& a,const PaletteColor& b) {return a.blend==b.blend && a.multiply==b.multiply && a.add==b.add;}
bool controller(const PaletteController& a,const PaletteController& b) {
    return a.flags==b.flags && a.elapsed==b.elapsed && a.duration==b.duration && a.loops==b.loops
        && a.reverse==b.reverse && a.eventMode==b.eventMode && a.eventLoops==b.eventLoops && color(a.target,b.target);
}
void resources() {
    unsigned loads=0;bool fail=false,empty=false;std::array<int,2> wanted{};
    FieldResources* ownerForLoader=nullptr;
    FieldResources r([&](const std::string& kind,int id,int pal) {
        require(kind=="btlbg" && std::array<int,2>{id,pal}==wanted,"Exact original background filename key");++loads;
        require(ownerForLoader && !ownerForLoader->battleBackground() && !ownerForLoader->palette.controllers.texture(12).valid && ownerForLoader->battleBackgroundKey()==std::array<int,2>{-1,-1},"Original dispose-before-loader ordering");
        if(fail) throw std::runtime_error("injected original resource failure");
        FieldImage image;if(!empty) image.pixels={2,1,{255,0,0,255,0,255,0,255}};return image;
    });
    ownerForLoader=&r;
    for(unsigned slot=0;slot<512;++slot) {r.palette.controllers.loadImage(int(slot),true,int(slot));r.palette.controllers.setChange(int(slot),0,{5,10,15,20},12,3,false);}
    const auto old=r.palette.controllers;wanted={3,7};require(r.loadBattleBackgroundImage(3,7),"Background loading failed");
    require(loads==1 && r.battleBackground() && r.battleBackgroundKey()==wanted && r.palette.controllers.texture(12).valid && !r.palette.controllers.texture(12).references && controller(r.palette.controllers.controller(12),{}) && color(r.palette.controllers.texture(12).color,{}),"Texture12 payload/key/reference/palette reset");
    for(unsigned slot=0;slot<512;++slot) if(slot!=12) {
        const auto& a=r.palette.controllers.texture(int(slot));const auto& b=old.texture(int(slot));
        require(a.valid==b.valid && a.references==b.references && color(a.color,b.color) && controller(r.palette.controllers.controller(int(slot)),old.controller(int(slot))),"Background altered unrelated shared texture/palette slot");
    }
    const auto* owner=&*r.battleBackground();r.initBattleTextureWork(35,511);
    require(&*r.battleBackground()==owner && r.palette.controllers.texture(12).valid,"Scene range35 must preserve existing background12 until its original reload");
    require(r.loadBattleBackgroundImage(3,7) && loads==2,"Original resource reload must not become a cache acknowledgement");
    fail=true;bool stopped=false;try {r.loadBattleBackgroundImage(3,7);}catch(const std::runtime_error&) {stopped=true;}
    require(stopped && !r.battleBackground() && !r.palette.controllers.texture(12).valid && controller(r.palette.controllers.controller(12),{}),"Failure retained old image or palette instead of original disposal");
    fail=false;empty=true;require(!r.loadBattleBackgroundImage(3,7) && !r.battleBackground() && !r.palette.controllers.texture(12).valid,"Empty resource silently created native ownership");
    empty=false;require(r.loadBattleBackgroundImage(3,7),"Reload after failure");r.initBattleTextureWork(12,12);
    require(!r.battleBackground() && !r.palette.controllers.texture(12).valid && r.battleBackgroundKey()==std::array<int,2>{-1,-1},"Shared range12 release lost native payload association");
}
void gate() {
    BattleState b;std::mt19937 random(67);for(auto& w:b.words) w=random();auto expected=b;expected.view().put64(0x154,0);expected.view().put32(0x15c,0);
    resetBattleFieldElement(b);require(b.words==expected.words,"Whole image field-element reset touches only twelve original bytes");
    Bytes script;script.data.resize(48);script.data[0]=1;script.data[4]=12;script.data[8]=48;script.data[15]=8;script.data[19]=8;
    b.view().put32(0x8bc0,1);
    for(int hook:{-32768,-2,-1,0,10}) {
        script.data[20]=std::uint8_t(unsigned(hook)>>8);script.data[21]=std::uint8_t(hook);const auto before=b.words;
        const auto entry=battleFormationInitEntry(b,script);
        require((hook<0?!entry:entry==std::optional<std::size_t>(20+unsigned(hook))) && b.words==before,"Signed hook0 entry/gate must not run main body or mutate a frame");
    }
    b.view().put32(0x8bc0,0);require(!battleFormationInitEntry(b,{}),"Disabled formation script must not read buffer");
    b.view().put32(0x8bc0,UINT32_MAX);require(!battleFormationInitEntry(b,{}),"Negative formation script must not read buffer");
}
void retail(const std::filesystem::path& root) {
    FieldResources r([&](const auto& prefix,int image,int palette){return loadFieldImage(root,prefix,image,palette);});
    require(r.loadBattleBackgroundImage(0,0) && r.battleBackground()->source.filename()=="btlbg0_0.png" && r.battleBackground()->pixels.width==650 && r.battleBackground()->pixels.height==398,"Actual encounter background asset");
    BattleState b;b.view().put32(0x8bc0,1000);const auto script=Bytes::load(root/"bsc.dat");const auto record=mainEntry(script,0,1000);
    require(record.record==108010 && script.sbe16(record.record)==-1 && !battleFormationInitEntry(b,script) && script.u8(record.pc)==9,"Actual script1000 hook0 absent; preserve later main body");
    const auto untouched=b.words;bool missing=false;try {r.loadBattleBackgroundImage(0,9999);}catch(const std::exception&) {missing=true;}
    require(missing && !r.battleBackground() && !r.palette.controllers.texture(12).valid && b.words==untouched,"Missing requested palette must fail after disposal, not fall back or run later phases");
    std::cout<<"RETAIL_BACKGROUND texture12 btlbg0_0 650x398; script1000 record108010 hook0=-1; main108018 deferred\n";
}
void formationHooks(){
    Bytes bytes;bytes.data.resize(48);bytes.data[0]=1;bytes.data[4]=12;bytes.data[8]=48;bytes.data[15]=8;bytes.data[19]=8;
    BattleState b;b.view().put32(0x8bc0,1);b.actor(0).put8(0,1);b.actor(5).put8(0,1);b.actor(12).put8(0,1);
    BattleInitWork work;std::vector<unsigned> order;unsigned selected=99;bool fail=true;
    const auto start=[&](unsigned slot,int script){require(script==1,"Formation hook script identity");order.push_back(slot);selected=slot;return true;};
    const auto execute=[&]{
        if(fail)throw Unsupported("test missing owner");
        if(selected==0){b.actor(5).put8(0,0);b.actor(7).put8(0,1);}
    };
    bool stopped=false;try{runBattleFormationInit(work,b,bytes,start,execute);}catch(const Unsupported&){stopped=true;}
    require(stopped&&work.nextFormationActor==0&&work.formationScriptPending&&order==std::vector<unsigned>{0},"Retained hook keeps its started frame");
    fail=false;
    require(runBattleFormationInit(work,b,bytes,start,execute)&&work.formationInitChecked&&work.nextFormationActor==13&&
        !work.formationScriptPending&&order==std::vector<unsigned>{0,7,12},"Formation hooks run in live present-actor order and retry without pushing twice");
    BattleInitWork rejected;unsigned attempts=0;
    runBattleFormationInit(rejected,b,bytes,[&](unsigned,int){++attempts;return false;},[]{throw std::runtime_error("Rejected frame executed");});
    require(attempts==3&&rejected.formationInitChecked,"A rejected frame does not execute");
    bytes.data[20]=255;bytes.data[21]=255;BattleInitWork absent;
    require(!runBattleFormationInit(absent,b,bytes,{},{} )&&absent.formationInitChecked&&!absent.nextFormationActor,"Absent hook completes without executing main or changing actor cursor");
}
}
int main(int argc,char** argv) {
    try {require(argc==2,"Expected actual asset root");resources();gate();retail(argv[1]);formationHooks();std::cout<<"4 grouped source/resource/hook/retail background contracts, 0 failures; no new ARM vectors\n";return 0;}
    catch(const std::exception& e) {std::cerr<<e.what()<<'\n';return 1;}
}
