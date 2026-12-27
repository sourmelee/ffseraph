#include "battle_render.h"
#include "field_story_render.h"
#include "story_save.h"
#include <fstream>
#include <iostream>
#include <set>
using namespace seraph;
namespace {
void require(bool ok,const char* message) {if(!ok) throw std::runtime_error(message);}
template<class F> void unsupported(F f) {try {f();} catch(const Unsupported&) {return;}throw std::runtime_error("Expected explicit rendering boundary");}
void sourceCases(const std::filesystem::path& path) {
    std::ifstream in(path);std::string magic;std::getline(in,magic);require(magic=="SERAPH_BATTLE_BACKGROUND_SOURCE_V1","Background fixture format");
    int width,height,phase,timer,sx,sy,x,y;float w,h;std::uint32_t color;unsigned count=0;
    while(in>>width) {
        require(bool(in>>height>>phase>>timer>>sx>>sy>>x>>y>>w>>h>>color),"Truncated source background case");
        const auto c=battleBackgroundDraw(width,height,phase,timer,{sx,sy});
        require(c.texture==12 && c.source==std::array<int,4>{0,0,width,height} && c.destination==std::array<float,4>{float(x),float(y),w,h} && c.color==color,"Original DrawBtlBg geometry/color projection differs");++count;
    }
    require(count==48,"Background source inventory");std::cout<<count<<" source-derived background geometry/color cases, 0 failures; not ARM cases\n";
}
void raster() {
    const ImagePixels colors{2,2,{255,0,0,255,0,255,0,255,0,0,255,255,255,255,255,255}};
    for(int flip=0;flip<4;++flip) {
        ImagePixels dst{2,2,std::vector<std::uint8_t>(16)};BattleDrawCommand c{19,5,1,flip,{0,0,2,2},{0,0,2,2}};
        drawBattleRectangle(dst,colors,c);
        for(int y=0;y<2;++y) for(int x=0;x<2;++x) for(unsigned k=0;k<4;++k)
            require(dst.rgba[std::size_t(y*2+x)*4+k]==colors.rgba[std::size_t((flip&2?1-y:y)*2+(flip&1?1-x:x))*4+k],"Flip raster axes");
    }
    ImagePixels dst{4,1,std::vector<std::uint8_t>(16)};BattleDrawCommand c{19,5,1,0,{0,0,2,1},{0,0,4,1}};drawBattleRectangle(dst,colors,c);
    require(dst.rgba[0]==255 && dst.rgba[4]==255 && dst.rgba[9]==255 && dst.rgba[13]==255,"Pixel-center nearest stretch");
    dst={1,1,{0,0,0,255}};c.destination={-1,0,2,1};drawBattleRectangle(dst,colors,c);require(dst.rgba==std::vector<std::uint8_t>{0,255,0,255},"Clipped source mapping");
    c.source={0,0,1,1};c.destination={0,0,1,1};c.color=0xffffff80U;dst={1,1,{0,0,0,255}};drawBattleRectangle(dst,colors,c);
    require(dst.rgba==std::vector<std::uint8_t>{128,0,0,255},"Source alpha/tint composition");
    PaletteColor pal;pal.multiply[0]=.5f;dst={1,1,{0,0,0,255}};drawBattleRectangle(dst,colors,c,pal);require(dst.rgba[0]==64,"Palette multiply precedes alpha");
    auto mixed=colors;
    mixed.rgba[3]=0;mixed.rgba[7]=103;
    for(int flip=0;flip<4;++flip)for(const auto opacity:{0xffU,0x93U}){
        BattleDrawCommand ordinary{12,-1,0,flip,{0,0,2,2},{-1.25f,-0.25f,6.5f,4.0f},0xffffff00U|opacity};
        auto reference=ordinary;
        reference.transform=std::array<float,6>{1,0,0,1,0,0};
        ImagePixels fast{5,3,std::vector<std::uint8_t>(60,73)},slow=fast;
        drawBattleRectangle(fast,mixed,ordinary);
        drawBattleRectangle(slow,mixed,reference);
        require(fast.rgba==slow.rgba,"Untinted draw must equal the general raster with scaling, clipping, flips and alpha");
    }
    for(unsigned tint:{0x000000ffU,0x96481292U,0xffcccc00U}){
        BattleDrawCommand solid{12,-1,0,0,{1,0,1,1},{-1,2,18,11},tint};
        auto reference=solid;reference.transform=std::array<float,6>{1,0,0,1,0,0};
        for(const auto* src:{&colors,static_cast<const ImagePixels*>(&mixed)}){
            ImagePixels fast{19,17,std::vector<std::uint8_t>(19*17*4,93)},slow=fast;
            drawBattleRectangle(fast,*src,solid);
            drawBattleRectangle(slow,*src,reference);
            require(fast.rgba==slow.rgba,"Solid tint, destination alpha and clip match the inverse sampler");
        }
    }
    for(int flip=0;flip<4;++flip){
        BattleDrawCommand actor{19,5,0,flip,{0,0,2,2},{0,0,2,2},0x968721cdU};
        actor.transform=std::array<float,6>{-32,0,0,32,63.75f,-.5f};
        ImagePixels whole{64,64,std::vector<std::uint8_t>(64*64*4,133)};
        drawBattleRectangle(whole,mixed,actor,pal);
        // Strips are small enough to use the original general path.
        for(int y=0;y<64;y+=8){
            ImagePixels strip{64,8,std::vector<std::uint8_t>(64*8*4,133)};
            auto part=actor;(*part.transform)[5]-=y;
            drawBattleRectangle(strip,mixed,part,pal);
            require(std::equal(strip.rgba.begin(),strip.rgba.end(),whole.rgba.begin()+y*64*4),"Scaled actor palette and alpha");
        }
    }
    c.source[2]=3;unsupported([&]{drawBattleRectangle(dst,colors,c);});c.source[2]=1;c.flip=4;unsupported([&]{drawBattleRectangle(dst,colors,c);});
    c.flip=0;pal.blend=0;unsupported([&]{drawBattleRectangle(dst,colors,c,pal);});
}
void model() {
    BattlePlayerModel m;m.singleImage=false;m.objectPriority=2;m.textures={14};auto data=std::make_shared<BattleAnimation>();m.data=data;
    data->frames={{0,1,2,2,3}};data->sequences={{{{2,{{0,2,-3,1,0xff00ff80U,0},{-1,0,0,0,0,0},{4,0,0,0,0,0}}},{2,{{0,-4,5,2,0xffffffffU,0}}}}, {}}};
    auto c=battleModelDraw(m,{10,20},true);require(c.size()==1 && c[0].source==std::array<int,4>{1,2,2,3} && c[0].destination==std::array<float,4>{6,17,2,3} && c[0].flip==0 && c[0].color==0xff00ff80U,"Local offset/facing/tint or invalid sprite guard");
    m.clock.phase=2;m.clock.enabled=false;c=battleModelDraw(m,{10,20});require(c[0].destination==std::array<float,4>{6,25,2,3} && c[0].flip==2,"Drawing sampled global time or required Exec enabled");
    for(unsigned flip:{0U,1U,2U,3U,8U,9U,255U}) {
        const unsigned effective=flip<=3?flip:0;
        c=battleModelDraw(m,{10,20},flip);
        require(c[0].flip==int(2^effective) && c[0].destination==std::array<float,4>{
            10+((effective&1)?2.f:-4.f),20+((effective&2)?-8.f:5.f),2,3},"Raw actor Flip must preserve axes and make8/9 identity");
    }
    for(unsigned flip:{4U,5U,6U,7U}) {
        c=battleModelDraw(m,{10,20},flip);
        require(c.size()==1&&c[0].transform==battleActorTransform(0,flip,{10,20})&&c[0].flip==2&&
            c[0].destination==std::array<float,4>{-4,5,2,3},
            "Quarter-turn facing composes around the actor anchor and preserves the animated part flip");
    }
    m.clock.sequence=100;require(battleModelDraw(m,{0,0}).empty(),"Original invalid sequence guard");m.clock.sequence=0;m.clock.phase=0;
    data->sequences[0].keys[0].parts[0].rotation=90;unsupported([&]{battleModelDraw(m,{0,0});});data->sequences[0].keys[0].parts[0].rotation=0;
    m.presentation.rotation=90;m.presentation.scale={2,1,1};
    c=battleModelDraw(m,{10,20},0);
    require(c.size()==1&&c[0].transform==std::array<float,6>{0,2,-1,0,10,20},"Animated actor native 90-degree XY scale basis");
    require(c[0].source==std::array<int,4>{1,2,2,3}&&c[0].flip==1,
        "Animated scaled actor preserves source and facing0 flip");
    c=battleModelDraw(m,{10,20},1);
    require(c.size()==1&&c[0].transform==std::array<float,6>{0,2,1,0,10,20},"Animated actor native 90-degree facing1 scale composition");
    m.textures.clear();unsupported([&]{battleModelDraw(m,{0,0});});m.visible=false;require(battleModelDraw(m,{0,0}).empty(),"Hidden controller draw guard");
    m.visible=true;m.singleImage=true;m.textures={19};m.box={32,48};
    m.presentation.rotation=0;m.presentation.scale={1,1,1};
    c=battleModelDraw(m,{156,140});require(c[0].destination==std::array<float,4>{140,116,32,48},"Static controller half-box layout");
    m.presentation.rotation=90;m.presentation.scale={2,1,1};
    c=battleModelDraw(m,{156,140},0);
    require(c.size()==1&&c[0].transform==std::array<float,6>{0,2,-1,0,156,140},"Single-image actor native 90-degree XY scale basis");
}
void live(const std::filesystem::path& root) {
    FieldStoryRuntime s(root);const auto constants=Bytes::load(root/"field_constant.dat"),messages=Bytes::load(root/"msg0.msd");const auto text=storyMessages(messages,1);
    s.scene.sentenceLayout=[&](int id,int width){return sentenceLines(fieldNameText(text.records.at(std::size_t(id)).text,s.names),width,[](const auto& t){return int(t.size())*10;});};
    s.scene.messageLayout=[&](int bank,int id,int width){require(bank==0,"Real opening message bank");const auto& t=text.records.at(std::size_t(id));return FieldMessageContent{sentenceLines(fieldNameText(t.text,s.names),width,[](const auto& p){return int(p.size())*10;}),fieldNameText(t.speaker,s.names)};};
    const std::set<unsigned> keys{533,700,800,1360,2000,2200,3000,3200,3600,3800,4000,4200};std::string boundary;unsigned fadeDraws=0;
    bool drewEntry=false;
    for(unsigned tick=0;tick<5000 && s.frame<4369 && boundary.empty();++tick) {
        const auto previousFade=s.battleFade.frames;
        try {const bool key=keys.count(tick)!=0;require(!s.tick(key?0x100000U:0U,key).service,"Unsupported real field service");}
        catch(const Unsupported& e) {boundary=e.what();}
        if(!drewEntry&&boundary.empty()&&s.battleGame.current==4) {
            require(s.battle.view().i32(0x6de8)==0&&!s.resources.battleBackground(),
                "Battle entry must be tested before texture 12 is installed");
            const auto entry=renderBattleStory(s,BattleRenderMode::sceneVisibility);
            require(entry.commands.empty()&&entry.actors.empty()&&
                std::all_of(entry.pixels.rgba.begin(),entry.pixels.rgba.end(),[](auto x){return x==255;}),
                "Native battle entry must draw only white without its background");
            unsupported([&]{renderBattleStory(s,BattleRenderMode::setupInspection);});
            drewEntry=true;
        }
        if(s.battleFade.frames!=previousFade) {
            require(s.battleFade.frames==previousFade+1 && s.battleFade.groupPreparations==s.battleFade.frames && s.frame==4275+s.battleFade.frames && s.battle.view().i32(0x6de8)==1,"Rendering must observe ten completed original fade frames");
            const auto words=s.battle.words;const auto phases=s.lifecycle.size();const auto groups=s.battleFade.groupPreparations;
            const auto assets=prepareBattleRenderAssets(s);
            const auto plain=renderBattleStory(s,assets,BattleRenderMode::setupInspection);
            auto dirty=plain;
            std::fill(dirty.pixels.rgba.begin(),dirty.pixels.rgba.end(),77);
            auto* storage=dirty.pixels.rgba.data();
            const auto reused=renderBattleStory(s,BattleRenderMode::setupInspection,std::move(dirty));
            require(reused.pixels.rgba.data()==storage&&reused.pixels.rgba==plain.pixels.rgba&&
                    reused.actors==plain.actors&&reused.commands.size()==plain.commands.size(),
                    "Reused frame storage leaked pixels or actor commands during a fade");
            const auto startup=renderBattleStory(s,assets,BattleRenderMode::startupInspection);
            const unsigned alpha=battleFadeWhiteAlpha(s.battle);
            require(startup.actors==std::vector<unsigned>{5,0} && startup.commands.size()==(alpha?4U:3U),"Startup inspection must preserve real actors and append only the original white overlay");
            if(alpha) {
                require(startup.commands.back().texture==-1 && startup.commands.back().color==(0xffffff00U|alpha),"Original state1 overlay source color differs");
                auto expected=plain.pixels;const ImagePixels white{1,1,{255,255,255,255}};
                drawBattleRectangle(expected,white,startup.commands.back());
                require(startup.pixels.rgba==expected.rgba && startup.pixels.rgba!=plain.pixels.rgba,"Startup overlay raster must blend after the actual battlefield");
            } else require(startup.pixels.rgba==plain.pixels.rgba,"Final fade frame must have no white overlay");
            require(s.battle.words==words && s.lifecycle.size()==phases && s.battleFade.groupPreparations==groups && s.battleModels[0].clock.phase==1 && s.battleModels[5].clock.phase==1 && s.battleInit.playerBeforeModel->executions==1 && s.battleEnemies.objects[0]->executions==1 && s.battlePersistent.random.used()==0,"Startup painting must not repeat draw-side group work, managers or RNG");
            ++fadeDraws;
        }
    }
    require(boundary.empty() && s.frame==4369 && s.mapId==300 && fadeDraws==10 && s.battleFade.frames==10 && s.battleFade.groupPreparations==10 && !s.battleFade.mainPending && s.battleMain.completedFrames==84 && !s.battleMain.schedulerPending && s.battle.view().i32(0x6de8)==2 && s.battle.view().i32(0x6dec)==2 && s.battle.view().u32(0x7dbc)==94 && !s.battle.view().u64(0x6df0) && s.battleEnemyRowsChecked && s.battleStartATB.completed && s.battleAppearance.completed && s.battleEnemies.completed && s.battleInit.statusCompleted && s.battleInit.backgroundCompleted && s.battleInit.formationInitChecked,"Real completed battle fade/caller boundary");
    require(drewEntry,"Opening route did not exercise the native entry frame");
    const auto retainedField=renderFieldStory(s,constants);const auto assets=prepareBattleRenderAssets(s);
    require(assets.background==0 && assets.palette==0 && assets.image.source.filename()=="btlbg0_0.png" && assets.image.pixels.width==650 && assets.image.pixels.height==398,"Real requested background key/asset");
    const auto sceneState=s.battle.view().u32(0x6de8);s.battle.view().put32(0x6de8,0);
    const auto hidden=renderBattleStory(s,assets);require(hidden.actors.empty() && hidden.commands.empty() && std::all_of(hidden.pixels.rgba.begin(),hidden.pixels.rgba.end(),[](auto x){return x==255;}),"Original state0 scene must draw only white");
    s.battle.view().put32(0x6de8,sceneState); // Restore the real boundary before read-only snapshots.
    const auto bc=s.battle.words;const auto members=s.battlePersistent.members;const auto models=s.battleModels;const auto used=s.scene.effects->objectPool.used,free=s.scene.effects->objectPool.free;
    const auto objects=s.scene.effects->objects;const auto field=s.actors->slots();const auto* loop=s.loop.get();const auto draws=s.battlePersistent.random.used();const auto lifecycle=s.lifecycle.size();
    const auto image=renderBattleStory(s,assets,BattleRenderMode::setupInspection);
    require(renderBattleStory(s,BattleRenderMode::setupInspection).pixels.rgba==image.pixels.rgba,
        "Rendering directly from the native background changed live pixels");
    require(image.actors==std::vector<unsigned>{5,0} && image.commands.size()==3,"Original enemy/player object priority order");
    const auto originalModel=s.battleModels[0];
    auto scaledModel=originalModel;
    scaledModel.presentation.rotation=90;
    scaledModel.presentation.scale={2,1,1};
    s.battleModels[0]=scaledModel;
    const auto liveScaled=renderBattleStory(s,assets,BattleRenderMode::setupInspection);
    s.battleModels[0]=originalModel;
    bool foundScaled=false;
    for(const auto& command:liveScaled.commands) if(command.actor==0) {
        require(command.transform==std::optional<std::array<float,6>>(
            std::array<float,6>{0,2,-1,0,400,80}),
            "Live player presentation did not publish the native 90-degree XY scale transform");
        foundScaled=true;
    }
    require(foundScaled,"Live scaled actor presentation produced no player command");
    unsupported([&]{renderBattleStory(s,assets);});
    require(renderBattleStory(s,assets,BattleRenderMode::startupInspection).pixels.rgba==image.pixels.rgba,"Finished startup inspection must preserve the current scoped battle raster");
    s.battleInit.playerBeforeModel->autoRelease=true;s.battleEnemies.objects[0]->autoRelease=true;
    require(renderBattleStory(s,assets,BattleRenderMode::setupInspection).pixels.rgba==image.pixels.rgba,"Release byte18 must not control drawing");
    s.battleInit.playerBeforeModel->autoRelease=false;s.battleEnemies.objects[0]->autoRelease=false;
    s.battleEnemies.objects[0]->active=false;
    require(renderBattleStory(s,assets,BattleRenderMode::setupInspection).actors==std::vector<unsigned>{0},"Original byte19 must gate sprite manager ownership");
    s.battleEnemies.objects[0]->active=true;
    require(image.commands[1].texture==19 && image.commands[1].actor==5 && image.commands[2].texture==14 && image.commands[2].actor==0,"Actual shared texture/controller owners");
    require(image.pixels.rgba!=hidden.pixels.rgba && image.pixels.rgba!=retainedField.pixels.rgba,"Battle assets failed to draw");
    for(int repeat=0;repeat<3;++repeat) require(renderBattleStory(s,assets,BattleRenderMode::setupInspection).pixels.rgba==image.pixels.rgba && renderFieldStory(s,constants).pixels.rgba==retainedField.pixels.rgba,"Read-only battle/field views changed pixels");
    require(s.battle.words==bc && s.battlePersistent.random.used()==draws && s.loop.get()==loop && s.lifecycle.size()==lifecycle && s.scene.effects->objectPool.used==used && s.scene.effects->objectPool.free==free && s.battleFade.frames==10 && s.battleFade.groupPreparations==10 && s.battle.view().i32(0x816c)==48 && s.battle.view().i32(0x8170)==1 && s.battle.view().u64(0x8198)==21 && !s.battle.view().u32(0x7df8) && !s.battle.view().u32(0x7df4),"Drawing changed battle/field lifecycle, group/hand ownership, waits, RNG or allocator");
    for(const auto& [id,m]:members) require(s.battlePersistent.members.at(id).words==m.words,"Drawing mutated persistent member");
    for(unsigned i=0;i<64;++i) require(s.actors->at(i).words==field[i].words,"Drawing mutated field actors");
    for(unsigned i=0;i<13;++i) require(s.battleModels[i].data==models[i].data && s.battleModels[i].textures==models[i].textures && s.battleModels[i].calls==models[i].calls && s.battleModels[i].clock.phase==models[i].clock.phase && s.battleModels[i].clock.sequence==models[i].clock.sequence,"Drawing advanced/rebound an animation");
    for(unsigned i=0;i<objects.size();++i) require(s.scene.effects->objects[i].x==objects[i].x && s.scene.effects->objects[i].y==objects[i].y,"Inspection installed anticipated actor positions");
    auto cache=assets;cache.image.pixels.rgba.assign(cache.image.pixels.rgba.size(),0);
    require(renderBattleStory(s,cache,BattleRenderMode::setupInspection).pixels.rgba==image.pixels.rgba,"Drawing used a stale UI snapshot instead of native background ownership");
    require(!s.battleInit.playerBeforeModel->autoRelease && !s.battleEnemies.objects[0]->autoRelease && s.battle.actor(0).i32(0x63c)==400 && s.scene.effects->objects[31].x==400 && s.battleModels[0].placement.flip==0 && image.commands[2].destination==std::array<float,4>{376,56,48,48} && image.commands[2].flip==0 && s.resources.palette.controllers.texture(12).valid && s.resources.battleBackground(),"Inspection must read actual placement/facing while preserving release ownership and background ownership");
    auto wrong=assets;wrong.palette=1;unsupported([&]{renderBattleStory(s,wrong);});
    bool missing=false;try {loadFieldImage(root,"btlbg",0,9999);}catch(const std::exception&) {missing=true;}require(missing,"Battle background must not fall back to palette0");
    // Direct controllers are drawn slot 0 then slot 1, independently of
    // their pool order, active byte, or the later back-attack sprite matrix.
    auto rect=std::make_shared<EffectData>();
    rect->layers.push_back({0,5,0,0,0,0,{}});
    const auto addRect=[&](unsigned offset,int rgb) {
        const int id=s.scene.effects->playPrepared(rect,-1,-1,0,0,{});
        auto& controller=s.scene.effects->controllers.at(id);
        controller.active=0;
        auto& key=controller.keys.at(0);
        key.integer(0,1);key.integer(4,1);
        key.real(8,4);key.real(0xc,4);
        key.real(0x60,1);key.real(0x64,1);key.real(0x68,1);
        for(int i=0;i<4;++i)key.real(0x6c+4*i,i==rgb||i==3?1.f:0.f);
        key.integer(0x7c,1);
        s.battleEffects.bindings[id].managerExec=false;
        s.battle.view().put64(offset,std::uint64_t(id)+1);
        return id;
    };
    const int second=addRect(0x30,1);
    addRect(0x28,0);
    s.battle.view().put32(0x7de8,s.battle.view().u32(0x7de8)|4);
    auto& foregroundGuard=s.scene.effects->controllers.at(second);
    foregroundGuard.active=1; // Even if active in the pool, it is not a sprite-manager effect.
    const auto beforeDraw=storyStateFingerprint(s);
    const auto direct=renderBattleStory(s,assets,BattleRenderMode::setupInspection);
    const auto pixel=[&](int x,int y) {
        const auto* p=direct.pixels.rgba.data()+4*(640*y+x);
        return std::array<std::uint8_t,3>{p[0],p[1],p[2]};
    };
    require(pixel(320,192)==std::array<std::uint8_t,3>{0,255,0}
        && pixel(170,192)!=std::array<std::uint8_t,3>{0,255,0}
        && storyStateFingerprint(s)==beforeDraw,"Direct background order, back-attack exclusion or read-only draw");
    s.battle.view().put64(0x30,s.scene.effects->controllers.size()+1);
    unsupported([&]{renderBattleStory(s,assets,BattleRenderMode::setupInspection);});
    std::cout<<"LIVE_BATTLE_RENDER frame4369/Map300 pre-damage prefix; ten real startup fade rasters; actual placement/facing, native background12 650x398; textures19/14; actors5,0; active model owners preserved; repeated draw/retry unchanged; 5 original combat RNG\n";
    for(const auto& c:image.commands) std::cout<<"DRAW actor="<<c.actor<<" texture="<<c.texture<<" priority="<<c.priority<<" source="<<c.source[0]<<','<<c.source[1]<<','<<c.source[2]<<','<<c.source[3]<<" destination="<<c.destination[0]<<','<<c.destination[1]<<','<<c.destination[2]<<','<<c.destination[3]<<" flip="<<c.flip<<'\n';
}
}
int main(int argc,char** argv) {
    try {require(argc==3,"Expected source fixture and actual game assets");sourceCases(argv[1]);raster();model();live(argv[2]);std::cout<<"3 grouped raster/controller/live rendering contracts, 0 failures; no new ARM conformance cases\n";return 0;}
    catch(const std::exception& e) {std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}
}
