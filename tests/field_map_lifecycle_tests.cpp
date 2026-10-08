#include "field_story.h"
#include <algorithm>
#include <fstream>
#include <iostream>
#include <sstream>
#include <iomanip>
using namespace seraph;
namespace {
using A=FieldActor;
void require(bool ok,const char* message) {if(!ok) throw std::runtime_error(message);}
Bytes bytes(const std::string& line) {Bytes b;std::istringstream in(line);int value;while(in>>value) b.data.push_back(std::uint8_t(value));return b;}
void player(const std::string& line,const Bytes& c,const Bytes& types) {
    std::istringstream in(line);int layer,x,y,dir;in>>layer>>x>>y>>dir;
    FieldActor a;for(auto& w:a.words) in>>w;
    std::array<int,50> expected;for(auto& w:expected) in>>w;
    int sequence;float phase,rate;in>>sequence>>phase>>rate;require(bool(in),"truncated InitPlayer fixture");
    FieldResources r([](const std::string&,int,int)->FieldImage {throw std::runtime_error("InitPlayer unexpectedly loads an image");});
    FieldActorAnimationState clock;FieldActorServices s;
    s.command=[&](FieldActor& actor,int command){fieldActorKeyboardCommand(actor,clock,command,c,types);};
    FieldActors actors(c,r,s);actors.at(0)=a;actors.initializePlayer(c,layer,x,y,dir);
    require(actors.at(0).words==expected,"InitPlayer original full actor mismatch");
    require(clock.sequence==sequence && clock.phase==phase && clock.rate==rate,"InitPlayer original controller scalar mismatch");
}
void resourceOwnership() {
    int decoded=0;FieldResources r([&](const std::string& prefix,int,int) {
        require(prefix=="feimg","resource image family");++decoded;return FieldImage{{1,1,{1,2,3,255}},{},{},{}};
    });
    require(r.loadResourceImage(7,0)==0 && r.loadResourceImage(7,0)==0 && decoded==1,"resource reference sharing");
    require(r.resourceImages()[0].owners==2,"resource reference count");
    r.palette.controllers.loadImage(110,true,17);r.palette.controllers.setChange(110,2,{1,2,3,255},12,1,true);
    r.disposeResourceImages();require(!r.resourceImages()[0].asset && r.resourceImages()[0].owners==0 && r.resourceImages()[0].image==7,"resource key retention and disposal");
    require(!r.palette.controllers.texture(111).valid && r.palette.controllers.texture(110).references==17 && r.palette.controllers.controller(110).duration==12,"resource disposal scope");
    require(r.loadResourceImage(7,0)==0 && decoded==2,"resource reuse after disposal must decode");
    for(int i=1;i<16;++i) require(r.loadResourceImage(i+20,0)==i,"resource slot order");
    require(r.loadResourceImage(99,0)==-1 && decoded==17,"resource exhaustion must not load");
}
void effectOwnership() {
    auto data=std::make_shared<EffectData>();data->duration=10;
    FieldEffects fx([&](int,int){return data;},[](int,int){return std::vector<std::array<int,2>>{};},4,3,5);
    FieldEffectCommand c;c.sourceMode=c.targetMode=2;c.flags=0x3000;
    require(fx.start(c)==0,"active effect reset setup");fx.textureReferences.push_back({1,2,3});
    fx.resetForFieldInit();
    require(fx.active.empty() && fx.controllerPool.used.empty() && fx.animationPool.used.empty() && fx.objectPool.used.empty(),"effect init leaked pooled ownership");
    require(fx.controllerPool.free==std::vector<int>{2,1,0} && fx.objectPool.free==std::vector<int>{3,2,1,0} && fx.textureReferences.empty(),"effect init allocation order/references");
    require(std::all_of(fx.controllers.begin(),fx.controllers.end(),[](const auto& x){return !x.data && x.keys.empty();}),"effect init retained controller data");
    require(fx.start(c)==0 && fx.records[0].controller==2 && fx.actorObject[0]==3,"effect allocation after reinitialization");
}
void missingCharacterImage() {
    int attempts=0;FieldResources r([&](const std::string&,int,int){++attempts;return FieldImage{};});
    r.setCharacterImage(1,0,0);r.setCharacterImage(2,0,0);
    require(attempts==1 && r.characters()[0].owners==2 && !r.characters()[0].asset,"absent texture retains shared image-info ownership");
    require(r.palette.targets.actors[1].imageInfo==0 && !r.palette.controllers.texture(44).valid,"absent image falsely made valid");
    r.releaseCharacterImage(1);r.releaseCharacterImage(2);
    require(r.characters()[0].image==-1 && r.characters()[0].owners==0,"absent image owner teardown");
}
void opening(const std::filesystem::path& root) {
    FieldStoryRuntime s(root);const auto* scene=&s.scene;const auto* actors=s.actors.get();const auto* resources=&s.resources;
    const auto initialMembers=s.battlePersistent.members;
    std::map<int,const MemberStatusImage*> memberOwners;for(const auto& [id,m]:s.battlePersistent.members) memberOwners[id]=&m;
    require(s.scene.money && s.scene.money->side==0 && s.scene.money->wallets==std::array<std::int32_t,2>{0,0},"New Game wallet provenance");
    const auto messages=storyMessages(Bytes::load(root/"msg0.msd"),1);
    s.scene.sentenceLayout=[&](int id,int width){return sentenceLines(fieldNameText(messages.records.at(std::size_t(id)).text,s.names),width,[](const auto& text){return int(text.size())*10;});};
    s.scene.messageLayout=[&](int bank,int id,int width) {
        require(bank==0,"opening requests story message bank");const auto& m=messages.records.at(std::size_t(id));
        return FieldMessageContent{sentenceLines(fieldNameText(m.text,s.names),width,[](const auto& text){return int(text.size())*10;}),fieldNameText(m.speaker,s.names)};
    };
    for(unsigned i=0;i<832;++i) {
        const bool input=i==533 || i==700 || i==800;const auto result=s.tick(input?0x100000:0,input);
        require(!result.service,"opening stopped before established map request");
        require(s.scene.controlVisible==((s.actors->at(0)[A::flags]&0x400)!=0),"opening control visibility diverged from persistent actor");
    }
    require(s.frame==832 && s.mapId==0 && s.mapGeneration==1,"old scene must survive through request frame tail");
    require(s.scene.mapChange->load==std::optional<std::array<int,6>>({101,0,1,1,0,0}),"live pending request words");
    require(s.loop->rootCount()>0 && s.scene.effects->textureReferences.size()==4 && s.scene.effects->active.empty(),"old event/effect ownership at832");
    auto oldParent=std::weak_ptr<const BattleAnimation>(s.characterAnimations[0].data);
    const auto shadowParent=s.shadows[0].data;
    const auto* chip=s.resources.chips()[0]?s.resources.chips()[0]->pixels.rgba.data():nullptr;
    s.banks.setFlag(2,7,true);s.banks.setVariable(3,2,17);s.banks.setVariable(2,31,19);s.banks.setVariable(2,37,23);
    s.banks.setFlag(5,17,true);s.work.miniMap[2]=71;s.work.miniMap[3]=72;s.work.miniMap[4]=73;
    require(s.tick().outcome==FieldOutcome::transition,"ModeInit frame outcome");
    require(s.frame==833 && s.mapId==101 && s.mapGeneration==2 && !s.scene.mapChange->load,"live destination entry");
    require(s.lookActorSlot==0 && s.work.selection[12]==40 && s.map.scriptFlags==0 && !s.map.optionDc33,"destination view/map flag initialization");
    require(&s.scene==scene && s.actors.get()==actors && &s.resources==resources && oldParent.expired(),"persistent scene/actor/resource owner or released animation lifetime");
    require(!s.banks.flag(2,7) && s.banks.variable(3,2)==0 && s.banks.variable(2,31)==0 && s.banks.variable(2,37)==23 && s.banks.flag(5,17),"map-select live bank scope");
    require(s.work.miniMap[2]==71 && s.work.miniMap[3]==72 && s.work.miniMap[4]==73,"InitMiniMap cleared unwritten words");
    require(s.scene.effects->textureReferences.empty() && s.loop->rootCount()==0,"InitEffect/reset event roots");
    require(s.local.size()==11 && std::count_if(s.local.begin(),s.local.end(),[](const auto& e){return e.header[7]==0;})==8,"actual Map101 event inventory");
    const auto& p=s.actors->at(0);
    require(p[A::id]==125 && p[A::layer]==0 && p[A::x]==1 && p[A::y]==1 && p[A::facing]==0 && p[A::look]==0 && s.map.start.direction==1,"requested player placement/direction");
    require(std::count_if(s.actors->slots().begin(),s.actors->slots().end(),[](const auto& a){return a[A::id]!=-1;})==9,"destination player plus actual NPCs");
    for(int id:{1,2,3,4,5,6,8,9}) {const auto i=s.actors->find(id);require(bool(i),"missing persistent NPC");require(s.characterAnimations[*i].data && s.actors->at(*i)[A::image]>=0,"NPC animation/image binding");}
    require(s.shadows[0].data && s.shadows[64].data && s.farAnimations[0] && s.farAnimations[0]->data && s.background && !s.background->data,"destination shadow/far/background ownership");
    require(s.shadows[0].data==shadowParent && s.shadows[64].data==shadowParent,"global resource parent lifetime changed at field release");
    require(s.work.farWork[2]==0 && s.work.farWork[3]==0 && s.work.farWork[4]==640 && s.work.farWork[5]==120,"original ARM far parent2 rectangle");
    require(s.resources.characters()[0].image==0 && s.resources.characters()[0].owners==6 && !s.resources.characters()[0].asset && !s.resources.palette.controllers.texture(44).valid,"Map101 image0 original invalid texture with six owners");
    for(int slot:{1,2,3}) require(s.resources.characters()[slot].asset.has_value() && s.resources.palette.controllers.texture(44+slot).valid,"Map101 nonzero character textures must decode");
    for(unsigned i=0;i<4;++i) require(s.resources.resourceImages()[i].image==int(i)+1 && s.resources.resourceImages()[i].owners==1 && s.resources.resourceImages()[i].asset && s.resources.palette.controllers.texture(111+int(i)).valid,"Map101 actual shadow/far pixels");
    require(s.map.layers.size()==4 && s.scroll.size()==4 && s.chipAttributes[0].size()==256,"destination geometry/scroll/chip attributes");
    if(chip && s.resources.palette.targets.mapChips[0]==0) require(chip==s.resources.chips()[0]->pixels.rgba.data(),"same chip cache lost during transition");
    std::vector<std::string> phases;for(const auto& e:s.lifecycle) {require(e.frame==832,"lifecycle at wrong frame");phases.push_back(e.phase);
        std::cout<<"phase "<<e.phase<<" roots="<<e.roots<<" events="<<e.events<<" layers="<<e.layers<<" bindings="<<e.actorBindings<<" effect_refs="<<e.effectReferences<<'\n';}
    const auto pos=[&](const char* name){const auto i=std::find(phases.begin(),phases.end(),name);require(i!=phases.end(),"missing lifecycle phase");return i-phases.begin();};
    require(pos("ReleaseEvent")<pos("ReleaseCharacterAnimations") && pos("ReleaseCharacterAnimations")<pos("DisposeCharacterImages") && pos("DisposeResourceImages")<pos("InitEffect") && pos("InitEffect")<pos("LoadShadow") && pos("LoadShadow")<pos("MapSelectReset") && pos("MapSelectReset")<pos("LoadMap.begin"),"original lifecycle phase order");
    require(!s.tick().service && s.frame==834,"first complete Map101 main frame");
    require(s.scene.dungeon==std::optional<std::array<std::int32_t,4>>({-1,0,0,0}),"live common dungeon reset");
    require(s.work.miniMapMode==1 && s.work.nextMiniMapMode==1 && s.work.miniMap[29]==110 && s.resources.miniMap(),"deferred minimap creation");
    const auto& mini=*s.resources.miniMap();require(mini.width==27 && mini.height==45 && mini.pixels.width==32 && mini.pixels.height==64,"Map101 native padded minimap");
    std::cout<<"MAP101 first_tail=833 minimap="<<mini.width<<','<<mini.height<<" padded="<<mini.pixels.width<<','<<mini.pixels.height<<" far="<<s.work.farWork[0]<<','<<s.work.farWork[1]<<'\n';
    require(s.loop->rootWaiting(10) && s.scene.eventMode->next==0x20100 && s.scene.eventMode->nextParameter==10,"live actor wait/root mode");
    require(s.actors->at(0)[A::speed]==s.actors->at(0)[A::normalSpeed] && s.scene.playerAnimationDuration==Bytes::load(root/"field_constant.dat").u8(0x11e),"parallel speed duration and control tail restore");
    require(s.lookActorSlot==7 && s.actors->at(std::size_t(s.lookActorSlot))[A::id]==8 && s.scene.controlEventId==125 && s.banks.controlMotion->eventId==125,"camera target must not replace control/trigger actor");
    require(s.work.selection[12]==70 && s.work.selection[13]==40 && s.work.selection[14]==70 && s.work.selection[15]==0 && s.work.selection[16]==0,"zero-duration oblique state");
    require(s.map.scriptFlags==0 && !s.map.optionDc33 && !s.map.clampCamera && s.banks.map->flags[0] && !s.banks.map->flags[1],"map flag operation changed unrelated serialized mirrors");
    require(s.scene.fade.duration==60 && s.scene.fade.progress==60 && s.scene.fade.state==1 && s.scene.fade.nextState==2,"destination fade first-tail delay");
    std::cout<<"view look_slot="<<s.lookActorSlot<<" look_actor=8 oblique="<<s.work.selection[12]<<" previous="<<s.work.selection[13]<<" target="<<s.work.selection[14]<<" flags="<<s.map.scriptFlags<<" dc33="<<s.map.optionDc33<<'\n';
    require(s.banks.flag(0,10) && s.banks.flag(0,11),"Map101 boot event did not run");
    for(int id:{6,9}) require(s.actors->at(*s.actors->find(id))[A::state]==2,"initial destination appearance");
    const auto& moving=s.actors->at(7);
    require(moving[A::id]==8 && moving[A::state]==4 && moving[A::eventOwner]==10 && moving[A::frequency]==4 && moving[A::commandIndex]==1 && moving[A::commandCount]==14 && moving[A::action]==2 && moving[A::elapsed]==1 && moving[A::duration]==14 && moving[A::facing]==0 && moving[A::moveDirection]==0,"live actor8 first motor tick");
    require(moving[A::x]==12 && moving[A::y]==34 && moving[A::pixelX]==400 && moving[A::pixelY]==1102 && s.actors->commands(7)==std::array<std::int32_t,32>{},"live actor8 first pixel delta");
    const auto actor6=*s.actors->find(6);const auto saved=s.actors->at(actor6);
    require(saved[A::flags]==18442 && saved[A::z]==64 && !s.resources.palette.targets.actors[actor6].active,"actor6 visibility/elevation");
    require(saved[A::layer]==0 && saved[A::x]==0 && saved[A::y]==21 && saved[A::pixelX]==16 && saved[A::pixelY]==688 && saved[A::origin]==0x21500 && saved[A::moveDirection]==3 && saved[A::facing]==3,"actor6 native position bookkeeping");
    require(s.characterAnimations[actor6].data && s.resources.characters()[1].owners==1 && s.resources.characters()[1].asset,"hidden actor lost animation/image ownership");
    const auto oldMap101Parent=std::weak_ptr<const BattleAnimation>(s.characterAnimations[7].data);
    bool complete=false;unsigned completionFrame=0,requestFrame=0;
    for(unsigned i=834;i<1083;++i) {
        const auto result=s.tick();require(!result.service,"live Map101 continuation service boundary");
        if(s.mapId==101 && !complete && moving[A::commandIndex]==14 && moving[A::elapsed]==14) {
            complete=true;completionFrame=i;
            require(moving[A::x]==12 && moving[A::y]==20 && moving[A::pixelY]==656,"all fourteen original upward steps");
            require(std::any_of(s.scene.nextFrameTriggers.begin(),s.scene.nextFrameTriggers.end(),[](const auto& t){return t.type==0x14 && t.parameter==7;}),"actor completion producer for next pass");
        }
        if(s.scene.mapChange->load) {requestFrame=i;require(*s.scene.mapChange->load==std::array<int,6>{100,0,1,1,0,0},"live Map100 request provenance");}
    }
    require(complete && completionFrame==1028 && requestFrame==1081 && s.frame==1083 && s.mapId==100 && s.mapGeneration==3,"live command completion and second transition timing");
    require(s.lastLoad==std::optional<std::array<int,6>>({100,0,1,1,0,0}) && s.controlMember==0,"Map100 requested player provenance");
    require(&s.scene==scene && s.actors.get()==actors && &s.resources==resources && oldMap101Parent.expired(),"second transition ownership lifecycle");
    require(s.local.size()==4 && s.loop->eventCount()==30 && s.actors->find(2) && s.actors->find(3) &&
        std::count_if(s.actors->slots().begin(),s.actors->slots().end(),[](const auto& a){return a[A::id]!=-1;})==3,"actual Map100 event/actor inventory");
    require(s.scene.dungeon==std::optional<std::array<std::int32_t,4>>({-1,0,0,0}) && s.resources.miniMap(),"persistent game/minimap state lost during map release");
    require(s.scene.money->wallets==std::array<std::int32_t,2>{0,0},"map lifecycle fabricated money before the story award");
    bool poseSeen=false,lockSeen=false;unsigned poseFrame=0,lockFrame=0;
    for(unsigned i=1083;i<1289;++i) {
        require(!s.tick().service,"Map100 money/actor continuation stopped early");
        require(s.scene.money->wallets==std::array<std::int32_t,2>{300,0},"live AddMoney must award once to scenario side0");
        const auto& a=s.actors->at(*s.actors->find(2));
        if(!poseSeen && a[A::action]==5 && a[A::pose]==2) {poseSeen=true;poseFrame=i;
            require(a[A::state]==4 && a[A::eventOwner]==1 && a[A::commandIndex]==3 && a[A::commandCount]==4 && a[A::anime]==15 && s.characterAnimations[1].clock.sequence==15,"live pose/controller ownership");}
        if(!lockSeen && a[A::action]==0 && (a[A::flags]&0x200)) {lockSeen=true;lockFrame=i;
            require(a[A::state]==4 && a[A::previousAction]==5 && a[A::commandIndex]==4 && a[A::commandCount]==4 && a[A::anime]==15,"live final animation-lock command");}
    }
    const auto& npc=s.actors->at(*s.actors->find(2));
    std::cout<<"NPC2 frame="<<s.frame<<" tile="<<npc[A::x]<<','<<npc[A::y]<<" pixels="<<npc[A::pixelX]<<','<<npc[A::pixelY]<<" flags="<<npc[A::flags]<<" state="<<npc[A::state]<<" queue="<<npc[A::commandIndex]<<'/'<<npc[A::commandCount]<<" action="<<npc[A::action]<<" duration="<<npc[A::duration]<<" elapsed="<<npc[A::elapsed]<<" sequence="<<npc[A::anime]<<'\n';
    require(npc[A::x]==13 && npc[A::y]==10 && npc[A::pixelX]==432 && npc[A::pixelY]==336 &&
        (npc[A::flags]&0x200) && npc[A::state]==2 && npc[A::commandIndex]==0 && npc[A::commandCount]==0 &&
        npc[A::eventOwner]==-1 && npc[A::anime]==15 && poseSeen && lockSeen && poseFrame==1242 && lockFrame==1287,"real NPC2 walk/pose/animation-lock completion");
    std::cout<<"NPC2 pose_frame="<<poseFrame<<" lock_frame="<<lockFrame<<" owner_cleared="<<npc[A::eventOwner]<<'\n';
    bool messageSeen=false;unsigned thirdRequest=0,thirdLoad=0;
    for(unsigned i=1289;i<1407;++i) {
        require(!s.tick(i==1360?0x100000:0,i==1360).service,"live message continuation stopped early");
        require(s.scene.money->wallets==std::array<std::int32_t,2>{300,0},"message/map cycle repeated gil award");
        if(i==1289) require(s.scene.soundEffectReservation && s.scene.soundEffectReservation->id==66 && s.scene.soundEffectReservation->pending,"live ReserveSE66 ownership");
        if(i==1349) {messageSeen=true;require(s.scene.message.words[FieldMessage::mode]==3 && s.scene.message.words[FieldMessage::timer]==1 &&
            s.scene.message.words[FieldMessage::flags]==6 && s.scene.message.words[FieldMessage::count]==1 && s.scene.message.lines==std::vector<std::string>{"This noise--I can almost feel it."},"actual story message50/page state");}
        if(i==1360) require(s.scene.message.words[FieldMessage::mode]==3 && s.scene.message.words[FieldMessage::next]==0 && s.scene.messageInput.keys==0x900000,"live confirmation and key injection");
        if(i==1361) require(s.scene.message.words[FieldMessage::mode]==0 && std::any_of(s.scene.nextFrameTriggers.begin(),s.scene.nextFrameTriggers.end(),[](const auto& t){return t.type==9;}),"live next-frame message close trigger");
        if(s.scene.mapChange->load) thirdRequest=i;
        if(s.mapGeneration==4 && !thirdLoad) thirdLoad=i;
    }
    std::cout<<"MESSAGE frame=1349 id=50 confirm=1360 close=1361 third_request="<<thirdRequest<<" third_load="<<thirdLoad<<'\n';
    require(messageSeen && thirdRequest==1395 && thirdLoad==1396 && s.mapId==101 && s.mapGeneration==4 && s.lastLoad==std::optional<std::array<int,6>>({101,0,2,1,0,0}),"live dialogue must return through real Map101 request");
    require(s.actors->at(0)[A::x]==2 && s.actors->at(0)[A::y]==1 && s.actors->at(0)[A::facing]==0 && s.local.size()==11 && s.loop->eventCount()==37,"third live destination/player provenance");
    unsigned elevatedEnd=0,map200Request=0,map200Load=0,map1Request=0,map1Load=0;
    for(unsigned i=1407;i<2255;++i) {
        require(!s.tick((i==2000 || i==2200)?0x100000:0,i==2000 || i==2200).service,"live elevated continuation stopped early");
        require(s.scene.money->wallets==std::array<std::int32_t,2>{300,0},"later transitions changed story wallets");
        if(i==1407) {
            const auto& a=s.actors->at(6);
            std::cout<<"ELEVATED start="<<i<<" speed="<<a[A::speed]<<" frequency="<<a[A::frequency]<<" queue="<<a[A::commandIndex]<<'/'<<a[A::commandCount]<<" duration="<<a[A::duration]<<" z="<<a[A::z]<<'\n';
            require(a[A::state]==4 && a[A::eventOwner]==7 && a[A::commandIndex]==2 && a[A::commandCount]==27 && a[A::speed]==3 && a[A::frequency]==4 && a[A::duration]==6 && a[A::z]==64,"speed command and immediate first elevated walk");
        }
        if(s.mapGeneration==4 && !elevatedEnd) {const auto& a=s.actors->at(6);
            if(a[A::commandIndex]==27 && a[A::elapsed]==a[A::duration]) {elevatedEnd=i;require(a[A::x]==26 && a[A::y]==21 && a[A::z]==64 && a[A::pixelX]==848 && a[A::pixelY]==688,"all26 right walks preserve elevation");}}
        if(s.scene.mapChange->load) {
            const auto& load=*s.scene.mapChange->load;
            if(load[0]==200) {map200Request=i;require(load==std::array<int,6>{200,0,1,1,0,0},"real Map200 request");std::cout<<"REQUEST map200 frame="<<i<<" words=";for(auto n:load) std::cout<<n<<',';std::cout<<'\n';}
            if(load[0]==1) {map1Request=i;require(load==std::array<int,6>{1,0,3,1,0,0},"real Map1 request");std::cout<<"REQUEST map1 frame="<<i<<" words=";for(auto n:load) std::cout<<n<<',';std::cout<<'\n';}
        }
        if((s.mapId==200 && !map200Load) || (s.mapId==1 && !map1Load)) {
            (s.mapId==200?map200Load:map1Load)=i;
            require(&s.scene==scene && s.actors.get()==actors && &s.resources==resources,"later map transitions replaced persistent owners");
            require(s.loop->rootCount()==0 && !s.scene.mapChange->load && s.shadows[64].data && s.shadows[0].data==shadowParent,"later destination event/shadow ownership");
            const bool world=s.mapId==1;
            require(s.local.size()==(world?23U:5U) && s.loop->eventCount()==(world?49U:31U) && std::count_if(s.local.begin(),s.local.end(),[](const auto& e){return e.header[7]==0;})==(world?10:3),"actual later destination event inventories");
            std::cout<<"DESTINATION map="<<s.mapId<<" generation="<<s.mapGeneration<<" local_events="<<s.local.size()<<" all_events="<<s.loop->eventCount()<<" character_events="<<std::count_if(s.local.begin(),s.local.end(),[](const auto& e){return e.header[7]==0;})<<'\n';
        }
    }
    std::cout<<"ELEVATED completed="<<elevatedEnd<<" map200_request="<<map200Request<<" load="<<map200Load<<" map1_request="<<map1Request<<" load="<<map1Load<<'\n';
    require(elevatedEnd==1562 && map200Request==1615 && map200Load==1616 && map1Request==2253 && map1Load==2254,"later live walk/transition timing");
    require(s.mapId==1 && s.mapGeneration==6 && s.controlMember==0 && s.lastLoad==std::optional<std::array<int,6>>({1,0,3,1,0,0}),"real Map1 placement provenance");
    const auto& destinationPlayer=s.actors->at(0);
    require(destinationPlayer[A::id]==125 && destinationPlayer[A::layer]==0 && destinationPlayer[A::x]==3 && destinationPlayer[A::y]==1 && destinationPlayer[A::pixelX]==112 && destinationPlayer[A::pixelY]==48 && destinationPlayer[A::facing]==0,"real Map1 player");
    require(std::count_if(s.actors->slots().begin(),s.actors->slots().end(),[](const auto& a){return a[A::id]!=-1;})==11,"real Map1 actor inventory");
    for(int id:{1,2,3,4,5,13,15,16,18,19}) {const auto slot=s.actors->find(id);require(slot && s.characterAnimations[*slot].data && s.actors->at(*slot)[A::image]>=0,"real Map1 character bindings");}
    for(unsigned i=0;i<4;++i) require(s.resources.resourceImages()[i].image==int(i)+1 && s.resources.resourceImages()[i].owners==1 && s.resources.resourceImages()[i].asset && s.resources.palette.controllers.texture(111+int(i)).valid,"later destination resource ownership");
    require(s.banks.inventory && s.banks.inventory->activeBag==0 && s.banks.inventory->catalog.size()==640 && s.banks.inventory->stock(418)==0,"live New Game inventory provenance");
    const auto inventoryOwner=s.banks.inventory;
    const auto* inventoryCatalog=s.banks.inventory->catalog.data();
    const auto oldCameraParent=std::weak_ptr<const BattleAnimation>(s.characterAnimations[10].data);
    unsigned cameraEnd=0,map300Request=0,map300Load=0;
    for(unsigned i=2255;i<2505;++i) {
        require(!s.tick().service,"live stock/camera continuation stopped early");
        require(s.scene.money->wallets==std::array<std::int32_t,2>{300,0} && s.banks.inventory->stock(418)==0 && s.banks.inventory==inventoryOwner && s.banks.inventory->catalog.data()==inventoryCatalog,"live transition changed inventory/wallet ownership");
        if(i==2255) {
            const auto& a=s.actors->at(10);
            require(s.map.scriptFlags==0x1000 && !s.map.optionDc33 && s.map.optionDc34 && s.lookActorSlot==10 && a[A::offsetX]==16 && a[A::offsetY]==0,"real Map1 camera flag/offset setup");
            require(a[A::state]==4 && a[A::eventOwner]==14 && a[A::commandIndex]==1 && a[A::commandCount]==14 && a[A::elapsed]==1 && s.loop->rootWaiting(14),"actual first camera motor tail");
            const auto& layer=s.map.layers[0];
            require(s.scroll[0].base==std::array<int,2>{fieldCameraPosition(s.map.start.width,640,a[A::pixelX],a[A::offsetX],layer.scrollX,s.map.clampCamera,true),fieldCameraPosition(s.map.start.height,384,a[A::pixelY],a[A::offsetY],layer.scrollY,s.map.clampCamera,true)},"live camera must use original actor offset words");
            std::cout<<"CAMERA first_tail="<<i<<" speed="<<a[A::speed]<<" duration="<<a[A::duration]<<" offset="<<a[A::offsetX]<<','<<a[A::offsetY]<<" scroll="<<s.scroll[0].base[0]<<','<<s.scroll[0].base[1]<<" item418_stock="<<s.banks.inventory->stock(418)<<'\n';
        }
        if(s.mapGeneration==6 && !cameraEnd) {const auto& a=s.actors->at(10);if(a[A::commandIndex]==14 && a[A::elapsed]==a[A::duration]) {cameraEnd=i;require(a[A::x]==66 && a[A::y]==66 && a[A::pixelX]==2128 && a[A::pixelY]==2128,"all14 camera actor walks");}}
        if(s.scene.mapChange->load) {map300Request=i;require(*s.scene.mapChange->load==std::array<int,6>{300,0,1,1,0,0},"actual Map300 pending request");}
        if(s.mapGeneration==7 && !map300Load) {map300Load=i;require(s.mapId==300 && s.local.size()==7 && s.loop->eventCount()==33 && s.loop->rootCount()==0 && oldCameraParent.expired(),"real Map300 event/controller ownership");
            require(&s.scene==scene && s.actors.get()==actors && &s.resources==resources && !s.map.optionDc34 && s.map.scriptFlags==0,"Map300 lifecycle owners/offset flag reset");}
    }
    std::cout<<"MAP300 camera_completion="<<cameraEnd<<" request="<<map300Request<<" load="<<map300Load<<" generation="<<s.mapGeneration<<'\n';
    require(cameraEnd==2450 && map300Request==2503 && map300Load==2504 && s.lastLoad==std::optional<std::array<int,6>>({300,0,1,1,0,0}),"real Map300 request/load provenance");
    require(s.actors->at(0)[A::id]==125 && s.actors->at(0)[A::x]==1 && s.actors->at(0)[A::y]==1 && s.actors->at(0)[A::facing]==0 && s.controlMember==0,"real Map300 player placement");
    require(std::count_if(s.actors->slots().begin(),s.actors->slots().end(),[](const auto& a){return a[A::id]!=-1;})==4,"real Map300 actor inventory");
    for(int id:{0,1,2}) {const auto slot=s.actors->find(id);require(slot && s.characterAnimations[*slot].data && s.actors->at(*slot)[A::image]>=0,"real Map300 NPC bindings");}
    for(const auto& shadow:s.shadows) require(shadow.data==shadowParent,"Map300 shadow parent ownership");
    for(unsigned i=0;i<16;++i) {const auto& r=s.resources.resourceImages()[i];
        require(i<2 ? r.owners==1 && r.image==int(i)+1 && r.asset && s.resources.palette.controllers.texture(111+int(i)).valid : r.owners==0,"Map300 actual two resource image owners");}
    unsigned map300WalkEnd=0;
    for(unsigned i=2505;i<2618;++i) {
        require(!s.tick().service,"live collision/walk continuation stopped early");
        require(!s.scene.controlVisible && !(s.actors->at(0)[A::flags]&0x440),"Real collision/visibility instruction did not persist");
        require(s.mapId==300 && s.mapGeneration==7 && s.banks.inventory==inventoryOwner && s.scene.money->wallets==std::array<std::int32_t,2>{300,0},"Map300 continuation changed persistent owners");
        if(i==2505) {const auto& npc=s.actors->at(1);
            require(s.lookActorSlot==1 && npc[A::id]==0 && npc[A::state]==4 && npc[A::eventOwner]==4 && npc[A::commandCount]==8 && npc[A::commandIndex]==1 && npc[A::action]==2 && npc[A::elapsed]==1 && s.loop->rootWaiting(4),"Actual Map300 camera/walk/wait setup");
            std::cout<<"MAP300 first_tail="<<i<<" speed="<<npc[A::speed]<<" duration="<<npc[A::duration]<<" player_flags="<<s.actors->at(0)[A::flags]<<" look_slot="<<s.lookActorSlot<<'\n';}
        const auto& npc=s.actors->at(1);if(!map300WalkEnd && npc[A::commandIndex]==8 && npc[A::elapsed]==npc[A::duration]) {map300WalkEnd=i;require(npc[A::x]==13 && npc[A::y]==24 && npc[A::pixelX]==432 && npc[A::pixelY]==784,"Actual NPC0 eight down steps");}
    }
    require(map300WalkEnd==2616,"Actual Map300 walk completion frame");
    std::cout<<"MAP300 walk_completion="<<map300WalkEnd<<" tile13,24 pixels432,784\n";
    bool jumpBoundary=false;unsigned previousGeneration=s.mapGeneration;
    for(unsigned i=2618;i<3436;++i) {
        try {require(!s.tick((i==3000 || i==3200)?0x100000:0,i==3000 || i==3200).service,"Live shake continuation stopped early");}
        catch(const Unsupported& e) {jumpBoundary=std::string(e.what()).find("Actor queue command 48")!=std::string::npos;std::cout<<"RETAINED "<<e.what()<<'\n';break;}
        require(s.banks.inventory==inventoryOwner && s.banks.inventory->stock(418)==0 && s.scene.money->wallets==std::array<std::int32_t,2>{300,0},"Shake corridor changed persistent game owners");
        if(i==2618) {require(s.work.shake==std::array<int,16>{1,0,7,1,1,0,2,0,4,0,6,2,0,0,0,0} && s.loop->rootWaiting(4),"Live triangle shake setup/first tail/wait cancellation");std::cout<<"SHAKE first_tail="<<i<<" phase="<<s.work.shake[3]<<" offset="<<s.work.shake[6]<<','<<s.work.shake[7]<<" duration="<<s.work.shake[5]<<'\n';}
        if(s.scene.mapChange->load) {std::cout<<"SHAKE_REQUEST frame="<<i<<" words=";for(auto value:*s.scene.mapChange->load) std::cout<<value<<',';std::cout<<'\n';}
        if(s.mapGeneration!=previousGeneration) {previousGeneration=s.mapGeneration;std::cout<<"SHAKE_DESTINATION frame="<<i<<" map="<<s.mapId<<" generation="<<s.mapGeneration<<" events="<<s.loop->eventCount()<<'\n';require(s.work.shake[0]==-1,"Original map InitInit did not clear shake owner");}
    }
    require(s.frame==3436 && s.mapGeneration==9 && s.lastLoad==std::optional<std::array<int,6>>({300,0,1,2,0,0}),"Live shake corridor must reach the original jump queue");
    unsigned firstJumpEnd=0,secondJumpEnd=0,ownerRelease=0,waitResume=0;
    for(unsigned i=3436;i<3817;++i) {
        try {require(!s.tick((i==3600 || i==3800)?0x100000:0,i==3600 || i==3800).service,"Live jump continuation stopped early");}
        catch(const Unsupported& e) {jumpBoundary=std::string(e.what()).find("Unimplemented field opcode 108")!=std::string::npos;std::cout<<"RETAINED "<<e.what()<<'\n';break;}
        const auto& a=s.actors->at(1);
        if(i==3436) {require(a[A::id]==0 && a[A::state]==4 && a[A::eventOwner]==5 && a[A::commandIndex]==1 && a[A::commandCount]==4 && a[A::action]==4 && a[A::elapsed]==1 && s.loop->rootWaiting(5),"Actual first jump/wait ownership");std::cout<<"JUMP first_tail="<<i<<" duration="<<a[A::duration]<<" z="<<a[A::z]<<" height="<<a.words[9]<<'\n';}
        require(a[A::x]==13 && a[A::y]==24 && a[A::pixelX]==432 && a[A::pixelY]==784,"Stationary jump moved NPC0 tile/pixels");
        if(a[A::action]==4 && a[A::elapsed]==a[A::duration]) {if(a[A::commandIndex]==1) firstJumpEnd=i;else if(a[A::commandIndex]==3) secondJumpEnd=i;require(a[A::z]==0,"Jump end failed original z alignment");}
        if(!ownerRelease && a[A::eventOwner]==-1) ownerRelease=i;
        if(!waitResume && std::any_of(s.loop->trace().begin(),s.loop->trace().end(),[](const auto& p){return p.event==5 && p.block>10;})) waitResume=i;
        require(s.banks.inventory==inventoryOwner && s.banks.inventory->stock(418)==0 && s.scene.money->wallets==std::array<std::int32_t,2>{300,0},"Jump corridor changed persistent game owners");
    }
    require(s.frame==3817 && s.mapId==300 && s.mapGeneration==9,"Live jump corridor must reach original name-input packet");
    require(firstJumpEnd==3449 && secondJumpEnd==3463 && ownerRelease==3465 && waitResume==3466,"Original live paired jumps/owner wait completion timing");
    std::cout<<"JUMP first_end="<<firstJumpEnd<<" second_end="<<secondJumpEnd<<" owner_release="<<ownerRelease<<" wait_resume="<<waitResume<<'\n';
    unsigned menuOpen=0,menuClose=0,pauseEnd=0,menuResume=0;
    for(unsigned i=3817;i<4056;++i) {
        const bool inMenu=s.scene.nameInput.active;const auto pausedActors=s.actors->slots();const auto pausedFar=s.work.farWork;
        const auto fieldFrames=s.modeWork.fieldFrames,mainFrames=s.modeWork.mainFrames,pauseFrames=s.modeWork.pauseFrames;
        std::array<float,64> phases{};for(unsigned k=0;k<64;++k) phases[k]=s.characterAnimations[k].clock.phase;
        try {require(!s.tick(i==4000?0x100000:0,i==4000).service,"Live name corridor stopped before its next message");}
        catch(const Unsupported& e) {std::cout<<"RETAINED "<<e.what()<<'\n';break;}
        if(i==3817) require(s.scene.nameInput.prepared && s.scene.nameInput.member==0 && s.scene.nameInput.text=="Sol" && s.scene.nameInput.backup=="Sol" && s.scene.eventMode->next==0x30003 && s.loop->rootWaiting(5),"Actual name request/native names/menu wait");
        if(!menuOpen && s.scene.nameInput.active) {menuOpen=i;std::cout<<"NAME open="<<i<<" text="<<s.scene.nameInput.text<<" mode="<<s.scene.eventMode->current<<" next="<<s.scene.eventMode->next<<'\n';}
        if(inMenu) {
            require(s.modeWork.fieldFrames==fieldFrames && s.modeWork.mainFrames==mainFrames && s.modeWork.pauseFrames==pauseFrames && s.work.farWork==pausedFar,"Game-level menu advanced field counters/far work");
            for(unsigned k=0;k<64;++k) require(s.actors->at(k).words==pausedActors[k].words && s.characterAnimations[k].clock.phase==phases[k],"Game-level menu advanced actor/controller ownership");
            if(!s.scene.nameInput.active) menuClose=i;
        }
        if(s.scene.eventMode->current==0x31000 && s.scene.eventMode->next==0x20000) {pauseEnd=i;require(s.banks.flag(0,Bytes::load(root/"field_constant.dat").u8(0x24)) && std::any_of(s.scene.nextFrameTriggers.begin(),s.scene.nextFrameTriggers.end(),[](const auto& t){return t.type==0x20 && t.parameter==0;}),"Menu end flag/retained trigger");}
        if(!menuResume && i>3817 && std::any_of(s.loop->trace().begin(),s.loop->trace().end(),[](const auto& p){return p.event==5 && p.block>16;})) menuResume=i;
        require(s.names.members.at(0)=="Sol" && s.names.defaults.at(0)=="Sol" && s.banks.inventory==inventoryOwner && s.banks.inventory->stock(418)==0 && s.scene.money->wallets==std::array<std::int32_t,2>{300,0},"Name corridor changed persistent provenance");
    }
    require(s.frame==4056 && s.mapId==300 && s.mapGeneration==9,"Actual name corridor must reach its original message");
    require(menuOpen==3826 && menuClose==4005 && pauseEnd==4006 && menuResume==4007,"Actual menu delay/close/queued trigger/resume timing");
    std::cout<<"NAME close="<<menuClose<<" pause_end="<<pauseEnd<<" resumed="<<menuResume<<" name="<<s.names.members.at(0)<<'\n';
    for(unsigned i=4056;i<4238;++i) {
        require(!s.tick(i==4200?0x100000:0,i==4200).service,"Live substituted dialogue stopped early");
        if(i==4056) {
            std::string text;for(const auto& line:s.scene.message.lines) text+=line;
            require(text=="Always with your head in the clouds, Sol!" && s.scene.message.speaker=="???" && s.loop->rootWaiting(5),"Actual member substitution/message ownership");
            std::cout<<"TEXT frame="<<i<<" speaker="<<s.scene.message.speaker<<" text="<<text<<'\n';
        }
        require(s.names.members.at(0)=="Sol" && s.banks.inventory==inventoryOwner && s.banks.inventory->stock(418)==0 && s.scene.money->wallets==std::array<std::int32_t,2>{300,0},"Text corridor changed persistent owners");
    }
    require(s.actors->at(0)[A::x]==1 && s.actors->at(0)[A::y]==2 && s.actors->at(0)[A::facing]==0 && s.controlMember==0,"Real returned Map300 player provenance");
    require(!s.tick().service && s.frame==4239 && s.scene.eventMode->next==0x40000,"Actual op50 must execute and request battle pause");
    require(s.encounterLocation && s.encounterLocation->event==257 && s.encounterLocation->block==11 && s.encounterLocation->sourceOffset==406 && s.encounterMembers==std::vector<int>{0},"Actual common launcher/party provenance captured");
    std::cout<<"ENCOUNTER initial flags="<<s.battle.at(0x7dd4)<<" start="<<s.battle.at(0x7de8)<<" lost_return="<<s.banks.variable(0,13)<<'\n';
    require(s.battle.at(0x7dc4)==150 && s.battle.at(0x7dc8)==0 && s.battle.at(0x7dcc)==0 && s.battle.at(0x7dd0)==31 && s.battle.at(0x7dd4)==10 && s.battle.at(0x7de8)==26 && s.banks.variable(0,13)==1,"Actual encounter flags/background/BGM/initiative/lost-return variable");
    require(s.battle.autoOn()==0 && s.battle.at(0x8bc0)==1000 && s.battle.at(0x6cec)==1 && s.battle.at(0x6cf0)==48 && s.battle.at(0x6cf4)==140 && s.battle.at(0x6cf8)==116 && s.battle.at(0x6cfc)==0 && !s.battle.party,"Actual formation150 native ownership");
    require(!s.loop->eventActive(257) && s.loop->eventActive(5),"Scene change discards launcher record but preserves caller until reload");
    const auto pauseActors=s.actors->slots();const auto pauseFar=s.work.farWork;const auto mainFrames=s.modeWork.mainFrames;
    unsigned startEffect=0,releasedEffect=0;
    while(s.frame<4274) {
        const auto tick=s.frame;require(!s.tick().service,"Real encounter pause returned an unsupported field service");
        if(tick==4239) {startEffect=tick;require(s.encounterEffectOwned && s.encounterController>=0 && s.scene.encounterEffect->kind==3 && s.scene.encounterEffect->duration==32 && s.scene.effects->controllers[std::size_t(s.encounterController)].autoRelease==0,"Actual effect6/45 native controller replaces configured22 ticks");}
        if(tick>=4241 && tick<=4272) require(s.scene.encounterEffect->elapsed==int(tick-4240) && s.scene.effects->controllers[std::size_t(s.encounterController)].elapsed==float(tick-4240),"Real pause/effect advance exactly once per frame");
        if(tick==4273) {releasedEffect=tick;require(!s.encounterEffectOwned && s.encounterController==-1 && s.scene.effects->active.empty() && s.battleGame.requested==4 && s.battleGame.requestFlag==1 && s.battleGame.returnMode==3 && s.battleGame.returnMap==300 && s.scene.eventMode->next==0x40100,"Actual SetWipe request and encounter ownership release");}
        require(s.work.farWork==pauseFar && s.modeWork.mainFrames==mainFrames,"Battle pause advanced field tail/main counter");
        for(unsigned i=0;i<64;++i) require(s.actors->at(i).words==pauseActors[i].words,"Battle pause advanced old field actors");
    }
    require(startEffect==4239 && releasedEffect==4273,"Actual encounter transition frame timing");
    require(s.battlePersistent.items.size()==640 && s.battlePersistent.magic.size()==512 && s.battlePersistent.monsters.size()==645 && s.battlePersistent.members.size()==21,"Live New Game member/table provenance");
    require(s.battlePersistent.monsters.at(48).view().u8(8)==2 && s.battlePersistent.monsters.at(48).view().i32(0xc)==43,"Live formation150 uses actual enemy48 definition");
    const auto* enemyDefinition=&s.battlePersistent.monsters.at(48);
    const auto* sol=&s.battlePersistent.members.at(0);const auto solWords=sol->words;
    for(const auto& [id,m]:s.battlePersistent.members) require(&m==memberOwners.at(id) && m.words==initialMembers.at(id).words,"Real map transitions/name entry changed persistent member ownership");
    require(sol->view().i32(0x118)==71 && sol->view().i32(0x11c)==21 && sol->view().i32(0x20c)==12 && sol->view().u16(0x304)==5,"Actual encounter lost Sol's initialized level3/Counter record");
    for(unsigned i=0;i<13;++i) require(s.battle.actor(i).u32(0)==0,"Member initialization incorrectly acknowledged InitBtl actor setup");
    auto battleWords=s.battle.words;bool enteredScene=false;
    auto boundary=[&] {
        if(!enteredScene) {
            require(!s.tick().service && s.frame==4275 && s.battleInitTail.completed && s.lifecycle.size()>1 && s.lifecycle[s.lifecycle.size()-2].phase=="InitBtl.complete" && s.lifecycle.back().phase=="BattleScene.PaletteSync" && s.lifecycle.back().frame==4274,"Actual InitBtl must return before original end-of-frame palette synchronization");
            require(s.battle.view().i32(0x6de8)==0 && s.battle.view().i32(0x6dec)==1 && !s.battle.view().u32(0x6e08) && !s.battle.view().u64(0x6e00) && !s.battle.view().u32(0x6dfc) && !s.battle.view().u64(0x7dbc),"Initializer must request state1 without executing its next-frame caller");
            const auto fieldActors=s.actors->slots();const auto farWork=s.work.farWork;
            const auto* eventLoop=s.loop.get();const auto roots=s.loop->rootCount(),events=s.loop->eventCount();
            const std::array<unsigned,10> gray{25,51,76,102,127,153,178,204,229,255};
            const std::array<unsigned,10> alpha{153,179,204,230,255,255,255,255,255,255};
            const std::array<unsigned,10> whiteAlpha{229,204,178,153,127,102,76,51,25,0};
            for(unsigned step=0;step<10;++step) {
                const auto tick=s.frame;const auto phases=s.lifecycle.size();
                require(tick==4275+step && !s.tick().service && s.frame==4276+step,"Actual fade must complete exactly one original caller frame");
                require(s.battleFade.frames==step+1 && s.battleFade.groupPreparations==step+1 && !s.battleFade.mainPending && !s.battleMain.schedulerPending && !s.battleMain.completedFrames && !s.battleMain.groupPreparations && !s.battleMain.gateCalls && s.battle.view().i32(0x6de8)==1 && s.battle.view().i32(0x6dec)==(step==9?2:1) && s.battle.view().u32(0x6df0)==step+1 && s.battle.view().u32(0x7dbc)==step+1,"Original ten-frame scene fade/adoption/request timing differs");
                require(s.lifecycle.size()==phases+4 && s.lifecycle[phases].phase=="BattleScene.caller" && s.lifecycle[phases+1].phase=="BattleScene.fadeIn" && s.lifecycle[phases+2].phase=="BattleScene.PaletteSync" && s.lifecycle[phases+3].phase=="BattleScene.prepareEnemyGroups" && s.lifecycle[phases].frame==tick && s.lifecycle[phases+1].frame==tick && s.lifecycle[phases+2].frame==tick && s.lifecycle[phases+3].frame==tick,"Caller/fade must precede palette synchronization and once-per-frame draw-side group work");
                require(s.battleModels[0].presentation.color==0xffffffffU && s.battleModels[5].presentation.color==(gray[step]<<24|gray[step]<<16|gray[step]<<8|alpha[step]) && s.battleModels[0].baseColor==0xffffffffU && s.battleModels[5].baseColor==0xffffffffU && battleFadeWhiteAlpha(s.battle)==whiteAlpha[step],"Source cached enemy tint/white overlay or preserved base color differs");
                require(s.battle.view().i32(0x816c)==48 && s.battle.view().i32(0x8170)==1 && s.battle.view().u64(0x8198)==21 && !s.battle.view().u64(0x81a0),"Live enemy group must preserve real cached hand ownership");
                for(unsigned group=1;group<5;++group) require(s.battle.view().u64(0x816c+8*group)==0xffffffffU,"Empty original enemy group pair differs");
                require(s.battleModels[0].clock.phase==1 && s.battleModels[5].clock.phase==1 && s.battleInit.playerBeforeModel->executions==1 && s.battleEnemies.objects[0]->executions==1 && s.battleEnemies.templates[0].controllers[0].clock.phase==0 && s.battlePersistent.random.used()==0,"Fade executed managers/templates or consumed battle RNG");
                require(s.battle.view().u32(0x7df8)==5 && s.battle.view().u32(0x7df4)==6 && s.battle.view().u32(0x6dfc)==0 && s.battle.actor(0).i32(0x408)==0 && s.battle.actor(0).i32(0x40c)==1440 && s.battle.actor(5).i32(0x408)==1568 && s.battle.actor(5).i32(0x40c)==1568 && !s.battle.view().u32(0x6df4) && !s.battle.view().u32(0x6df8),"Fade must preserve scheduler wait/gauges/phase and unrelated caller work");
                require(s.loop.get()==eventLoop && s.loop->rootCount()==roots && s.loop->eventCount()==events && s.work.farWork==farWork && s.mapId==300 && s.mapGeneration==9,"Fade changed the retained live field root/scene");
                for(unsigned slot=0;slot<64;++slot) require(s.actors->at(slot).words==fieldActors[slot].words,"Fade advanced retained field actor ownership");
            }
            const auto mainStart=s.lifecycle.size();
            for(unsigned step=0;step<5;++step) {
                require(s.frame==4285+step && !s.tick().service && s.frame==4286+step,"Startup wait must finish exactly one original Main frame");
                require(s.battleMain.completedFrames==step+1 && s.battleMain.groupPreparations==step+1 && s.battleMain.gateCalls==step+1 && !s.battleMain.schedulerPending && !s.battleMain.tailStage,"Main wait frame completion/group/continuation differs");
                require(s.battle.view().i32(0x7df8)==4-int(step) && s.battle.view().u32(0x7df4)==2 && s.battle.view().u32(0)==step+1 && s.battle.view().u32(0x7dbc)==step+11,"Wait decrement including last held zero, moving-flag clear or frame counters differ");
                require(s.battleModels[0].clock.phase==float(step+2) && s.battleModels[5].clock.phase==float(step+2) && s.battleInit.playerBeforeModel->executions==step+2 && s.battleEnemies.objects[0]->executions==step+2 && !s.battleEnemies.templates[0].controllers[0].clock.phase && !s.battlePersistent.random.used(),"Held scheduler must still tick actual objects, never templates or RNG");
                require(s.battleModels[0].statusOffsetY==0 && s.battleModels[5].statusOffsetY==0 && !(s.battleModels[0].displayFlags&3) && !(s.battleModels[5].displayFlags&3) && s.battleModels[0].placement.offset==std::array<float,3>{0,0,0} && s.battleModels[5].placement.offset==std::array<float,3>{0,0,0},"Original neutral status/actor-shake branches differ");
                require(s.battle.actor(0).i32(0x408)==0 && s.battle.actor(5).i32(0x408)==1568 && s.battle.view().i32(0x6dfc)==0 && s.battle.view().i32(0x81c0)==-1,"Startup wait advanced gauges, scheduler or formation script");
                require(s.loop.get()==eventLoop && s.loop->rootCount()==roots && s.loop->eventCount()==events && s.work.farWork==farWork,"Main wait rebuilt or advanced retained field scene");
                for(unsigned slot=0;slot<64;++slot) require(s.actors->at(slot).words==fieldActors[slot].words,"Main wait advanced retained field actors");
            }
            require(s.lifecycle.size()>mainStart && s.lifecycle.back().phase=="BattleScene.prepareEnemyGroups" && s.lifecycle.back().frame==4289,"Main tail/palette/groups completion order differs");
            // Continue the same real battle owner; no synthetic scene or PC jump.
            for(unsigned step=0;step<60;++step) {
                require(s.frame==4290+step && !s.tick().service && s.frame==4291+step,"Startup message must complete exactly one Main frame");
                const auto v=s.battle.view();
                require(v.i32(0x6dfc)==1 && v.u32(0x7df4)==0x100 && v.i32(0x7d70)==59-int(step) && v.u8(0x7c6c)==(step<59?1:0),"Real60-frame message installation/countdown/last held frame differs");
                if(step<59) require(battleTopMessageText(s.battle)==std::optional<std::string>{"Sneak attack!"},"Startup must use actual retail system message0x10a");
                require(v.i32(0x7d74)==-1 && s.battleSchedulerStart.passes==1 && s.battleMain.completedFrames==step+6 && s.battleMain.gateCalls==step+6 && !s.battleMain.schedulerPending,"Message wait must hold the original phase1 until the next gate");
                require(s.battleModels[0].clock.phase==float(step+7) && s.battleModels[5].clock.phase==float(step+7) && s.battleInit.playerBeforeModel->executions==step+7 && s.battleEnemies.objects[0]->executions==step+7,"Message wait must still execute actual embedded controllers");
                require(s.battle.actor(0).i32(0x408)==0 && s.battle.actor(5).i32(0x408)==1568 && v.i32(0x81c0)==-1 && !s.battlePersistent.random.used(),"Startup message must not schedule a turn or execute a script/RNG");
                require(s.loop.get()==eventLoop && s.loop->rootCount()==roots && s.loop->eventCount()==events,"Message wait replaced retained field root");
                for(unsigned slot=0;slot<64;++slot) require(s.actors->at(slot).words==fieldActors[slot].words,"Message wait advanced retained field actors");
            }
            require(s.frame==4350 && !s.tick().service && s.frame==4351,"Waiting poses must complete on the first gate after message closes");
            require(s.battleSchedulerStart.passes==2 && !s.battleSchedulerStart.stage && !s.battleSchedulerStart.mainPending && s.battle.view().i32(0x6dfc)==2 && !s.battle.view().u32(0x7df4),"Original phase1/2 transition and wait release differ");
            require(s.battleModels[0].clock.phase==1 && s.battleModels[5].clock.phase==1 && s.battleInit.playerBeforeModel->executions==67 && s.battleEnemies.objects[0]->executions==67 && !s.battleModels[0].placement.flip && s.battle.actor(0).u8(0x505)==1 && s.battle.actor(5).u8(0x505)==1,"Wait pose must reset sequence clocks/facing, display status and preserve object execution ownership");
            const auto message=std::find_if(s.lifecycle.begin(),s.lifecycle.end(),[](const auto& p){return p.phase=="BattleScadule.StartTopMessage";});
            const auto poses=std::find_if(s.lifecycle.begin(),s.lifecycle.end(),[](const auto& p){return p.phase=="BattleScadule.SetChrWaitAnim";});
            require(message!=s.lifecycle.end() && message->frame==4290 && poses!=s.lifecycle.end() && poses->frame==4350 && message<poses,"Actual message must precede later waiting poses");
        }
        if(!enteredScene) {
            require(s.frame==4351 && !s.battle.actor(0).u8(0x62f) && !s.battle.actor(5).u8(0x62f),"Enemy init must follow the real waiting-pose frame");
            require(!s.tick().service && s.frame==4352,"Real actor init start did not finish its Main frame");
            auto v=s.battle.view();
            for(unsigned slot=0;slot<13;++slot) require(v.u8(0x8b8d+slot)==(slot<=5?1:0),"Main must mark indexed init flags before starting the first real hook");
            require(v.i32(0x81c0)==0 && v.i32(0x8130)==0 && v.u32(0x81e0)==6854 && v.u32(0x81e4)==0xff
                && !s.battle.actor(0).u8(0x62f) && !s.battle.actor(5).u8(0x62f),"Starting hook0 executed it on the same frame or fabricated its entry");
            require(!s.tick().service && s.frame==4353,"Real busy script frame did not complete its Main tail");
            require(v.i32(0x81c0)==-1 && v.i32(0x8130)==0 && v.u32(0x81e0)==6854 && v.u32(0x81e4)==0xff
                && v.i32(0x81d8)==5 && v.i32(0x81dc)==5 && s.battle.actor(0).u8(0x62f)==1 && s.battle.actor(5).u8(0x62f)==1,
                "Mode0 END_ACTION must pop only the live frame and preserve saved PC/owner/selected/sequence");
            require(s.battle.actor(0).i32(0x408)==0 && s.battle.actor(5).i32(0x408)==1568
                && !s.battlePersistent.random.used(),"Enemy init reset ATB, ran damage or consumed RNG");
        }
        if(!enteredScene) {
            require(!s.tick().service && s.frame==4354,"First real field calculation/gauge pass did not finish");
            auto v=s.battle.view();const auto enemy=s.battle.actor(5);
            require(s.battle.actor(0).i32(0x408)==16 && enemy.i32(0x408)==1584 && enemy.i32(0x410)==0 && enemy.i32(0x414)==11 && enemy.u32(0xbc)==0x100000 && v.i32(0x7dc0)==1 && v.i32(0x14c)==344 && v.i32(0x150)==344,"Frame4353 original calculation/status/gauge/charge stores differ");
            require(!s.tick().service && s.frame==4355,"Real enemy charge pass did not finish");
            require(s.battle.actor(0).i32(0x408)==32 && enemy.i32(0x410)==16 && enemy.u32(0xbc)==0x200000 && v.i32(0x8058)==0 && v.i32(0x805c)==1 && v.u64(0x8060)==battleActorHandle(5) && v.i32(0x7dc0)==2,"Frame4354 original ready-queue stores differ");
            require(!s.tick().service && s.frame==4356,"Real enemy turn start did not finish its deferred frame");
            require(v.i32(0x8058)==1 && v.i32(0x805c)==1 && !v.u64(0x8060) && enemy.i32(0x19c)==1 && enemy.u32(0xbc)==0x2200000 && v.i32(0x7e80)==0 && v.i32(0x81c0)==0 && v.u32(0x81e0)==6795 && v.i32(0x81d0)==4 && v.i32(0x81d8)==5 && s.battleScriptRuntime.instructions==35,"Frame4355 must pop queue and push real enemy turn without executing it yet");
            require(!s.tick().service && s.frame==4357 && s.battleScriptRuntime.instructions==38 && s.battle.view().u32(0x81e0)==6827 && s.battle.view().u32(0x8134)==1 && s.battle.view().i32(0x8138)==5 && s.battle.actor(5).i32(0x508)==18 && s.battlePersistent.random.used()==1,"Actual TARGET/ACTION did not yield with real pending actor ownership");
        }
        bool stopped=false;try {s.tick();} catch(const Unsupported& e) {stopped=std::string(e.what()).find("before ChrActionExec active action dispatch")!=std::string::npos;}
        require(stopped,"expected retained real battle request");const auto& loc=s.loop->trace().back();
        std::cout<<"BOUNDARY frame="<<s.frame<<" event="<<loc.event<<" block="<<loc.block<<" offset="<<loc.sourceOffset<<'\n';
        require(s.frame==4357 && s.mapId==300 && loc.event==257 && loc.block==11 && loc.sourceOffset==406 && s.battleGame.current==4 && s.scene.eventMode->current==0x40004 && s.scene.eventMode->next==0x40100,"exact live battle fade boundary/source request");
        require(s.battleFade.frames==10 && s.battleFade.groupPreparations==10 && !s.battleFade.mainPending && s.battleMain.schedulerPending && s.battleMain.completedFrames==72 && s.battleMain.groupPreparations==72 && s.battleMain.gateCalls==73 && s.battle.view().i32(0x6de8)==2 && s.battle.view().i32(0x6dec)==2 && s.battle.view().u32(0x7dbc)==83 && !s.battle.view().u64(0x6df0) && !s.battle.view().u32(0x6df8) && s.battle.view().i32(0x816c)==48 && s.battle.view().i32(0x8170)==1 && s.battle.view().u64(0x8198)==21,"Exact state2 caller adoption/group ownership before ChrActionExec active action dispatch differs");
        require(!s.pendingService,"Native battle packet must not remain pending");
        require(s.battleSceneActorPrefixApplied && s.battle.view().u32(0x8bb0)==3,"Real BattleSceneInit prefix/field return mode not installed");
        if(!enteredScene) {
            for(unsigned slot=0;slot<13;++slot) {
                const auto a=s.battle.actor(slot);
                require(a.u8(0)==(slot==0 || slot==5?1:0) && a.i32(4)==int(slot) && a.i32(0xa8)==100 && a.i32(0x13c)==100 && a.i32(0x140)==32 && a.i32(0x164)==(slot==0 || slot==5?20:-1),"Original scene actor reset/player/enemy completion differs");
                if(slot && slot!=5) require(a.i32(0x18)==-1,"Uncreated actor member state changed");
            }
            require(s.battle.at(0x7fe8)==0 && s.battle.at(0x8058)==1 && s.battle.at(0x6ce8)==0,"Original scene queues/wait reset differs");
            require(s.lifecycle.back().frame==4357 && s.battleEnemyRowsChecked && s.battleStartATB.completed && s.battleStartATB.nextActor==13 && s.battleAppearance.completed && s.battleInit.statusCompleted && s.battleInit.backgroundCompleted && s.battleInit.fieldElementReset && s.battleInit.formationInitChecked && s.battleInit.prefixApplied && s.battleInit.partyCompleted && s.battleInit.nextPartySlot==5 && s.battleEnemies.completed && s.battleEnemies.next==1,"Live InitBtl/fade/caller completion not recorded");
            const auto phase=[&](const char* name) {return std::find_if(s.lifecycle.begin(),s.lifecycle.end(),[&](const auto& p){return p.phase==name;});};
            require(phase("InitBtl.complete")!=s.lifecycle.end() && phase("InitBtl.complete")->frame==4274 && phase("InitBtl.complete")<phase("BattleScene.fadeIn"),"Actual initializer completion must precede the ten later fade frames");
            require(phase("InitBtl.enemiesComplete")<phase("InitBtlStatus.complete") && phase("InitBtlStatus.complete")<phase("InitBtl.ambushDebt") && phase("InitBtl.ambushDebt")<phase("InitBtl.backgroundTexture12") && phase("InitBtl.backgroundTexture12")<phase("InitBtl.fieldElementReset") && phase("InitBtl.fieldElementReset")<phase("InitBtl.formationInitHookAbsent") && s.battle.view().i32(0x7e88)==59 && s.battle.view().i32(0x7e80)==0 && s.battle.view().i32(0x7e84)==0 && s.battle.view().i32(0x6dfc)==2,"Original initializer order/timing/debt or later phase boundary differs");
            require(phase("InitBtl.formationInitHookAbsent")<phase("AppearBtlCharacter.complete"),"Appearance must follow the actual formation hook gate");
            require(phase("AppearBtlCharacter.complete")<phase("CheckEnemyPosition.complete") && phase("CheckEnemyPosition.complete")<phase("SetStartATB.complete"),"Rows and timing must follow appearance in original order");
            require(phase("SetStartATB.complete")<phase("InitBtl.ReserveBGM") && phase("InitBtl.ReserveBGM")<phase("InitBtl.tailScalars") && phase("InitBtl.tailScalars")<phase("InitBtl.resetMemoryListType") && phase("InitBtl.resetMemoryListType")<phase("InitBtl.AnmManager.Exec") && phase("InitBtl.AnmManager.Exec")<phase("InitBtl.ObjManager.Exec") && phase("InitBtl.ObjManager.Exec")<phase("InitBtl.complete"),"Original tail/manager order differs");
            require(s.battleInitTail.completed && s.battleInitTail.result==1 && s.battleInitTail.objectOrder==std::vector<int>{31,30} && s.battleAllocationTags.current==1 && !s.battleAllocationTags.count && s.battleGame.softReservation==std::optional<std::array<int,2>>({0,0}),"Live initializer return, allocation tags or caller soft reservation differs");
            require(!s.battle.view().u32(0x6e08) && !s.battle.view().u64(0x6e00) && s.battle.view().u32(0x6dfc)==2,"Fade/caller adoption must preserve initialized gameplay phase work");
            require(s.scene.soundReservation && s.scene.soundReservation->id==31 && s.scene.soundReservation->mode==0 && !s.scene.soundReservation->sourceFlag1c && !s.scene.soundReservation->restart && !s.scene.playingBgm,"Battle BGM reservation must preserve unknown playback");
            require(s.battleInit.playerBeforeModel->executions==73 && s.battleEnemies.objects[0]->executions==73 && s.battleModels[0].presentation.valid && s.battleModels[5].presentation.valid && s.battleModels[0].presentation.position==std::array<float,3>{400,80,0} && s.battleModels[5].presentation.position==std::array<float,3>{156,140,0} && s.battleModels[0].presentation.flip==0 && s.battleModels[5].presentation.flip==0 && s.battleEnemies.templates[0].controllers[0].clock.phase==0,"Manager cached transform, clock ownership or counter differs");
            require(s.resources.battleBackground() && s.resources.battleBackgroundKey()==std::array<int,2>{0,0} && s.resources.battleBackground()->source.filename()=="btlbg0_0.png" && s.resources.palette.controllers.texture(12).valid && !s.battle.view().u64(0x154) && !s.battle.view().u32(0x15c) && s.battle.view().i32(0x81c0)==0 && !s.battle.view().u32(0x7df4) && !s.battle.view().u32(0x7df8),"Native background/field-element/no-init-script/appearance wait ownership");
            require(s.battleInit.playerBeforeModel && s.battleInit.playerBeforeModel->index==31 && s.battleInit.playerBeforeModel->actorSlot==0 && s.battleInit.playerBeforeModel->memberId==0 && s.battleInit.playerBeforeModel->present && s.battleInit.playerBeforeModel->active && !s.battleInit.playerBeforeModel->autoRelease && s.battleInit.playerBeforeModel->complete,"Original Sol object owner/flags not retained");
            const auto player=s.battle.actor(0);
            require(player.u64(0x648)==32 && player.i32(0x10)==0 && player.i32(0x640)==80 && player.i32(0x30)==71 && player.i32(0x38)==21 && player.i32(0x4c)==12,"Real Sol object binding/vitals/position/stat prefix differs");
            require(player.i32(0x2b0)==4 && player.i32(0x2b4)==1 && player.i32(0x2b8)==2 && player.i32(0x2bc)==3 && player.i32(0x2c0)==4 && player.i32(0x2c4)==-1,"Actual Sol battle command list differs");
            for(unsigned command=1;command<=4;++command) require(player.u8(0x3b4+command)==1,"Actual Sol command enable flag differs");
            require(player.u8(0x628)==1 && player.u8(0x834)==0 && player.u32(0x838)==UINT32_MAX && player.i32(0x164)==20 && player.i32(0x168)==0 && player.i32(0x16c)==2 && player.i32(0x170)==0 && player.i32(0x160)==1 && s.battle.view().u32(0x7dfc)==1 && s.battle.view().u32(0x7e00)==1,"Real player/enemy count differs");
            const auto& model=s.battleModels[0];
            const auto& placement=model.placement;const auto& liveObject=s.scene.effects->objects[31];
            require(player.i32(0x608)==-1 && !player.u8(0x504) && player.u8(0x505)==1 && !player.u8(0x506) && player.i32(0x638)==0 && player.i32(0x63c)==400 && player.i32(0xa0)==0 && placement.home==std::array<float,3>{400,80,0} && placement.current==placement.home && placement.flip==0 && !placement.moving && liveObject.x==400 && liveObject.y==80,"Actual Sol appearance stack/wait/home/current/facing differs");
            std::cout<<"PLAYER_MODEL image="<<player.i32(0x20)<<" palette="<<player.i32(0x24)<<" sub="<<player.i32(0x1c)<<" references="<<model.textures.size()<<" sequence="<<model.clock.sequence<<" phase="<<model.clock.phase<<" rate="<<model.clock.rate<<" exec="<<model.clock.enabled<<" draw="<<model.visible<<" mode18="<<model.mode18<<" shared_sizes="<<model.sharedSizes<<" priorities="<<model.objectPriority<<','<<model.animationPriority<<" box="<<model.box[0]<<','<<model.box[1]<<'\n';
            require(player.i32(0x20)==13 && player.i32(0x24)==0 && player.i32(0x1c)==0 && model.data && model.textures==std::vector<int>{14} && model.clock.sequence==0 && model.clock.phase==7 && model.clock.rate==1 && model.clock.enabled && model.visible && !model.mode18 && model.sharedSizes && model.objectPriority==2 && model.animationPriority==2 && model.box==std::array<float,2>{32,48},"Real embedded Sol controller/image state differs");
            require(s.resources.battleCharacters()[0] && s.resources.battleCharacters()[0]->source.filename()=="fldchr13_0.png" && s.resources.palette.controllers.texture(14).valid && s.resources.palette.controllers.texture(14).color.blend==0x2100 && !s.resources.palette.controllers.controller(14).flags,"Real Sol image/original status palette not owned");
            require(s.battle.view().i32(0x7de0)==90 && s.battle.view().i32(0x7de4)==32 && s.battlePersistent.random.used()==1,"Actual New Game timing/RNG provenance differs");
            require(s.battleScene.initialized && s.battleScene.script.references==1 && s.battleOpeningStage,"Real script/UI/stop raster ownership not installed");
            require(s.battleScene.script.bytes.data==Bytes::load(root/"bsc.dat").data,"Real BattleSceneInit used a synthetic battle script");
            require(s.resources.referenceRange()==std::array<int,2>{35,511} && !s.resources.palette.controllers.texture(108).valid && !s.resources.chips()[0],"Original shared battle texture release did not execute");
            require(s.scene.effects->objectPool.free.size()==30 && s.scene.effects->objectPool.used==std::vector<int>{31,30} && s.scene.effects->controllerPool.free.size()==256 && s.scene.effects->animationPool.free.size()==1024 && s.scene.effects->particlePool.free.size()==512,"Original battle allocator/player/enemy ownership differs");
            const auto enemy=s.battle.actor(5);const auto& enemyModel=s.battleModels[5];const auto& record=s.battleEnemies.objects[0];
            require(enemy.i32(0x608)==0 && enemy.u8(0x504)==1 && enemyModel.placement.home==std::array<float,3>{156,140,0} && enemyModel.placement.current==enemyModel.placement.home && !enemyModel.placement.flip && !enemyModel.placement.moving && s.scene.effects->objects[30].x==156 && s.scene.effects->objects[30].y==140,"Actual enemy appearance stack/current position/facing differs");
            require(record && record->index==30 && record->enemyId==48 && record->actorSlot==5 && record->rawPosition==std::array<int,2>{140,116} && record->complete && !record->autoRelease && enemy.u64(0x648)==31 && enemy.i32(0x10)==48 && enemy.i32(0x14)==1 && enemy.i32(0x18)==48,"Actual enemy owner/association differs");
            require(enemy.i32(0x28)==2 && enemy.i32(0x30)==43 && enemy.i32(0x38)==5 && enemy.i32(0x68)==11 && enemy.i32(0x63c)==156 && enemy.i32(0x640)==140 && enemy.i32(0x20)==532 && enemy.i32(0x24)==0 && enemy.i32(0x1c)==2 && enemy.u8(0x628)==1 && enemy.u8(0x834)==0 && enemy.u32(0x838)==UINT32_MAX,"Actual enemy numeric/model/position state differs");
            std::cout<<"BATTLE_START_ATB SolSPD="<<player.i32(0x68)<<" base="<<s.battle.view().i32(0x7e8c)<<" SolGauge="<<player.i32(0x408)<<'/'<<player.i32(0x40c)<<" enemyGauge="<<enemy.i32(0x408)<<'/'<<enemy.i32(0x40c)<<" enemyRow="<<enemy.i32(0xa0)<<" RNG="<<s.battlePersistent.random.used()<<" before ChrActionExec active action dispatch\n";
            require(player.i32(0x68)==12 && s.battle.view().i32(0x7e8c)==12 && player.i32(0x408)==32 && player.i32(0x40c)==1440 && enemy.i32(0x408)==1584 && enemy.i32(0x40c)==1568 && !enemy.i32(0xa0) && player.i32(0x13c)==100 && enemy.i32(0x13c)==100,"Actual start26 sneak gauges/base/front row/delay differ");
            require(enemyModel.data && enemyModel.data==s.battleEnemies.templates[0].controllers[0].data && enemyModel.textures==std::vector<int>{19} && enemyModel.textures.data()!=s.battleEnemies.templates[0].controllers[0].textures.data() && enemyModel.clock.phase==7 && enemyModel.clock.rate==1 && enemyModel.clock.enabled && enemyModel.visible && enemyModel.box==std::array<float,2>{32,48} && enemyModel.animationPriority==1 && s.resources.battleEnemies()[0] && s.resources.battleEnemies()[0]->source.filename()=="fldchr20_0.png" && s.resources.palette.controllers.texture(19).valid,"Actual enemy image/template/copied object ownership differs");
            require(enemy.i32(0x164)==20 && enemy.i32(0x168)==0 && enemy.i32(0x16c)==2 && enemy.i32(0x160)==1 && !enemy.u32(0x9c) && s.battle.view().u64(0x8198)==21 && !s.battle.view().u64(0x81a0),"Actual enemy equipment/automatic status/cached item differs");
            require(s.battleScene.list->buttons[1]->text=="AUTO" && !s.battleScene.list->buttons[1]->selected && s.battleScene.list->buttons[2]->text=="PAUSE" && s.battleScene.list->buttons[3]->text=="ESCAPE" && s.battleScene.autoMode->text=="Auto Mode","Actual localized battle menu ownership differs");
            battleWords=s.battle.words;enteredScene=true;
        } else require(s.battle.words==battleWords,"Retained SceneInit retry mutated initialized prefix");
        require(s.battle.view().u32(0x7de8)==26 && s.battle.view().u8(0x6e35)==0 && s.battle.view().u32(0x8bc0)==1000,"Scene prefix changed encounter flags/script/Auto");
        require(&s.battlePersistent.monsters.at(48)==enemyDefinition && &s.battlePersistent.members.at(0)==sol && sol->words==solWords,"Retained battle entry rebuilt tables or persistent member");
        require(s.scene.money->wallets==std::array<std::int32_t,2>{300,0} && s.banks.inventory->stock(418)==0,"boundary retry changed persistent game owners");
    };
    boundary();
    std::cout<<"ENCOUNTER formation="<<s.battle.at(0x7dc4)<<" start_flags="<<s.battle.at(0x7de8)<<" flags="<<s.battle.at(0x7dd4)<<" script="<<s.battle.at(0x8bc0)<<" enemy="<<s.battle.at(0x6cf0)<<" effect_start="<<startEffect<<" effect_release="<<releasedEffect<<" game_mode="<<s.battleGame.current<<" player_saved="<<s.banks.variable(0,10)<<','<<s.banks.variable(0,11)<<" caller="<<s.banks.variable(0,60)<<'\n';
    std::cout<<"BATTLE_TABLES items="<<s.battlePersistent.items.size()<<" magic="<<s.battlePersistent.magic.size()<<" monsters="<<s.battlePersistent.monsters.size()<<" enemy48_level="<<unsigned(enemyDefinition->view().u8(8))<<" hp="<<enemyDefinition->view().i32(0xc)<<" persistent_members="<<s.battlePersistent.members.size()<<'\n';
    std::cout<<"BATTLE_MEMBERS same21 owners through real opening; Sol level3 HP="<<sol->view().i32(0x118)<<" MP="<<sol->view().i32(0x11c)<<" ATK="<<sol->view().i32(0x20c)<<" hit="<<sol->view().i32(0x210)<<" Counter="<<sol->view().u16(0x304)<<" Sol actor0 and enemy48 actor5 present; other11 slots absent\n";
    std::cout<<"BATTLE_PLAYER live setup applied once; time90/message32; Sol actor0/member0/object31/baseY80; texture14 image13/palette0/sub0; commands1,2,3,4 enabled; hand20/type2; player completion count1\n";
    std::cout<<"BATTLE_ENEMY live enemy48 actor5/object30/handle31; raw140,116 centre156,140; texture19 image532=>fldchr20_0/sub2; HP43 MP5 SPD11 hand20/type2; enemy count1; no RNG\n";
    std::cout<<"BATTLE_INITIATIVE live Sol level3/enemy48 level2; forced start26; escape_frames59; enemy_turns0; phase0; no RNG\n";
    std::cout<<"BATTLE_BACKGROUND native texture12 btlbg0_0 650x398; field element0/0/0; script1000 hook0=-1 skipped during InitBtl; main body executed on4353\n";
    std::cout<<"BATTLE_STARTUP InitBtl returned1 at4274; fade started4275; retained4357 before ChrActionExec active action dispatch; current/requested2/2; BGM31 unknown playback; allocation tag1/stack0; standalone0; object order31,30; embedded phases7,7 counters73,73; template phase0; target RNG1\n";
    std::cout<<"BATTLE_APPEARANCE Sol current/home400,80 flip0/pose0; enemy48 current/home156,140 flip0; Sol stack=-1/enemy stack=0; active/non-auto-release objects; wait0/flags0; 73 embedded Execs; no movement; target RNG1; retained before ChrActionExec active action dispatch\n";
    std::cout<<"BATTLE_FADE frames=10 groups=10 current/requested=2/2 timer=0 scene_counter=83 enemy_group=48/1 wait=0/0 clocks=7,7 executions=73,73 RNG=1 retained before ChrActionExec active action dispatch\n";
    std::cout<<"BATTLE_MAIN frames=72 gates=73 groups=72 BCframe=72 scene_counter=83 wait=0/0 phase=2 clocks=7,7 executions=73,73 object_order=31,30 RNG=1 retained4357 before ChrActionExec active action dispatch\n";
    std::cout<<"BATTLE_SCHEDULER_START message=0x10a Sneak attack! frame4290 timer60/59; close4349; wait poses0,5 at4350; passes=8; phase2/main pending; retained4357 before ChrActionExec active action dispatch; real hook0 and formation1000 monitor; no combat; target RNG1\n";
    require(s.battleScriptRuntime.instructions==38 && s.battleScriptRuntime.completedFrames==4 && s.battle.view().i32(0x81c0)==0 && s.battle.view().i32(0x8130)==2 && s.battle.view().u32(0x81e0)==6827 && s.battle.view().u32(0x81e4)==100 && s.battle.view().i32(0x81d8)==5 && s.battle.view().i32(0x81dc)==5 && s.battleSchedulerMain.stage==0 && s.battleSchedulerStart.passes==8,"Actual enemy turn frame/deferred execution boundary differs");
    require(s.battleScriptRuntime.cursor==6827 && s.battleScriptRuntime.trace.size()==38 && s.battleScriptRuntime.trace.back().completed && s.battle.actor(5).i32(0x19c)==1 && s.battle.actor(0).i32(0x19c)==0 && s.battle.actor(5).u32(0xbc)==0x2200000 && s.battle.actor(5).i32(0x410)==16 && s.battle.actor(5).i32(0x414)==11 && s.battle.view().i32(0x7dc0)==3 && s.battle.view().i32(0x14c)==344 && s.battle.view().i32(0x150)==344,"Actual turn provenance, counter/status/charge or retained TARGET differs");
    for(unsigned i=0;i<12;++i) require(!s.battle.view().u32(0x11c+4*i) && !s.battle.view().u32(0x160+4*i),"Actual no-song tables were not rebuilt natively");
    for(unsigned i=0;i<13;++i) require(!s.battle.actor(i).u32(0x1a4) && !s.battle.view().u64(0x8060+8*i),"Counter cleanup or command-queue pop left an unexpected owner");
    std::cout<<"BATTLE_TURN charge4353; queued4354; enemy48/actor5 mode4 PC6795 started4355; tick4356 TARGET6821/ACTION6823 completed; retained4357 before ChrActionExec\n";
    require(s.battle.view().u32(0x7e9c)==1 && s.battle.view().u64(0x7ea0)==1 && s.battle.view().u32(0x7f08)==1 && s.battle.view().u64(0x7f10)==1 &&
        s.battle.view().i32(0x81f0)==2 && s.battle.view().i32(0x81f4)==0 && s.battle.actor(5).u64(0x618)==1 && s.battle.actor(5).i32(0x418)==1 &&
        s.battlePersistent.commands.size()==50 && s.battlePersistent.commands.at(1).view().u8(0x26)==1 && s.battle.view().u32(0x81c4)==1 &&
        s.battle.view().u32(0x8134)==1 && s.battle.view().i32(0x8138)==5 && s.battle.actor(5).i32(0x508)==18 && s.battle.actor(5).i32(0x50c)==2 &&
        s.battleSchedulerStart.stage==6 && s.battlePersistent.random.used()==1,"Live target/command/pending action provenance differs");
    for(unsigned k=1;k<13;++k) require(s.battle.view().i32(0x8138+4*k)==-1,"Attack request duplicated pending ownership");
    std::cout<<"BATTLE_REQUEST TARGET02 ->Sol0 handle1 lists1/1; commands50/Attack1/play1; pending1/slot5/action18/sequence2/depth0; acting1/visible0; savedPC6827; RNG1; next ChrActionExec\n";
    require(s.banks.variable(0,10)==1 && s.banks.variable(0,11)==2 && s.banks.variable(0,60)==5,"Actual story player/caller provenance");
    require(fieldReference(s.banks,5,0,2,0)==0 && fieldReference(s.banks,5,0,2,6)==1 && fieldReference(s.banks,5,0,3,0)==300,"Actual battle request party/member/money provenance");
    require(!s.scene.controlVisible && !(s.actors->at(0)[A::flags]&0x400),"Map300 keeps the controlled player hidden through the walk");
    const auto before=s.actors->slots();const auto far=s.work.farWork;
    const auto* sceneWidget=s.battleScene.widget.get();const auto* sceneList=s.battleScene.list.get();
    const auto* sceneButton=s.battleScene.autoMode.get();const auto* scriptBytes=s.battleScene.script.bytes.data.data();
    const auto scenePhases=s.battleScene.phases;const auto* retainedField=s.battleOpeningStage->pixels.rgba.data();
    const auto* retainedLoop=s.loop.get();const auto roots=s.loop->rootCount(),events=s.loop->eventCount();
    const auto* playerAnimation=s.battleModels[0].data.get();const auto playerCalls=s.battleModels[0].calls;
    const auto* playerPixels=s.resources.battleCharacters()[0]->pixels.rgba.data();const auto lifecycle=s.lifecycle;
    const auto* enemyAnimation=s.battleModels[5].data.get();const auto* enemyPixels=s.resources.battleEnemies()[0]->pixels.rgba.data();const auto enemyCalls=s.battleModels[5].calls;
    const auto* backgroundOwner=&*s.resources.battleBackground();const auto* backgroundPixels=backgroundOwner->pixels.rgba.data();
    boundary();for(unsigned i=0;i<64;++i) require(s.actors->at(i).words==before[i].words,"retry advanced retained Map300 actor");
    require(s.work.farWork==far,"retry advanced retained Map300 far work");
    require(s.battleScene.widget.get()==sceneWidget && s.battleScene.list.get()==sceneList && s.battleScene.autoMode.get()==sceneButton && s.battleScene.script.bytes.data.data()==scriptBytes && s.battleScene.script.references==1 && s.battleScene.phases==scenePhases,"Retained retry reallocated menus/script or repeated lifecycle phases");
    require(s.battleOpeningStage->pixels.rgba.data()==retainedField && s.loop.get()==retainedLoop && s.loop->rootCount()==roots && s.loop->eventCount()==events && s.battlePersistent.configCommandMemory==0,"Retained retry replaced field stage/events/settings");
    require(s.battleModels[0].data.get()==playerAnimation && s.battleModels[0].calls==playerCalls && s.battleModels[0].clock.phase==7 && s.resources.battleCharacters()[0]->pixels.rgba.data()==playerPixels && s.lifecycle.size()==lifecycle.size() && s.battleInit.nextPartySlot==5,"Retained retry reloaded/advanced player model or repeated lifecycle work");
    require(s.battleModels[5].data.get()==enemyAnimation && s.battleModels[5].calls==enemyCalls && s.battleModels[5].clock.phase==7 && s.resources.battleEnemies()[0]->pixels.rgba.data()==enemyPixels && s.battleEnemies.next==1 && s.scene.effects->objectPool.used==std::vector<int>{31,30},"Retained retry reloaded/advanced enemy owner or repeated allocation");
    require(s.battleInit.playerBeforeModel->executions==73 && s.battleEnemies.objects[0]->executions==73 && s.battleInitTail.objectOrder==std::vector<int>{31,30} && s.battleAllocationTags.current==1 && !s.battleAllocationTags.count,"Retained retry repeated manager execution or allocation-tag restore");
    require(&*s.resources.battleBackground()==backgroundOwner && s.resources.battleBackground()->pixels.rgba.data()==backgroundPixels && s.battleInit.formationInitChecked,"Retained retry reloaded background or repeated script gate");
    std::cout<<"SCENE_RETRY same menu/script/stage/event owners; script_refs=1 field_roots="<<roots<<" field_events="<<events<<" command_memory="<<s.battlePersistent.configCommandMemory<<'\n';
    const auto& location=s.loop->trace().back();
    std::cout<<"LIVE frame="<<s.frame<<" map="<<s.mapId<<" generation="<<s.mapGeneration<<" event="<<location.event<<" block="<<location.block<<" offset="<<location.sourceOffset<<" control_member="<<s.controlMember<<" completion_frame="<<completionFrame<<" request_frame="<<requestFrame<<" wallets="<<s.scene.money->wallets[0]<<','<<s.scene.money->wallets[1]<<'\n';
    const auto index=mapPackIndex(Bytes::load(root/"mpkh0.dat"));
    const auto entry=std::find_if(index.begin(),index.end(),[](const auto& e){return e.mapId==10000;});
    require(entry!=index.end(),"Common map provenance");
    const auto commons=fieldEvents(mapPackChunk(Bytes::load(root/("mpk0_"+std::to_string(entry->pack)+".dat")),*entry));
    const auto ev=std::find_if(commons.begin(),commons.end(),[&](const auto& e){return e.id()==location.event;});
    require(ev!=commons.end(),"retained instruction must be a real common event");std::cout<<"PACKET ";
    require(ev->commands.at(location.block).bytes==std::vector<std::uint8_t>{0x50,1,0,0,1,0,1,1,0,2,1,0,3,1,0,4,1,0,5,1,0,6,0},"Exact real indirect battle request including retained trailing byte");
    for(auto b:ev->commands.at(location.block).bytes) std::cout<<std::hex<<std::setfill('0')<<std::setw(2)<<int(b);
    std::cout<<std::dec<<'\n';
    for(unsigned i=0;i<64;++i) if(s.actors->at(i)[A::id]!=-1) {
        const auto& a=s.actors->at(i);std::cout<<"actor slot="<<i<<" id="<<a[A::id]<<" image_slot="<<a[A::image]<<" animation="<<a[A::header40]<<" sequence="<<a[A::anime]<<" state="<<a[A::state]<<" flags="<<a[A::flags]<<" tile="<<a[A::x]<<','<<a[A::y]<<" pixels="<<a[A::pixelX]<<','<<a[A::pixelY]<<" z="<<a[A::z]<<" origin="<<a[A::origin]<<'\n';
    }
    for(unsigned i=0;i<16;++i) {const auto& r=s.resources.resourceImages()[i];if(r.owners) std::cout<<"resource slot="<<111+i<<" image="<<r.image<<" palette="<<r.palette<<" registry_refs="<<r.owners<<" texture_owned="<<bool(r.asset)<<'\n';}
}
}
int main(int argc,char** argv) {
    int pass=0,fail=0;
    try {
        require(argc==3,"Expected lifecycle ARM fixture and retail assets");std::ifstream file(argv[1]);std::string line;
        std::getline(file,line);require(line=="SERAPH_MAP_LIFECYCLE_ARM_V1","lifecycle fixture version");
        std::getline(file,line);const auto c=bytes(line);std::getline(file,line);const auto types=bytes(line);
        int rows=0;while(std::getline(file,line)) if(!line.empty()) {try {player(line,c,types);++pass;} catch(const std::exception& e) {++fail;std::cout<<"FAIL player "<<rows<<": "<<e.what()<<'\n';}++rows;}
        require(rows==64,"InitPlayer fixture inventory");
        resourceOwnership();++pass;effectOwnership();++pass;missingCharacterImage();++pass;opening(argv[2]);++pass;
    } catch(const std::exception& e) {++fail;std::cout<<"FAIL "<<e.what()<<'\n';}
    std::cout<<pass<<" map-lifecycle cases, "<<fail<<" failures\n";return fail?1:0;
}
