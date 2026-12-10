#include "field_runtime.h"
#include "field_effect_player.h"
#include "field_resources.h"
#include "field_walk.h"
#include <algorithm>
#include <iostream>
#include <limits>

using namespace seraph;
namespace {
int checks=0,failures=0;
void check(bool ok,const char* name) { ++checks;if(!ok) ++failures;std::cout<<(ok?"PASS ":"FAIL ")<<name<<'\n'; }
template<class F> void rejects(F fn,const char* name) { bool ok=false;try { fn(); } catch(const std::runtime_error&) { ok=true; }check(ok,name); }
FieldEvent event(int id,std::initializer_list<std::vector<std::uint8_t>> commands) {
    FieldEvent e{};e.header[0]=std::uint8_t(unsigned(id)>>8);e.header[1]=std::uint8_t(id);
    e.header[7]=1;
    for(const auto& c:commands) e.commands.push_back({100+e.commands.size()*30,c});return e;
}
Bytes map(const std::filesystem::path& root,const std::vector<MapPackEntry>& index,int id) {
    auto i=std::find_if(index.begin(),index.end(),[&](const MapPackEntry& e){return e.mapId==id;});
    if(i==index.end()) throw std::runtime_error("Retail map missing");
    return mapPackChunk(Bytes::load(root/("mpk0_"+std::to_string(i->pack)+".dat")),*i);
}
void itemEventTests() {
    Bytes constants{std::vector<std::uint8_t>(64)};
    constants.data[0x0c]=1;constants.data[0x17]=9;constants.data[0x18]=10;
    constants.data[0x23]=3;constants.data[0x25]=20;
    const auto immediate=event(266,{{0x64,2,0,0x20,0},{0x57}});
    auto queued=event(265,{{0x6b,2,1,0,0,0,0,0,9},{0x57}});queued.header[8]=4;
    auto ordinary=event(1,{{0x6b,2,1,0,0,1,0,0,8},{0x57}});ordinary.header[8]=7;
    FieldBanks banks(0);FieldSceneServices scene(constants);FieldTileMap tileMap;
    scene.view.map=&tileMap;
    FieldEventLoop loop({ordinary,queued,immediate},nullptr,&tileMap);
    loop.callItemEvent(3,constants,banks,scene);
    check(banks.flag(0,3)&&banks.flag(0,23)&&(tileMap.scriptFlags&0x2000U)&&loop.eventActive(265)&&
        !loop.eventActive(266)&&banks.variable(2,0)==0,"field item common runs its immediate gate and only queues its deferred root");
    rejects([&]{loop.callItemEvent(4,constants,banks,scene);},"an already queued item common retains its explicit boundary");
    check(!banks.flag(0,24),"a rejected item event leaves the request flag untouched");
    loop.tick(banks,{{0x1c,1}},scene);
    check(banks.variable(2,0)==9&&banks.variable(2,1)==0&&!loop.eventActive(265),
        "disabled starts preserve the explicitly queued root and suppress fresh triggers");
}
void effectTests() {
    Bytes packet{{0x25,7,72,1,3,0,2,1,64,0,150,2,0,0,0,0,5}};
    const auto command=fieldEffectCommand(packet);
    check(command.bank==7 && command.entry==72 && command.observe==1 && command.drawOrder==3 && command.variant==0
        && command.sourceX==320 && command.sourceY==150 && command.targetX==0 && command.flags==0x3005,"effect packet decodes flags, observe ID, draw order and two coordinate pairs");
    packet.data[7]=255;packet.data[8]=255;check(fieldEffectCommand(packet).sourceX==-1,"effect coordinates retain signed words");
    packet.data[16]=0;check(fieldEffectCommand(packet).flags==1,"effect without attachment bits replaces entire flag word with wait1");
    packet.data[16]=6;check(fieldEffectCommand(packet).observe==0,"auto-release effect clears observe ID");
    packet.data[6]=7;packet.data[11]=7;packet.data[16]=4;
    check(fieldEffectCommand(packet).flags==4,"effect position shifts preserve original 32-bit overflow");
    packet.data.pop_back();rejects([&]{fieldEffectCommand(packet);},"truncated effect packet rejected");
    packet.data.push_back(5);packet.data[0]=0x26;rejects([&]{fieldEffectCommand(packet);},"wrong effect opcode rejected");
    check(localizedFieldEffect(7,5,1)==8 && localizedFieldEffect(7,145,2)==9 && localizedFieldEffect(7,127,5)==157,"effect localization matches any member of all thirteen six-language rows");
    check(localizedFieldEffect(7,72,1)==72 && localizedFieldEffect(6,5,1)==5,"unlisted effects and other banks retain entry ID");
    rejects([&]{localizedFieldEffect(7,5,6);},"effect language cannot index beyond six-column table");
    EffectTrack track{0,{{2,0,10},{5,0,11},{9,0,12}}, {}};
    check(!effectTrackKey(track,1) && effectTrackKey(track,2)==0 && effectTrackKey(track,8)==1 && effectTrackKey(track,999)==2,"effect key search preserves before-first, exact, preceding and held-last cases");
    track.keys={{2,0,0},{2,0,1},{2,0,2}};check(effectTrackKey(track,2)==1,"effect duplicate timestamps preserve original binary-search midpoint");
    track.loops={{2,6,10}};check(effectTrackFrame(track,6)==2 && effectTrackFrame(track,10)==2 && effectTrackFrame(track,11)==11,"effect loop end wraps and limit is inclusive");
    track.loops={{2,6,0},{3,5,0}};check(effectTrackFrame(track,9)==3,"effect loops apply sequentially to remapped time");
    track.loops={{8,12,0},{0,3,0}};check(effectTrackFrame(track,5)==5,"effect loop iteration stops before a future loop");
    track.loops={{2,2,0},{3,2,0}};check(effectTrackFrame(track,20)==20,"zero and reversed effect loop spans do not wrap");
    check(fieldEffectState(std::nullopt,std::nullopt)==3,"effect with no actor-linked controller reports removed");
    check(fieldEffectState(EffectActorClock{2,1},std::nullopt)==2 && fieldEffectState(EffectActorClock{2,2},std::nullopt)==1,"ARM effect state retains unusual before-end2 / at-end1 comparison");
    check(fieldEffectState(EffectActorClock{2,2},EffectActorClock{5,1})==1,"effect actor state1 takes precedence over state2");
    FieldBanks banks(0);FieldMachine vm({event(0,{{0x25,7,72,1,3,0,2,1,64,0,150,2,0,0,0,0,5},{0x57}})},0);
    check(vm.step(banks)==FieldOutcome::service && vm.service()->effect->entry==72,"field effect produces typed resumable service");
    rejects([&]{vm.completeService();},"effect cannot be acknowledged without playback and actor ownership");
    check(vm.location().block==0 && vm.step(banks)==FieldOutcome::service,"unimplemented effect preserves exact continuation");
    // Minimal archive: one layer, one track/key and one loop; payload remains raw.
    Bytes data;data.data.resize(168);auto put=[&](std::size_t p,std::uint32_t v){for(unsigned i=0;i<4;++i) data.data.at(p+i)=std::uint8_t(v>>(8*i));};
    put(0,1);put(4,8);put(8,1);put(12,8);
    const std::array<unsigned,24> offsets{96,104,120,130,136,142,142,142,142,142,142,142,142,142,142,142,142,142,142,142,142,142,142,148};
    for(unsigned i=0;i<24;++i) put(16+4*i,offsets[i]);
    put(112,2);put(116,1);data.data[122]=3;data.data[124]=7;data.data[126]=3;data.data[128]=1;
    data.data[138]=1;data.data[142]=1;data.data[154]=2;
    auto parsed=effectData(data,0,0);
    check(parsed.duration==2 && parsed.layers.size()==1 && parsed.layers[0].type==3 && parsed.layers[0].tracks[0].keys.size()==1,"native effect reader decodes layer, track, key and duration");
    check(parsed.layers[0].tracks[0].loops[0].end==2 && parsed.sourceOffset==16,"effect loop records and archive provenance retained");
    rejects([&]{effectData(data,1,0);},"effect bank outside table rejected");
    put(20,95);rejects([&]{effectData(data,0,0);},"effect subsection cannot point into its header");put(20,104);
    data.data[128]=255;data.data[129]=127;rejects([&]{effectData(data,0,0);},"effect layer cannot overrun track table");data.data[128]=1;data.data[129]=0;
    data.data[140]=255;data.data[141]=127;rejects([&]{effectData(data,0,0);},"effect track cannot overrun key table");data.data[140]=0;data.data[141]=0;
    data.data.resize(166);rejects([&]{effectData(data,0,0);},"truncated effect variant count rejected");
}
void paletteTests() {
    const std::array<std::uint8_t,4> blue{0,0,200,255},red{255,0,0,255};
    PaletteControllers p;
    p.setChange(44,2,blue,3,1,true);
    check(!p.changing(44) && p.controller(44).target.blend==0x2100,"missing texture ignores palette request entirely");
    rejects([&]{p.pause(512);},"palette rejects controller past original array");
    rejects([&]{p.texture(-1);},"palette rejects negative controller");
    p.loadImage(44,true,1);
    for(int mode=0;mode<=4;++mode) {
        p.setChange(44,mode,blue,0,1,false);
        check(p.texture(44).color.blend==0xbe2 && p.texture(44).color.multiply==std::array<float,4>{0,0,200.0f/255,1}
            && p.texture(44).color.add==std::array<float,4>{0,0,0,1},"palette modes zero through four share original color path");
    }
    p.setChange(44,7,red,-1,1,false);
    check(p.texture(44).color.add==p.texture(44).color.multiply,"mode seven applies both color vectors even for negative duration");
    p.setChange(44,-1,red,0,1,false);
    check(p.texture(44).color.blend==0x2100 && p.texture(44).color.multiply==std::array<float,4>{1,1,1,1},"original palette mode restores neutral colors");
    p.setChange(44,2,blue,3,1,true);
    check(p.changing(44) && p.time(44)==6 && p.texture(44).color.blend==0x2100,"timed palette starts without inventing intermediate rendering; time retains original doubled formula");
    p.sync();p.sync();check(p.changing(44) && p.controller(44).elapsed==2 && p.time(44)==4,"palette remains active before final sync");
    p.sync();check(!p.changing(44) && p.controller(44).elapsed==3 && p.controller(44).loops==1 && p.time(44)==0
        && p.texture(44).color.multiply[2]==200.0f/255,"final forward sync applies color and retains original counters");
    p.setOriginal(44);p.setChange(44,7,red,1,1,false);p.sync();
    check(!p.changing(44) && p.texture(44).color.blend==0x2100,"reverse completion does not write target color");
    p.setChange(44,-1,red,1,1,false);check(!p.controller(44).reverse,"original palette mode forces forward direction");p.sync();
    p.setChange(44,2,blue,2,1,true);p.sync();p.setChange(44,7,red,0,9,false);
    check(p.changing(44) && p.controller(44).elapsed==1 && p.controller(44).duration==2 && p.controller(44).loops==1
        && !p.controller(44).reverse && p.texture(44).color.multiply[0]==1,"instant change preserves active timing and direction");
    p.sync();check(!p.changing(44) && p.texture(44).color.add[0]==1,"existing transition completes using overwritten instant target");
    p.setChange(44,2,blue,2,1,true);p.pause(44);p.sync();
    check(!p.changing(44) && p.time(44)==4 && p.controller(44).elapsed==0,"paused palette is not changing but time still reports active flag");
    p.setChange(44,2,blue,2,1,true);p.sync();check(!p.changing(44) && p.controller(44).elapsed==0,"new change preserves paused flag");
    p.restart(44);p.sync();check(p.changing(44) && p.controller(44).elapsed==1,"restart resumes paused controller");
    p.pause(44);p.resetChange(44);check(p.changing(44) && p.controller(44).elapsed==1,"reset schedules final sync and removes pause");
    p.sync();check(!p.changing(44),"reset completes on next sync");
    p.setOriginal(44);p.setChange(44,2,blue,1,2,true);p.sync();
    check(p.changing(44) && p.controller(44).reverse && p.controller(44).loops==1 && p.controller(44).elapsed==0,"multi-loop boundary reverses and resets elapsed");
    p.sync();check(!p.changing(44) && p.texture(44).color.blend==0x2100,"even-loop reverse finish retains texture color");
    p.setChange(44,2,blue,1,0,true);for(int i=0;i<10;++i) p.sync();
    check(p.changing(44) && p.controller(44).loops==0 && !p.controller(44).reverse && p.time(44)==0,"zero-loop palette stays active indefinitely");
    p.resetChange(44);p.sync();check(!p.changing(44),"reset ends infinite palette loop");
    p.setChange(44,2,blue,1,-1,true);p.sync();check(p.controller(44).loops==-2,"signed negative loop count is retained and decremented");
    p.setChange(44,2,blue,2147483647,1,true);check(p.time(44)==-2,"palette time uses original 32-bit wrap");
    p.setChange(44,999,red,0,1,true);check(p.texture(44).color.multiply[2]==200.0f/255,"unknown low-level palette mode retains previous target");
    p.resetWork(44);check(!p.changing(44) && p.texture(44).valid && p.texture(44).color.blend==0xbe2,"work reset does not release image or reset its color");
    p.setChange(44,2,blue,3,1,true);p.loadImage(44,false,0);
    check(!p.changing(44) && !p.texture(44).valid && p.controller(44).duration==0,"failed image replacement still disposes previous controller");
    FieldPaletteTargets targets;targets.actors[0]={125,5,true};targets.actors[1]={7,0,false};
    targets.actors[2]={8,2,true};targets.mapChips={-1,6};p.loadImage(127,true,1);p.loadImage(128,true,2);
    check(targets.select(0,0,p).none(),"zero target mask selects nothing");
    const auto actors=targets.select(0,2,p);
    check(actors.count()==2 && actors[46] && actors[49] && !actors[44],"actor mask selects active image slots, not event IDs");
    const auto chips=targets.select(0,1,p);check(chips.count()==1 && chips[109] && !chips[108],"chip mask follows image IDs including absent first chip");
    const auto effects=targets.select(0,4,p);check(effects.count()==17 && effects[111] && effects[126] && !effects[110] && !effects[127] && effects[128],"effect mask keeps sixteen unconditional slots and reference count greater than one");
    check(targets.select(0,7,p).count()==20 && targets.select(0,8,p).none(),"combined raw target mask retains all families and ignores unused bit");
    check(targets.select(1,125,p).count()==1 && targets.select(1,125,p)[49],"single event target selects original image slot");
    targets.actors[3]={125,0,true};check(targets.select(1,125,p)[49] && !targets.select(1,125,p)[44],"duplicate actor IDs resolve first occurrence");
    rejects([&]{targets.select(1,999,p);},"missing palette actor stops before original out-of-bounds search");
    check(targets.select(2,125,p).none(),"unknown target kind selects nothing");
    FieldPaletteTargets empty;
    check(fieldPaletteChange(p,empty,3,blue,0,1,0,4)==111 && !p.texture(111).valid,"first selected controller can be an unloaded effect slot");
    check(fieldPaletteChange(p,targets,3,blue,0,1,0,7)==44,"first palette controller follows numeric slot order, not actor order");
    rejects([&]{fieldPaletteChange(p,targets,7,blue,0,1,0,7);},"field palette table bounds reject invalid mode index");
    targets.actors[3].imageInfo=64;rejects([&]{targets.select(0,2,p);},"invalid character image slot cannot spill into chip registry");
    FieldBanks banks(0);FieldPaletteScene scene;
    auto packet=std::vector<std::uint8_t>{0x27,3,0,0,200,0,0,1,0,4,1,0};
    FieldMachine instant({event(1,{packet,{0x57}})},1);instant.step(banks);instant.applyPaletteService(scene);
    check(instant.waiting() && instant.paletteWaitController()==111 && instant.location().block==1,"instant palette with wait flag still yields and saves next block");
    rejects([&]{instant.tickWait();},"palette wait cannot poll unknown controller state");
    std::vector<FieldTrigger> full(32,{99,0});check(instant.tickWait(&scene.controllers,&full),"full trigger queue prevents palette wait completion");
    std::vector<FieldTrigger> triggers;check(!instant.tickWait(&scene.controllers,&triggers) && triggers.size()==1 && triggers[0].type==0xe && triggers[0].parameter==111,"inactive palette emits matching completion trigger");
    check(instant.step(banks)==FieldOutcome::finished,"completed palette wait resumes original continuation");
    packet[6]=2;scene.controllers.loadImage(111,true,1);
    FieldMachine timed({event(1,{packet,{0x57}})},1);timed.step(banks);timed.applyPaletteService(scene);
    check(timed.tickWait(&scene.controllers),"timed palette cannot complete before sync");
    scene.controllers.sync();check(timed.tickWait(&scene.controllers),"palette duration two still waits after first sync");
    scene.controllers.sync();check(!timed.tickWait(&scene.controllers),"palette duration two releases after second sync");
    FieldMachine cached({event(1,{packet,{0x57}})},1);cached.step(banks);cached.applyPaletteService(scene);
    check(scene.controllers.changing(111) && !cached.tickWait(&scene.controllers,&triggers),"earlier same-frame completion trigger remains visible after a controller restarts");
    for(int mode=0;mode<2;++mode) {
        auto noWait=packet;noWait[mode==0 ? 7 : 10]=0;
        FieldMachine machine({event(1,{noWait,{0x57}})},1);machine.step(banks);machine.applyPaletteService(scene);
        check(!machine.waiting() && machine.step(banks)==FieldOutcome::finished,"zero loops or disabled wait continues immediately");
    }
    auto noTarget=packet;noTarget[9]=0;FieldMachine untargeted({event(1,{noTarget,{0x57}})},1);
    untargeted.step(banks);untargeted.applyPaletteService(scene);check(!untargeted.waiting(),"no selected controller creates no wait");
    Bytes constants;constants.data.resize(12);constants.data[11]=125;
    FieldSceneServices services(constants);services.palette.emplace();services.palette->controllers.loadImage(111,true,1);
    auto root=event(1,{packet,{0x6b,2,1,0,0,0,0,0,9},{0x57}});root.header[8]=7;
    auto parallel=event(2,{{0x04,0,0,0,0,7,0,1},{0x57}});parallel.header[8]=5;
    FieldEventLoop loop({root,parallel});
    check(loop.tick(banks,{{0x1c,1}},services).outcome==FieldOutcome::waiting && banks.flag(0,7) && banks.variable(2,0)==0,"palette wait gates root continuation while parallel event still executes");
    services.palette->controllers.sync();loop.tick(banks,{},services);
    check(banks.variable(2,0)==0,"dispatcher preserves pending palette after one frame tail");
    services.palette->controllers.sync();loop.tick(banks,{},services);
    check(banks.variable(2,0)==9,"dispatcher resumes after palette completion on subsequent field pass");
}
void resourceTests() {
    Bytes header{{'I','C','P',1,1,0,1,0,2,0,1,0}};
    std::vector<std::uint8_t> packed(1032,0);packed[0]=0;packed[1]=1;packed[2]=2;packed[3]=77;
    const std::array<std::uint8_t,12> colors{255,0,255,255,1,2,3,128,10,20,30,0};
    std::copy(colors.begin(),colors.end(),packed.begin()+4);packed[1028]=1;packed[1029]=2;
    ImagePixels embedded{344,1,std::vector<std::uint8_t>(344*4,255)};
    for(std::size_t i=0;i<packed.size();++i) embedded.rgba[(i/3)*4+2-i%3]=packed[i];
    const auto decoded=decodeIcpPixels(header,embedded);
    check(decoded.pixels.width==2 && decoded.pixels.height==1 && decoded.pixels.rgba==std::vector<std::uint8_t>{1,2,3,128,10,20,30,0},"ICP unpacks index stream with exact RGBA including hidden transparent RGB");
    check(decoded.logicalSize==std::array<int,2>{1,1} && decoded.nearest==true,"ICP retains logical size separately from pixel allocation and filter bit");
    auto permuted=embedded;
    for(std::size_t i=0;i<packed.size();++i) permuted.rgba[(i/3)*4+i%3]=packed[i];
    check(decodeIcpPixels(header,permuted).pixels.rgba==decoded.pixels.rgba,"ICP honors channel permutation marker instead of hardcoded triplet reversal");
    embedded.rgba[(1028/3)*4+2-1028%3]=0;
    check(decodeIcpPixels(header,embedded).pixels.rgba[0]==255 && decodeIcpPixels(header,embedded).pixels.rgba[3]==255,"native ICP preserves magenta placeholder instead of Toolkit transparency substitution");
    auto bad=header;bad.data[8]=0;rejects([&]{decodeIcpPixels(bad,embedded);},"zero-sized ICP image rejected");
    bad=header;bad.data[9]=128;rejects([&]{decodeIcpPixels(bad,embedded);},"signed negative ICP dimensions rejected");
    auto truncated=embedded;truncated.rgba.pop_back();rejects([&]{decodeIcpPixels(header,truncated);},"truncated embedded pixels rejected");
    auto wrong=embedded;wrong.rgba[0]=wrong.rgba[1]=wrong.rgba[2]=0;rejects([&]{decodeIcpPixels(header,wrong);},"incomplete ICP channel marker rejected");
    rejects([&]{decodeFieldImage(Bytes{{1,2,3,4}});},"unknown short image format rejected");
    Bytes png;png.data.resize(33);rejects([&]{decodePng(png);},"invalid PNG signature cannot create a valid texture");
    unsigned loads=0;
    FieldResources resources([&](const std::string&,int id,int)->FieldImage {
        if(id==9) throw std::runtime_error("fixture load failure");
        ++loads;FieldImage f;f.pixels={1,1,{1,2,3,255}};return f;
    });
    resources.setCharacterImage(0,13,2);resources.setCharacterImage(1,13,2);
    check(loads==1 && resources.characters()[0].owners==2 && resources.palette.targets.actors[1].imageInfo==0,"character image pair is shared with original owner count");
    resources.setCharacterImage(0,13,2);check(loads==1 && resources.characters()[0].owners==2,"reassigning same image slot does not increment ownership");
    check(resources.palette.controllers.texture(44).valid && resources.palette.controllers.texture(44).references==0,"character owners do not become texture-manager reference work");
    resources.palette.controllers.setChange(44,2,{0,0,255,255},10,1,true);
    resources.releaseCharacterImage(0);check(resources.characters()[0].owners==1 && resources.palette.controllers.changing(44),"releasing one owner preserves shared image and active palette");
    resources.releaseCharacterImage(1);check(resources.characters()[0].image==-1 && !resources.palette.controllers.texture(44).valid && !resources.palette.controllers.changing(44),"final owner disposes image and palette work");
    resources.setCharacterImage(0,1,0);resources.setCharacterImage(1,2,0);resources.setCharacterImage(0,2,0);
    check(resources.characters()[0].image==-1 && resources.characters()[1].owners==2 && resources.palette.targets.actors[0].imageInfo==1,"switch to an existing pair releases old pair and shares target");
    resources.setCharacterImage(2,3,0);check(resources.palette.targets.actors[2].imageInfo==0,"new pair reuses first free image-info slot");
    rejects([&]{resources.setCharacterImage(2,9,0);},"missing resource stops ownership change");
    check(resources.characters()[0].image==3 && resources.palette.targets.actors[2].imageInfo==0,"failed native load preserves old scene for diagnostics");
    rejects([&]{resources.setCharacterImage(64,1,0);},"actor beyond original registry rejected");
    resources.setChipImage(0,0,0);const auto count=loads;resources.setChipImage(0,0,0);
    check(loads==count && resources.palette.targets.mapChips[0]==0 && resources.palette.controllers.texture(108).valid,"same map-chip pair recycles image");
    resources.palette.controllers.setChange(108,2,{0,0,255,255},10,1,true);resources.setChipImage(0,1,0);
    check(resources.palette.controllers.changing(108),"direct map-chip texture replacement preserves palette controller work");
    resources.setChipImage(0,-1,0);check(resources.palette.targets.mapChips[0]==-1 && resources.palette.controllers.texture(108).valid,"disabled map chip leaves original texture allocation intact but unselected");
}
void fadeTests() {
    FieldFade fade;std::vector<FieldTrigger> triggers;
    fade.set(1,0,0x123456ff,2);fade.advance(triggers);
    check(fade.state==1 && fade.nextState==2 && fade.progress==2 && triggers.empty(),"fade creation frame advances state without consuming duration");
    fade.advance(triggers);check(fade.progress==1 && triggers.empty(),"fade-in decrements on first active frame");
    fade.advance(triggers);check(fade.state==0 && fade.color==0 && triggers.size()==2 && triggers[0].type==6 && triggers[1].type==4,"fade-in clears controller and emits direction then generic completion");
    triggers.clear();fade.set(0,0,0xabcdef80,1);fade.advance(triggers);fade.advance(triggers);
    check(fade.state==2 && fade.nextState==3 && fade.progress==1 && triggers.size()==2 && triggers[0].type==5 && triggers[1].type==4,"fade-out retains full overlay and schedules hold state");
    triggers.clear();fade.advance(triggers);check(fade.state==3 && triggers.empty(),"held fade does not repeat completion trigger");
    for(int mode=0;mode<2;++mode) {
        fade.set(mode,0,0xffffffff,0);fade.advance(triggers);fade.advance(triggers);
        check(fade.state==2 && triggers.empty() && fade.progress==(mode==0 ? 1 : -1),"zero-duration original fade does not complete immediately");
    }
    fade.set(1,3,0xffffffff,1);check(fade.color==0 && fade.type==3,"wipe type preserves type while ignoring solid color");
    triggers.assign(31,{99,0});fade.advance(triggers);fade.advance(triggers);
    check(triggers.size()==32 && triggers.back().type==6,"nearly-full queue can lose generic fade completion after direction trigger");
    FieldBanks banks(0);FieldMachine vm({event(1,{{0x2a,1,0,0,0,0,255,0,2,1},{0x57}})},1);
    vm.step(banks);rejects([&]{vm.completeService();},"generic acknowledgement cannot skip fade wait");vm.applyFadeService(fade);
    triggers.clear();check(vm.waiting() && vm.tickWait(nullptr,&triggers),"fade wait needs completion trigger, not duration alone");
    triggers={{5,0}};check(vm.tickWait(nullptr,&triggers),"direction trigger alone does not satisfy generic fade wait");
    triggers={{4,9}};check(!vm.tickWait(nullptr,&triggers) && vm.step(banks)==FieldOutcome::finished,"generic fade wait ignores trigger parameter as original MoveWait does");
    Bytes constants;constants.data.resize(12);FieldSceneServices services(constants);
    auto e=event(1,{{0x2a,1,0,0,0,0,255,0,1,1},{0x6b,2,1,0,0,0,0,0,9},{0x57}});e.header[8]=7;
    FieldEventLoop loop({e});loop.tick(banks,{{0x1c,1}},services);services.finishFrame();
    loop.tick(banks,{},services);check(banks.variable(2,0)==0,"field pass cannot see fade completion before its frame tail");services.finishFrame();
    loop.tick(banks,{},services);check(banks.variable(2,0)==9,"tail fade trigger resumes root on following field pass");
}
void contextTests() {
    Bytes bytes;bytes.data.resize(66);bytes.data[3]=61;bytes.data[9]=1;bytes.data[11]=1;
    for(unsigned i=0;i<7;++i) bytes.data[18+i]=std::uint8_t(11+i);
    bytes.data[47]=2;bytes.data[50]=2;bytes.data[53]=3;bytes.data[60]=7;
    const auto refs=fieldMapReferences(bytes);
    check(refs.values==std::array<std::int32_t,12>{17,2,13,14,11,12,10,15,16,17,11,12},"map references retain current/default music and rate separately and sum encounter weights");
    check(!refs.flags[0] && refs.flags[1],"map reference flag order follows dc31 then dc30 and normalizes nonzero");
    bytes.data[50]=3;rejects([&]{fieldMapReferences(bytes);},"map encounter metadata cannot consume event records");
    FieldBanks banks(0);
    rejects([&]{fieldReference(banks,17,0,0,4);},"map reference cannot invent unloaded metadata");
    banks.map=refs;banks.map->values[4]=99;
    check(fieldReference(banks,17,999,0,4)==99 && fieldReference(banks,17,0,0,10)==11
        && fieldReference(banks,17,0,1,1)==1 && fieldReference(banks,17,0,2,0)==0,"map references ignore target operand and preserve original invalid-index default");
    rejects([&]{fieldReference(banks,6,125,0,4);},"control movement reference requires explicit startup state");
    Bytes constants;constants.data.resize(12);constants.data[11]=125;banks.controlMotion=startingFieldControl(constants);
    check(fieldReference(banks,6,125,0,4)==1,"fresh control actor is stationary from original cleared movement counters");
    banks.controlMotion->duration=2;banks.controlMotion->endedThisPass=true;
    check(fieldReference(banks,6,125,0,4)==2,"incomplete movement takes precedence over completion trigger");
    banks.controlMotion->elapsed=2;
    check(fieldReference(banks,6,125,0,4)==3,"finished movement reports completion only in its trigger pass");
    rejects([&]{fieldReference(banks,6,124,0,4);},"unknown event does not reuse control actor state");
    rejects([&]{fieldReference(banks,6,125,1,4);},"other control actor reference families remain explicit boundaries");
    FieldSceneServices services(constants);FieldEventLoop loop({});
    loop.tick(banks,{{0x13,1}},services);check(fieldReference(banks,6,125,0,4)==1,"control movement completion rejects trigger for another actor");
    services.nextFrameTriggers={{0x13,0}};loop.tick(banks,{},services);
    check(fieldReference(banks,6,125,0,4)==3,"frame-tail control completion is visible in next event pass");
    loop.tick(banks,{},services);check(fieldReference(banks,6,125,0,4)==1,"control movement completion does not persist across passes");
    const FieldService remove{{1,0,100},0xa1,{1}};
    check(!services.apply(remove),"button removal cannot acknowledge unknown UI state");
    services.scriptButtons.emplace();check(services.apply(remove),"original empty startup button slots allow removal of absent ID");
    services.apply({{1,0,100},0xa0,{1,1,0x1e4,436,6,96,40,1,1}});
    check((*services.scriptButtons)[0]&&(*services.scriptButtons)[0]->id==1&&(*services.scriptButtons)[0]->message==0x1e4&&(*services.scriptButtons)[0]->select,"AddScriptButton fills the first free slot");
    services.apply({{1,0,100},0xa0,{1,1,0x1e8,400,6,96,40,0,1}});
    check((*services.scriptButtons)[0]->message==0x1e8&&(*services.scriptButtons)[0]->x==400&&!(*services.scriptButtons)[0]->select&&!(*services.scriptButtons)[1],"An id in use is relabelled and moved");
    check(services.apply({{1,0,100},0xa1,{2}})&&(*services.scriptButtons)[0]&&services.apply(remove)&&!(*services.scriptButtons)[0],"RemoveScriptButton empties only its own slot");
    for(int id=0;id<9;++id)services.apply({{1,0,100},0xa0,{id,1,0x1e4,0,0,96,40,0,0}});
    check(std::all_of(services.scriptButtons->begin(),services.scriptButtons->end(),[](const auto& b){return bool(b);})&&(*services.scriptButtons)[7]->id==7,"A ninth button finds no slot");
    services.scriptButtons->fill({});
    {   // The retail Disembark button (common 267 block 119) decodes to AddScriptButton's operands.
        FieldMachine add({event(1,{{0xa0,0x00,0x01,0x01,0xe4,0x01,0xb4,0x00,0x06,0x00,0x60,0x00,0x28,0x01,0x01},{0x57}})},1);add.step(banks);
        check(add.service()&&add.service()->opcode==0xa0&&add.service()->arguments==std::vector<std::int32_t>{0,1,0x1e4,436,6,96,40,1,1},"AddScriptButton operands");
        check(services.apply(*add.service())&&(*services.scriptButtons)[0]->id==0&&(*services.scriptButtons)[0]->width==96,"AddScriptButton applies");
        services.scriptButtons->fill({});
    }
    FieldMachine effect({event(1,{{0x74,3,0xff,0xff},{0x57}})},1);effect.step(banks);
    check(effect.service()->arguments==std::vector<std::int32_t>{3,-1} && services.apply(*effect.service())
        && services.encounterEffect->duration==22 && services.encounterEffect->flags==15 && services.encounterEffect->elapsed==0,
        "encounter effect parses signed duration but preserves original table-based override");
    rejects([&]{services.apply({{1,0,100},0x74,{4,20}});},"encounter effect rejects kind beyond original four tables");
}
void sentenceTests() {
    Bytes messages{{0,1}};
    for(int i=0;i<12;++i) {messages.data.push_back(0);messages.data.push_back(1);messages.data.push_back(std::uint8_t('A'+i));messages.data.push_back(0);}
    messages.data.push_back(77);
    const auto en=storyMessages(messages,1);
    check(en.records.size()==1 && en.records[0].text=="C" && en.records[0].speaker=="D" && en.consumed==50,"story reader selects language text/name pair and preserves counted boundary before trailer");
    check(storyMessages(messages,5).records[0].text=="K","story reader reaches sixth language without flattening records");
    rejects([&]{storyMessages(messages,6);},"story reader rejects nonexistent language");
    auto bad=messages;bad.data[5]=1;rejects([&]{storyMessages(bad,1);},"story parser validates terminators even in unselected languages");
    bad=messages;bad.data.resize(48);rejects([&]{storyMessages(bad,1);},"story parser rejects truncated language pair");
    bad=messages;bad.data[2]=128;rejects([&]{storyMessages(bad,1);},"story parser rejects signed negative string lengths");
    const SentenceMeasure measure=[](const std::string& s){return int(s.size());};
    check(sentenceLines("  one two\nthree",8,measure)==std::vector<std::string>{"one two","three"},"sentence layout strips leading spaces and honors explicit newlines");
    check(sentenceLines("one two",4,measure)==std::vector<std::string>{"one ","two"},"original word wrapping retains trailing space in previous line");
    check(sentenceLines("ab-cd",3,measure)==std::vector<std::string>{"ab-","cd"},"original English word boundary includes the hyphen");
    check(sentenceLines("\nA\n\n",640,measure)==std::vector<std::string>{"\n","A","\n"} && sentenceLines("",640,measure).empty(),"blank and terminal newlines preserve original line-count behavior");
    rejects([&]{sentenceLines("longword",2,measure);},"oversized word stops instead of entering original nonprogress loop");
    rejects([&]{sentenceLines("<NAME>",640,measure);},"unimplemented message substitutions cannot appear as literal tags");
    rejects([&]{sentenceLines(std::string(1024,'a'),0,measure);},"sentence layout respects original line buffer bound");
    Bytes packet{{1,0,53,0,5,0,0,2,0,5,0,0,0,110,2,128,1,128,1,255,255,255,0,0,255}};
    const auto c=sentenceCommand(packet);
    check(c.message==53 && c.enterTicks==5 && c.mode==2 && c.x==0 && c.y==110 && c.width==640 && c.height==384 && c.wait && c.foreground==0xffffff && c.background==255,"sentence packet preserves signed timings, clip, alignment and RGB colors");
    FieldSentences sentences;check(sentences.start(c,{"one","two"})==0 && sentences.slots()[0].exitTicks==2,"sentence mode2 uses truncated per-line exit duration");
    check(!sentences.advance(true) && sentences.slots()[0].elapsed==1 && sentences.slots()[0].nextState==1,"sentence reveal consumes creation tick and ignores early confirm");
    sentences.advance(false);const auto draws=sentences.drawLines(0);
    check(draws.size()==2 && draws[0].rgb==0xccccff && draws[1].rgb==255 && draws[1].y==135 && draws[1].anchorX==320,"mode2 draw preserves integer color fractions, center anchor and original25-pixel line stride");
    for(int i=0;i<3;++i) sentences.advance(false);
    check(sentences.slots()[0].state==1 && sentences.slots()[0].nextState==2 && !sentences.awaitingInput(),"reveal endpoint schedules hold for following frame");
    sentences.advance(false);check(sentences.awaitingInput() && sentences.slots()[0].elapsed==1,"hold begins on next frame at elapsed one");
    for(int i=0;i<10;++i) sentences.advance(false);
    check(sentences.awaitingInput(),"zero hold duration waits for input indefinitely");
    sentences.advance(true);check(!sentences.awaitingInput() && sentences.slots()[0].nextState==3,"confirm schedules exit without skipping its transition");
    sentences.advance(false);sentences.advance(false);
    check(sentences.slots()[0].state==3 && sentences.slots()[0].nextState==0,"exit endpoint schedules disposal rather than completing early");
    check(!sentences.advance(false) && sentences.slots()[0].state==0 && sentences.enabled(),"slot disposal precedes shared completion by one frame");
    check(sentences.advance(false) && !sentences.enabled() && !sentences.advance(false),"all-empty cleanup emits shared sentence completion only once");
    auto instant=c;instant.enterTicks=0;instant.holdTicks=1;
    FieldSentences full;for(int i=0;i<16;++i) full.start(instant,{"x"});
    check(!full.hasFreeSlot() && !full.start(c,{"ignored"}),"original sixteen-slot capacity rejects seventeenth allocation");
    full.advance(false);full.advance(false);check(full.advance(false),"zero reveal/exit sentence completes through hold and cleanup states");
    Bytes constants;constants.data.resize(12);FieldBanks banks(0);FieldSceneServices services(constants);
    services.sentenceLayout=[](int,int){return std::vector<std::string>{"one"};};
    packet.data[4]=0;packet.data[6]=1;
    auto e=event(1,{packet.data,{0x6b,2,1,0,0,0,0,0,9},{0x57}});e.header[8]=7;FieldEventLoop loop({e});
    loop.tick(banks,{{0x1c,1}},services);services.finishFrame();loop.tick(banks,{},services);services.finishFrame();loop.tick(banks,{},services);
    check(banks.variable(2,0)==0,"sentence wait remains blocked through disposal frame");
    services.finishFrame();loop.tick(banks,{},services);
    check(banks.variable(2,0)==9,"sentence tail completion releases event on following pass");
    FieldMachine vm({event(1,{packet.data,{0x57}})},1);vm.step(banks);rejects([&]{vm.completeService();},"generic service acknowledgement cannot bypass sentence timing");
    FieldSentences busy;for(int i=0;i<16;++i) busy.start(c,{"x"});bool layoutCalled=false;
    vm.applySentenceService(busy,[&](int,int){layoutCalled=true;return std::vector<std::string>{};});
    check(!vm.waiting() && !layoutCalled && vm.step(banks)==FieldOutcome::finished,"full sentence table continues opcode without layout or wait as original does");
    FieldSceneServices crowded(constants);crowded.sentences.start(instant,{"x"});crowded.finishFrame();crowded.finishFrame();crowded.nextFrameTriggers.assign(32,{99,0});crowded.finishFrame();
    check(!crowded.sentences.enabled() && crowded.nextFrameTriggers.size()==32,"full shared trigger queue can drop sentence completion without retry");
}
}
int main(int argc,char** argv) {
    try {
        paletteTests();
        resourceTests();fadeTests();contextTests();sentenceTests();effectTests();itemEventTests();
        FieldBanks s(3);
        check(s.page()==3 && !s.flag(5,31) && s.variable(2,511)==0,"new-game clearing includes six pages and global flags");
        s.setVariable(1,79,-7);check(s.variable(2,351)==-7,"page-three variable aliases work word 351");
        s.setVariable(2,32,91);s.setVariable(5,2,0);check(s.variable(1,0)==91,"work-bank alias survives page switch");
        s.setFlag(1,511,true);s.setVariable(5,2,255);
        check(s.page()==3 && !s.flag(1,511),"special page 255 restores scenario base page");
        s.setVariable(5,2,0);check(s.flag(1,511),"paged flags remain isolated");
        s.setFlag(0,127,true);s.setVariable(5,2,5);check(s.flag(0,127),"global flags survive page switch");
        rejects([&]{s.flag(2,96);},"reject flag word beyond original bank");
        rejects([&]{s.variable(1,80);},"reject unverified page-bank overflow");
        rejects([&]{s.variable(2,-1);},"reject negative reference into unrelated memory");
        rejects([&]{s.variable(5,4);},"unknown language is not fabricated for localized event branches");
        s.language=5;check(s.variable(5,4)==1,"Korean language uses English field asset branch");
        s.setVariable(5,6,-123);check(s.variable(5,6)==1,"special boolean write normalizes nonzero");
        s.setVariable(5,2,-1);check(s.page()==-1,"signed invalid page assignment retained for diagnosis");
        rejects([&]{s.variable(1,0);},"invalid page cannot silently select page zero");
        s.setVariable(5,2,300);check(s.page()==3,"all page values at least 255 restore base");
        for(int op=0;op<=9;++op) {
            const std::array<bool,10> expected{false,true,false,true,false,true,true,true,true,false};
            check(fieldCompare(-2,op,3)==expected[op],"signed ScriptIf comparison contract");
        }
        check(fieldCompare(0,7,1) && !fieldCompare(0,7,0),"field OR condition is truthiness, not arithmetic");
        check(fieldCalculate(2147483647,1,1)==std::numeric_limits<std::int32_t>::min() && fieldCalculate(std::numeric_limits<std::int32_t>::min(),4,-1)==std::numeric_limits<std::int32_t>::min(),"field arithmetic wraps addition and signed division overflow");
        check(fieldCalculate(-7,4,3)==-2 && fieldCalculate(-7,5,3)==-1 && fieldCalculate(99,9,7)==0,"field division truncates, unknown operation writes zero unlike BSC");
        rejects([&]{fieldReference(s,5,0,0,0);},"unimplemented party reference stops instead of returning zero");
        check(fieldReference(s,9,999,999,-7)==-7 && fieldReference(s,2,0,0,-7)==1,"literal and boolean references preserve source rules");
        auto e=event(12,{{0x57}});e.header[8]=7;e.header[2]=1;e.header[3]=2;e.header[4]=2;e.header[5]=1;e.header[46]=3;
        auto t=fieldRangeTriggers({e},s,3,1,2,true,true);
        check(t.size()==3 && t[0].type==0x1c && t[1].type==0x1b && t[2].type==0x1d,"range triggers retain original insertion order");
        check(fieldRangeTriggers({e},s,3,3,2,false,false).empty() && fieldRangeTriggers({e},s,2,1,2,false,false).empty(),"range excludes right edge and wrong layer");
        check(fieldEventStarts({e},0,s,t,false) && !fieldEventStarts({e},0,s,t,true),"boot7 consumes matching trigger but active root cannot restart");
        check(!fieldEventStarts({e},0,s,{},false),"boot7 does not start without trigger");
        e.header[8]=0;check(!fieldEventStarts({e},0,s,t,false),"boot0 is call-only");
        e.header[8]=4;e.header[9]=1;e.header[10]=0;e.header[12]=7;e.header[13]=1;
        check(!fieldEventStarts({e},0,s,{},false),"auto event respects appearance flag");s.setFlag(0,7,true);
        check(fieldEventStarts({e},0,s,{},false),"appearance flag enables auto event");
        auto duplicate=e;duplicate.header[9]=0;s.setFlag(0,7,false);
        check(!fieldEventStarts({e,duplicate},1,s,{},false),"duplicate event IDs use first local/common appearance record");
        e.header[9]=0;e.header[14]=0;e.header[19]=0;
        e.header[28]=1;e.header[31]=0;e.header[34]=0;
        rejects([&]{fieldEventAppears(e,s);},"item appearance needs a live inventory");
        s.inventory=std::make_shared<FieldItemInventory>();
        s.inventory->catalog.resize(640);
        e.header[29]=1;e.header[30]=17; // Item 273, big-endian.
        s.inventory->counts[0][273]=2;
        check(fieldEventAppears(e,s),"Positive stock makes the event appear");
        s.inventory->slots[0][273]=-1;
        check(!fieldEventAppears(e,s),"Original -1 inventory marker masks the positive stock");
        s.inventory->activeBag=1;
        check(!fieldEventAppears(e,s),"An item in another bag does not make the event appear");
        s.inventory->counts[1][273]=1;
        check(fieldEventAppears(e,s),"The active bag is queried after a bag change");
        s.retainItemAppearanceBoundary=true;
        rejects([&]{fieldEventAppears(e,s);},"Preserve the exact old item appearance stop when replaying it");
        s.retainItemAppearanceBoundary=false;
        e.header[28]=0;e.header[31]=1;e.header[32]=0;e.header[33]=10;
        std::array<int,8> ids{0,4,10,-1,-1,-1,-1,-1};
        int controlPosition=2;
        s.partyReferences=std::make_shared<FieldPartyReferences>();
        s.partyReferences->game=[&](const std::string& name,int arg) {
            if(name=="GameClass::GetPartyMemberID")return ids[std::size_t(arg)];
            if(name=="GameClass::GetControlMemberPos")return controlPosition;
            if(name=="GameClass::GetMemberNum")return int(std::count_if(ids.begin(),ids.end(),[](int id){return id!=-1;}));
            throw std::runtime_error("unexpected party query");
        };
        check(fieldEventAppears(e,s),"member appearance finds target in normal party slots");
        ids={0,4,-1,-1,-1,10,-1,-1};controlPosition=5;
        check(fieldEventAppears(e,s),"member appearance uses the control-member position");
        ids={0,4,-1,-1,-1,-1,-1,-1};controlPosition=1;
        check(!fieldEventAppears(e,s),"member 10 is blocked when absent");
        e.header[19]=1;e.header[20]=0;e.header[21]=0;e.header[27]=1;
        s.setVariable(0,0,0);
        check(!fieldEventAppears(e,s),"matching member cannot bypass an enabled variable condition");
        e.header[19]=0;e.header[31]=0;e.header[34]=1;
        for(unsigned i=35;i<40;++i)e.header[i]=0; // Value 0, mode 0: the window 0..14 (CheckEventAppearTimer, 0.1.309).
        check(fieldEventAppears(e,s),"timer appearance window includes tick 0");
        s.timer.ticks=15;check(!fieldEventAppears(e,s),"timer appearance window ends at value + 15");s.timer.ticks=0;
        auto caller=event(1,{{0x66,1,0,1,4,0,0},{0x6b,2,1,0,0,0,0,0,9},{0x57}});
        auto callee=event(260,{{0x32,0,2},{0x6b,2,1,0,0,0,0,0,5},{0x57}});
        FieldMachine vm({caller,callee},1);
        check(vm.step(s)==FieldOutcome::running && vm.depth()==2 && vm.location().event==260,"common event call pushes real continuation");
        check(vm.step(s)==FieldOutcome::waiting && vm.location().block==1,"timer saves next command before yielding");
        check(vm.step(s)==FieldOutcome::waiting && vm.tickWait(),"wait cannot be bypassed by stepping");
        check(!vm.tickWait(),"field timer two releases on second poll");
        vm.step(s);check(s.variable(2,0)==5,"callee writes shared work bank");vm.step(s);
        check(vm.depth()==1 && vm.location().event==1 && vm.location().block==1,"END returns to caller, not end of root");
        vm.step(s);check(s.variable(2,0)==9,"caller resumes after call");
        check(vm.step(s)==FieldOutcome::finished && vm.finished(),"root finishes after its own END");
        for(auto raw:{std::uint16_t(0),std::uint16_t(0xffff)}) {
            FieldMachine zero({event(0,{{0x32,std::uint8_t(raw>>8),std::uint8_t(raw)},{0x57}})},0);
            check(zero.step(s)==FieldOutcome::waiting && !zero.tickWait(),"nonpositive original wait still yields once");
        }
        FieldMachine implicit({event(0,{{0x66,0,0,0,1,0,0},{0x57}}),event(1,{})},0);
        implicit.step(s);check(implicit.step(s)==FieldOutcome::running && implicit.depth()==1,"empty callee implicitly returns");
        FieldMachine missing({event(0,{{0x66,0,0,0,2,0,0}})},0);
        rejects([&]{missing.step(s);},"missing call does not fall back to event zero");check(missing.location().block==0,"failed call retains diagnostic continuation");
        FieldMachine bad({event(0,{{0x6b,2,2,0,0,0,0,0,1,0xff,0xff,0,0,0,2}})},0);
        s.setVariable(2,0,99);rejects([&]{bad.step(s);},"bulk write rejects invalid second index");check(s.variable(2,0)==99,"failed bulk write leaves banks intact");
        FieldMachine svc({event(0,{{0x35,0,0,1},{0x57}})},0);
        check(svc.step(s)==FieldOutcome::service && svc.service()->arguments[0]==1,"original BGM command issues explicit service request");
        check(svc.step(s)==FieldOutcome::service && svc.location().block==0,"unserved audio retains same command");
        svc.completeService();check(svc.step(s)==FieldOutcome::finished,"acknowledged service resumes continuation");
        FieldMachine unknown({event(0,{{0x01,0,0}})},0);rejects([&]{unknown.step(s);},"unsupported narration cannot be treated as no-op");
        Bytes constants;constants.data.resize(144);constants.data[11]=125;
        FieldSceneServices scene(constants);
        scene.apply({{0,0,0},0x35,{1}});
        check(scene.currentMapBgm==1 && scene.soundReservation->id==1 && !scene.soundReservation->restart,"BGM reservation preserves unknown playback state");
        scene.playingBgm=1;scene.apply({{0,0,0},0x35,{1}});
        check(scene.soundReservation->restart==false,"same playing track does not request restart");
        scene.apply({{0,0,0},0x35,{100}});check(scene.currentMapBgm==1,"field BGM IDs at least100 do not reserve or replace map BGM");
        auto sync=event(0,{{0x32,0,2},{0x57}});sync.header[8]=4;
        auto gated=event(1,{{0x6b,2,1,0,1,0,0,0,8},{0x57}});gated.header[8]=4;
        auto parallel=event(2,{{0x04,0,0,0,0,9,0,1},{0x57}});parallel.header[8]=5;
        FieldBanks loopBanks(0);FieldEventLoop loop({sync,gated,parallel});
        check(loop.tick(loopBanks,{},scene).outcome==FieldOutcome::waiting && loopBanks.variable(2,1)==0 && loopBanks.flag(0,9),"synchronous wait gates later root but permits parallel flag mutation");
        loop.tick(loopBanks,{},scene);check(loopBanks.variable(2,1)==0,"field wait is not consumed in its creation pass");
        loop.tick(loopBanks,{},scene);check(loopBanks.variable(2,1)==8,"later synchronous root runs when earlier timer ends");
        FieldMachine calc({event(0,{{0x03,0x0a,0,0,2,0,1,0,1,0,0,0,0,0,0,0,4},{0x57}})},0);
        calc.step(loopBanks);check(loopBanks.variable(2,1)==12,"native field SetReferenceVariable writes literal arithmetic");
        if(argc==2) {
            const std::filesystem::path root=argv[1];const auto index=mapPackIndex(Bytes::load(root/"mpkh0.dat"));
            const auto scenario=scenarioStarts(Bytes::load(root/"boot_data.dat")).at(0);
            auto banks=scenarioFieldBanks(scenario,0);const auto bytes=map(root,index,0);const auto start=fieldMapStart(bytes);
            const auto fieldConstants=Bytes::load(root/"field_constant.dat");
            auto local=fieldEvents(bytes),all=local;auto common=fieldEvents(map(root,index,fieldConstants.sbe16(0x8d)));all.insert(all.end(),common.begin(),common.end());
            check(banks.page()==0 && banks.variable(5,0)==0,"retail scenario0 selects original flag/variable page zero");
            const auto triggers=fieldRangeTriggers(local,banks,int(start.layer),start.x,start.y,false,false);
            check(triggers.size()==1 && triggers[0].type==0x1c && triggers[0].parameter==1,"retail map0 default spawn generates event1 range trigger");
            check(fieldEventStarts(all,0,banks,triggers,false) && fieldEventStarts(all,1,banks,triggers,false) && !fieldEventStarts(all,2,banks,triggers,false),"retail opening selects auto event0 and range event1, not alternate event2");
            FieldMachine opening(all,0);opening.step(banks);
            check(opening.location().block==2 && opening.location().sourceOffset==227,"retail fresh ScriptIf jumps to block2 music request");
            check(opening.step(banks)==FieldOutcome::service && opening.service()->opcode==0x35 && opening.service()->arguments[0]==1,"retail execution stops at unserved ReserveBGM(1) without forged state");
            banks.setFlag(1,109,true);FieldMachine alternate(all,0);alternate.step(banks);
            check(alternate.location().block==1,"retail existing flag109 follows different conditional branch");alternate.step(banks);
            check(alternate.location().block==3 && alternate.step(banks)==FieldOutcome::service && alternate.service()->arguments==std::vector<std::int32_t>{125,0},"retail flagged branch skips music and requests hide control actor125");
            FieldMachine intro(all,1);
            check(intro.step(banks)==FieldOutcome::service && intro.service()->opcode==0x27 && intro.service()->arguments[7]==7,"retail palette request preserves original mask7 without bool normalization");
            rejects([&]{intro.completeService();},"palette cannot be acknowledged without wait/controller semantics");
            // A supplied resource fixture exercises the unchanged retail packet.
            // It is deliberately not passed to the fresh-start production trace.
            FieldPaletteScene paletteFixture;paletteFixture.targets.actors[0]={125,0,true};
            paletteFixture.controllers.loadImage(44,true,1);intro.applyPaletteService(paletteFixture);
            check(intro.paletteWaitController()==44 && intro.location().block==1 && intro.location().sourceOffset==316
                && paletteFixture.controllers.texture(44).color.multiply==std::array<float,4>{0,0,200.0f/255,1},
                "retail palette packet applies mode2 blue and retains wait in explicitly supplied image fixture");
            check(!intro.tickWait(&paletteFixture.controllers),"retail instant palette releases next poll only under supplied inactive-controller fixture");
            FieldMachine previouslyActive(all,1);previouslyActive.step(banks);
            paletteFixture.controllers.setChange(44,2,{255,255,255,255},5,1,true);
            previouslyActive.applyPaletteService(paletteFixture);
            check(previouslyActive.tickWait(&paletteFixture.controllers) && paletteFixture.controllers.controller(44).duration==5,
                "same retail instant packet preserves an earlier active transition in alternate-state fixture");
            banks=scenarioFieldBanks(scenario,0);FieldSceneServices openingScene(fieldConstants);FieldEventLoop openingLoop(all);
            auto dispatch=openingLoop.tick(banks,triggers,openingScene);
            check(dispatch.outcome==FieldOutcome::service && dispatch.service->location.event==1 && dispatch.service->location.block==0 && dispatch.service->location.sourceOffset==303,"retail file-order dispatcher finishes event0 and reaches event1 palette service");
            check(openingScene.currentMapBgm==1 && !openingScene.controlVisible && openingLoop.trace().size()==5,"retail execution reserves music1 and hides actual constant-defined control actor125");
            const auto imageInfo=fieldMapImages(bytes);
            check(imageInfo.ids==std::array<int,2>{0,-1} && imageInfo.palettes==std::array<int,2>{0,0}
                && !imageInfo.farEnabled && !imageInfo.backgroundAnimationEnabled,"retail map0 loads chip0 and has no second chip or far/background animation");
            const auto starts=startingData(Bytes::load(root/"chara_set.dat"));
            auto resources=startingFieldResources(root,bytes,local,fieldConstants,scenario,starts);
            check(resources.characters()[0].image==13 && resources.characters()[0].palette==0 && resources.characters()[0].owners==1
                && resources.palette.targets.actors[0].eventId==125 && resources.palette.targets.actors[0].imageInfo==0,"retail initial party leader selects actual image13 in controller44 for control actor125");
            check(resources.characters()[0].asset->pixels.width==256 && resources.characters()[0].asset->pixels.height==512
                && resources.chips()[0]->pixels.width==512 && resources.palette.targets.select(0,7,resources.palette.controllers).count()==18,
                "retail bootstrap decodes real character/chip images and selects eighteen original palette targets");
            const auto rawImages=root.parent_path()/"raw_obb";
            if(std::filesystem::is_directory(rawImages)) {
                for(const auto& key:std::vector<std::pair<std::string,int>>{{"fldchr",13},{"mc",0}}) {
                    const auto raw=loadFieldImage(rawImages,key.first,key.second,0),converted=loadFieldImage(root,key.first,key.second,0);
                    check(raw.pixels.width==converted.pixels.width && raw.pixels.height==converted.pixels.height && raw.pixels.rgba==converted.pixels.rgba,
                        "retail native original ICP pixels match independent Toolkit PNG decode");
                }
                const auto raw=loadFieldImage(rawImages,"fldchr",13,0);
                check(raw.logicalSize==std::array<int,2>{250,300} && raw.nearest==false,"retail raw character preserves original logical dimensions and filter flag");
                const auto fallback=loadFieldImage(rawImages,"fldchr",13,255);
                check(fallback.source.filename()=="fldchr13_0.dat" && fallback.pixels.rgba==raw.pixels.rgba,"retail absent palette variant uses original palette-zero file fallback");
            }
            banks=scenarioFieldBanks(scenario,0);banks.map=fieldMapReferences(bytes);
            banks.controlMotion=startingFieldControl(fieldConstants);
            FieldSceneServices live(fieldConstants);live.currentMapBgm=banks.map->values[4];live.palette=std::move(resources.palette);FieldEventLoop liveLoop(all);
            live.scriptButtons.emplace();
            unsigned frame=0,ambient110=0,ambient118=0;bool commonCall=false,commonReturn=false,commonEnd=false;
            FieldDispatch liveResult{FieldOutcome::running,std::nullopt};
            for(;frame<100;++frame) {
                liveResult=liveLoop.tick(banks,fieldRangeTriggers(local,banks,int(start.layer),start.x,start.y,false,false),live);
                for(const auto& p:liveLoop.trace()) {
                    if(p.event==261 && p.block==37) commonCall=true;
                    if(p.event==261 && p.block==64) commonReturn=true;
                    if(p.event==261 && p.block==41 && frame==32) commonEnd=true;
                    if(p.event==272 && p.block==0) ++ambient110;
                    if(p.event==280 && p.block==0) ++ambient118;
                }
                if(liveResult.service) break;live.finishFrame();
            }
            check(frame==52 && liveResult.service && liveResult.service->opcode==1 && liveResult.service->arguments[0]==53
                && liveResult.service->location.event==1 && liveResult.service->location.block==3 && liveResult.service->location.sourceOffset==331,
                "retail original bootstrap passes palette, thirty-tick fade and twenty-tick wait to narration53 at frame52");
            check(live.fade.state==0 && !live.palette->controllers.changing(44) && live.currentMapBgm==1 && !live.controlVisible,
                "retail narration boundary retains completed visual waits and original music/visibility state");
            check(commonCall && commonReturn && commonEnd && banks.flag(0,10) && banks.flag(0,12) && !banks.flag(0,52),
                "retail common105 calls its music branch and finishes alongside the opening fade without skipped events");
            check(ambient110==52 && ambient118==52 && live.encounterEffect && live.encounterEffect->kind==3 && live.encounterEffect->duration==22,
                "retail parallel110 and118 execute throughout waits while common105 configures original encounter effect");
            const auto text=storyMessages(Bytes::load(root/"msg0.msd"),1);
            check(text.records.size()==1069 && text.consumed==248704 && text.records[53].speaker.empty()
                && text.records[53].text.rfind("In an age long past, ",0)==0,"retail original six-language story records resolve English narration53 with empty speaker");
            const SentenceMeasure fixtureMeasure=[](const std::string& s){return int(s.size())*10;};
            const auto lines=sentenceLines(text.records[53].text,640,fixtureMeasure);
            check(lines.size()==6 && lines.back()=="it toward a new age of prosperity.","retail opening preserves six explicit lines under labelled ten-pixel glyph fixture");
            const auto command=*liveResult.service->sentence;
            check(command.enterTicks==480 && command.holdTicks==0 && command.mode==2 && command.wait,"retail narration reveals over480 ticks then requires input");
            FieldSentences retailSentence;retailSentence.start(command,lines);
            for(int i=0;i<481;++i) retailSentence.advance(false);
            check(retailSentence.awaitingInput() && retailSentence.slots()[0].exitTicks==80,"retail six-line narration reaches input hold with80-tick exit");
            retailSentence.advance(true);for(int i=0;i<81;++i) retailSentence.advance(false);
            check(retailSentence.advance(false),"retail explicit confirmation completes exit and shared cleanup");
            auto narrationBanks=scenarioFieldBanks(scenario,0);narrationBanks.map=fieldMapReferences(bytes);
            narrationBanks.language=1;narrationBanks.controlMotion=startingFieldControl(fieldConstants);
            auto narrationResources=startingFieldResources(root,bytes,local,fieldConstants,scenario,starts);
            FieldSceneServices narrationScene(fieldConstants);narrationScene.palette=std::move(narrationResources.palette);
            narrationScene.scriptButtons.emplace();narrationScene.currentMapBgm=narrationBanks.map->values[4];
            narrationScene.sentenceLayout=[&](int id,int width){return sentenceLines(text.records.at(std::size_t(id)).text,width,fixtureMeasure);};
            FieldEventLoop narrationLoop(all);bool held=false;std::optional<FieldService> effectRequest;unsigned narrationFrame=0;
            for(;narrationFrame<700;++narrationFrame) {
                if(narrationFrame==533) held=narrationScene.sentences.awaitingInput();
                const auto result=narrationLoop.tick(narrationBanks,fieldRangeTriggers(local,narrationBanks,int(start.layer),start.x,start.y,false,false),narrationScene);
                if(result.service) {effectRequest=result.service;break;}
                narrationScene.finishFrame(narrationFrame==533); // Explicit test input, never a runtime auto-confirm.
            }
            check(held && narrationFrame==659 && !narrationScene.sentences.enabled(),"retail event loop holds for input then completes narration and following waits under explicit font/input fixture");
            check(effectRequest && effectRequest->effect && narrationLoop.trace().back().event==3 && narrationLoop.trace().back().block==3
                && narrationLoop.trace().back().sourceOffset==922,"retail English continuation reaches original image-effect0x25 at event3 block3 without skipping it");
            const auto prepared=prepareFieldEffect(*effectRequest->effect,1,Bytes::load(root/"btlefc_sp.dat"),Bytes::load(root/"btlanm_sp.dat"),
                [&](const EffectImageKey& key){return loadEffectImage(root,key);});
            check(prepared.resolvedEntry==72 && prepared.data.sourceOffset==2206528 && prepared.data.duration==2
                && prepared.data.layers.size()==4,"retail opening effect resolves original bank7 entry72 and four layers");
            check(prepared.data.layers[0].category==1 && prepared.bindings.size()==4 && !prepared.bindings[0].animation
                && prepared.bindings[1].animation==0 && prepared.bindings[2].animation==0 && prepared.bindings[3].animation==0,
                "retail event layer retained and three drawable layers share decoded animation7/3");
            check(prepared.animations.size()==1 && prepared.animations[0].data.sequences.size()==4
                && prepared.animations[0].data.imageReferences==std::vector<std::array<int,2>>{{3,38}},"retail animation resolves full group3 image38 reference");
            check(prepared.images.size()==1 && prepared.images[0].asset.pixels.width==512 && prepared.images[0].asset.pixels.height==362
                && prepared.images[0].asset.source.filename()=="efcimg3_38_0.png","retail native effect preparation decodes actual title-logo atlas once");
            check(prepared.data.layers[1].tracks.size()==8 && prepared.data.layers[2].tracks.size()==8
                && prepared.data.layers[3].tracks.size()==8,"retail drawable layers retain eight original property tracks each");
            if(std::filesystem::is_directory(rawImages)) {
                const auto raw=loadEffectImage(rawImages,{3,38,0});
                check(raw.pixels.rgba==prepared.images[0].asset.pixels.rgba && raw.logicalSize.has_value(),"retail raw effect image decodes identically to independent Toolkit PNG");
            }
            const auto stillPending=narrationLoop.tick(narrationBanks,{},narrationScene);
            check(stillPending.service && stillPending.service->location.event==3 && stillPending.service->location.block==3,
                "retail asset preparation does not advance event or synthesize effect completion");
            FieldEffectPlayer player(root,1);narrationScene.effects=player.runtime;
            const auto started=narrationLoop.tick(narrationBanks,{},narrationScene);
            auto& fx=*player.runtime;
            check(!started.service && fx.records[0].state==1 && fx.records[0].controller==255
                && fx.actorObject[0]==31 && fx.actorObject[1]==30 && fx.animationPool.used==std::vector<int>{1023,1022,1021},
                "retail frame659 allocates original effect record, borrowed actors and LIFO controllers");
            narrationScene.finishFrame();
            check(fx.records[0].state==2 && fx.controllers[255].elapsed==1 && fx.textureReferences.size()==3
                && std::any_of(narrationScene.nextFrameTriggers.begin(),narrationScene.nextFrameTriggers.end(),[](const FieldTrigger& t){return t.type==16 && t.parameter==0;}),
                "retail frame659 evaluates layers then emits effect trigger with three texture references");
            const auto resumed=narrationLoop.tick(narrationBanks,{},narrationScene);
            check(!resumed.service && std::any_of(narrationLoop.trace().begin(),narrationLoop.trace().end(),[](const FieldLocation& p){return p.event==3 && p.block==4;}),
                "retail frame660 consumes wait15 and resumes event3 in the same call");
            narrationScene.finishFrame();
            ImagePixels logo{640,384,std::vector<std::uint8_t>(640*384*4,255)};player.draw(logo);
            check(fx.records[0].state==2 && fx.controllers[255].elapsed==2
                && std::any_of(logo.rgba.begin(),logo.rgba.end(),[](std::uint8_t b){return b!=255;}),
                "retail duration2 retains live looping logo and renders original animation parts");
            unsigned nextFrame=661;std::string boundary;
            for(;nextFrame<2000;++nextFrame) {
                try {
                    const auto result=narrationLoop.tick(narrationBanks,{},narrationScene);
                    if(result.service) {boundary="service "+std::to_string(result.service->opcode)+" event "+std::to_string(result.service->location.event)+" block "+std::to_string(result.service->location.block)+" offset "+std::to_string(result.service->location.sourceOffset);break;}
                    narrationScene.finishFrame();
                } catch(const Unsupported& e) {boundary=e.what();break;}
            }
            std::cout<<"OPENING next frame="<<nextFrame<<" boundary="<<boundary<<'\n';
            check(nextFrame==697 && boundary.find("service 103 event 1 block 10")!=std::string::npos && boundary.find("offset 417")!=std::string::npos
                && fx.records[0].state==2 && fx.controllers[255].elapsed==38,
                "retail opening preserves live logo at next opcode67 boundary on frame697 event1 block10 payload417");
            narrationScene.heldKeys=0;narrationScene.eventMode=FieldEventMode{0x20000,0x20000};
            narrationLoop.tick(narrationBanks,{},narrationScene);narrationScene.finishFrame();
            check(narrationLoop.awaitingKey() && narrationScene.eventMode->next==0x20100 && narrationScene.eventMode->nextParameter==1,
                "retail opcode67 creates wait2 and requests same-scene event mode for root1");
            for(unsigned frame=698;frame<700;++frame) {narrationLoop.tick(narrationBanks,{},narrationScene);narrationScene.finishFrame();}
            check(narrationLoop.awaitingKey() && narrationBanks.variable(0,3)==0 && fx.records[0].state==2,
                "retail logo stays visible indefinitely without a key and polling writes zero to global3");
            narrationScene.heldKeys=0x100000;narrationLoop.tick(narrationBanks,{},narrationScene);narrationScene.finishFrame();narrationScene.heldKeys=0;
            check(!narrationLoop.awaitingKey() && narrationBanks.variable(0,3)==16,
                "explicit key at700 resumes original logo fade and records confirm bit16");
            unsigned removedAt=0;bool logoReleased=false;boundary.clear();
            for(nextFrame=701;nextFrame<1000;++nextFrame) {
                try {
                    narrationScene.heldKeys=nextFrame==800 ? 0x100000U : 0U;
                    const auto result=narrationLoop.tick(narrationBanks,{},narrationScene);
                    if(result.service) {boundary="service "+std::to_string(result.service->opcode);break;}
                    narrationScene.finishFrame();if(!fx.records[0].state && !removedAt) {
                        removedAt=nextFrame;logoReleased=fx.active.empty() && fx.objectPool.used.empty() && fx.animationPool.used.empty()
                            && fx.textureReferences.size()==3 && fx.present[0]==0 && fx.present[1]==0;
                    }
                    if(nextFrame==748) check(fx.records[0].state==2 && fx.controllers[fx.records[0].controller].duration==40
                        && fx.controllers[fx.records[0].controller].elapsed==1 && fx.textureReferences.size()==4 && fx.animationPool.used.empty()
                        && narrationScene.nextFrameTriggers.size()==1 && narrationScene.nextFrameTriggers[0].type==16,
                        "retail chapter image starts at748 with one direct texture and original wait15 trigger");
                    if(nextFrame==749) check(narrationLoop.awaitingKey(),"chapter creation wait releases at749 and original script reaches its second key wait");
                    if(nextFrame==787) {
                        const auto& controller=fx.controllers[fx.records[0].controller];
                        check(controller.elapsed==40 && controller.keys.at(1).real(0x78)==1 && fx.records[0].state==2,
                            "chapter opacity reaches one at frame39 and duration40 retains its live record");
                    }
                    if(nextFrame==799) {
                        ImagePixels card{640,384,std::vector<std::uint8_t>(640*384*4,255)};player.draw(card);
                        check(narrationLoop.awaitingKey() && std::any_of(card.rgba.begin(),card.rgba.end(),[](auto b){return b!=255;}),
                            "chapter title remains drawn while original script waits for another key");
                        FieldEffectCommand unknown;unknown.bank=7;unknown.entry=13;unknown.sourceMode=unknown.targetMode=2;
                        const auto used=fx.controllerPool.used,objects=fx.objectPool.used;const auto refs=fx.textureReferences.size();bool refused=false;
                        try {fx.start(unknown);} catch(const Unsupported&) {refused=true;}
                        check(refused && fx.controllerPool.used==used && fx.objectPool.used==objects && fx.textureReferences.size()==refs && fx.records[1].state==0,
                            "unbound next effect refuses before changing pools, references or records");
                    }
                } catch(const Unsupported& e) {boundary=e.what();break;}
            }
            std::cout<<"KEY OPENING removed="<<removedAt<<" next frame="<<nextFrame<<" boundary="<<boundary<<'\n';
            check(removedAt==737 && logoReleased,
                "original opening script now executes opcode26 and releases logo ownership while retaining textures");
            const auto stop=narrationLoop.trace().back();
            std::cout<<"KEY LOCATION event="<<stop.event<<" block="<<stop.block<<" offset="<<stop.sourceOffset<<'\n';
            check(nextFrame==800 && stop.event==1 && stop.block==16 && stop.sourceOffset==462 && boundary=="service 52",
                "third explicit key retains opcode34 at frame800 without an initialized sound provider");
            narrationScene.bgmFade.emplace();
            narrationLoop.tick(narrationBanks,{},narrationScene);narrationScene.finishFrame();
            check(narrationScene.bgmFade->mode==0 && narrationScene.bgmFade->elapsed==0 && narrationScene.bgmFade->duration==24 && narrationScene.fade.duration==30,
                "retail frame800 schedules nonblocking music fade24 then original visual fade30 in the same pass");
            narrationScene.heldKeys=0;boundary.clear();
            // A supported owner must be present before the pass begins. Retrying
            // the deliberately unserved branch below starts another MoveEvent pass.
            auto transitionBanks=narrationBanks;auto transitionLoop=narrationLoop;
            auto transitionScene=std::make_unique<FieldSceneServices>(narrationScene);
            transitionScene->effects=std::make_shared<FieldEffects>(fx);
            transitionScene->mapChange=FieldMapChange{true};
            for(nextFrame=801;nextFrame<2000;++nextFrame) {
                try {
                    const auto result=narrationLoop.tick(narrationBanks,{},narrationScene);
                    if(result.service) {boundary="service "+std::to_string(result.service->opcode);break;}
                    narrationScene.finishFrame();
                } catch(const Unsupported& e) {boundary=e.what();break;}
            }
            const auto next=narrationLoop.trace().back();
            std::cout<<"BGM OPENING frame="<<nextFrame<<" event="<<next.event<<" block="<<next.block<<" offset="<<next.sourceOffset<<" boundary="<<boundary<<'\n';
            check(narrationScene.currentMapBgm==0 && narrationBanks.map->values[4]==0 && narrationScene.soundReservation->id==0 && !narrationScene.playingBgm,
                "original stop-BGM clears map music and reserves zero without inventing playback state");
            check(fx.records[0].state==0 && fx.present[0]==0 && fx.present[1]==0 && fx.textureReferences.size()==4,
                "original script removes Prologue actors while retaining all four texture references");
            const auto pending=narrationLoop.tick(narrationBanks,{},narrationScene);
            check(nextFrame==831 && next.event==260 && next.block==35 && next.sourceOffset==2362
                && pending.service && pending.service->opcode==0x41 && pending.service->arguments==std::vector<std::int32_t>{101,0,1,1,0}
                && pending.service->location.block==35,
                "retail map101 request retains all five resolved operands and continuation at831 common104 block35 payload2362");
            FieldDispatch handoff{FieldOutcome::running,std::nullopt};unsigned transitionFrame=801;
            for(;transitionFrame<2000;++transitionFrame) {
                handoff=transitionLoop.tick(transitionBanks,{},*transitionScene);
                if(handoff.outcome==FieldOutcome::transition || handoff.service) break;
                transitionScene->finishFrame();
            }
            check(handoff.outcome==FieldOutcome::transition && !handoff.service
                && transitionFrame==831 && transitionScene->mapChange->load==std::array<std::int32_t,6>{101,0,1,1,0,0}
                && transitionScene->eventMode->next==0x10000 && transitionScene->eventMode->current==0x20100,
                "retail frame831 executes map select and ends event dispatch with original load parameters");
            transitionScene->finishFrame();const auto& handedOff=*transitionScene->effects;
            check(handedOff.active.empty() && handedOff.controllerPool.used.empty() && handedOff.objectPool.used.empty() && handedOff.animationPool.used.empty()
                && handedOff.textureReferences.size()==4 && transitionScene->currentMapBgm==0 && transitionBanks.map->values[4]==0,
                "old frame831 tail frees the removed Prologue controller before map initialization");
            bool initBoundary=false;try{transitionLoop.tick(transitionBanks,{},*transitionScene);}catch(const Unsupported& e){initBoundary=std::string(e.what()).find("Map 101 initialization pending")!=std::string::npos;}
            check(initBoundary && transitionScene->eventMode->current==0x20100 && transitionScene->mapChange->load->at(0)==101,
                "frame832 retains destination and old scene before unimplemented InitInit ownership");
        }
    } catch(const std::exception& e) {++failures;std::cout<<"ERROR "<<e.what()<<'\n';}
    std::cout<<checks<<" field checks, "<<failures<<" failures\n";return failures ? 1 : 0;
}
