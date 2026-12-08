#include "field_walk.h"
#include <iostream>
#include <algorithm>
using namespace seraph;
namespace {
int checks=0,failures=0;
void check(bool ok,const char* name) {++checks;if(!ok) ++failures;std::cout<<(ok?"PASS ":"FAIL ")<<name<<'\n';}
template<class F> void rejects(F fn,const char* name) {bool ok=false;try {fn();} catch(const std::runtime_error&) {ok=true;}check(ok,name);}
void le(Bytes& b,std::size_t p,unsigned n) {for(unsigned i=0;i<4;++i) b.data.at(p+i)=std::uint8_t(n>>(8*i));}
void synthetic() {
    Bytes b;b.data.resize(90);b.data[3]=85;b.data[9]=2;b.data[11]=1;b.data[25]=2;
    b.data[26]=1;b.data[27]=1;b.data[28]=1;b.data[29]=16;b.data[30]=16;b.data[31]=1;
    b.data[33]=1;b.data[36]=16;b.data[37]=16;b.data[39]=1;
    b.data[40]=4;b.data[41]=1;b.data[42]=7; // First layer words 0x104,7.
    b.data[44]=11;b.data[45]=12;b.data[46]=1;b.data[47]=2; // A before B.
    b.data[48]=6;b.data[50]=9;
    b.data[55]=0;b.data[56]=0;b.data[57]=3; // Spawn facing3.
    b.data[58]=19;b.data[60]=20;b.data[72]=1;b.data[75]=1;b.data[13]=32;
    auto parsed=fieldTileMap(b);
    check(parsed.layers.size()==2 && parsed.layers[0].tiles==std::vector<std::uint16_t>{260,7} && parsed.layers[1].tiles==std::vector<std::uint16_t>{6,9},"map words retain LE slot/index and separate layer order");
    check(parsed.layers[0].attributes==std::vector<std::uint8_t>{11,12} && parsed.layers[0].effects==std::vector<std::uint8_t>{1,2},"serialized attribute planes retain A then B order");
    check(parsed.layers[0].wrapX && !parsed.layers[0].wrapY && !parsed.layers[1].wrapX && parsed.layers[1].wrapY && parsed.layers[0].scrollX==16,"wrap uses serialized bytes5/6, not numeric scroll bytes3/4");
    check(parsed.start.direction==3 && parsed.images.ids==std::array<int,2>{19,20} && parsed.overhead==1,"tile parser agrees with existing spawn/image offsets");
    check(parsed.clampCamera && parsed.outsideTile==32,"map camera clamp and outside tile are retained from original header");
    b.data[3]=44;rejects([&]{fieldTileMap(b);},"tile planes cannot consume event records");
    Bytes cap;cap.data.resize(30);le(cap,0,1);le(cap,4,12);le(cap,8,30);cap.data[13]=2;
    cap.data[17]=5;cap.data[18]=0x80;cap.data[19]=1;cap.data[20]=2;cap.data[24]=15;
    auto attrs=fieldChipAttributes(cap,0);
    check(attrs.size()==2 && attrs[0].a==5 && attrs[0].b==0x800102 && attrs[1].a==15,"chip reader keeps BE wordA and all24 bits of wordB");
    rejects([&]{fieldChipAttributes(cap,1);},"chip reader rejects missing sheet");
    cap.data[13]=3;rejects([&]{fieldChipAttributes(cap,0);},"chip count cannot consume section tail/next section");
    FieldTileMap map;map.start.width=3;map.start.height=3;map.layers.resize(1);
    map.layers[0].enabled=true;map.layers[0].tiles.assign(9,0);
    std::array<std::vector<FieldChip>,2> chips;chips[0]={{15,0},{15,0}};
    check(fieldMapPass(map,chips,0,1,1,0) && fieldMapPass(map,chips,0,1,1,1) && fieldMapPass(map,chips,0,1,1,2) && fieldMapPass(map,chips,0,1,1,3),"open tiles permit all cardinal crossings");
    check(!fieldMapPass(map,chips,0,1,0,0) && !fieldMapPass(map,chips,0,1,2,1) && !fieldMapPass(map,chips,0,0,1,2) && !fieldMapPass(map,chips,0,2,1,3),"original direction0 up/1 down and all edges clamp");
    map.layers[0].tiles[1]=1;chips[1]={{15,0}};
    chips[0][1].a=13; // Up destination cannot exit down.
    check(!fieldMapPass(map,chips,0,1,1,0),"nonzero destination nibble still blocks wrong incoming direction");
    chips[0][1].a=15;chips[0][0].a=14;
    check(!fieldMapPass(map,chips,0,1,1,0),"source outgoing direction is also required");
    chips[0][0].b=2;
    check(fieldMapPass(map,chips,0,1,1,0),"source effect2 opens outgoing pass bits");
    chips[0][1]={0,2};
    check(fieldMapPass(map,chips,0,1,1,0),"destination effect2 overrides directional walls");
    chips[0][1]={15,1};
    check(!fieldMapPass(map,chips,0,1,1,0),"destination effect1 overrides open directions");
    chips[0][1]={15,32};
    check(fieldMapPass(map,chips,0,1,1,0),"counter flag32 is not itself a collision wall");
    map.layers[0].effects.assign(9,0);map.layers[0].effects[1]=1;
    check(!fieldMapPass(map,chips,0,1,1,0),"map effect plane overrides chip effects when nonzero");
    map.layers[0].effects[1]=2;chips[0][1]={0,1};
    check(fieldMapPass(map,chips,0,1,1,0),"effect table index2 is force-pass");
    map.layers[0].effects[1]=19;rejects([&]{fieldMapPass(map,chips,0,1,1,0);},"unknown effect index stops");
    map.layers[0].effects.clear();chips[0][1]={15,4};check(fieldMapPass(map,chips,0,1,1,0),"map-only collision ignores layer metadata; motor retains the layer-transition boundary");
    map.layers[0].wrapX=true;map.retainLegacyWrapBoundary=true;
    rejects([&]{fieldMapPass(map,chips,0,1,1,3);},"legacy wrap stops before checking the tiles");
    map.retainLegacyWrapBoundary=false;
    rejects([&]{fieldWalkPosition(0,0,4,1,6);},"diagonal command rejected");
    check(fieldWalkPosition(6,10,0,1,6)==std::array<int,2>{208,331} && fieldWalkPosition(6,10,0,5,6)==std::array<int,2>{208,310} && fieldWalkPosition(6,10,0,6,6)==std::array<int,2>{208,304},"upward walk uses signed truncation and exact sixth-tick center");
    check(fieldWalkPosition(6,10,1,1,6)==std::array<int,2>{208,341} && fieldWalkPosition(6,10,2,6,6)==std::array<int,2>{176,336} && fieldWalkPosition(6,10,3,6,6)==std::array<int,2>{240,336},"down/left/right end at neighboring cell centers");
    rejects([&]{fieldWalkPosition(6,10,0,7,6);},"walking cannot overrun completed step");
    Bytes constants;constants.data.resize(0x130);constants.data[0x34]=8;constants.data[0x3a]=6;constants.data[0x3e]=6;
    check(fieldWalkDuration(constants,3)==6 && fieldWalkDuration(constants,20)==6,"normal speed clamps to original table range");
    constants.data[0x11e + (129&15)]=15;
    check(fieldWalkDuration(constants,129)==15,"special speed reads field_constant.dat nibble table");
    constants.data[0x11e + (128&15)]=0;
    check(fieldWalkDuration(constants,128)==0,"native zero special duration remains valid");
    rejects([&]{fieldWalkDuration(constants,-1);},"special contextual speed does not invent game state");
    constants.data[0x92]=30;FieldChip fire{256|(3<<11)|(1<<15),1};
    check(fieldChipFrame(fire,256,29,constants)==256 && fieldChipFrame(fire,256,30,constants)==257 && fieldChipFrame(fire,256,60,constants)==258 && fieldChipFrame(fire,256,90,constants)==256,"chip loop reads actual30-tick cadence and wraps three frames");
    fire.a|=512;
    check(fieldChipFrame(fire,256,60,constants)==258 && fieldChipFrame(fire,256,90,constants)==257 && fieldChipFrame(fire,256,120,constants)==256,"chip ping-pong endpoints do not duplicate");
    rejects([&]{fieldAnimation(Bytes{{1,0,0,0,255,0,0,0}},0);},"field animation offset cannot leave archive");
}
void retail(const std::filesystem::path& root) {
    FieldWalkPreview world(root);
    check(world.map().start.width==21 && world.map().start.height==14 && world.x()==6 && world.y()==10 && world.facing()==0,"retail room501 dimensions and original up-facing spawn");
    check(world.map().images.ids==std::array<int,2>{19,20} && world.map().overhead==0 && world.map().layers[1].enabled,"retail room uses both chip sheets and overhead layer1");
    check(world.duration()==6 && world.sequence()==1,"retail InitPlayer speed3 gives6 ticks; idle up is sequence1");
    check(!world.map().clampCamera && world.map().outsideTile==32 && world.camera()==std::array<int,2>{-112,144},"retail room501 selects original free-follow camera and outside chip32");
    const auto initial=world.render();
    check(initial.width==640 && initial.height==384 && initial.rgba.size()==640*384*4,"retail scene renders original assets into preview viewport");
    world.tick(0);
    check(world.walking() && world.pixelY()==331 && world.sequence()==5 && world.steps()==0,"retail up key starts original walking sequence5 and5-pixel first delta");
    check(world.selectionDraws()==1 && world.interactionChecks()==1 && !world.moveEnded(),"new keyboard command consumes one selection draw and checks interaction before moving");
    world.tick(3);
    check(world.facing()==0 && world.pixelX()==208 && world.pixelY()==326,"a new direction does not redirect a step already in progress");
    check(world.selectionDraws()==1 && world.interactionChecks()==1,"active movement does not issue another input selection or interaction check");
    for(int i=0;i<4;++i) world.tick();
    check(!world.walking() && world.y()==9 && world.pixelY()==304 && world.steps()==1,"released input completes current six-tick step");
    check(world.moveEnded(),"original player_move_end signal is emitted on the final movement tick");
    world.tick();
    check(world.sequence()==1,"released input returns to original idle facing");
    check(!world.moveEnded() && world.steps()==1,"idle frame cannot duplicate the movement-complete signal");
    world.reset();check(world.render().rgba==initial.rgba && world.clock()==0 && world.steps()==0,"reset restores exact starting scene and clocks");
    for(int i=0;i<240;++i) world.tick(0);
    check(world.blocked() && world.y()<10 && world.y()>=0 && !world.walking(),"held up reaches and remains blocked by actual room furniture/wall");
    std::cout<<"Retail up-wall stop="<<world.x()<<','<<world.y()<<" steps="<<world.steps()<<'\n';
    const auto stoppedSteps=world.steps(),draws=world.selectionDraws();world.tick(0);
    check(world.sequence()==5 && world.steps()==stoppedSteps && !world.moveEnded() && world.selectionDraws()==draws+1,
          "holding an already-faced wall retains the original walking action without moving or repeating completion");
    world.tick(3);
    check(world.blocked() && world.x()==6 && world.y()==3 && world.facing()==3 && world.sequence()==4 && world.steps()==stoppedSteps,
          "a different blocked direction issues the original stationary face-right command");
    const auto faceElapsed=world.elapsed();world.tick(3);
    check(world.elapsed()==faceElapsed+1 && world.sequence()==4,"already-facing blocked input does not restart the face action");
    world.reset();world.tickKeys(0xf0000);
    check(world.facing()==0 && world.pixelY()==331 && world.selectionDraws()==1,"simultaneous desktop directions enter original up-first arbitration");
    world.reset();for(int i=0;i<11*world.duration();++i) world.tick(3);
    for(int i=0;i<4*world.duration();++i) world.tick(0);
    world.tick(); // Idle the actor before isolating the clock's animation.
    const auto full=world.render(672,448);const auto camera=world.camera(0,672,448);
    for(int i=0;i<14;++i) world.tick();
    const auto after=world.render(672,448);
    bool clockOnly=false,elsewhere=false;
    for(int y=0;y<448;++y) for(int x=0;x<672;++x) {
        const auto p=(std::size_t(y)*672+x)*4;
        if(!std::equal(full.rgba.begin()+p,full.rgba.begin()+p+4,after.rgba.begin()+p)) {
            if(x>=608-camera[0] && x<640-camera[0] && y>=32-camera[1] && y<64-camera[1]) clockOnly=true;else elsewhere=true;
        }
    }
    check(world.x()==17 && world.y()==6 && clockOnly && !elsewhere,"after14 idle ticks only the original wall-clock tile changes at its camera-relative position");
    const auto anim=fieldAnimation(Bytes::load(root/"field_anm.dat"),1);
    FieldWalkPreview npc(root,true);
    check(npc.hasNpc() && npc.npcVisible() && npc.talkEvent()==-1,"explicit NPC fixture initializes original event2 appearance");
    const auto visible=npc.render();npc.toggleNpc();
    const auto hidden=npc.render();
    check(!npc.npcVisible() && visible.rgba!=hidden.rgba,"appearance flag hides the rendered NPC");
    FieldWalkPreview empty(root);
    check(hidden.rgba==empty.render().rgba,"hidden NPC fixture preserves the original initial scene pixels");
    npc.reset();
    const unsigned route[]{0,0,0,2,2,0};
    for(auto d:route) for(int tick=0;tick<npc.duration();++tick) npc.tick(d);
    check(npc.x()==4 && npc.y()==7 && npc.blocked() && npc.talkEvent()==-1,"NPC occupancy blocks the approach without starting talk");
    npc.interact();npc.tick();
    check(npc.talkEvent()==2,"Space-equivalent selection finds original room501 event2");
    npc.toggleNpc();npc.interact();
    check(npc.talkEvent()==-1,"hidden NPC cannot be selected");
    for(int tick=0;tick<npc.duration();++tick) npc.tick(0);
    check(npc.x()==4 && npc.y()==6,"hiding NPC releases its collision cell");
    npc.reset();
    check(npc.x()==6 && npc.y()==10 && npc.npcVisible() && npc.talkEvent()==-1 && npc.render().rgba==visible.rgba,
        "NPC reset restores position, appearance, animation phase and inspection selection");
    check(anim.imageReferences==std::vector<std::array<int,2>>{{0,16}} && anim.sequences.size()==53,"retail field animation shares recovered MtxAnm record parser");
    const auto& up=anim.sequences[1].keys[0].parts[0];const auto& upFrame=anim.frames.at(up.sprite);
    check(upFrame.x==1 && upFrame.y==51 && upFrame.width==48 && upFrame.height==48 && up.x==-24 && up.y==-48,"retail Sol up rectangle/anchor come from original ANM");
#ifdef _WIN32
    const auto raw=root.parent_path()/"raw_obb";
    if(std::filesystem::exists(raw/"mc19_0.dat")) {
        bool match=true;
        for(const auto& spec:std::vector<std::pair<std::string,int>>{{"mc",19},{"mc",20},{"fldchr",13}})
            match=match && loadFieldImage(raw,spec.first,spec.second,0).pixels.rgba==loadFieldImage(root,spec.first,spec.second,0).pixels.rgba;
        check(match,"both chip sheets and Sol decode identically from original ICP and converted PNG");
    }
#endif
}
}
int main(int argc,char** argv) {
    try {synthetic();if(argc>1) retail(std::filesystem::path(argv[1]));}
    catch(const std::exception& e) {std::cerr<<"Unexpected failure: "<<e.what()<<'\n';return 1;}
    std::cout<<checks<<" walking checks, "<<failures<<" failures\n";return failures?1:0;
}
