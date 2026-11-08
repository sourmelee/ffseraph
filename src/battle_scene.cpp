#include "battle_scene.h"

namespace seraph {
namespace {
void fill(BattleImageView v,unsigned begin,unsigned end,std::uint8_t value=0) {
    for(unsigned i=begin;i<end;++i) v.put8(i,value);
}
std::unique_ptr<BattleMenuButton> button(int style,int id,int image,std::string text,std::array<int,4> rect) {
    auto p=std::make_unique<BattleMenuButton>();p->style=style;p->id=id;p->image=image;p->text=std::move(text);p->rect=rect;return p;
}
}
void BattleScriptBuffer::load(const std::function<Bytes()>& source) {
    if(!references) {
        if(!source) throw Unsupported("Battle script buffer requires its original resource loader");
        auto loaded=source();if(loaded.data.empty()) throw Unsupported("Battle script buffer load failed");
        bytes=std::move(loaded);
    }
    ++references;
}
void BattleScriptBuffer::release() {
    if(references) --references;
    if(!references) bytes.data.clear();
}
namespace {
std::vector<std::string> localizedBattleMessages(const Bytes& b,int language,unsigned header) {
    if(language<0 || language>=6) throw Unsupported("Battle message language outside original six slots");
    std::size_t at=b.le32(header);const auto end=b.le32(header+4);
    if(at>=end || end>b.data.size()) throw Unsupported("Battle system-message section bounds");
    const auto count=b.sbe16(at);at+=2;if(count<0) throw Unsupported("Negative battle message count");
    std::vector<std::string> out;
    for(int i=0;i<count;++i) for(int lang=0;lang<6;++lang) {
        const auto length=b.sbe16(at);at+=2;
        if(length<0 || at>end || std::size_t(length)+1>end-at) throw Unsupported("Battle message record bounds");
        if(b.u8(at+length)!=0) throw Unsupported("Battle message lacks original NUL terminator");
        if(lang==language) {
            std::string text(b.data.begin()+at,b.data.begin()+at+length);
            if(text.find('\0')!=std::string::npos) throw Unsupported("Embedded NUL in battle message");
            out.push_back(std::move(text));
        }
        at+=std::size_t(length)+1;
    }
    return out;
}
}
std::vector<std::string> battleSystemMessages(const Bytes& b,int language) {return localizedBattleMessages(b,language,4);}
std::vector<std::string> battleScriptMessages(const Bytes& b,int language) {return localizedBattleMessages(b,language,0x10);}
void initBattleSceneCommandWork(BattleState& b) {
    auto v=b.view();v.put32(0x6e80,0);
    fill(v,0x6e84,0x6f84,255);fill(v,0x6f84,0x6fc4);
    fill(v,0x6fcc,0x79cc,255);fill(v,0x79cc,0x7c4c);
}
void initBattleScriptImage(BattleState& b) {
    auto v=b.view();v.put32(0x81c0,UINT32_MAX);
    for(unsigned row=0;row<32;++row) {
        const unsigned at=0x81cc+row*0x2c;fill(v,at,at+0x2c,255);v.put32(at+0x18,255);
    }
    fill(v,0x874c,0x89cc);fill(v,0x8b8c,0x8b9a);
}
void initBattleSceneScalarWork(BattleState& b) {
    auto v=b.view();v.put32(0xd0,0);v.put8(0x20,0);v.put32(0x8168,UINT32_MAX);
    fill(v,0x8138,0x8168,255);v.put16(0x7d78,0x100);
    fill(v,0x50,0xd0);fill(v,0xd4,0x160);v.put64(0x7d80,0);
    v.put16(0x6e7b,1);v.put16(0x6e0c,1);v.put8(0x7db6,0);v.put32(0x7db2,0);
    v.put8(0x6e34,1);v.put64(0x8130,0xffffffffULL);v.put64(0x6de8,0);
    for(unsigned at:{0x38U,0x7c4cU,0x6e7dU,0x7c6cU,0x7db0U,0x81a8U}) v.put8(at,0);
    v.put32(0x7d88,0);v.put32(0x7db8,0);
}
void initBattleSceneMemberWork(BattlePersistentState& game) {
    for(auto& [id,m]:game.members) {
        (void)id;auto v=m.view();
        if(game.configCommandMemory!=1) {v.put16(0x494,0xffff);v.put32(0x49c,UINT32_MAX);}
        for(unsigned i=0;i<4;++i) if(v.u16(0x4ac+2*i)!=0) {
            v.put16(0x4b4+2*i,0xffff);
            if(v.u16(0x4ac+2*i)==4) v.put16(0x4bc+2*i,0);
        }
    }
}
void initBattleSceneAfterActorPrefix(BattleSceneWork& owner,BattleState& b,BattlePersistentState& game,
    FieldResources& resources,FieldEffects& effects,const BattleSceneServices& services) {
    if(owner.initialized || owner.widget) throw Unsupported("Battle scene already owns initialized widgets");
    resources.initBattleTextureWork(35,512);owner.phases.push_back("InitEffectWork.textures35..511");
    effects.initBattleManagers();owner.phases.push_back("InitEffectWork.managers");
    initBattleSceneCommandWork(b);owner.phases.push_back("CommandWork");
    owner.script.load(services.loadScript);initBattleScriptImage(b);owner.phases.push_back("LoadBattleScript");
    initBattleSceneScalarWork(b);owner.phases.push_back("ScalarWork");
    initBattleSceneMemberWork(game);owner.phases.push_back("PersistentCommandWork");
    auto v=b.view();const int script=v.i32(0x8bc0);
    if(script>0 && owner.script.bytes.sbe16(mainEntry(owner.script.bytes,0,unsigned(script)).record+8)<0)
        v.put32(0x8bc0,0);
    owner.phases.push_back("FormationScriptCheck");
    if(!services.parsedSystemMessage || !services.rawSystemMessage) throw Unsupported("Battle menus require original localized text");
    owner.widget=std::make_unique<BattleMenuWidget>();v.put64(0x6e38,BattleSceneWork::widgetHandle);
    owner.list=std::make_unique<BattleMenuList>();auto& list=*owner.list;
    list.initialized=true;list.id=100;list.rect={586,275,160,109};list.motion=true;list.motionStep=24;list.motionTarget=-100;
    v.put64(0x6e40,BattleSceneWork::listHandle);
    list.buttons.push_back(button(2,100,8,"",{2,2,54,105}));
    // GetSystemMessage calls are ordered 471,469,470, before construction.
    const auto autoText=services.parsedSystemMessage(471),pauseText=services.parsedSystemMessage(469),escapeText=services.parsedSystemMessage(470);
    list.buttons.push_back(button(2,100,-1,autoText,{56,2,101,35}));
    list.buttons.push_back(button(2,100,-1,pauseText,{56,37,101,35}));
    list.buttons.push_back(button(2,100,-1,escapeText,{56,72,101,35}));
    for(unsigned i=1;i<4;++i) list.buttons[i]->caption=true;
    list.buttons[1]->selected=b.autoOn()!=0;owner.widget->items.push_back(BattleSceneWork::listHandle);
    owner.autoMode=button(3,200,-1,services.rawSystemMessage(502),{498,8,140,40});
    owner.autoMode->active=owner.autoMode->visible=false;owner.autoMode->touch=true;
    v.put64(0x6e48,BattleSceneWork::autoModeHandle);owner.widget->items.push_back(BattleSceneWork::autoModeHandle);
    owner.phases.push_back("MenuWidget.list.autoMode");
    for(auto& p:owner.subLists) {p=std::make_unique<BattleMenuList>();p->initialized=true;}
    v.put64(0x6e50,BattleSceneWork::subListsHandle);owner.phases.push_back("SubLists6");
    for(auto& p:owner.subWidgets) p=std::make_unique<BattleMenuWidget>();
    v.put64(0x6e70,BattleSceneWork::subWidgetsHandle);owner.phases.push_back("SubWidgets6");
    v.put16(0x6e78,0);v.put8(0x6e7a,0);v.put32(0,0);
    owner.initialized=true;owner.phases.push_back("BattleSceneInit.complete");
}
}
