#pragma once
#include "field_story_render.h"
#include <algorithm>
#include <iostream>
inline void verifyHelpZoomPacket(const std::filesystem::path& root) {
    using namespace seraph;
    const auto constants=Bytes::load(root/"field_constant.dat");
    const auto index=mapPackIndex(Bytes::load(root/"mpkh0.dat"));
    const auto chunk=std::find_if(index.begin(),index.end(),[&](const auto& c){return c.mapId==constants.sbe16(0x8d);});
    if(chunk==index.end()) throw std::runtime_error("Actual common map missing from index");
    const auto events=fieldEvents(mapPackChunk(Bytes::load(root/("mpk0_"+std::to_string(chunk->pack)+".dat")),*chunk));
    const auto event=std::find_if(events.begin(),events.end(),[](const auto& e){return e.id()==261;});
    if(event==events.end() || event->commands.at(18).sourceOffset!=2646 || event->commands.at(18).bytes!=std::vector<std::uint8_t>{0x72,0x40,0,0,0})
        throw std::runtime_error("Retained map zoom lost exact retail packet");
    std::cout<<"PACKET common=261 block=18 payload=2646 bytes=7240000000\n";
}
inline void verifyZoomMemberPacket(const std::filesystem::path& root) {
    using namespace seraph;
    const auto constants=Bytes::load(root/"field_constant.dat");const auto index=mapPackIndex(Bytes::load(root/"mpkh0.dat"));
    const auto chunk=std::find_if(index.begin(),index.end(),[&](const auto& c){return c.mapId==constants.sbe16(0x8d);});
    if(chunk==index.end()) throw std::runtime_error("Actual common map missing");
    const auto events=fieldEvents(mapPackChunk(Bytes::load(root/("mpk0_"+std::to_string(chunk->pack)+".dat")),*chunk));
    const auto e=std::find_if(events.begin(),events.end(),[](const auto& e){return e.id()==281;});
    const std::string hex="3d010204001f0004000000040207018900000000000000000004";std::vector<std::uint8_t> bytes;
    for(unsigned i=0;i<hex.size();i+=2) bytes.push_back(std::uint8_t(std::stoi(hex.substr(i,2),nullptr,16)));
    if(e==events.end() || e->commands.at(2).sourceOffset!=18943 || e->commands.at(2).bytes!=bytes) throw std::runtime_error("Retained member-reference packet changed");
    std::cout<<"PACKET common=281 block=2 payload=18943 bytes="<<hex<<'\n';
}
inline void verifyZoomDeferredFrame(const seraph::FieldStoryRuntime& s,const std::filesystem::path& root) {
    using namespace seraph;const auto& f=s.scene.fade;
    if(f.state!=1 || f.nextState!=1 || f.type!=0 || f.color!=255 || f.progress!=12 || f.duration!=12)
        throw std::runtime_error("Retained member check must preserve the newly requested original 12-frame fade");
    const auto c=Bytes::load(root/"field_constant.dat");const auto frame=s.frame,random=s.randomDraws;const auto selection=s.work.selection;
    const auto flat=renderFieldStory(s,c);const auto view=renderFieldView(s,c);
    if(view.pixels.rgba!=flat.pixels.rgba) throw std::runtime_error("Pending 3D mode was drawn before its original commit");
    bool ink=false;for(unsigned i=0;i<flat.pixels.rgba.size();i+=4)ink|=flat.pixels.rgba[i]||flat.pixels.rgba[i+1]||flat.pixels.rgba[i+2];
    if(!ink) throw std::runtime_error("Map1 image owners disappeared behind the pending fade");
    auto covered=flat.pixels;drawFieldFade(covered,f,c);
    for(unsigned i=0;i<covered.rgba.size();i+=4)if(covered.rgba[i]||covered.rgba[i+1]||covered.rgba[i+2])throw std::runtime_error("Original pending fade should cover the field until its first tail tick");
    if(frame!=s.frame || random!=s.randomDraws || selection!=s.work.selection)throw std::runtime_error("Retained zoom drawing advanced simulation");
    std::cout<<"DEFERRED_VIEW current=0 next=1 fade=1 progress=12 duration=12 map_pixels_retained=1\n";
}
inline void verifyMemberContinuation(const seraph::FieldStoryRuntime& s,const std::filesystem::path& root) {
    using namespace seraph;verifyZoomDeferredFrame(s,root);
    const auto& trace=s.loop->trace();
    for(int block:{2,4,17}) if(std::none_of(trace.begin(),trace.end(),[&](const auto& op){return op.event==281 && op.block==std::size_t(block);})) throw std::runtime_error("Actual equipment iteration did not continue and return");
    if(!s.banks.memberReferences || !s.banks.itemReferences || s.banks.memberReferences->diagnostics || s.banks.itemReferences->diagnostics) throw std::runtime_error("Live member/item checks require actual owners and no diagnostics");
    const auto constants=Bytes::load(root/"field_constant.dat");const auto index=mapPackIndex(Bytes::load(root/"mpkh0.dat"));
    const auto chunk=std::find_if(index.begin(),index.end(),[&](const auto& c){return c.mapId==constants.sbe16(0x8d);});
    if(chunk==index.end())throw std::runtime_error("Actual common map missing");
    const auto events=fieldEvents(mapPackChunk(Bytes::load(root/("mpk0_"+std::to_string(chunk->pack)+".dat")),*chunk));
    const auto e=std::find_if(events.begin(),events.end(),[](const auto& e){return e.id()==267;});
    if(e==events.end() || e->commands.at(32).sourceOffset!=7882)throw std::runtime_error("New game reference lost retail provenance");
    static constexpr char digits[]="0123456789abcdef";std::string hex;
    for(auto byte:e->commands.at(32).bytes){hex+=digits[byte>>4];hex+=digits[byte&15];}
    if(hex!="3d00020b00000004000000040609000000070000000800060022" || s.banks.variable(2,31)!=7)throw std::runtime_error("Exact next Etc reference packet/equipment iteration changed");
    std::cout<<"PRESERVED_PACKET common=267 block=32 payload=7882 bytes="<<hex<<" work31="<<s.banks.variable(2,31)<<'\n';
}
struct SceneEffectStoryEvidence {
    bool reached=false,cleared=false;unsigned queries=0;
    void attach(seraph::FieldStoryRuntime& s,const std::filesystem::path& root,unsigned formerStop) {
        const auto provider=s.banks.sceneEffectReference;
        s.banks.sceneEffectReference=[this,&s,root,formerStop,provider] {
            const int mask=provider();const auto& at=s.loop->trace().back();
            if(at.event==267 && at.block==32 && at.sourceOffset==7882) {
                if(!reached) {
                    if(s.frame!=formerStop || s.mapId!=1 || s.mapGeneration!=12 || s.work.miniMapMode!=0 || s.work.nextMiniMapMode!=1 ||
                        s.work.selection[17]!=3072 || s.work.selection[18]!=3072 || s.work.selection[19]!=3072 || s.work.selection[20] || s.work.selection[21] ||
                        std::any_of(s.scene.nextFrameTriggers.begin(),s.scene.nextFrameTriggers.end(),[](const auto& t){return t.type==0x21;})) throw std::runtime_error("Former scene-query boundary lost original zoom/deferred view ownership");
                    verifyZoomMemberPacket(root);verifyMemberContinuation(s,root);reached=true;
                }
                if(s.frame!=formerStop+queries || mask!=(queries<13?8:0)) throw std::runtime_error("Original scene-effect fade poll cadence changed");
                ++queries;
                if(mask==0) {cleared=true;std::cout<<"SCENE_EFFECT_CLEAR frame="<<s.frame<<" mask=0 queries="<<queries<<'\n';}
                else std::cout<<"SCENE_EFFECT_POLL frame="<<s.frame<<" mask="<<mask<<" fade="<<s.scene.fade.state<<" progress="<<s.scene.fade.progress<<'\n';
            }
            return mask;
        };
    }
};
inline void verifySceneEffectContinuation(const seraph::FieldStoryRuntime& s,const std::filesystem::path& root,const SceneEffectStoryEvidence& evidence) {
    using namespace seraph;
    if(!evidence.reached || !evidence.cleared || evidence.queries!=14 || s.scene.sceneEffectActive()!=0 || s.scene.fade.state || s.scene.fade.nextState ||
        s.work.miniMapMode!=1 || s.work.nextMiniMapMode!=1 || s.work.miniMap[29]!=110 || !s.resources.miniMap() || !s.resources.palette.controllers.texture(110).valid) throw std::runtime_error("Scene-effect continuation must finish the real fade and commit its view/minimap owners");
    const auto constants=Bytes::load(root/"field_constant.dat");const auto index=mapPackIndex(Bytes::load(root/"mpkh0.dat"));
    const auto chunk=std::find_if(index.begin(),index.end(),[&](const auto& c){return c.mapId==constants.sbe16(0x8d);});
    if(chunk==index.end())throw std::runtime_error("Actual common map missing");
    const auto events=fieldEvents(mapPackChunk(Bytes::load(root/("mpk0_"+std::to_string(chunk->pack)+".dat")),*chunk));
    const auto e=std::find_if(events.begin(),events.end(),[](const auto& e){return e.id()==267;});
    const std::string hex="3d01020600010000000000040609000000020000000000010034";std::vector<std::uint8_t> bytes;
    for(unsigned i=0;i<hex.size();i+=2)bytes.push_back(std::uint8_t(std::stoi(hex.substr(i,2),nullptr,16)));
    if(e==events.end() || e->commands.at(49).sourceOffset!=8117 || e->commands.at(49).bytes!=bytes)throw std::runtime_error("Retained actor-state query lost exact retail packet");
    std::cout<<"NEXT_PACKET common=267 block=49 payload=8117 bytes="<<hex<<" actor_event=1 type=0 index=4 view=1 fade=0\n";
}
inline bool worldMapInputReady(const seraph::FieldStoryRuntime& s) {
    const auto& mode=*s.scene.eventMode;const auto& a=s.actors->at(0);
    return s.battleSceneEnd.completed && s.mapId==1 && s.mapGeneration==12 && !s.retainedBoundary &&
        mode.current==0x20000 && mode.next==0x20000 && !s.loop->synchronousActive() &&
        s.banks.system5.value_or(0)<=0 && !s.scene.fade.state && !s.scene.message.active() &&
        !s.scene.helpInput.active && !s.scene.nameInput.active && a[seraph::FieldActor::state]==3 &&
        a[seraph::FieldActor::elapsed]>=a[seraph::FieldActor::duration];
}
struct ActorStateStoryEvidence {
    bool reached=false;std::vector<int> ids;
    void attach(seraph::FieldStoryRuntime& s,const std::filesystem::path& root,unsigned formerStop,const SceneEffectStoryEvidence& sceneEffect) {
        const auto provider=s.banks.eventActiveReference;
        s.banks.eventActiveReference=[this,&s,root,formerStop,&sceneEffect,provider](const seraph::FieldBanks& banks,int id) {
            const auto& at=s.loop->trace().back();
            if(s.frame==formerStop && at.event==267 && at.block==49 && at.sourceOffset==8117) {
                if(!reached) {verifySceneEffectContinuation(s,root,sceneEffect);reached=true;}
                const int value=provider(banks,id);ids.push_back(id);
                if(value!=0 || id!=int(ids.size())) throw std::runtime_error("Actual Map1 actor-appearance iteration changed");
                std::cout<<"EVENT_STATE frame="<<s.frame<<" event="<<id<<" value="<<value<<'\n';return value;
            }
            return provider(banks,id);
        };
    }
    void verify() const {if(!reached || ids!=std::vector<int>{1,2,3,4,5})throw std::runtime_error("Actual five-event actor-state scan did not complete");}
};
struct HelpStoryEvidence {
    bool requested=false,opened=false,closed=false,resumed=false;
    unsigned openFrame=0,closeFrame=0,traceSize=0,random=0,generation=0;
    int fieldFrames=0,mainFrames=0,pauseFrames=0;
    std::map<int,seraph::MemberStatusImage> members;
    std::array<seraph::FieldActor,64> actors;
    std::array<int,8> party{};
    void observe(const seraph::FieldStoryRuntime& s,unsigned requestFrame) {
        const auto& h=s.scene.helpInput;
        if(h.prepared && !requested) {
            if(s.frame!=requestFrame+1 || s.mapId!=301 || s.mapGeneration!=11 || s.scene.eventMode->next!=0x30004 || h.active || h.column!=0 || h.page!=0 || h.topStart || h.returnMode!=-1)
                throw std::runtime_error("Real retained Help request ownership/mode changed");
            const auto e=std::find_if(s.local.begin(),s.local.end(),[](const auto& e){return e.id()==1;});
            if(e==s.local.end() || e->commands.at(2).sourceOffset!=232 || e->commands.at(2).bytes!=std::vector<std::uint8_t>{0x76,0,0,0}) throw std::runtime_error("Help request lost actual retail packet provenance");
            requested=true;std::cout<<"HELP_REQUEST operation="<<requestFrame<<" completed="<<s.frame<<" map=301 event=1 block=2 payload=232 packet=76000000\n";
        }
        if(h.active && !opened) {
            opened=true;openFrame=s.frame;traceSize=unsigned(s.loop->trace().size());generation=s.mapGeneration;
            members=s.battlePersistent.members;actors=s.actors->slots();party=s.scene.partyMembers->ids();random=unsigned(s.battlePersistent.random.used());
            fieldFrames=s.modeWork.fieldFrames;mainFrames=s.modeWork.mainFrames;pauseFrames=s.modeWork.pauseFrames;
            if(s.scene.helpCatalog.columns.at(0).title!="How to Play" || h.stage!=0 || h.frames!=0) throw std::runtime_error("Help menu must open its real content before input");
            std::cout<<"HELP_OPEN completed="<<openFrame<<" column=0 title=How_to_Play lines="<<s.scene.helpCatalog.columns[0].lines.size()<<'\n';
        } else if(h.active) {
            if(traceSize!=s.loop->trace().size() || generation!=s.mapGeneration || s.mapId!=301 || random!=s.battlePersistent.random.used() || party!=s.scene.partyMembers->ids() ||
                fieldFrames!=s.modeWork.fieldFrames || mainFrames!=s.modeWork.mainFrames || pauseFrames!=s.modeWork.pauseFrames) throw std::runtime_error("Active Help advanced field/event/RNG/party owners");
            for(const auto& [id,m]:members) if(m.words!=s.battlePersistent.members.at(id).words) throw std::runtime_error("Active Help changed a persistent member");
            for(unsigned i=0;i<64;++i) if(actors[i].words!=s.actors->at(i).words) throw std::runtime_error("Active Help advanced field actors");
        }
        if(opened && !h.active && !closed) {
            closed=true;closeFrame=s.frame;if(h.stage!=2 || h.next!=0) throw std::runtime_error("Help must complete its original close stage");
            std::cout<<"HELP_CLOSED completed="<<closeFrame<<" menu_frames="<<h.frames<<" next="<<h.next<<'\n';
        }
        if(closed && !resumed && std::any_of(s.loop->trace().begin(),s.loop->trace().end(),[](const auto& p){return p.event==1 && p.block==3 && p.sourceOffset==237;})) {
            resumed=true;std::cout<<"HELP_RESUMED completed="<<s.frame<<" event=1 block=3 payload=237\n";
        }
    }
};
