#include "battle_effects.h"
#include "effect_image_cache.h"
#include "battle_main.h"
#include "effect_sine_table.h"
#include "field_effect_player.h"
#include <fstream>
#include <iostream>
#include <cstring>
#include <set>
using namespace seraph;
namespace {
void require(bool v,const char* text) {if(!v) throw std::runtime_error(text);}
void unblendedSprite() {
    ImagePixels image{2,1,{201,92,35,128,44,33,22,2}};
    ImagePixels canvas{2,1,{11,22,33,255,11,22,33,255}};
    drawAffineEffectSprite(canvas,image,{1,0,0,1,0,0},{0,0,2,1},0,0xffffffffU,0xffffffffU,0);
    require(canvas.rgba==std::vector<std::uint8_t>{201,92,35,128,11,22,33,255},
        "Blend disabled replaces the fragment while retaining the alpha test");
}
void largeEffectPalette() {
    {
        EffectImageCache cache(8);
        int loads=0;
        const auto read=[&]{++loads;return FieldImage{{1,1,{1,2,3,4}}};};
        auto first=cache.get("one",{1,2,3},{},read);
        first.pixels.rgba[0]=42;
        require(cache.get("one",{1,2,3},{},read).pixels.rgba[0]==1&&loads==1,"Effect source retained independently");
        cache.get("one",{1,2,3},{2,2},read);
        cache.get("one",{1,2,3},{},read);
        cache.get("two",{1,2,3},{},read);
        cache.get("one",{1,2,3},{2,2},read);
        cache.get("one",{1,2,4},{2,2},read);
        require(loads==5,"Atlas size, export, variant and LRU eviction must be respected");
    }
    ImagePixels image{64,64,std::vector<std::uint8_t>(64*64*4)};
    ImagePixels canvas=image;
    for(unsigned i=0;i<64*64;++i)for(unsigned k=0;k<4;++k){
        image.rgba[i*4+k]=std::uint8_t(i*(2*k+1)+k*13);
        canvas.rgba[i*4+k]=std::uint8_t(i*17+k*37);
    }
    for(int texture:{0x2100,0xbe2})for(int blend:{1,2}){
        PaletteColor palette;
        palette.blend=texture;
        palette.multiply={1.f,.7f,.45f,.85f};
        palette.add={.3f,.6f,.2f,1.f};
        auto whole=canvas,halves=canvas;
        // The full sprite uses the lookup table. Each half is below the
        // threshold and exercises the original per-pixel blend calculation.
        drawAffineEffectSprite(whole,image,{1,0,0,1,0,0},{0,0,64,64},0,0xffbc92d7U,0xffffffffU,blend,&palette);
        for(int y:{0,32})
            drawAffineEffectSprite(halves,image,{1,0,0,1,0,double(y)},{0,y,64,32},0,0xffbc92d7U,0xffffffffU,blend,&palette);
        require(whole.rgba==halves.rgba,"Large effect palette changed RGB or alpha coverage");
        using Matrix=std::array<double,6>;
        for(auto matrix:{Matrix{-1.25,0,0,1.5,65.25,-2.5},Matrix{1.25,.625,-.625,1.25,12.5,-28.5},
                         Matrix{.125,-1.7,-1.42,.25,74.125,79.25},Matrix{0,1,-1,0,64.5,.5}})
        for(int flip=0;flip<4;++flip){
            auto big=canvas;
            drawAffineEffectSprite(big,image,matrix,{0,0,64,64},flip,0xffbc92d7U,0xffffffffU,blend,&palette);
            for(int y:{0,32}){
                const auto start=canvas.rgba.begin()+y*64*4;
                ImagePixels strip{64,32,{start,start+32*64*4}};
                auto shifted=matrix;shifted[5]-=y;
                drawAffineEffectSprite(strip,image,shifted,{0,0,64,64},flip,0xffbc92d7U,0xffffffffU,blend,&palette);
                require(std::equal(strip.rgba.begin(),strip.rgba.end(),big.rgba.begin()+y*64*4),"Transformed particle sampling changed");
            }
        }
    }
}
void colorBlendSprites() {
    const ImagePixels image{2,1,{201,92,35,128,201,92,35,2}};
    const std::array<std::array<unsigned,2>,5> factors{{
        {0x302,0x303},{0,0x300},{0x307,0},{0x307,1},{0x307,0x301}
    }};
    const std::array<std::array<std::uint8_t,3>,5> colors{{
        {146,121,129},{71,54,31},{130,38,4},{220,188,228},{149,134,198}
    }};
    for(int mode=3;mode<=7;++mode) {
        ImagePixels canvas{2,1,{90,150,224,255,90,150,224,255}};
        drawAffineEffectSprite(canvas,image,{1,0,0,1,0,0},{0,0,2,1},0,0xffffffffU,0xffffffffU,mode);
        const auto& rgb=colors[mode-3];
        require(battleEffectBlendFactors(mode)==factors[mode-3],"Original effect GL blend factors");
        require(canvas.rgba==std::vector<std::uint8_t>{rgb[0],rgb[1],rgb[2],255,90,150,224,255},
            "Effect blend RGB, alpha rejection or canvas coverage");
    }
}
void put(Bytes& b,unsigned p,std::uint32_t n) {if(b.data.size()<p+4) b.data.resize(p+4);for(unsigned i=0;i<4;++i) b.data[p+i]=std::uint8_t(n>>(i*8));}
void real(Bytes& b,unsigned p,float f) {std::uint32_t n;std::memcpy(&n,&f,4);put(b,p,n);}
// legacy: anchors on the drawn position, as before 0.1.217 (journals recorded earlier replay so).
void boundLifetime(bool legacy) {
    FieldEffects f({},{});FieldResources resources({});BattleState b;std::array<BattlePlayerModel,13> models;BattleEffects effects;effects.homeAnchors=!legacy;
    const int object=f.objectPool.allocate();f.objects[object]={100,200,32,48};b.actor(0).put8(0,1);b.actor(0).put64(0x648,object+1);
    models[0].placement.home=models[0].placement.current={100,200,0}; // standing at its MovePos destination
    auto d=std::make_shared<EffectData>();d->duration=2;
    EffectLayer event;event.category=1;event.tracks.resize(4);event.tracks[1].keys={{0,0,0}};event.tracks[3].keys={{0,1,0},{2,0,1}};
    d->sections[22].data={9,0};put(d->sections[20],0,0);put(d->sections[20],4,0xff000000);put(d->sections[20],8,0);put(d->sections[20],12,0xff0000ff);
    EffectLayer layer;layer.type=3;layer.bank=0;layer.entry=0;layer.tracks.resize(3);
    for(auto& t:layer.tracks) t.keys={{0,0,0}};
    put(d->sections[8],0,1);put(d->sections[8],4,3U<<16);put(d->sections[8],8,5);real(d->sections[8],12,2);
    d->sections[13].data={1,1,1,1};real(d->sections[14],0,10);real(d->sections[14],4,20);real(d->sections[14],8,99);
    d->layers={event,layer};const int id=f.playPrepared(d,object,-1,0,1,{});effects.bindings[id]={};
    require(battleMainEffectsPlaying(f),"Allocated active effect must block before its first evaluation");
    unsigned sounds=0;effects.exec(f,resources,b,models,[&](int n){require(n==9,"Effect sound value");++sounds;});
    require(f.controllers[id].elapsed==1 && models[0].placement.current==std::array<float,3>{110,220,0} && models[0].presentation.position==models[0].placement.current,"Evaluate before increment; anchor/offset and forced zero Z");
    require(models[0].visible && models[0].clock.sequence==3 && models[0].clock.phase==5 && sounds==1 && battleMainEffectsPlaying(f),"Object animation and one exact-key sound");
    f.controllers[id].notCheckPlaying=true;require(!battleMainEffectsPlaying(f),"Flag3c bit0 is excluded from blocking query");f.controllers[id].notCheckPlaying=false;
    f.controllers[id].releaseProtected=true;require(!battleMainEffectsPlaying(f),"Protected byte1c excluded from blocking query");f.controllers[id].releaseProtected=false;
    effects.exec(f,resources,b,models,[&](int){++sounds;});
    require(effects.released==1 && effects.executed==2 && sounds==1 && f.active.empty() && f.controllerPool.used.empty() && !battleMainEffectsPlaying(f),"Completion removes controller on duration tick without a repeated sound");
    require(f.objectPool.used==std::vector<int>{object} && b.actor(0).u64(0x648)==std::uint64_t(object)+1 && models[0].clock.phase==7 && models[0].placement.current==(legacy?std::array<float,3>{120,240,0}:std::array<float,3>{110,220,0}),"Finalize preserves borrowed actor and last evaluated key state");
    float alpha;const auto n=b.view().u32(0xe0);std::memcpy(&alpha,&n,4);require(alpha==.5f,"Original event flash interpolation");
    // CalcAnchorPosition reads +0x1c (ARM); the bound layer writes +0x28, so it does not feed back.
    require(effects.anchorsDiffered==legacy&&std::all_of(f.objects.begin(),f.objects.end(),[](const auto& o){return !o.origin;}),
        "Legacy replays note where the drawn and destination anchors differ; anchor origins never outlive a pass");
}
void imageReferences(const std::filesystem::path& root) {
    FieldResources r({});r.initBattleTextureWork(35,511);
    const auto a=r.acquireEffectImage(root,0,2,0),b=r.acquireEffectImage(root,0,2,0);
    require(a==35 && b==35 && r.effectReferenceCount(35)==2 && r.palette.controllers.texture(35).references==2,"Original first-free ascending slot and shared packed-key reference count");
    r.releaseEffectImage(a);require(r.effectImage(35) && r.palette.controllers.texture(35).valid,"Shared image released too early");
    r.releaseEffectImage(b);require(!r.effectImage(35) && !r.effectReferenceCount(35) && !r.palette.controllers.texture(35).valid,"Last reference must release image and texture");
    require(r.acquireEffectImage(root,0,2,0)==35,"Freed original texture slot not reused");
}
void weaponAtlasSelection(const std::filesystem::path& root) {
    // Two solid-color PNGs with different canvases, for one packed texture key.
    constexpr unsigned char tall[]{
        0x89,0x50,0x4e,0x47,0x0d,0x0a,0x1a,0x0a,0x00,0x00,0x00,0x0d,
        0x49,0x48,0x44,0x52,0x00,0x00,0x00,0x01,0x00,0x00,0x00,0x02,
        0x08,0x06,0x00,0x00,0x00,0x99,0x81,0xb6,0x27,0x00,0x00,0x00,
        0x0f,0x49,0x44,0x41,0x54,0x78,0x9c,0x63,0xa8,0x56,0xb2,0xf8,
        0xcf,0x00,0x22,0x00,0x10,0xb0,0x03,0xa9,0x3a,0x68,0x28,0x11,
        0x00,0x00,0x00,0x00,0x49,0x45,0x4e,0x44,0xae,0x42,0x60,0x82};
    constexpr unsigned char wide[]{
        0x89,0x50,0x4e,0x47,0x0d,0x0a,0x1a,0x0a,0x00,0x00,0x00,0x0d,
        0x49,0x48,0x44,0x52,0x00,0x00,0x00,0x02,0x00,0x00,0x00,0x01,
        0x08,0x06,0x00,0x00,0x00,0xf4,0x22,0x7f,0x8a,0x00,0x00,0x00,
        0x0e,0x49,0x44,0x41,0x54,0x78,0x9c,0x63,0xa8,0x56,0xb2,0xf8,
        0x0f,0xc2,0x00,0x0e,0xdb,0x03,0xa9,0x7d,0xe1,0x4a,0xa1,0x00,
        0x00,0x00,0x00,0x49,0x45,0x4e,0x44,0xae,0x42,0x60,0x82};
    std::filesystem::create_directories(root);
    const auto write=[](const auto& path,const auto& bytes) {
        std::ofstream stream(path,std::ios::binary);
        stream.write(reinterpret_cast<const char*>(bytes),sizeof(bytes));
        require(bool(stream),"Could not write the synthetic weapon atlas");
    };
    const auto packed=root/"efcimg0_9_6.dat",loose=root/"efcimg0_9_6.png";
    write(packed,tall);
    write(loose,wide);
    const EffectImageKey key{0,9,6};
    require(loadEffectImage(root,key).source==packed,"Unqualified loader keeps DAT precedence");
    require(loadEffectImage(root,key,{1,2}).source==packed,"A compatible DAT keeps precedence");
    require(loadEffectImage(root,key,{2,2}).source==packed,"An undersized alternate is ignored");
    FieldResources resources({});
    resources.initBattleTextureWork(35,511);
    const auto a=resources.acquireEffectImage(root,0,9,6,{2,1});
    const auto b=resources.acquireEffectImage(root,0,9,6,{2,1});
    const auto* image=resources.effectImage(a);
    require(a==35&&b==a&&resources.effectReferenceCount(a)==2&&image&&image->source==loose&&
        image->pixels.width==2&&image->pixels.height==1,"The compatible same-key PNG owns the shared texture");
    ImagePixels canvas{1,1,{0,0,0,0}};
    drawAffineEffectSprite(canvas,image->pixels,{1,0,0,1,0,0},{1,0,1,1},0,0xffffffffU,0xffffffffU,1);
    require(canvas.rgba==std::vector<std::uint8_t>{123,34,56,255},"The animation draws the previously out-of-bounds crop");
    resources.releaseEffectImage(a);resources.releaseEffectImage(b);
    require(!resources.effectImage(a)&&resources.effectReferenceCount(a)==0,"An alternate atlas uses original reference lifetime");
}
// BattleSceneEnd / ReleaseEffectWork with effects still bound (0.1.307's Shango stop): every
// in-use controller is finalized, returning its texture references; a nested child once only.
void teardownReleasesBindings(const std::filesystem::path& root) {
    FieldEffects f({},{});FieldResources resources({});resources.initBattleTextureWork(35,511);BattleEffects effects;
    const auto data=std::make_shared<EffectData>();data->duration=4;
    const int parent=f.playPrepared(data,-1,-1,0,0,{}),child=f.playPrepared(data,-1,-1,0,0,{}),other=f.playPrepared(data,-1,-1,0,7,{});
    require(parent>=0&&child>=0&&other>=0,"Synthetic controllers");
    f.controllers[std::size_t(parent)].nested={child};f.controllers[std::size_t(parent)].releaseProtected=true;
    const int shared=resources.acquireEffectImage(root,0,9,6,{2,1});
    resources.acquireEffectImage(root,0,9,6,{2,1});resources.acquireEffectImage(root,0,9,6,{2,1});
    effects.bindings[parent].ownedReferences={shared};effects.bindings[child].ownedReferences={shared};
    effects.bindings[other].ownedReferences={shared};
    effects.releaseRemainingBindings(f,resources);
    require(effects.bindings.empty()&&effects.released==3&&resources.effectReferenceCount(shared)==0&&!resources.effectImage(shared),
        "Teardown returns every owned texture reference of protected, nested and ordinary effects");
    effects.releaseRemainingBindings(f,resources);require(effects.released==3,"Nothing left to finalize");
}
void fusedActorClock() {
    FieldEffects f({},{});FieldResources r({});BattleState b;std::array<BattlePlayerModel,13> m;BattleEffects e;
    const int object=f.objectPool.allocate();b.actor(0).put8(0,1);b.actor(0).put64(0x648,object+1);
    auto d=std::make_shared<EffectData>();d->duration=10;
    EffectLayer layer;layer.type=3;layer.bank=0;layer.entry=0;layer.tracks.resize(3);
    for(auto& t:layer.tracks) t.keys={{0,0,0}};
    put(d->sections[8],0,1);put(d->sections[8],4,3U<<16);put(d->sections[8],8,0xffff);real(d->sections[8],12,1.f/3.f);
    d->sections[13].data={0,0,0,0};d->sections[14].data.resize(12);d->layers={layer};
    const int id=f.playPrepared(d,object,-1,0,1,{});e.bindings[id]={};f.controllers[id].elapsed=3;
    e.exec(f,r,b,m,{});
    std::uint32_t bits;std::memcpy(&bits,&m[0].clock.phase,4);
    require(bits==0x33000000U,"Bound actor clock must fuse float(1/3)*3-1; separately rounded arithmetic returns zero");
}
void damageNumbers(const std::filesystem::path& root) {
    FieldResources r([&](const std::string& name,int id,int p){return loadFieldImage(root,name,id,p);});r.loadSystemNumberImage();
    FieldEffects f({},{});f.sine=&originalEffectSineTable;BattleState b;BattlePersistentState game;std::array<BattlePlayerModel,13> models;BattleEffects effects;
    const int object=f.objectPool.allocate();f.objects[object]={400,80,32,48};auto a=b.actor(0);a.put64(0x648,object+1);a.put32(0xbc,0x19);a.put32(0xc8,std::uint32_t(-8));
    const int id=effects.damageNumber(root,f,r,b,game,models,0,true);auto& c=f.controllers[id];c.notCheckPlaying=true;
    const auto& binding=effects.bindings.at(id);
    require(c.duration==30 && c.baseStart==std::array<float,2>{400,80} && f.animationPool.used.size()==5 && binding.ownedReferences.empty(),"Retail number duration, anchor and five borrowed-image animations");
    require(binding.numberRects[1].visible && binding.numberRects[1].x==128 && binding.numberRects[1].y==0 && binding.numberRects[1].offset==32 && !binding.numberRects[2].visible,"Original single digit crop/offset and remaining hidden cells");
    ImagePixels out{640,384,std::vector<std::uint8_t>(640*384*4)};
    for(unsigned tick=0;tick<30;++tick) {
        effects.exec(f,r,b,models,[](int){});
        if(tick<29) {const auto before=b.words;effects.draw(id,out,f,r);require(before==b.words,"Number drawing changed gameplay");}
    }
    require(effects.released==1 && effects.executed==30 && effects.bindings.empty() && f.active.empty() && f.animationPool.used.empty() && f.objectPool.used==std::vector<int>{object},"Number completion must release all five controllers and preserve borrowed object");
    require(r.systemNumberImage() && r.palette.controllers.texture(2).valid && r.effectReferenceCount(35)==0,"Number release must preserve the startup image and avoid temporary texture references");
}
void missEffects(const std::filesystem::path& root) {
    FieldResources resources([&](const std::string& name,int id,int p){return loadFieldImage(root,name,id,p);});resources.loadSystemNumberImage();
    const auto textureRefs=resources.palette.controllers.texture(2).references;
    const auto texturePixels=resources.systemNumberImage()->pixels.rgba;
    {
        FieldEffects f({},{});BattleState b;BattlePersistentState game;std::array<BattlePlayerModel,13> models;BattleEffects effects;
        const int object=f.objectPool.allocate();b.actor(0).put64(0x648,object+1);const auto words=b.words;
        auto rejected=[&](FieldResources& r,int language) {
            bool stopped=false;
            try {effects.miss(root,f,r,b,game,models,0,language);}catch(const Unsupported&) {stopped=true;}
            require(stopped && effects.bindings.empty() && !effects.played && effects.history.empty() && f.active.empty() && f.controllerPool.used.empty() && f.animationPool.used.empty() && f.objectPool.used==std::vector<int>{object},"Missing miss inputs must stop before effect ownership changes");
        };
        rejected(resources,-1);rejected(resources,6);
        FieldResources missingTexture({});rejected(missingTexture,1);
        require(words==b.words,"Invalid miss language/texture changed battle state");
        b.actor(0).put64(0x648,0);rejected(resources,1);
    }
    for(bool noController:{false,true}) {
        FieldEffects f({},{},1,noController?0:1,noController?1:0);
        BattleState b;BattlePersistentState game;std::array<BattlePlayerModel,13> models;BattleEffects effects;
        const int actor=f.objectPool.allocate();b.actor(0).put64(0x648,actor+1);const auto words=b.words;
        const auto controllers=f.controllerPool.free,animations=f.animationPool.free;
        bool stopped=false;try {effects.miss(root,f,resources,b,game,models,0,1);}catch(const Unsupported&) {stopped=true;}
        require(stopped && b.words==words && effects.bindings.empty() && effects.history.empty() && !effects.played && f.active.empty() && f.controllerPool.used.empty() && f.animationPool.used.empty() && f.controllerPool.free==controllers && f.animationPool.free==animations,"Exhausted miss pools must retain a boundary before allocation or gameplay mutation");
    }
    // DAT_004187b0 in the pinned ARM library: the sixth language uses row -1.
    const std::array<int,6> languageRows{0,1,2,3,4,-1};
    for(int language=0;language<6;++language) for(unsigned flags=0;flags<8;++flags) {
        FieldEffects f({},{});f.sine=&originalEffectSineTable;BattleState b;BattlePersistentState game;
        std::array<BattlePlayerModel,13> models;BattleEffects effects;
        const int object=f.objectPool.allocate();const float y=flags%3==0?-20.f:flags%3==1?300.f:80.f;
        f.objects[object]={400,y,32,48};auto a=b.actor(0);a.put8(0,1);a.put64(0x648,object+1);
        a.put8(0x83c,flags&1);models[0].placement.reverse=(flags&2)!=0;b.view().put8(0x7de8,flags&4);
        const auto before=b.words;
        const int id=effects.miss(root,f,resources,b,game,models,0,language);
        require(id>=0 && before==b.words,"Miss allocation changed battle state or failed to allocate its original controller");
        auto& c=f.controllers[id];const auto& binding=effects.bindings.at(id);
        const auto& rect=binding.numberRects.at(1);
        require(binding.bank==0 && binding.entry==1 && c.duration==30 && c.drawOrder==7 && c.base==object && c.target==-1,"Original miss effect identity, priority and borrowed base");
        require(c.baseStart==std::array<float,2>{400,flags%3==0?16.f:flags%3==1?243.f:80.f},"Miss anchor must preserve X and clamp Y using original object half-height");
        require(binding.flip==int(((flags&1) && !(flags&2)) || (flags&4)),"Miss flip precedence must apply actor, object reverse, then battle direction");
        require(binding.numberRects.size()==2 && !binding.numberRects[0].visible && rect.visible && rect.x==8 && rect.y==176+16*languageRows[language] && rect.width==56 && rect.height==16 && rect.offset==0,"Miss must use the localized 56x16 image rectangle, not a digit cell");
        require(binding.textures.at(1).at(0)==2 && binding.ownedReferences.empty() && f.animationPool.used.size()==1 && f.objectPool.used==std::vector<int>{object},"Miss must borrow global texture2 and its actor while owning only one animation");
        require(battleMainEffectsPlaying(f),"Miss helper must leave notCheckPlaying configuration to DamageActionExec");
        c.notCheckPlaying=true;require(!battleMainEffectsPlaying(f),"Configured miss must not block the ordinary effect wait query");
        ImagePixels out{640,384,std::vector<std::uint8_t>(640*384*4)};bool drawn=false;
        for(unsigned tick=0;tick<30;++tick) {
            effects.exec(f,resources,b,models,[](int){});
            if(tick<29) {
                require(f.active.size()==1 && effects.bindings.count(id)==1,"Miss released before its original duration");
                const auto words=b.words;const float elapsed=c.elapsed;
                effects.draw(id,out,f,resources);
                require(words==b.words && c.elapsed==elapsed,"Miss drawing changed gameplay or advanced its effect clock");
                for(std::size_t pixel=3;pixel<out.rgba.size() && !drawn;pixel+=4) drawn=out.rgba[pixel]!=0;
            }
        }
        require(drawn,"Localized miss custom rectangle never produced visible pixels");
        require(effects.released==1 && effects.executed==30 && effects.bindings.empty() && f.active.empty() && f.animationPool.used.empty() && f.controllerPool.used.empty(),"Miss must auto-release its effect and animation on the thirtieth evaluation");
        require(f.objectPool.used==std::vector<int>{object} && a.u64(0x648)==std::uint64_t(object)+1 && f.objects[object].x==400 && f.objects[object].y==y,"Miss completion changed or released its borrowed actor");
        require(resources.systemNumberImage() && resources.palette.controllers.texture(2).valid && resources.palette.controllers.texture(2).references==textureRefs && resources.systemNumberImage()->pixels.rgba==texturePixels && resources.effectReferenceCount(35)==0,"Miss completion changed or released borrowed startup texture2");
    }
}
void stunEffects(const std::filesystem::path& root) {
    // PlayStanEfc (libjniproxy.so_new.c:95069): PlayMissEfc with effect 0/2 and cell x=80, width=72.
    FieldResources resources([&](const std::string& name,int id,int p){return loadFieldImage(root,name,id,p);});resources.loadSystemNumberImage();
    const auto textureRefs=resources.palette.controllers.texture(2).references;
    {
        FieldEffects f({},{});BattleState b;BattlePersistentState game;std::array<BattlePlayerModel,13> models;BattleEffects effects;
        const int object=f.objectPool.allocate();b.actor(0).put64(0x648,object+1);const auto words=b.words;
        for(int language:{-1,6}) {
            bool stopped=false;try {effects.stun(root,f,resources,b,game,models,0,language);}catch(const Unsupported&) {stopped=true;}
            require(stopped && words==b.words && effects.bindings.empty() && f.active.empty() && f.controllerPool.used.empty() && f.animationPool.used.empty(),"Invalid stun language must stop before effect ownership changes");
        }
    }
    const std::array<int,6> languageRows{0,1,2,3,4,-1};
    for(int language=0;language<6;++language) for(unsigned flags=0;flags<8;++flags) {
        FieldEffects f({},{});f.sine=&originalEffectSineTable;BattleState b;BattlePersistentState game;
        std::array<BattlePlayerModel,13> models;BattleEffects effects;
        const int object=f.objectPool.allocate();const float y=flags%3==0?-20.f:flags%3==1?300.f:80.f;
        f.objects[object]={400,y,32,48};auto a=b.actor(0);a.put8(0,1);a.put64(0x648,object+1);
        a.put8(0x83c,flags&1);models[0].placement.reverse=(flags&2)!=0;b.view().put8(0x7de8,flags&4);
        const auto before=b.words;
        const int id=effects.stun(root,f,resources,b,game,models,0,language);
        require(id>=0 && before==b.words,"Stun allocation changed battle state or failed to allocate its original controller");
        auto& c=f.controllers[id];const auto& binding=effects.bindings.at(id);
        require(binding.bank==0 && binding.entry==2 && c.drawOrder==7 && c.base==object && c.target==-1 && c.duration>0,"Original stun effect identity, priority and borrowed base");
        require(c.baseStart==std::array<float,2>{400,flags%3==0?16.f:flags%3==1?243.f:80.f},"Stun anchor must preserve X and clamp Y using original object half-height");
        require(binding.flip==int(((flags&1) && !(flags&2)) || (flags&4)),"Stun flip precedence must apply actor, object reverse, then battle direction");
        unsigned cells=0;
        for(std::size_t i=0;i<c.data->layers.size();++i) {
            const auto& rect=binding.numberRects.at(i);
            if(c.data->layers[i].category || c.animations[i]<0) {require(!rect.visible,"Stun cell bound to a non-image layer");continue;}
            ++cells;
            require(rect.visible && rect.x==80 && rect.y==176+16*languageRows[language] && rect.width==72 && rect.height==16 && rect.offset==0 && binding.textures.at(i).at(0)==2,"Stun must use the localized 72x16 texture2 cell at x=80");
        }
        require(cells>0 && binding.ownedReferences.empty() && f.objectPool.used==std::vector<int>{object},"Stun must borrow global texture2 and its actor");
        const int duration=c.duration;
        ImagePixels out{640,384,std::vector<std::uint8_t>(640*384*4)};bool drawn=false;
        for(int tick=0;tick<duration;++tick) {
            effects.exec(f,resources,b,models,[](int){});
            if(tick<duration-1) {
                require(f.active.size()==1 && effects.bindings.count(id)==1,"Stun released before its original duration");
                const auto words=b.words;effects.draw(id,out,f,resources);
                require(words==b.words,"Stun drawing changed gameplay");
                for(std::size_t pixel=3;pixel<out.rgba.size() && !drawn;pixel+=4) drawn=out.rgba[pixel]!=0;
            }
        }
        require(drawn,"Localized stun cell never produced visible pixels");
        require(effects.released==1 && effects.bindings.empty() && f.active.empty() && f.animationPool.used.empty() && f.controllerPool.used.empty(),"Stun must auto-release its effect and animation at its duration");
        require(f.objectPool.used==std::vector<int>{object} && resources.palette.controllers.texture(2).references==textureRefs,"Stun completion changed its borrowed actor or texture2 ownership");
    }
}
void bossDeathEffect(const std::filesystem::path& root) {
    FieldResources resources([&](const std::string& name,int id,int palette){return loadFieldImage(root,name,id,palette);});
    resources.initBattleTextureWork(35,511);
    FieldEffects f({},{});f.sine=&originalEffectSineTable;
    BattleState battle;BattlePersistentState game;
    std::array<BattlePlayerModel,13> models;BattleEffects effects;
    const int object=f.objectPool.allocate();
    f.objects[object]={150,160,144,96};battle.actor(5).put64(0x648,object+1);
    const int id=effects.play(root,f,resources,battle,game,models,6,0x30,5,5,-1,7,0);
    require(id>=0,"Original boss effect requires an owned controller");
    const int duration=f.controllers.at(id).duration;
    require(duration>=120 && duration<=1000,"Boss effect must survive its disintegration gate");
    const auto blank=std::vector<std::uint8_t>(640*384*4,64);
    ImagePixels image{640,384,blank};unsigned drawn=0;
    for(int tick=0;tick<duration;++tick) {
        effects.exec(f,resources,battle,models,[](int){});
        if(!effects.bindings.count(id))continue;
        image.rgba=blank;
        const auto state=battle.words;
        effects.draw(id,image,f,resources);
        require(battle.words==state,"Drawing the boss effect mutated battle state");
        drawn+=image.rgba!=blank;
    }
    require(drawn>0&&effects.bindings.empty()&&f.active.empty()&&f.objectPool.used==std::vector<int>{object},
        "Boss effect must draw and release only its owned resources");
}
void quarterTurnRetailEffect(const std::filesystem::path& root) {
    FieldResources resources([&](const std::string& name,int id,int palette){return loadFieldImage(root,name,id,palette);});
    resources.initBattleTextureWork(35,511);
    FieldEffects f({},{});f.sine=&originalEffectSineTable;
    BattleState battle;BattlePersistentState game;
    std::array<BattlePlayerModel,13> models;BattleEffects effects;
    const int object=f.objectPool.allocate();
    f.objects[object]={150,160,144,96};battle.actor(5).put64(0x648,object+1);
    const int id=effects.play(root,f,resources,battle,game,models,1,75,5,5,-1,7,0);
    require(id>=0,"Effect 1/75 needs a controller");
    const int duration=f.controllers.at(id).duration;
    ImagePixels image{640,384,std::vector<std::uint8_t>(640*384*4)};
    bool quarterTurn=false,identityChecked=false,drawn=false;
    for(int tick=0;tick<duration;++tick) {
        effects.exec(f,resources,battle,models,[](int){});
        if(!effects.bindings.count(id))continue;
        auto& c=f.controllers.at(id);
        EffectDrawControl control;control.variant=c.variant;control.flip=effects.bindings.at(id).flip;control.nestedDraw=true;
        control.bound.resize(c.keys.size());
        for(std::size_t i=0;i<c.keys.size();++i)control.bound[i]=c.animations[i]>=0||c.nested[i]>=0;
        int quarterLayer=-1;
        for(const auto& op:effectDrawOps(*c.data,c.keys,control))
            if(op.name=="anm"&&op.args[3]>=4&&op.args[3]<=7) {quarterTurn=true;quarterLayer=op.layer;}
        if(quarterLayer>=0&&!identityChecked) {
            const auto saved=c.keys.at(quarterLayer);
            const auto setFlip=[&](int flip) {
                const auto bits=std::uint32_t(saved.integer(8)&0xffff)|(std::uint32_t(std::uint16_t(flip))<<16);
                int word;std::memcpy(&word,&bits,sizeof(word));c.keys[quarterLayer].integer(8,word);
            };
            setFlip(0);
            ImagePixels identity{640,384,std::vector<std::uint8_t>(640*384*4)};
            effects.draw(id,identity,f,resources);
            for(int flip:{-1,8,9}) {
                setFlip(flip);
                ImagePixels actual{640,384,std::vector<std::uint8_t>(640*384*4)};
                effects.draw(id,actual,f,resources);
                require(actual.rgba==identity.rgba,"Out-of-range animation orientation must use the native identity matrix");
            }
            c.keys[quarterLayer]=saved;
            identityChecked=true;
        }
        std::fill(image.rgba.begin(),image.rgba.end(),0);
        const auto state=battle.words;
        effects.draw(id,image,f,resources);
        require(battle.words==state,"Drawing effect 1/75 changed battle state");
        drawn|=std::any_of(image.rgba.begin(),image.rgba.end(),[](std::uint8_t p){return p!=0;});
    }
    require(quarterTurn&&identityChecked&&drawn&&effects.bindings.empty()&&f.active.empty()&&f.objectPool.used==std::vector<int>{object},
        "Effect 1/75 must draw its quarter-turn animation and release its owned resources");
}
void sustainedWaitEffect(const std::filesystem::path& root) {
    FieldResources resources([&](const std::string& name,int id,int palette){return loadFieldImage(root,name,id,palette);});
    resources.initBattleTextureWork(35,511);
    FieldEffects f({},{});f.sine=&originalEffectSineTable;
    BattleState battle;BattlePersistentState game;
    std::array<BattlePlayerModel,13> models;BattleEffects effects;
    const int object=f.objectPool.allocate();
    f.objects[object]={400,160,32,32};battle.actor(0).put64(0x648,object+1);
    const int id=effects.play(root,f,resources,battle,game,models,1,106,0,-1,0,7,0);
    require(id>=0,"Original Aiding Anthem wait effect needs a controller");
    auto& c=f.controllers.at(id);
    const auto owned=effects.bindings.at(id).ownedReferences;
    require(!owned.empty()&&c.base==object&&c.target==-1,"Wait effect owns its images and borrows the singer");
    c.autoRelease=0;c.releaseProtected=true;
    for(int tick=0;tick<c.duration+4;++tick)effects.exec(f,resources,battle,models,[](int){});
    require(effects.bindings.count(id)&&c.elapsed>c.duration&&!battleMainEffectsPlaying(f),
        "A sustained effect outlives its initial duration without blocking the scheduler");
    effects.release(id,f,resources);
    require(effects.bindings.empty()&&f.controllerPool.used.empty()&&f.animationPool.used.empty()&&
        f.objectPool.used==std::vector<int>{object},"Interruption releases the effect and preserves the borrowed singer");
    for(int texture:owned)require(resources.effectReferenceCount(texture)==0,"Wait effect release leaked a texture reference");
}
void nestedEffectPool(const std::filesystem::path& root) {
    FieldResources resources([&](const std::string& name,int id,int palette){return loadFieldImage(root,name,id,palette);});
    resources.initBattleTextureWork(35,511);
    FieldEffects field({},{});BattleState battle;BattlePersistentState game;
    std::array<BattlePlayerModel,13> models;BattleEffects effects;
    const auto play=[&]{return effects.play(root,field,resources,battle,game,models,4,179,-1,-1,0,7,0);};
    std::vector<int> roots;
    // Retail 4/179 uses one controller and sixteen children. Five targets
    // can share the pool on a single field-to-battle route.
    for(unsigned n=0;n<15;++n) {
        const auto id=play();
        require(id>=0&&effects.bindings.size()==17*(n+1),"Nested battle effects must share the original controller pool");
        roots.push_back(id);
    }
    const auto last=play();
    require(last>=0&&field.active.size()==16&&field.controllerPool.free.empty()&&
        effects.bindings.size()==256&&play()==-1,"The native pool permits a parent with no available child controllers");
    roots.push_back(last);
    std::set<int> textures;
    for(const auto& [id,binding]:effects.bindings) {
        require(field.controllers.at(id).externallyDriven,"Every binding owns a live controller");
        textures.insert(binding.ownedReferences.begin(),binding.ownedReferences.end());
    }
    for(int id:roots)effects.release(id,field,resources);
    require(effects.released==256&&effects.bindings.empty()&&field.active.empty()&&
        field.controllerPool.used.empty()&&field.animationPool.used.empty(),"Finalizing roots returns all child ownership to the pools");
    for(int texture:textures)require(resources.effectReferenceCount(texture)==0,"Nested effect release leaked a texture reference");
}
}
int main(int argc,char** argv) {try {
    if(argc==3&&std::string_view(argv[1])=="--weapon-atlas") {
        weaponAtlasSelection(argv[2]);teardownReleasesBindings(argv[2]);
        std::cout<<"Weapon atlas selection, draw, texture lifetime and teardown passed\n";
        return 0;
    }
    if(argc!=2) throw std::runtime_error("Expected retail assets");
    unblendedSprite();colorBlendSprites();largeEffectPalette();boundLifetime(false);boundLifetime(true);fusedActorClock();imageReferences(argv[1]);
    damageNumbers(argv[1]);missEffects(argv[1]);stunEffects(argv[1]);bossDeathEffect(argv[1]);
    quarterTurnRetailEffect(argv[1]);sustainedWaitEffect(argv[1]);nestedEffectPool(argv[1]);
    std::cout<<"14 grouped effect ownership/evaluation contracts, 0 failures\n";return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
