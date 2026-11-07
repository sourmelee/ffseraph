// Ordinary-input route exploration. No script dispatch, actor edits or slot writes.
#include "story_save.h"
#include "field_dialog_control.h"
#include "field_actor_commands.h"
#include "field_collision.h"
#include <fstream>
#include <iostream>
#include <queue>
#include <set>
#include <sstream>
using namespace seraph;
namespace {
using A=FieldActor;
std::array<int,256> widths{};
bool observe=false;
struct Message {unsigned frame;int map,bank,id;};
std::vector<Message> messages;
void check(bool value,const char* why){if(!value)throw std::runtime_error(why);}
std::string quote(const std::string& s){std::string out="\"";for(unsigned char c:s){if(c=='\\'||c=='\"')out+='\\';if(c=='\n'){out+="\\n";continue;}if(c=='\r'){out+="\\r";continue;}out+=char(c);}return out+'\"';}
void configure(FieldStoryRuntime& s){
    s.setFieldTextLayout([](const std::string& str){int n=0;for(unsigned char c:str)if(c!='\n')n+=widths[c];return n;});
    s.scene.sentenceLayout=[&s,layout=s.scene.sentenceLayout](int id,int w){
        auto lines=layout(id,w);
        if(observe){messages.push_back({s.frame,s.mapId,0,id});std::cout<<"SENTENCE "<<s.frame<<" map "<<s.mapId<<" id "<<id<<'\n';}
        return lines;
    };
    s.scene.messageLayout=[&s,layout=s.scene.messageLayout](int bank,int id,int w){
        auto content=layout(bank,id,w);
        if(observe){messages.push_back({s.frame,s.mapId,bank,id});std::cout<<"MESSAGE "<<s.frame<<" map "<<s.mapId<<" bank "<<bank<<" id "<<id<<'\n';}
        return content;
    };
}
std::unique_ptr<FieldStoryRuntime> replay(const StoryCheckpoint& c,const std::filesystem::path& root,StoryCheckpoint* upgraded=nullptr){
    StoryReplay load(c,c.assets,c.layout,root,configure);while(!load.step()){}auto verified=load.checkpoint();auto s=load.take();check(storyStateFingerprint(*s)==verified.state,"complete checkpoint fingerprint");if(upgraded)*upgraded=verified;return s;
}
bool moving(const A& a){return a[A::action]>=0&&a[A::action]<9&&((1U<<a[A::action])&0x196U)&&a[A::elapsed]<a[A::duration];}
struct NavigationStop:std::runtime_error{using std::runtime_error::runtime_error;};
struct Route {
    std::filesystem::path root,out;
    StoryCheckpoint source,before,after;
    StoryJournal journal;
    std::unique_ptr<FieldStoryRuntime> s;
    unsigned attempts=0;
    bool boundary=false;
    std::string navigation;
    std::set<int> maps;
    std::set<std::pair<int,int>> automaticActors,movedActors;
    unsigned automaticTicks=0,movedTicks=0,flashActiveTicks=0,flashCompletions=0;
    std::vector<unsigned> flashStarts;
    Route(const std::filesystem::path& assets,const std::filesystem::path& checkpoint,const std::filesystem::path& metrics,const std::filesystem::path& output):root(assets),out(output),source(readStoryCheckpoint(checkpoint)){
        std::ifstream in(metrics);std::uint64_t layout;in>>layout;for(auto& w:widths)in>>w;check(bool(in)&&layout==source.layout,"original text metrics");check(storyAssetFingerprint(root)==source.assets,"complete original asset fingerprint");
        observe=false;const auto archived=source;s=replay(archived,root,&source);
        if(!archived.boundary.empty()&&source.boundary.empty()){
            check(source.journal.ticks+1==archived.journal.ticks,"Verified archived failure resumes only its successful prefix");
            auto altered=archived;altered.state^=1;bool rejects=false;
            try{auto wrong=replay(altered,root);}catch(const std::exception&){rejects=true;}
            check(rejects,"Tampered archived failure rejects before upgrade");
        }
        journal=source.journal;maps.insert(s->mapId);before=after=save();std::filesystem::create_directories(out);
    }
    StoryCheckpoint save()const{auto c=source;c.runtime=checkpointRuntime;c.savedAt=0;c.frame=s->frame;c.map=s->mapId;c.generation=s->mapGeneration;c.state=storyStateFingerprint(*s);c.journal=journal;c.boundary=s->retainedBoundary.value_or("");return c;}
    bool ready()const{return s->canOpenFieldMenu()&&!moving(s->actors->at(0))&&!s->scene.message.active()&&!s->scene.sentences.awaitingInput()&&!s->loop->awaitingKey();}
    void tick(unsigned keys=0,bool confirm=false){
        const int oldFlash=s->scene.fade.flashCount;const bool oldFlashOwned=s->scene.scriptFlashOwned;
        const int oldMap=s->mapId;std::array<A,64> oldActors;for(unsigned i=0;i<64;++i)oldActors[i]=s->actors->at(i);
        before=save();StoryInput input;input.keys=keys|(confirm?0x100000U:0U);input.confirm=confirm;journal.append(input);++attempts;
        try{check(!applyStoryInput(*s,input).service,"unowned field service");}catch(const Unsupported&){boundary=true;after=save();maps.insert(s->mapId);throw;}
        after=save();maps.insert(s->mapId);
        if(s->scene.scriptFlashOwned){
            flashActiveTicks+=s->scene.fade.flashCount>0;
            if(!oldFlashOwned||s->scene.fade.flashCount>oldFlash)flashStarts.push_back(s->frame);
            for(const auto& t:s->scene.nextFrameTriggers)flashCompletions+=t.type==13;
        }
        if(s->mapId==oldMap)for(unsigned i=0;i<64;++i){const auto& a=s->actors->at(i);const auto& old=oldActors[i];
            if(a[A::id]==-1||a[A::id]!=old[A::id]||a[A::state]!=2||old[A::state]!=2||(a[A::pattern]&~1)!=2||a.words==old.words)continue;
            automaticActors.emplace(s->mapId,a[A::id]);++automaticTicks;
            if(a[A::pixelX]!=old[A::pixelX]||a[A::pixelY]!=old[A::pixelY]){movedActors.emplace(s->mapId,a[A::id]);++movedTicks;}
        }
    }
    void settle(unsigned stable=1,bool fightEncounters=false){
        unsigned held=0;
        for(unsigned i=0;i<10000;++i){if(ready()){if(++held>=stable)return;}else held=0;
            if(fightEncounters&&s->battleGame.current==4){fight(3200);continue;}
            const bool input=s->scene.message.active()||s->scene.sentences.awaitingInput()||s->loop->awaitingKey();tick(0,input&&(attempts%8)==0);
        }
        throw NavigationStop("Field control did not return within the route budget");
    }
    FieldEventAt events(const std::vector<FieldCollisionActor>& actors){return [&,actors](FieldCell cell){return fieldAppearingEventAt(s->local,actors,cell,[&](const auto& e){return fieldEventAppears(e,s->banks);});};}
    std::vector<unsigned> path(int gx,int gy){
        const auto& player=s->actors->at(0);const int width=s->map.start.width,height=s->map.start.height;
        if(gx<0||gy<0||gx>=width||gy>=height)throw NavigationStop("Route goal outside current map");
        const int planeSize=width*height;
        const auto index=[&](FieldCell cell){return cell.layer*planeSize+cell.y*width+cell.x;};
        const int start=index({player[A::layer],player[A::x],player[A::y]});
        std::vector<int> previous(s->map.layers.size()*planeSize,-1),dirs(previous.size(),-1);
        std::queue<int> pending;previous.at(std::size_t(start))=start;pending.push(start);
        auto actors=s->actors->collision(s->map,s->chipAttributes);const auto at=events(actors);
        int goal=-1;
        while(!pending.empty()){
            const int from=pending.front();pending.pop();
            const int x=from%width,y=from%planeSize/width;
            if(x==gx && y==gy){goal=from;break;}
            actors[0].cell={from/planeSize,x,y};
            for(unsigned d=0;d<4;++d){
                const auto cell=fieldAdjacentCell(s->map,actors[0].cell,d);
                if(cell.x<0||cell.y<0||cell.x>=width||cell.y>=height)continue;
                if(fieldMovePass(s->map,s->chipAttributes,actors,0,0,d,at)!=FieldPass::open)continue;
                const int next=index(fieldWalkDestination(s->map,s->chipAttributes,actors[0].cell,d));
                if(previous[std::size_t(next)]>=0)continue;
                previous[std::size_t(next)]=from;dirs[std::size_t(next)]=int(d);pending.push(next);
            }
        }
        if(goal<0)throw NavigationStop("No currently collision-open route to goal");
        std::vector<unsigned> result;for(int n=goal;n!=start;n=previous[std::size_t(n)])result.push_back(unsigned(dirs[std::size_t(n)]));std::reverse(result.begin(),result.end());return result;
    }
    void go(int x,int y,bool fightEncounters=false){
        const int map=s->mapId;unsigned stalled=0;constexpr unsigned keys[]{0x20000,0x80000,0x10000,0x40000};
        for(unsigned i=0;i<800;++i){settle(1,fightEncounters);if(s->mapId!=map)return;const auto& p=s->actors->at(0);if(p[A::x]==x&&p[A::y]==y)return;
            const auto plan=path(x,y);check(!plan.empty(),"path direction");const int px=p[A::x],py=p[A::y],layer=p[A::layer];tick(keys[plan.front()]);settle(1,fightEncounters);
            if(s->mapId!=map)return;const auto& next=s->actors->at(0);stalled=next[A::x]==px&&next[A::y]==py&&next[A::layer]==layer?stalled+1:0;
            if(stalled>=8)throw NavigationStop("Native control did not advance along planned route");
        }
        throw NavigationStop("Route movement budget exhausted");
    }
    void talk(int id){
        settle();std::optional<std::size_t> slot=s->actors->find(id);if(!slot)throw NavigationStop("Requested actor is not present");
        const auto actor=s->actors->at(*slot);constexpr int dx[]{0,0,-1,1},dy[]{-1,1,0,0};std::size_t length=std::size_t(-1);int bestX=0,bestY=0;
        for(unsigned d=0;d<4;++d){const int x=actor[A::x]+dx[d],y=actor[A::y]+dy[d];try{const auto plan=path(x,y);if(plan.size()<length){length=plan.size();bestX=x;bestY=y;}}catch(const NavigationStop&) {}}
        if(length==std::size_t(-1))throw NavigationStop("No reachable tile beside actor");go(bestX,bestY);settle();
        const auto& target=s->actors->at(*slot);const auto& player=s->actors->at(0);int d=-1;
        for(unsigned j=0;j<4;++j)if(player[A::x]+dx[j]==target[A::x]&&player[A::y]+dy[j]==target[A::y])d=int(j);
        if(d<0)throw NavigationStop("Actor moved away before interaction");
        const auto snapshot=s->actors->collision(s->map,s->chipAttributes);if(fieldMovePass(s->map,s->chipAttributes,snapshot,0,0,unsigned(d),events(snapshot))==FieldPass::open)throw NavigationStop("Actor is nonblocking; choose a normal-input interaction position explicitly");
        constexpr unsigned keys[]{0x20000,0x80000,0x10000,0x40000};tick(keys[d]);settle();tick(0,true);tick();settle(16);
    }
    void fight(unsigned budget){
        check(s->battleGame.current==4,"Expected an active battle");
        const auto toward=[](const BattleMenuRows& rows,int value){
            const auto at=std::find(rows.values.begin(),rows.values.end(),value);
            if(at==rows.values.end())return 0U;
            const int wanted=int(at-rows.values.begin()),columns=std::max(1,rows.columns);
            if(rows.cursor/columns!=wanted/columns)return rows.cursor/columns<wanted/columns?0x80000U:0x20000U;
            if(rows.cursor%columns!=wanted%columns)return rows.cursor%columns<wanted%columns?0x40000U:0x10000U;
            return 0x100000U;
        };
        for(unsigned frame=0;frame<budget;++frame){
            if(ready())return;
            unsigned key=0;
            if(!(frame%2)){
                const auto v=s->battle.view();
                const auto owner=battleActorSlot(v.u64(0x6e20));
                if(owner&&v.u8(0x7c4c)){
                    const auto& rows=s->battleControls.rows.at(s->battle.actor(*owner).i32(0x478)+3);
                    const auto enemy=std::find_if(rows.values.begin(),rows.values.end(),[&](int slot){
                        return slot>=5&&slot<13&&s->battle.actor(slot).u8(0)&&!(s->battle.actor(slot).u32(0xb4)&0xc0U);
                    });
                    if(enemy!=rows.values.end())key=toward(rows,*enemy);
                }else if(owner&&v.u8(0x6e0d)&&v.i32(0x6e18)==1&&v.i32(0x6e30)<=0&&v.u8(0x6f85)){
                    key=toward(s->battleControls.rows[0],1);
                }else if(!owner||s->battleGame.current!=4)key=0x100000U;
            }
            tick(key,key==0x100000U);
        }
        throw NavigationStop("Field control did not return within the battle input budget");
    }
    void inspect(){
        const auto& p=s->actors->at(0);std::cout<<"STATE "<<s->frame<<" map "<<s->mapId<<" generation "<<s->mapGeneration<<" player "<<p[A::x]<<','<<p[A::y]<<" layer "<<p[A::layer]<<" flags "<<p[A::flags]<<" ready "<<ready()<<'\n';
        std::cout<<"FLASH owned "<<s->scene.scriptFlashOwned<<" count "<<s->scene.fade.flashCount<<" color "<<s->scene.fade.flashColor<<" waiters "<<s->loop->flashWaitingRoots().size()<<'\n';
        std::cout<<"MAP_DRAW overhead "<<s->map.overhead<<" script "<<s->map.scriptOverheadChanged<<" flags "<<s->map.scriptFlags<<'\n';
        const auto& choice=s->scene.yesNo;
        if(s->scene.money)std::cout<<"WALLET "<<s->scene.money->wallets.at(s->scene.money->side)<<'\n';
        if(s->fieldShopOpen()){
            const auto& shop=*s->fieldShop;
            std::cout<<"SHOP "<<shop.definition.title<<" phase "<<int(shop.phase)<<" cursor "<<shop.cursor
                <<" quantity "<<shop.quantity<<" total "<<shop.total<<" notice "<<shop.notice<<'\n';
            for(int id:shop.rows)std::cout<<"OFFER "<<id<<" count "<<s->banks.inventory->counts.at(s->banks.inventory->activeBag).at(id)
                <<" price "<<(shop.definition.magic&&!shop.selling()?s->battlePersistent.magic.at(id).view().i32(0x14):
                    shop.selling()?fieldShopSellPrice(s->battlePersistent.items.at(id).view()):s->battlePersistent.items.at(id).view().i32(0x14))<<'\n';
        }
        if(choice.active||choice.result>=0)std::cout<<"YES_NO "<<choice.active<<" cursor "<<choice.cursor<<" cancel "<<choice.allowCancel<<" result "<<choice.result<<'\n';
        std::cout<<"CONTROL battle "<<s->battleGame.current<<" field_menu "<<s->fieldMenu.active()<<" message "<<s->scene.message.active()<<" key_wait "<<s->loop->awaitingKey()<<" name "<<s->scene.nameInput.active<<" help "<<s->scene.helpInput.active<<" fade "<<s->scene.fade.state<<" system5 "<<s->banks.system5.value_or(-99)<<" sync "<<s->loop->synchronousActive()<<" mode "<<s->scene.eventMode->current<<" next "<<s->scene.eventMode->next<<" action "<<p[A::action]<<" elapsed "<<p[A::elapsed]<<" duration "<<p[A::duration]<<'\n';
        if(s->battleGame.current==4)for(unsigned slot=0;slot<13;++slot){
            const auto a=s->battle.actor(slot);
            if(a.u8(0))std::cout<<"BATTLER "<<slot<<" HP "<<a.i32(0x30)<<" MP "<<a.i32(0x38)
                <<" status "<<a.u32(0xb4)<<" action "<<a.i32(0x508)<<" spell "<<a.i32(0x46c)<<'\n';
        }
        for(unsigned i=0;i<64;++i){const auto& a=s->actors->at(i);if(a[A::id]==-1)continue;std::cout<<"ACTOR "<<i<<" id "<<a[A::id]<<" cell "<<a[A::x]<<','<<a[A::y]<<" layer "<<a[A::layer]<<" state "<<a[A::state]<<" pattern "<<a[A::pattern]<<" flags "<<a[A::flags]<<" event_active "<<s->loop->eventActive(a[A::id])<<'\n';}
        for(const auto& e:s->local)std::cout<<"EVENT "<<e.id()<<" type "<<unsigned(e.header[7])<<" boot "<<unsigned(e.header[8])<<" rect "<<unsigned(e.header[2])<<','<<unsigned(e.header[3])<<'+'<<unsigned(e.header[4])<<','<<unsigned(e.header[5])<<" appears "<<fieldEventAppears(e,s->banks)<<'\n';
        for(std::size_t i=s->loop->trace().size()>12?s->loop->trace().size()-12:0;i<s->loop->trace().size();++i){const auto& l=s->loop->trace()[i];std::cout<<"TRACE event "<<l.event<<" block "<<l.block<<" source "<<l.sourceOffset<<'\n';}
    }
    void finish(){
        observe=false;writeStoryCheckpoint(out/"route-before.ffs",before);writeStoryCheckpoint(out/"route-next.ffs",after);
        auto sourceReplay=replay(source,root),beforeReplay=replay(before,root),afterReplay=replay(after,root);
        auto altered=after;altered.state^=1;bool rejects=false;try{auto wrong=replay(altered,root);}catch(const std::exception&){rejects=true;}check(rejects,"altered final fingerprint must reject");
        std::ofstream json(out/"route.json");const auto& p=s->actors->at(0);
        json<<"{\"runtime\":"<<quote(checkpointRuntime)<<",\"source_frame\":"<<source.frame<<",\"before_frame\":"<<before.frame<<",\"frame\":"<<after.frame<<",\"map\":"<<after.map<<",\"generation\":"<<after.generation<<",\"player_x\":"<<p[A::x]<<",\"player_y\":"<<p[A::y]<<",\"attempted_inputs\":"<<attempts<<",\"field_control_restored\":"<<(ready()?"true":"false")<<",\"retained_boundary\":"<<(boundary?"true":"false")<<",\"reason\":"<<quote(after.boundary)<<",\"navigation_stop\":"<<quote(navigation)<<",\"source_before_final_replayed\":true,\"tamper_rejected\":true,\"compatibility_profile_markers\":"<<std::count_if(journal.inputs.begin(),journal.inputs.end(),[](const StoryInput& a){return int(a.kind)==12;})<<",\"state_injection\":false,\"player_save_writes\":false,\"flash_starts\":"<<flashStarts.size()<<",\"flash_active_ticks\":"<<flashActiveTicks<<",\"flash_completion_triggers\":"<<flashCompletions<<",\"automatic_actor_ticks\":"<<automaticTicks<<",\"automatic_actor_pixel_ticks\":"<<movedTicks<<",\"automatic_actors\":[";bool comma=false;for(const auto& id:automaticActors){if(comma)json<<',';comma=true;json<<'['<<id.first<<','<<id.second<<']';}json<<"],\"moved_automatic_actors\":[";comma=false;for(const auto& id:movedActors){if(comma)json<<',';comma=true;json<<'['<<id.first<<','<<id.second<<']';}json<<"],\"maps_observed\":[";comma=false;for(int map:maps){if(comma)json<<',';comma=true;json<<map;}json<<"],\"messages_observed\":[";comma=false;for(const auto& m:messages){if(comma)json<<',';comma=true;json<<"{\"frame\":"<<m.frame<<",\"map\":"<<m.map<<",\"bank\":"<<m.bank<<",\"id\":"<<m.id<<'}';}json<<"]}\n";check(bool(json),"route metadata");inspect();
    }
};
void census(const std::filesystem::path& root,const std::filesystem::path& output,bool exercise=false,bool flash=false,const std::filesystem::path& fixture={},bool frequency=false){
    std::map<std::array<int,3>,int> frequencyModels;unsigned propertyPass=0,propertyContexts=0,propertyPassContexts=0,propertyFailed=0,frequencyOccurrences=0;
    std::map<std::string,unsigned> fullOutcomes;
    const auto constants=frequency?Bytes::load(root/"field_constant.dat"):Bytes{};Bytes actorTypes;
    if(frequency){
        std::ifstream in(fixture);std::string line;std::getline(in,line);check(line=="SERAPH_ACTOR_FREQUENCY_ARM_V1","Frequency census fixture");
        while(std::getline(in,line)){std::istringstream row(line);char kind;row>>kind;if(kind!='V')continue;int old,base,cmd,value;row>>old>>base>>cmd>>value;check(bool(row),"Original scalar row");frequencyModels[{old,base,cmd}]=value;}
        check(frequencyModels.size()==125&&constants.u8(0x3f)==0&&constants.u8(0x40)==5,"Reviewed retail frequency domain");
        const auto boot=Bytes::load(root/"boot_data.dat");const auto begin=boot.le32(0x38),end=boot.le32(0x3c);boot.require(begin,end-begin);actorTypes.data.assign(boot.data.begin()+begin,boot.data.begin()+end);
    }
    std::map<std::array<int,3>,std::pair<int,std::uint64_t>> flashModels;
    if(flash){std::ifstream in(fixture);std::string line;std::getline(in,line);check(line=="SERAPH_FIELD_FLASH_MODEL_V1","Flash census fixture");while(std::getline(in,line)){std::istringstream row(line);char kind;row>>kind;if(kind!='L')continue;int operand,fade,capacity,ticks;std::uint64_t hash;row>>operand>>fade>>capacity>>ticks>>hash;check(bool(row),"Complete model digest");flashModels[{operand,fade,capacity}]={ticks,hash};}check(flashModels.size()==2304,"Complete signed-duration model matrix");}
    unsigned nonpositive=0,alphaQueues=0;std::map<unsigned,unsigned> alphaCommands;std::set<std::pair<int,int>> alphaMaps;std::map<unsigned,unsigned> opcodeSites;std::map<unsigned,std::set<std::pair<int,int>>> opcodeMaps;
    const auto digest=[](std::uint64_t& h,std::uint32_t n){for(int i=0;i<4;++i){h=(h^(n&255))*1099511628211ULL;n>>=8;}};

    unsigned passed=0,contexts=0,backgroundColorSites=0;std::set<std::pair<int,int>> backgroundColorMaps;
    unsigned maps=0,commands=0,skip=0,reset=0;std::set<std::pair<int,int>> affectedMaps;
    std::ofstream json(output);json<<"{\"scope\":\"Static retail command sites across all indexed chapter/map records; affected sites are not guaranteed unlocks\",\"sites\":[";bool comma=false;
    for(int chapter=0;chapter<=15;++chapter){const auto indexPath=root/("mpkh"+std::to_string(chapter)+".dat");if(!std::filesystem::exists(indexPath))continue;std::map<unsigned,Bytes> packs;
        for(const auto& entry:mapPackIndex(Bytes::load(indexPath))){++maps;if(!packs.count(entry.pack))packs[entry.pack]=Bytes::load(root/("mpk"+std::to_string(chapter)+"_"+std::to_string(entry.pack)+".dat"));
            const auto events=fieldEvents(mapPackChunk(packs.at(entry.pack),entry));
            for(const auto& event:events)for(std::size_t i=0;i<event.commands.size();++i){++commands;const auto& command=event.commands[i];
                if(flash&&!command.bytes.empty()){
                    ++opcodeSites[command.bytes[0]];opcodeMaps[command.bytes[0]].emplace(chapter,entry.mapId);
                    if(command.bytes[0]==0x68){const Bytes packet{command.bytes};packet.require(0,5);const auto count=packet.u8(4);packet.require(5,count);bool alpha=false;
                        for(unsigned j=0;j<count;++j){const auto code=packet.u8(5+j);if(code>=0x20&&code<=0x24){++alphaCommands[code];alpha=true;}}
                        if(alpha){++alphaQueues;alphaMaps.emplace(chapter,entry.mapId);}
                    }
                }
                if(frequency){
                    if(command.bytes.empty()||command.bytes[0]!=0x68)continue;
                    const Bytes packet{command.bytes};packet.require(0,5);const auto count=packet.u8(4);packet.require(5,count);
                    std::vector<int> all,properties;for(unsigned j=0;j<count;++j){const int code=packet.u8(5+j);all.push_back(code);if(code>=0x20&&code<=0x24)properties.push_back(code);}
                    if(properties.empty())continue;frequencyOccurrences+=unsigned(properties.size());affectedMaps.emplace(chapter,entry.mapId);
                    const auto run=[&](bool full,int old,int base){
                        FieldResources resources([](const auto&,int,int)->FieldImage{throw Unsupported("Projection unexpectedly requested images");});FieldActors actors(constants,resources,{});FieldTileMap map;map.start.width=map.start.height=64;map.layers.resize(1);map.layers[0].enabled=true;map.layers[0].tiles.assign(4096,0);std::array<std::vector<FieldChip>,2> chips;chips[0]={{15,0}};
                        auto& a=actors.at(1);a[A::id]=8;a[A::slot]=1;a[A::image]=0;a[A::layer]=0;a[A::x]=a[A::y]=32;a[A::pixelX]=a[A::pixelY]=1040;a[A::z]=0;a[A::flags]=0x4c02;a[A::state]=2;a[A::action]=0;a[A::speed]=a[A::baseSpeed]=a[A::normalSpeed]=3;a[A::frequency]=old;a[A::baseFrequency]=base;a[A::look]=a[A::previousLook]=a[A::facing]=0;a[A::alpha]=constants.u8(0x59);a[A::animeType]=0;a[A::idleAnime]=1;a[A::origin]=0x2020;
                        const int alpha=a[A::alpha];FieldActorAnimationState clock{2,7.25f,1.5f,true};unsigned draws=0;
                        FieldActorCommands owner{actors,constants,actorTypes,map,chips,[&](std::size_t)->FieldActorAnimationState&{return clock;},[](FieldCell)->std::optional<FieldContactEvent>{return {};},[&](int){++draws;return 0;}};
                        owner.start(8,event.id(),full?packet.u8(2):old,full?unsigned((packet.u8(3)&3)<<12):0,full?all:properties);
                        if(!full){int expected=old;for(int code:properties)expected=frequencyModels.at({expected,base,code});check(a[A::frequency]==expected&&a[A::alpha]==alpha&&a[A::commandIndex]==int(properties.size())&&a[A::commandCount]==int(properties.size())&&a[A::eventOwner]==event.id()&&draws==0,"Retail property subsequence differs from original scalar chain");return std::string{};}
                        for(unsigned tick=0;tick<4096;++tick){if(a[A::state]!=4)return std::string{};owner.tick(1);}return std::string("Projection tick budget exceeded");
                    };
                    std::string propertyReason;for(int old:{0,4})for(int base=0;base<5;++base){++propertyContexts;try{run(false,old,base);++propertyPassContexts;}catch(const std::exception& e){propertyReason=e.what();}}
                    propertyPass+=propertyReason.empty();propertyFailed+=!propertyReason.empty();
                    std::string fullReason;try{fullReason=run(true,0,0);}catch(const std::exception& e){fullReason=e.what();}
                    const std::string status=fullReason.empty()?"completed-prescribed-queue":fullReason=="Projection tick budget exceeded"?"bounded-projection":"implementation-or-projection-boundary";++fullOutcomes[status];
                    if(comma)json<<',';comma=true;json<<"{\"chapter\":"<<chapter<<",\"map\":"<<entry.mapId<<",\"event\":"<<event.id()<<",\"block\":"<<i<<",\"payload_offset\":"<<command.sourceOffset<<",\"frequency_occurrences\":"<<properties.size()<<",\"property_pass\":"<<(propertyReason.empty()?"true":"false")<<",\"property_reason\":"<<quote(propertyReason)<<",\"full_projection_status\":"<<quote(status)<<",\"full_projection_reason\":"<<quote(fullReason)<<'}';continue;
                }
                if(exercise&&!command.bytes.empty()&&command.bytes[0]==0x2b){++backgroundColorSites;backgroundColorMaps.emplace(chapter,entry.mapId);}
                if(command.bytes.empty()||(flash?command.bytes[0]!=0x2b:(command.bytes[0]!=0x30&&command.bytes[0]!=0x31)))continue;
                if(flash){
                    const int operand=command.bytes.at(4);nonpositive+=operand==0||operand>=128;
                    for(int fade:{0,1,2})for(int capacity:{0,31,32}){
                        FieldEvent e{};e.header[1]=event.header[1];e.commands={command};FieldMachine vm({e},e.id());FieldBanks banks(0);FieldFade f;
                        if(fade)f.set(fade==1?1:0,0,fade==1?0x112233ff:0x223344ff,1);
                        check(vm.step(banks)==FieldOutcome::service,"Retail flash decode");vm.applyFlashService(f);
                        const auto& bytes=command.bytes;const auto expectedColor=(unsigned(bytes[1])<<24)|(unsigned(bytes[2])<<16)|(unsigned(bytes[3])<<8)|255U;
                        check(f.flashColor==expectedColor&&f.flashCount==(operand<128?operand:operand-256)*2&&vm.flashWaiting()&&vm.location().block==1,"Retail setup/wait");
                        const auto [ticks,expected]=flashModels.at({operand,fade,capacity});std::uint64_t h=14695981039346656037ULL;unsigned prints=0;
                        std::vector<FieldTrigger> queue(std::size_t(capacity),{6,7});bool waiting=true;
                        for(int tick=0;tick<ticks;++tick){if(tick){waiting=vm.tickWait(nullptr,&queue);queue.assign(std::size_t(capacity),{6,7});}f.advance(queue,&prints);
                            digest(h,unsigned(waiting));for(auto w:{unsigned(f.state),unsigned(f.nextState),unsigned(f.mode),unsigned(f.type),f.color,unsigned(f.progress),unsigned(f.duration),f.flashColor?0x6789abffU:0U,unsigned(f.flashCount)})digest(h,w);
                            digest(h,unsigned(queue.size()));for(const auto& t:queue){digest(h,unsigned(t.type));digest(h,unsigned(t.parameter));}digest(h,prints);
                        }
                        check(h==expected,"Retail flash coupled trace differs from immutable model family");++contexts;
                    }++passed;
                }else if(exercise){
                    for(int mode:{0,2,3})for(bool oldSkip:{false,true}){
                        FieldEvent e{};e.header[1]=event.header[1];e.commands={command};FieldBanks banks(0);
                        FieldMachine vm({e},e.id());Bytes constants{std::vector<std::uint8_t>(256)};FieldSceneServices scene(constants);
                        bool skipMode=oldSkip,shown=true;scene.message.words[FieldMessage::mode]=mode;scene.message.words[FieldMessage::next]=mode;
                        auto expected=scene.message.words;if(command.bytes[0]==0x31)expected[FieldMessage::next]=0;
                        scene.dialogueControl=[&](unsigned code,int operand){if(code==0x30)fieldSetMessageSkipMode(skipMode,unsigned(operand));else fieldResetMessageMode(skipMode,shown,scene.message);};
                        check(vm.step(banks)==FieldOutcome::service&&scene.apply(*vm.service()),"Retail control owner");vm.completeService();
                        check(vm.location().block==1&&scene.message.words==expected&&scene.nextFrameTriggers.empty(),"Retail exact stores/deferred lifecycle");
                        check(skipMode==(command.bytes[0]==0x30?command.bytes.at(1)!=0:false)&&shown==(command.bytes[0]==0x30),"Retail control flags");++contexts;
                    }++passed;
                }
                const auto opcode=command.bytes[0];skip+=opcode==0x30;reset+=opcode==0x31;affectedMaps.emplace(chapter,entry.mapId);if(comma)json<<',';comma=true;
                json<<"{\"chapter\":"<<chapter<<",\"map\":"<<entry.mapId<<",\"event\":"<<event.id()<<",\"block\":"<<i<<",\"payload_offset\":"<<command.sourceOffset<<",\"opcode\":"<<unsigned(opcode)<<'}';
            }
        }
    }
    json<<']';
    if(frequency){json<<",\"runtime\":"<<quote(checkpointRuntime)<<",\"scope_result\":\"ISOLATED_FREQUENCY_SUBSEQUENCES_AND_PRESCRIBED_FULL_QUEUES\",\"property_pass_sites\":"<<propertyPass<<",\"property_failed_sites\":"<<propertyFailed<<",\"property_contexts\":"<<propertyContexts<<",\"property_pass_contexts\":"<<propertyPassContexts<<",\"frequency_occurrences\":"<<frequencyOccurrences<<",\"full_projection_outcomes\":{";bool comma=false;for(const auto& [key,n]:fullOutcomes){if(comma)json<<',';comma=true;json<<quote(key)<<':'<<n;}json<<"},\"full_projection_policy\":\"One literal queue on a prescribed64x64 flat noncollidable actor; not an actual-map admission. Targets remapped to a synthetic actor; actual command bytes, frequency argument and flags retained.\"";}
    if(flash){json<<",\"retail_opcode_counts\":[";bool comma=false;for(const auto& [opcode,count]:opcodeSites){if(comma)json<<',';comma=true;json<<"{\"opcode\":"<<opcode<<",\"sites\":"<<count<<",\"indexed_map_records\":"<<opcodeMaps.at(opcode).size()<<'}';}json<<']';}
    if(flash){json<<",\"next_actor_alpha_family\":{\"queue_sites\":"<<alphaQueues<<",\"indexed_map_records\":"<<alphaMaps.size()<<",\"command_occurrences\":[";bool comma=false;for(const auto& [code,count]:alphaCommands){if(comma)json<<',';comma=true;json<<"{\"command\":"<<code<<",\"count\":"<<count<<'}';}json<<"]}";}
    if(flash)json<<",\"scope_result\":\"PASS_MODEL_COUPLED_FLASH_OWNER\",\"owner_pass_sites\":"<<passed<<",\"owner_contexts\":"<<contexts<<",\"nonpositive_duration_sites\":"<<nonpositive;
    else if(exercise&&!frequency)json<<",\"scope_result\":\"PASS_ISOLATED_CONTROL_OWNER\",\"owner_pass_sites\":"<<passed<<",\"owner_contexts\":"<<contexts<<",\"background_color_0x2b_sites\":"<<backgroundColorSites<<",\"background_color_affected_map_records\":"<<backgroundColorMaps.size();
    json<<",\"map_records\":"<<maps<<",\"command_sites_scanned\":"<<commands<<",\"skip_mode_0x30_sites\":"<<skip<<",\"dialog_reset_0x31_sites\":"<<reset<<",\"affected_map_records\":"<<affectedMaps.size()<<"}\n";check(bool(json),"census output");if(frequency)std::cout<<"Frequency owner: "<<propertyPass<<" subsequences / "<<propertyContexts<<" contexts across "<<affectedMaps.size()<<" map records\n";else if(flash)std::cout<<"Flash owner: "<<passed<<" sites / "<<contexts<<" contexts across "<<affectedMaps.size()<<" map records\n";else std::cout<<"Dialog controls: "<<skip<<" skip-mode / "<<reset<<" reset sites across "<<affectedMaps.size()<<" map records\n";
}
// An ordinary world-map encounter verifies that a saved Row edit reaches the
// existing battle initializer. Stop before any battle commands are issued.
void rowBattleProof(Route& r){
    auto& s=*r.s;check(r.ready()&&s.mapId==1&&s.formationMenusAdopted,"Expected a returned world-map Row checkpoint");
    const auto ids=s.scene.partyMembers->ids();const std::array<int,8> expected{7,-1,1,0,6,-1,-1,-1};check(ids==expected,"Expected reordered party with a retained active gap");
    std::array<int,5> rows{};for(unsigned k=0;k<5;++k)rows[k]=ids[k]<0?-1:s.battlePersistent.members.at(ids[k]).view().i32(0x134);
    const auto& player=s.actors->at(0);const FieldCell home{player[A::layer],player[A::x],player[A::y]};
    const auto actors=s.actors->collision(s.map,s.chipAttributes);const auto events=r.events(actors);
    constexpr int dx[]{0,0,-1,1},dy[]{-1,1,0,0};constexpr unsigned keys[]{0x20000,0x80000,0x10000,0x40000};
    int direction=-1;FieldCell away;
    for(unsigned d=0;d<4;++d){const FieldCell to{home.layer,home.x+dx[d],home.y+dy[d]};if(events(home)||events(to))continue;
        auto back=actors;back[0].cell=to;
        if(fieldMovePass(s.map,s.chipAttributes,actors,0,0,d,events)==FieldPass::open&&fieldMovePass(s.map,s.chipAttributes,back,0,0,d^1U,events)==FieldPass::open){direction=int(d);away=to;break;}}
    check(direction>=0,"No safe pair of ordinary world-map walking cells");
    const auto tick=[&](unsigned key=0){StoryInput a;a.keys=key;r.journal.append(a);check(!applyStoryInput(s,a).service,"Unexpected route service");};
    unsigned steps=0;
    for(unsigned i=0;i<2400&&s.battleGame.current!=4;++i){check(s.mapId==1,"Formation proof left the world map");
        if(r.ready()){const bool atHome=player[A::x]==home.x&&player[A::y]==home.y;check(atHome||(player[A::x]==away.x&&player[A::y]==away.y),"Formation proof left its walking cells");
            tick(keys[unsigned(atHome?direction:direction^1)]);++steps;
        }else tick();}
    check(s.battleGame.current==4,"Ordinary walking did not roll an encounter");
    for(unsigned i=0;i<64&&!s.battleInit.partyCompleted;++i)tick();
    check(s.battleInit.partyCompleted,"Battle did not initialize the actual party");
    for(unsigned k=0;k<5;++k){const auto a=s.battle.actor(k);const auto& o=s.battleInit.object(k);
        if(ids[k]<0)check(!a.u8(0)&&!o,"Empty formation position was compacted in battle");
        else check(a.u8(0)&&o&&o->memberId==ids[k]&&a.u64(8)==std::uint64_t(ids[k])+1&&a.i32(0xa0)==rows[k],"Battle slot did not consume its member/row");}
    const auto cp=r.save();writeStoryCheckpoint(r.out/"row-battle.ffs",cp);auto again=replay(cp,r.root);check(storyStateFingerprint(*again)==cp.state,"Formation battle handoff replay");
    std::ofstream out(r.out/"row-battle.json");out<<"{\"frame\":"<<s.frame<<",\"map\":"<<s.mapId<<",\"generation\":"<<s.mapGeneration
        <<",\"formation\":"<<s.battle.view().i32(0x7dc4)<<",\"walk_inputs\":"<<steps<<",\"members\":[";
    for(unsigned k=0;k<5;++k){if(k)out<<',';out<<ids[k];}out<<"],\"rows\":[";for(unsigned k=0;k<5;++k){if(k)out<<',';out<<rows[k];}
    out<<"],\"replay_verified\":true,\"state_injection\":false,\"player_save_writes\":false}\n";
    check(bool(out),"Formation battle report write");std::cout<<"Row battle handoff: five positions and rows verified after "<<steps<<" walk inputs\n";
}
}
int main(int argc,char** argv){try{
    if(argc==6&&std::string(argv[1])=="row-battle"){Route r(argv[2],argv[3],argv[4],argv[5]);rowBattleProof(r);return 0;}
    if(argc==5&&std::string(argv[1])=="frequency-census"){census(argv[2],argv[3],true,false,argv[4],true);return 0;}
    if(argc==5&&std::string(argv[1])=="flash-census"){census(argv[2],argv[3],true,true,argv[4]);return 0;}
    if(argc==4&&(std::string(argv[1])=="census"||std::string(argv[1])=="census-owners")){census(argv[2],argv[3],std::string(argv[1])=="census-owners");return 0;}
    check(argc==7,"Expected inspect/run assets/checkpoint/metrics/route-file/output");Route r(argv[2],argv[3],argv[4],argv[6]);if(std::string(argv[1])=="inspect"){r.inspect();return 0;}
    const bool strict=std::string(argv[1])=="strict-run";
    check(strict||std::string(argv[1])=="run","route mode");std::ifstream file(argv[5]);check(bool(file),"route input file");observe=true;std::string line;
    try{while(std::getline(file,line)){std::istringstream row(line);std::string command;row>>command;if(command.empty()||command[0]=='#')continue;std::cout<<"ROUTE "<<line<<'\n';
        if(command=="map"){int id;row>>id;if(r.s->mapId!=id)throw NavigationStop("Route expected another map");}
        else if(command=="go"||command=="go-fight"){int x,y;row>>x>>y;check(bool(row),"Route destination");r.go(x,y,command=="go-fight");}
        else if(command=="talk"){int id;row>>id;r.talk(id);}
        else if(command=="step"){unsigned d;row>>d;check(d<4,"cardinal route step");constexpr unsigned keys[]{0x20000,0x80000,0x10000,0x40000};r.settle();r.tick(keys[d]);r.settle();}
        else if(command=="confirm"){r.tick(0,true);r.tick();r.settle(16);}
        else if(command=="wait"){unsigned count;row>>count;for(unsigned i=0;i<count;++i)r.tick();}
        else if(command=="input"){unsigned keys;int confirm;row>>keys>>confirm;check(confirm==0||confirm==1,"Boolean confirmation input");r.tick(keys,confirm!=0);}
        else if(command=="party"){
            std::array<int,8> expected{};
            for(auto& id:expected)row>>id;
            check(bool(row)&&r.ready()&&r.s->scene.partyMembers->ids()==expected,"Expected controllable party order");
            std::cout<<"PARTY";for(int id:expected)std::cout<<' '<<id;std::cout<<'\n';
        }else if(command=="flag"){
            int bank,id,value;row>>bank>>id>>value;
            check(bool(row)&&(value==0||value==1)&&r.s->banks.flag(bank,id)==(value!=0),"Expected story flag");
            std::cout<<"FLAG "<<bank<<' '<<id<<' '<<value<<'\n';
        }
        else if(command=="stock"){
            int id,expected;row>>id>>expected;
            check(bool(row)&&r.s->banks.inventory->stock(id)==expected,"Expected persistent item count");
            std::cout<<"STOCK "<<id<<' '<<expected<<'\n';
        }
        else if(command=="wallet"){
            int expected;row>>expected;
            check(bool(row)&&r.s->scene.money&&r.s->scene.money->wallets.at(r.s->scene.money->side)==expected,"Expected active wallet");
        }
        else if(command=="shop"){
            int title,phase,item,quantity,total;row>>title>>phase>>item>>quantity>>total;
            check(bool(row)&&r.s->fieldShopOpen(),"Expected an open shop");
            const auto& shop=*r.s->fieldShop;
            check(shop.definition.title==title&&int(shop.phase)==phase&&!shop.rows.empty()&&
                shop.rows.at(shop.cursor)==item&&shop.quantity==quantity&&shop.total==total,"Expected shop quote or selection");
        }
        else if(command=="shop-select"){
            int item;row>>item;check(bool(row)&&r.s->fieldShopOpen(),"Expected an open shop");
            const auto& shop=*r.s->fieldShop;
            check(shop.phase==FieldShop::Phase::buy||shop.phase==FieldShop::Phase::sell,"Expected a shop list");
            const auto at=std::find(shop.rows.begin(),shop.rows.end(),item);
            check(at!=shop.rows.end(),"Item must be present in the live shop list");
            const int destination=int(at-shop.rows.begin());
            while(shop.cursor!=destination) {
                const int old=shop.cursor;const bool forward=old<destination;
                r.tick();r.tick(shop.selling()?(forward?0x40000:0x10000):(forward?0x80000:0x20000));
                check(shop.cursor!=old,"Ordinary keys did not move the shop selection");
            }
        }
        else if(command=="attached-effects"){
            int count;row>>count;
            const auto& records=r.s->scene.effects->records;
            const auto attached=[](const EffectRecord& e){return e.state&&(e.sourceCharacter>=0||e.targetCharacter>=0);};
            check(bool(row)&&std::count_if(records.begin(),records.end(),attached)==count,"Expected live field attachments");
        }
        else if(command=="tile"){
            unsigned layer,x,y,tile;row>>layer>>x>>y>>tile;
            const auto& map=r.s->map;
            check(bool(row)&&x<unsigned(map.start.width)&&y<unsigned(map.start.height)&&layer<map.layers.size(),"Tile assertion outside live map");
            const auto& plane=map.layers[layer];
            check(plane.enabled&&plane.tiles.at(y*unsigned(map.start.width)+x)==tile,"Expected live tile ID");
        }
        else if(command=="healed"){
            const auto& party=r.s->scene.partyMembers;
            check(bool(party),"Expected live party");
            bool found=false;
            for(unsigned slot=0;slot<party->ids().size();++slot) {
                const auto* member=party->member(slot);if(!member)continue;
                const auto v=member->view();found=true;
                check(v.i32(0x118)==std::min(9999,v.i32(0x1f0))&&v.i32(0x11c)==std::min(999,v.i32(0x1f4)),
                    "Expected full party HP and MP");
            }
            check(found,"Expected at least one healed party member");
        }
        else if(command=="yes-no"){
            int cursor,cancel;row>>cursor>>cancel;const auto& box=r.s->scene.yesNo;
            check(bool(row)&&box.active&&box.cursor==cursor&&int(box.allowCancel)==cancel,"Expected active yes/no prompt");
        }
        else if(command=="system-message"){
            int id,item;row>>id>>item;const auto& box=r.s->scene.message;
            check(bool(row)&&!messages.empty()&&messages.back().bank==1&&messages.back().id==id&&
                box.active()&&box.speaker.empty()&&!box.lines.empty(),"Expected active system message with no speaker");
            const auto catalog=battleLocalizedSection(Bytes::load(r.root/"system_message.msd"),0x1c,2,1);
            std::string wrapped;for(const auto& line:box.lines)wrapped+=line;
            check(wrapped.find(catalog.at(item).front())!=std::string::npos,"Expected localized item name in system message");
            std::cout<<"SYSTEM_MESSAGE "<<id<<" item "<<item<<'\n';
        }
        else if(command=="settle")r.settle(16);
        else if(command=="fight"){unsigned budget;row>>budget;check(bool(row)&&budget>0,"Battle input budget");r.fight(budget);}
        else if(command=="inspect")r.inspect();else throw std::runtime_error("Unknown route instruction");check(bool(row),"truncated route instruction");
    }}catch(const Unsupported& e){if(strict)throw;if(!r.boundary)r.navigation=std::string("Planning boundary: ")+e.what();std::cout<<"STOP "<<e.what()<<'\n';}
    catch(const NavigationStop& e){if(strict)throw;r.navigation=e.what();std::cout<<"NAVIGATION "<<e.what()<<'\n';}
    r.finish();return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
