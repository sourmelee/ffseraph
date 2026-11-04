// Read-only retail NPC corpus contexts and ordinary-input Castle Lux route.
#include "field_auto.h"
#include "story_save.h"
#include <cstring>
#include <fstream>
#include <iostream>
#include <map>
#include <set>
#include <sstream>
using namespace seraph;
namespace {
using A=FieldActor;
void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
std::string quote(const std::string& s){std::string out="\"";for(unsigned char c:s){if(c=='\\'||c=='\"')out+='\\';if(c=='\n'){out+="\\n";continue;}if(c=='\r'){out+="\\r";continue;}out+=char(c);}return out+'\"';}
std::string category(const std::string& reason){
    if(reason.empty())return "PASS_ISOLATED_OWNER";
    if(reason.find("wrap/attribute")!=std::string::npos || reason.find("flat nonwrapping")!=std::string::npos)return "IMPLEMENTATION_GAP_GEOMETRY_WRAP_OR_ATTRIBUTES";
    if(reason.find("layer transition")!=std::string::npos)return "IMPLEMENTATION_GAP_MOTOR_LAYER_TRANSITION";
    if(reason.find("speed")!=std::string::npos || reason.find("walking duration")!=std::string::npos)return "IMPLEMENTATION_GAP_SPEED_MODE";
    if(reason.find("animation type")!=std::string::npos || reason.find("animation requires")!=std::string::npos)return "IMPLEMENTATION_GAP_ANIMATION_PARAMETERS";
    if(reason.find("outside map")!=std::string::npos || reason.find("actor geometry")!=std::string::npos || reason.find("layer outside")!=std::string::npos)return "CONTEXT_GEOMETRY_PRECONDITION";
    if(reason.find("Cannot open")!=std::string::npos || reason.find("image")!=std::string::npos || reason.find("chip has no")!=std::string::npos)return "MISSING_OR_UNSUPPORTED_RESOURCE";
    return "NEEDS_INSPECTION";
}
std::uint64_t fingerprint(const A& a,const FieldActorAnimationState& clock,unsigned draws){
    std::uint64_t h=14695981039346656037ULL;const auto add=[&](std::uint32_t v){for(int i=0;i<4;++i){h=(h^(v&255))*1099511628211ULL;v>>=8;}};
    for(auto v:a.words)add(unsigned(v));add(unsigned(clock.sequence));unsigned bits;std::memcpy(&bits,&clock.phase,4);add(bits);std::memcpy(&bits,&clock.rate,4);add(bits);add(draws);return h;
}
struct Result {std::string reason;unsigned ticks=0,draws=0;std::uint64_t state=0;};
Result exercise(const std::filesystem::path& root,const FieldEvent& event,int eventIndex,const FieldTileMap& map,
    const std::array<std::vector<FieldChip>,2>& chips,const Bytes& c,const Bytes& types,unsigned roll) {
    Result out;
    try {
        std::array<FieldActorAnimationState,64> clocks;
        FieldResources resources{[&](const auto& prefix,int image,int palette){return loadFieldImage(root,prefix,image,palette,prefix=="fldchr");}};
        FieldActorServices setup;
        setup.command=[&](A& a,int command){fieldAppearanceCommand(a,command,c,types,[&](unsigned slot,int seq,unsigned rate,bool preserve){clocks.at(slot).select(seq,rate,preserve);});};
        setup.random=[&](int bound){if(bound<0)throw Unsupported("Negative appearance RNG bound");if(!bound)return 0;++out.draws;return int(roll%unsigned(bound));};
        FieldActors actors(c,resources,setup);
        actors.at(0)[A::id]=c.u8(11);actors.at(0)[A::flags]=0; // No controlled-actor collision in an isolated NPC context.
        const auto slot=actors.initialize(event,eventIndex);check(slot && *slot==1,"isolated NPC actor ownership");
        auto& a=actors.at(1);auto& clock=clocks[1];fieldActorAppear(a,setup);
        FieldAutoServices s;
        s.eventActive=[&](int id){check(id==event.id(),"retail actor event identity");return out.ticks>=392;};
        const auto empty=[](FieldCell)->std::optional<FieldContactEvent>{return {};};
        s.passFlags=[&]{const auto snapshot=actors.collision(map,chips);const auto& h=event.header;return fieldActorPassFlags(map,a,{a[A::layer],a[A::x],a[A::y]},15,FieldActorRect{h[2],h[3],h[4],h[5]},[&](unsigned d){return fieldMovePass(map,chips,snapshot,1,0,d,empty);});};
        s.random=[&](unsigned bound){check(bound>0,"retail choice bound");++out.draws;return int(roll%bound);};
        s.command=[&](int cmd){fieldAutoActorCommand(a,clock,cmd,c,types);};
        s.passiveHit=[&](unsigned direction){check(!fieldPassiveHit(map,chips,actors.collision(map,chips),1,0,direction,empty),"isolated context has no passive hit");};
        s.motor=[&]{fieldActorMotor(a,clock,map,chips,types);};
        for(;out.ticks<400;++out.ticks)fieldAutoStep(a,int(c.u8(0x40))-1,s);
        out.state=fingerprint(a,clock,out.draws);
    }catch(const std::exception& e){out.reason=e.what();}
    return out;
}
int census(const std::filesystem::path& root,const std::filesystem::path& output){
    const auto c=Bytes::load(root/"field_constant.dat"),boot=Bytes::load(root/"boot_data.dat"),attributes=Bytes::load(root/"capk.dat");
    const auto begin=boot.le32(0x38),end=boot.le32(0x3c);boot.require(begin,end-begin);Bytes types;types.data.assign(boot.data.begin()+begin,boot.data.begin()+end);
    unsigned maps=0,records=0,passes=0,contexts=0;std::map<std::string,unsigned> classes;std::map<int,Bytes> packs;
    std::ofstream json(output);json<<"{\"runtime\":"<<quote(checkpointRuntime)<<",\"scope\":\"All retail chapter/map NPC headers with pattern2/3; four isolated fixed-choice streams, 400 ticks each, repeated for determinism. Appearance forced; no story-condition evaluation, other actors, event obstacles, scheduler or drawing claim.\",\"records\":[";
    bool comma=false;
    for(int chapter=0;chapter<=15;++chapter){const auto name="mpkh"+std::to_string(chapter)+".dat";if(!std::filesystem::exists(root/name))continue;packs.clear();
        const auto index=mapPackIndex(Bytes::load(root/name));
        for(const auto& entry:index){++maps;if(!packs.count(int(entry.pack)))packs[int(entry.pack)]=Bytes::load(root/("mpk"+std::to_string(chapter)+"_"+std::to_string(entry.pack)+".dat"));
            const auto chunk=mapPackChunk(packs.at(int(entry.pack)),entry);const auto events=fieldEvents(chunk);
            for(std::size_t i=0;i<events.size();++i){const auto& e=events[i];if(e.header[7]!=0 || (e.header[53]&~1)!=2)continue;++records;
                std::string reason,geometryClass;unsigned ticks=0,draws=0;std::uint64_t digest=0;
                try {const auto map=fieldTileMap(chunk);std::array<std::vector<FieldChip>,2> chips;
                    const auto layer=std::size_t(e.header[46]);
                    if(layer<map.layers.size()){const auto& l=map.layers[layer];if(l.wrapX||l.wrapY)geometryClass=l.attributes.empty()?"IMPLEMENTATION_GAP_MOTOR_WRAP":"IMPLEMENTATION_GAP_MOTOR_WRAP_AND_ATTRIBUTES";else if(!l.attributes.empty())geometryClass="IMPLEMENTATION_GAP_MOTOR_ATTRIBUTE_PLANE";}
                    for(unsigned j=0;j<2;++j)if(map.images.ids[j]>=0)chips[j]=fieldChipAttributes(attributes,unsigned(map.images.ids[j]));
                    for(unsigned roll=0;roll<4;++roll){const auto a=exercise(root,e,int(i),map,chips,c,types,roll),b=exercise(root,e,int(i),map,chips,c,types,roll);contexts+=2;
                        check(a.reason==b.reason && a.ticks==b.ticks && a.draws==b.draws && a.state==b.state,"retail context determinism failure");
                        ticks+=a.ticks;draws+=a.draws;digest^=a.state;
                        if(!a.reason.empty()){reason=a.reason;break;}
                    }
                }catch(const std::exception& ex){reason=ex.what();}
                const auto label=category(reason)=="IMPLEMENTATION_GAP_GEOMETRY_WRAP_OR_ATTRIBUTES"&&!geometryClass.empty()?geometryClass:category(reason);++classes[label];passes+=reason.empty();
                if(comma)json<<',';comma=true;json<<"{\"chapter\":"<<chapter<<",\"map\":"<<entry.mapId<<",\"event\":"<<e.id()<<",\"event_index\":"<<i<<",\"pattern\":"<<unsigned(e.header[53])<<",\"class\":"<<quote(label)<<",\"reason\":"<<quote(reason)<<",\"successful_ticks_per_repetition\":"<<ticks<<",\"draws_per_repetition\":"<<draws<<",\"deterministic_state_check\":"<<quote(std::to_string(digest))<<'}';
            }
        }
    }
    json<<"],\"map_records_scanned\":"<<maps<<",\"npc_records\":"<<records<<",\"isolated_pass\":"<<passes<<",\"bounded\":"<<records-passes<<",\"contexts_including_repeats\":"<<contexts<<",\"classes\":{";comma=false;for(const auto& v:classes){if(comma)json<<',';comma=true;json<<quote(v.first)<<':'<<v.second;}json<<"}}\n";check(bool(json),"census output");std::cout<<"NPC census: "<<maps<<" map records, "<<records<<" NPC records; "<<passes<<" isolated pass / "<<records-passes<<" bounded\n";return 0;
}
std::array<int,256> widths{};
void configure(FieldStoryRuntime& s,const std::filesystem::path& root){
    auto messages=std::make_shared<StoryMessages>(storyMessages(Bytes::load(root/"msg0.msd"),1));
    const auto width=[](const std::string& text){int n=0;for(unsigned char c:text)if(c!='\n')n+=widths[c];return n;};s.fieldStringWidth=width;
    s.scene.sentenceLayout=[&s,messages,width](int id,int w){return sentenceLines(fieldNameText(messages->records.at(id).text,s.names),w,width);};
    s.scene.messageLayout=[&s,messages,width](int bank,int id,int w){check(bank==0,"message bank");const auto& m=messages->records.at(id);return FieldMessageContent{sentenceLines(fieldNameText(m.text,s.names),w,width),fieldNameText(m.speaker,s.names)};};
}
struct Replayed {StoryCheckpoint checkpoint;std::unique_ptr<FieldStoryRuntime> state;};
Replayed replay(const StoryCheckpoint& c,const std::filesystem::path& root){StoryReplay load(c,c.assets,c.layout,root,[&](auto& s){configure(s,root);});while(!load.step()){}auto upgraded=load.checkpoint();auto s=load.take();check(storyStateFingerprint(*s)==upgraded.state,"complete replay fingerprint");return {upgraded,std::move(s)};}
bool moving(const A& a){return a[A::action]>=0&&a[A::action]<9&&((1U<<a[A::action])&0x196U)&&a[A::elapsed]<a[A::duration];}
int story(const std::filesystem::path& root,const std::filesystem::path& metricsPath,const std::filesystem::path& out){
    std::filesystem::create_directories(out);auto source=readStoryCheckpoint("reports/castle-lux-stop-151.ffs"),oldBefore=readStoryCheckpoint("reports/castle-lux-before-151.ffs");
    std::ifstream metrics(metricsPath);std::uint64_t layout;metrics>>layout;for(auto& w:widths)metrics>>w;check(bool(metrics)&&layout==source.layout,"text layout pin");check(storyAssetFingerprint(root)==source.assets,"complete original asset fingerprint");
    auto loaded=replay(source,root);check(loaded.checkpoint.boundary.empty()&&loaded.checkpoint.state==oldBefore.state,"old complete failure verified before successful-prefix resume");
    auto altered=source;altered.state^=1;bool rejected=false;try{auto wrong=replay(altered,root);}catch(const std::exception&){rejected=true;}check(rejected,"tampered historical failure must reject");
    auto journal=loaded.checkpoint.journal;auto s=std::move(loaded.state);unsigned inputs=0,steps=0,npcChanges=0,npcPixelChanges=0,controlFrames=0;std::set<std::pair<int,int>> naturalNpcs,movedNpcs;std::set<int> maps{s->mapId};bool sawMessage=false,conversationCompleted=false;
    const auto checkpoint=[&]{auto c=loaded.checkpoint;c.runtime=checkpointRuntime;c.savedAt=0;c.frame=s->frame;c.map=s->mapId;c.generation=s->mapGeneration;c.state=storyStateFingerprint(*s);c.journal=journal;c.boundary=s->retainedBoundary.value_or("");return c;};
    const auto resume=checkpoint();writeStoryCheckpoint(out/"npc-wander-resume-152.ffs",resume);StoryCheckpoint before,after;std::string reason;bool stopped=false,activeCaptured=false;
    for(unsigned i=0;i<3000;++i){StoryInput input;
        if(s->canOpenFieldMenu()&&!moving(s->actors->at(0))){if(!sawMessage){input.keys=0x20000;input.confirm=(i%8)==0;}}
        else if(s->scene.message.active() || s->scene.sentences.awaitingInput() || s->loop->awaitingKey())input.confirm=(i%8)==0;
        std::array<A,64> prior;for(unsigned j=0;j<64;++j)prior[j]=s->actors->at(j);before=checkpoint();journal.append(input);++inputs;
        try{check(!applyStoryInput(*s,input).service,"unowned field service");}catch(const Unsupported& e){reason=e.what();stopped=true;}
        for(unsigned j=0;j<64;++j){const auto& a=s->actors->at(j);if(a[A::state]==2&&(a[A::pattern]&~1)==2&&a[A::id]!=-1&&a.words!=prior[j].words){++npcChanges;naturalNpcs.emplace(s->mapId,a[A::id]);if(a[A::id]==prior[j][A::id]&&(a[A::pixelX]!=prior[j][A::pixelX]||a[A::pixelY]!=prior[j][A::pixelY])){++npcPixelChanges;movedNpcs.emplace(s->mapId,a[A::id]);}}}
        sawMessage=sawMessage||s->scene.message.active();
        const bool controlRestored=sawMessage&&!s->scene.message.active()&&!s->scene.sentences.awaitingInput()&&!s->loop->awaitingKey()&&s->canOpenFieldMenu()&&!moving(s->actors->at(0));
        controlFrames=controlRestored?controlFrames+1:0;conversationCompleted=controlFrames>=16;
        maps.insert(s->mapId);steps+=s->playerControl.moveEnded;after=checkpoint();
        if(!activeCaptured&&npcPixelChanges>0&&!stopped){writeStoryCheckpoint(out/"npc-wander-active-152.ffs",after);activeCaptured=true;}
        if(stopped||conversationCompleted)break;
    }
    writeStoryCheckpoint(out/"npc-wander-before-152.ffs",before);writeStoryCheckpoint(out/"npc-wander-next-152.ffs",after);
    const auto beforeReplay=replay(before,root),afterReplay=replay(after,root);check(beforeReplay.checkpoint.state==before.state&&afterReplay.checkpoint.state==after.state,"new complete journals replay");
    check(activeCaptured,"natural NPC movement specimen");const auto active=readStoryCheckpoint(out/"npc-wander-active-152.ffs");auto activeReplay=replay(active,root);check(activeReplay.checkpoint.state==active.state,"active movement replay");
    auto wrong=after;wrong.state^=1;bool newRejected=false;try{auto bad=replay(wrong,root);}catch(const std::exception&){newRejected=true;}check(newRejected,"new tamper rejects");
    std::ofstream json(out/"npc-wander-story-152.json");const auto& player=s->actors->at(0);
    json<<"{\"runtime\":"<<quote(checkpointRuntime)<<",\"source_frame\":"<<resume.frame<<",\"before_frame\":"<<before.frame<<",\"frame\":"<<after.frame<<",\"map\":"<<after.map<<",\"generation\":"<<after.generation<<",\"player_x\":"<<player[A::x]<<",\"player_y\":"<<player[A::y]<<",\"attempted_inputs\":"<<inputs<<",\"player_step_ends\":"<<steps<<",\"npc_changed_ticks\":"<<npcChanges<<",\"npc_pixel_changed_ticks\":"<<npcPixelChanges<<",\"naturally_exercised_npcs\":"<<naturalNpcs.size()<<",\"naturally_moved_npcs\":"<<movedNpcs.size()<<",\"gate_conversation_completed\":"<<(conversationCompleted?"true":"false")<<",\"retained_boundary\":"<<(stopped?"true":"false")<<",\"reason\":"<<quote(reason)<<",\"historical_complete_failure_verified\":true,\"historical_successful_prefix_restored\":true,\"historical_tamper_rejected\":true,\"new_before_and_after_replayed\":true,\"new_tamper_rejected\":true,\"state_injection\":false,\"player_save_writes\":false,\"maps_observed_after_resume\":[";bool comma=false;for(int map:maps){if(comma)json<<',';comma=true;json<<map;}json<<"]}\n";
    check(bool(json),"story output");std::cout<<"Story: "<<resume.frame<<" -> "<<after.frame<<" map "<<after.map<<" player "<<player[A::x]<<','<<player[A::y]<<"; "<<naturalNpcs.size()<<" NPCs, boundary "<<reason<<'\n';return 0;
}
}
int main(int argc,char** argv){try{check(argc>=4,"Expected census assets/output or story assets/metrics/output");if(std::string(argv[1])=="census"){check(argc==4,"census arguments");return census(argv[2],argv[3]);}check(argc==5&&std::string(argv[1])=="story","story arguments");return story(argv[2],argv[3],argv[4]);}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
