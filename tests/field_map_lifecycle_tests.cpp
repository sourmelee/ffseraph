#include "field_story.h"
#include <algorithm>
#include <fstream>
#include <iostream>
#include <sstream>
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
    const auto messages=storyMessages(Bytes::load(root/"msg0.msd"),1);
    s.scene.sentenceLayout=[&](int id,int width){return sentenceLines(messages.records.at(std::size_t(id)).text,width,[](const auto& text){return int(text.size())*10;});};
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
    auto boundary=[&] {
        bool stopped=false;try {s.tick();} catch(const Unsupported& e) {stopped=std::string(e.what()).find("Unimplemented field opcode 94")!=std::string::npos;}
        require(stopped,"expected retained common dungeon-reset instruction");const auto& p=s.loop->trace().back();
        require(s.frame==833 && p.event==261 && p.block==13 && p.sourceOffset==2591,"exact destination unsupported event boundary");
    };
    boundary();const auto& location=s.loop->trace().back();
    std::cout<<"LIVE frame="<<s.frame<<" map="<<s.mapId<<" event="<<location.event<<" block="<<location.block<<" offset="<<location.sourceOffset<<" opcode=94 control_member="<<s.controlMember<<" rng_draws="<<s.randomDraws<<'\n';
    require(s.loop->rootWaiting(10) && s.scene.eventMode->next==0x20100 && s.scene.eventMode->nextParameter==10,"live actor wait/root mode");
    require(s.actors->at(0)[A::speed]==-1 && s.scene.playerAnimationDuration==Bytes::load(root/"field_constant.dat").u8(0x11e),"parallel common player speed/duration");
    require(s.lookActorSlot==7 && s.actors->at(std::size_t(s.lookActorSlot))[A::id]==8 && s.scene.controlEventId==125 && s.banks.controlMotion->eventId==125,"camera target must not replace control/trigger actor");
    require(s.work.selection[12]==70 && s.work.selection[13]==40 && s.work.selection[14]==70 && s.work.selection[15]==0 && s.work.selection[16]==0,"zero-duration oblique state");
    require(s.map.scriptFlags==0 && !s.map.optionDc33 && !s.map.clampCamera && s.banks.map->flags[0] && !s.banks.map->flags[1],"map flag operation changed unrelated serialized mirrors");
    require(s.scene.fade.duration==60 && s.scene.fade.progress==60 && s.scene.fade.state==1 && s.scene.fade.nextState==1,"fade request or premature destination frame tail");
    std::cout<<"view look_slot="<<s.lookActorSlot<<" look_actor=8 oblique="<<s.work.selection[12]<<" previous="<<s.work.selection[13]<<" target="<<s.work.selection[14]<<" flags="<<s.map.scriptFlags<<" dc33="<<s.map.optionDc33<<'\n';
    require(s.banks.flag(0,10) && s.banks.flag(0,11),"Map101 boot event did not run");
    for(int id:{6,9}) require(s.actors->at(*s.actors->find(id))[A::state]==2,"initial destination appearance");
    const auto& moving=s.actors->at(7);
    require(moving[A::id]==8 && moving[A::state]==4 && moving[A::eventOwner]==10 && moving[A::frequency]==4 && moving[A::commandIndex]==1 && moving[A::commandCount]==14 && moving[A::action]==2 && moving[A::elapsed]==0 && moving[A::duration]==14 && moving[A::facing]==0 && moving[A::moveDirection]==0,"live actor8 first command setup");
    require(moving[A::x]==12 && moving[A::y]==34 && moving[A::pixelX]==400 && moving[A::pixelY]==1104 && s.actors->commands(7)==std::array<std::int32_t,32>{},"queue bytes or premature actor movement");
    const auto movingBefore=moving.words;
    const auto actor6=*s.actors->find(6);const auto saved=s.actors->at(actor6);
    require(saved[A::flags]==18442 && saved[A::z]==64 && !s.resources.palette.targets.actors[actor6].active,"actor6 visibility/elevation");
    require(saved[A::layer]==0 && saved[A::x]==0 && saved[A::y]==21 && saved[A::pixelX]==16 && saved[A::pixelY]==688 && saved[A::origin]==0x21500 && saved[A::moveDirection]==3 && saved[A::facing]==3,"actor6 native position bookkeeping");
    require(s.characterAnimations[actor6].data && s.resources.characters()[1].owners==1 && s.resources.characters()[1].asset,"hidden actor lost animation/image ownership");
    boundary();require(s.actors->at(actor6).words==saved.words && moving.words==movingBefore,"retry changed retained actor state");
    for(unsigned i=0;i<64;++i) if(s.actors->at(i)[A::id]!=-1) {
        const auto& a=s.actors->at(i);std::cout<<"actor slot="<<i<<" id="<<a[A::id]<<" image_slot="<<a[A::image]<<" animation="<<a[A::header40]<<" sequence="<<a[A::anime]<<" state="<<a[A::state]<<" flags="<<a[A::flags]<<" tile="<<a[A::x]<<','<<a[A::y]<<" pixels="<<a[A::pixelX]<<','<<a[A::pixelY]<<" z="<<a[A::z]<<" origin="<<a[A::origin]<<'\n';
    }
    for(unsigned i=0;i<16;++i) {const auto& r=s.resources.resourceImages()[i];if(r.owners) std::cout<<"resource slot="<<111+i<<" image="<<r.image<<" palette="<<r.palette<<" refs="<<r.owners<<'\n';}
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
