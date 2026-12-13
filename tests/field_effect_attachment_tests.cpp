#include <map>
#include "effect_runtime.h"
#include "field_actors.h"
#include "field_effect_player.h"
#include "field_walk.h"
#include <algorithm>
#include <cstring>
#include <fstream>
#include <iostream>
#include <sstream>

using namespace seraph;
namespace {
void check(bool value,const char* error) {if(!value) throw std::runtime_error(error);}

void actor(FieldActor& a,int id,int layer,int z,int offsetX,int offsetY,int x,int y) {
    using A=FieldActor;
    a[A::id]=id;a[A::layer]=layer;a[A::z]=z;
    a[A::offsetX]=offsetX;a[A::offsetY]=offsetY;a[A::pixelX]=x;a[A::pixelY]=y;
}

void project(std::istringstream& row) {
    unsigned geometry=0;row>>geometry;
    Bytes packet{std::vector<std::uint8_t>(17)};
    for(auto& value:packet.data) {
        unsigned byte=0;row>>byte;value=std::uint8_t(byte);
    }
    std::array<int,12> expected{};
    for(auto& value:expected) row>>value;
    check(bool(row)&&geometry<=2,"attachment fixture operands");

    Bytes constants{std::vector<std::uint8_t>(256)};
    FieldResources resources([](const auto&,int,int)->FieldImage {throw std::runtime_error("unexpected actor image load");});
    FieldActors actors(constants,resources,{});
    auto& source=actors.at(7);auto& target=actors.at(11);
    actor(source,16,1,22,4,-3,429,200);
    actor(target,27,0,0,0,5,202,170);
    FieldTileMap map;
    map.start.width=12;map.start.height=10;map.layers.resize(2);
    map.layers[0].wrapX=map.layers[1].wrapY=geometry>=1;
    map.layers[0].wrapY=map.layers[1].wrapX=geometry==2;
    std::vector<FieldScrollLayer> scroll(2);
    // The ARM harness writes layer 1's scroll record +0 / +4 (tools/field_effect_attachment_contract.py:
    // scroll + 0x30 / + 0x34), the GetScrollPos base. The presented origin (+0x28 / +0x2c) is a decoy here.
    scroll[0].base={81,51};scroll[1].base={-43,67};scroll[0].presented={9081,9051};scroll[1].presented={7043,7067};
    std::array<int,16> shake{};
    auto data=std::make_shared<EffectData>();data->duration=30;
    FieldEffects effects([&](int bank,int entry){check(bank==0&&entry==0,"wrong effect resource");return data;},{});
    effects.field.emplace(EffectFieldScene{actors,map,scroll,shake});
    constexpr std::array<std::array<float,2>,3> zoom{{{1,1},{.75f,1.25f},{1.5f,.5f}}};
    constexpr std::array<std::array<float,2>,3> screens{{{640,384},{672,352},{624,416}}};
    effects.view.screen=screens[geometry];effects.view.zoom=zoom[geometry];
    const auto slot=effects.start(fieldEffectCommand(packet));
    check(slot==0,"attached effect did not allocate a record");
    const auto& r=effects.records[0];
    const std::array<int,12> actual{r.state,r.index,int(r.flags),r.sourceCharacter,r.targetCharacter,
        r.sourceActor,r.targetActor,r.observe,r.position[0],r.position[1],r.position[2],r.position[3]};
    check(actual==expected,"attached effect setup differs from ARM");
    const auto& c=effects.controllers.at(r.controller);
    check(c.baseStart==std::array<float,2>{float(r.position[0]),float(r.position[1])}&&
        c.targetStart==std::array<float,2>{float(r.position[2]),float(r.position[3])},"controller must capture its initial anchors");
    for(int tick=0;tick<2;++tick) {
        source[FieldActor::pixelX]=429+17*tick;
        target[FieldActor::pixelY]=170-24*tick;
        scroll[1].base[0]=-43+21*tick;
        shake[6]=-7;shake[7]=9;shake[13]=tick?1<<7:0;
        int state=0,triggerCount=0;float elapsed=0;std::array<float,4> positions{};
        row>>state>>triggerCount>>elapsed;
        for(auto& position:positions) row>>position;
        check(bool(row),"attachment fixture tick");
        int seen=0;
        effects.advance([&](int type,int index){check(type==16&&index==0,"wrong attachment trigger");++seen;});
        const auto& from=effects.objects.at(c.base);
        const auto& to=effects.objects.at(c.target);
        check(std::array<float,4>{from.x,from.y,to.x,to.y}==positions,"live attachment position differs from ARM");
        check(r.state==state&&seen==triggerCount&&c.elapsed==elapsed,"attachment tail differs from ARM");
    }
}

void verifyCircle(const std::filesystem::path& assets) {
    Bytes constants{std::vector<std::uint8_t>(256)};
    FieldResources resources([](const auto&,int,int)->FieldImage {throw std::runtime_error("unexpected actor image load");});
    FieldActors actors(constants,resources,{});
    actor(actors.at(3),10,0,0,0,0,320,192);
    FieldTileMap map;map.start.width=20;map.start.height=12;map.layers.resize(1);
    const std::vector<FieldScrollLayer> scroll(1);
    const std::array<int,16> shake{};
    FieldEffectPlayer player(assets,1);
    player.runtime->field.emplace(EffectFieldScene{actors,map,scroll,shake});
    const FieldEffectCommand torch{6,52,1,7,0,0,10,0,0,10,0,0x3c};
    check(player.runtime->start(torch)==0,"torch projection failed to start");
    const auto trigger=[](int,int){};
    player.runtime->advance(trigger);
    const auto draw=[&] {
        ImagePixels canvas{640,384,std::vector<std::uint8_t>(640*384*4)};
        player.draw(canvas);
        return canvas;
    };
    const auto ink=[](const ImagePixels& canvas,int x,int y){return canvas.rgba.at((std::size_t(y)*640+x)*4);};
    const auto first=draw();
    // ARM GL arrays place the opaque colour at the centre, not the rim.
    check(ink(first,320,192)>ink(first,340,192)&&ink(first,340,192)>ink(first,360,192)&&ink(first,360,192)>0&&ink(first,370,192)==0,
          "torch must fade from the native centre alpha to the transparent rim");
    // Override only evaluated depth for a flat, visible primitive. The original
    // 2D orthographic projection maps eye Z [−1024, 0] to NDC [+1, −1].
    auto& controller=player.runtime->controllers.at(player.runtime->records[0].controller);
    const auto keys=controller.keys;
    for(float depth:{1.f,-1.f,-1024.f,-1025.f}) {
        controller.keys.at(2).real(0xac,depth);
        const auto rendered=draw();
        if(depth==-1.f || depth==-1024.f)
            check(rendered.rgba==first.rgba,"Visible depth changed the flat projection or prevented drawing");
        else
            check(std::none_of(rendered.rgba.begin(),rendered.rgba.end(),[](auto channel){return channel!=0;}),
                "Primitive outside the flat projection's depth planes wrote pixels");
    }
    controller.keys=keys;
    controller.keys.at(1).real(0xac,2.f); // Parent starts outside the near plane.
    controller.keys.at(1).real(0x68,2.f);
    controller.keys.at(2).real(0xac,-2.f); // Child at 2 + 2*(-2) must still render.
    check(draw().rgba==first.rgba,"Child clipping did not use the composed parent/child depth");
    controller.keys=keys;
    for(int frame=1;frame<=8;++frame) player.runtime->advance(trigger);
    const auto smaller=draw();
    check(ink(smaller,340,192)>0&&ink(smaller,360,192)==0,"torch keyframe scaling did not reach the renderer");
    player.releaseSceneResources();
    check(ink(draw(),340,192)==0&&player.runtime->objectPool.used.empty(),"scene release retained attached effects");
    for(int entry:{51,52,58}) {
        auto sibling=torch;sibling.entry=entry;
        check(player.runtime->start(sibling)==0,"sibling primitive effect did not start");
        const int duration=player.runtime->controllers.at(player.runtime->records[0].controller).duration;
        bool visible=false;
        for(int frame=0;frame<=duration;++frame) {
            player.runtime->advance(trigger);
            const auto canvas=draw();
            visible|=std::any_of(canvas.rgba.begin(),canvas.rgba.end(),[](auto channel){return channel!=0;});
        }
        check(visible,"sibling primitive effect never rendered");
        player.releaseSceneResources();
    }
}
void verifyAttachedAnimation(const std::filesystem::path& assets) {
    Bytes constants{std::vector<std::uint8_t>(256)};
    FieldResources resources([](const auto&,int,int)->FieldImage {throw std::runtime_error("unexpected actor image load");});
    FieldActors actors(constants,resources,{});
    actor(actors.at(3),125,0,0,0,0,320,192);
    FieldTileMap map;map.start.width=20;map.start.height=12;map.layers.resize(1);
    const std::vector<FieldScrollLayer> scroll(1);
    const std::array<int,16> shake{};
    FieldEffectPlayer player(assets,1);
    player.runtime->field.emplace(EffectFieldScene{actors,map,scroll,shake});
    const auto teleport=fieldEffectCommand(Bytes{{0x25,4,50,1,7,0,2,0,0,0,0,0,0,125,0,0,0x0a}});
    check(player.runtime->start(teleport)==0,"Teleport projection failed to start");
    unsigned visible=0;
    for(unsigned frame=0;frame<=65;++frame) {
        player.runtime->advance([](int,int){});
        ImagePixels canvas{640,384,std::vector<std::uint8_t>(640*384*4)};
        player.draw(canvas);
        visible+=std::any_of(canvas.rgba.begin(),canvas.rgba.end(),[](auto channel){return channel!=0;});
    }
    check(visible==63,"Teleport attached animation and additive blend frame coverage");
    player.releaseSceneResources();
    check(player.runtime->active.empty()&&player.runtime->objectPool.used.empty(),"Teleport left a borrowed effect object");

    actor(actors.at(4),126,0,0,0,0,360,192);
    const FieldEffectCommand attached{4,206,1,7,0,0,125,0,0,126,0,0x3c};
    player.runtime->retainLegacyAttachedAnimationBoundary=true;
    bool retained=false;
    try{player.runtime->start(attached);}
    catch(const Unsupported& e){retained=std::string_view(e.what())==fieldAttachedAnimationLegacyBoundary;}
    check(retained&&player.runtime->objectPool.used.empty(),"Archived attached animation must stop before allocation");
    player.runtime->retainLegacyAttachedAnimationBoundary=false;
    check(player.runtime->start(attached)==0,"Retail three-animation attached effect did not start");
    const auto duration=player.runtime->controllers.at(player.runtime->records[0].controller).duration;
    check(duration>0&&player.runtime->animationPool.used.size()==3&&
        player.runtime->records[0].sourceCharacter==3&&player.runtime->records[0].targetCharacter==4,
        "Retail attached animation lost a layer or actor binding");
    bool played=false;
    for(int frame=0;frame<=duration;++frame){
        player.runtime->advance([](int,int){});
        ImagePixels canvas{640,384,std::vector<std::uint8_t>(640*384*4)};
        player.draw(canvas);
        played|=std::any_of(canvas.rgba.begin(),canvas.rgba.end(),[](auto channel){return channel!=0;});
    }
    check(played,"Retail attached animation produced no visible pixels");
    player.releaseSceneResources();
    check(player.runtime->active.empty()&&player.runtime->animationPool.used.empty()&&
        player.runtime->objectPool.used.empty()&&player.runtime->textureReferences.empty(),
        "Retail attached animation left borrowed resources");

    actor(actors.at(3),6,0,0,0,0,320,192);
    const auto unbound=fieldEffectCommand(Bytes{{0x25,6,8,1,0,0,0,0,6,0,0,0,0,6,0,0,0x0e}});
    check(player.runtime->start(unbound)==0,"Original attached effect must accept unbound animation layers");
    const auto& c=player.runtime->controllers.at(player.runtime->records[0].controller);
    check(c.duration==60&&c.animations.size()==6&&
        std::all_of(c.animations.begin(),c.animations.begin()+4,[](int id){return id<0;})&&
        c.animations[4]>=0&&c.animations[5]>=0&&player.runtime->animationPool.used.size()==2,
        "Only the two real animations may acquire controllers");
    bool drewUnboundEffect=false;
    for(unsigned frame=0;frame<=60;++frame){
        player.runtime->advance([](int,int){});
        ImagePixels canvas{640,384,std::vector<std::uint8_t>(640*384*4)};
        player.draw(canvas);
        drewUnboundEffect|=std::any_of(canvas.rgba.begin(),canvas.rgba.end(),[](auto channel){return channel!=0;});
    }
    check(drewUnboundEffect,"Valid layers must still render beside unbound layers");
    player.releaseSceneResources();
    check(player.runtime->active.empty()&&player.runtime->animationPool.used.empty()&&player.runtime->objectPool.used.empty(),
        "Unbound layers must not leave allocations");

    actor(actors.at(3),7,0,0,0,0,320,192);
    auto packet=Bytes{{0x25,4,98,1,4,1,0,0,7,0,0,0,0,7,0,0,0x0f}};
    const auto sample=[&](int requested) {
        packet.data[5]=std::uint8_t(requested);
        auto& fx=*player.runtime;
        const auto record=fx.start(fieldEffectCommand(packet));
        check(record.has_value(),"Map 441 effect has a record");
        const auto& c=fx.controllers.at(fx.records.at(*record).controller);
        check(c.duration==60&&c.data->variants.empty()&&c.variant==-1&&fx.animationPool.used.size()==6,
            "An absent indexed variant uses the base effect and its six animations");
        std::vector<std::uint8_t> sample;
        for(int frame=0;frame<60;++frame) {
            fx.advance([](int,int){});
            ImagePixels canvas{640,384,std::vector<std::uint8_t>(640*384*4)};
            player.draw(canvas);
            if(sample.empty()&&std::any_of(canvas.rgba.begin(),canvas.rgba.end(),[](auto n){return n!=0;}))
                sample=std::move(canvas.rgba);
        }
        player.releaseSceneResources();
        check(fx.active.empty()&&fx.objectPool.used.empty()&&fx.animationPool.used.empty(),
            "Variant fallback releases effect owners");
        check(!sample.empty(),"Variant fallback has a rendered frame");
        return sample;
    };
    check(sample(1)==sample(0),"Map 441 variant request must draw the same base effect as variant zero");
    check(effectVariantIndex(0,2)==-1&&effectVariantIndex(1,2)==0&&effectVariantIndex(2,2)==1&&effectVariantIndex(3,2)==-1,
        "EffectPlay variant range and one-based selection");
}
void verifyAttachedRectangles(const std::filesystem::path& assets) {
    Bytes constants{std::vector<std::uint8_t>(256)};
    FieldResources resources([](const auto&,int,int)->FieldImage {throw std::runtime_error("unexpected actor image load");});
    FieldActors actors(constants,resources,{});
    actor(actors.at(3),7,0,0,0,0,320,192);
    FieldTileMap map;map.start.width=20;map.start.height=12;map.layers.resize(1);
    const std::vector<FieldScrollLayer> scroll(1);
    const std::array<int,16> shake{};
    FieldEffectPlayer player(assets,1);
    auto& effects=*player.runtime;
    effects.field.emplace(EffectFieldScene{actors,map,scroll,shake});
    const auto command=fieldEffectCommand(Bytes{{0x25,4,36,1,1,0,0,0,7,0,0,0,0,7,0,0,0x0f}});
    effects.retainLegacyAttachedAnimationBoundary=true;
    bool retained=false;
    try{effects.start(command);}
    catch(const Unsupported& e){retained=std::string_view(e.what())==fieldAttachedAnimationLegacyBoundary;}
    check(retained&&effects.objectPool.used.empty(),"Archived attached rectangle must stop before allocation");
    effects.retainLegacyAttachedAnimationBoundary=false;
    check(effects.start(command)==0,"Attached rectangle effect did not acquire its source and target");
    const auto advance=[&]{effects.advance([](int,int){});};
    advance();
    auto& controller=effects.controllers.at(effects.records[0].controller);
    const auto retailKeys=controller.keys;
    // Isolate one of the retail effect's filled layers. Match its transformed
    // coverage and verify zero scale and near-plane clipping before live playback.
    for(auto& k:controller.keys) {
        k={};
        for(unsigned offset:{0x60U,0x64U,0x68U,0x6cU,0x70U,0x74U,0x78U})k.real(offset,1);
    }
    auto& k=controller.keys.at(2);
    check(controller.data->layers.at(2).type==5,"Retail rectangle layer changed");
    k.integer(0,1);k.integer(4,1);k.integer(0x7c,1);
    k.real(8,4);k.real(0xc,2);k.real(0x5c,90);k.real(0x60,-2);
    k.real(0x70,0);k.real(0x74,0);k.real(0xa4,.25f);k.real(0xa8,.25f);
    const auto drawShape=[&]{
        ImagePixels canvas{32,32,std::vector<std::uint8_t>(32*32*4)};
        player.draw(canvas,624,368);
        return canvas;
    };
    const auto shape=drawShape();
    for(int y=0;y<32;++y)for(int x=0;x<32;++x) {
        const auto offset=(y*32+x)*4;
        const bool covered=x>=15&&x<17&&y>=12&&y<20;
        check(shape.rgba[offset]==(covered?255:0)&&!shape.rgba[offset+1]&&!shape.rgba[offset+2],
            "Rotated, reflected and scaled rectangle differs at a pixel center");
    }
    k.real(0xac,1);
    const auto clipped=drawShape();
    check(std::none_of(clipped.rgba.begin(),clipped.rgba.end(),[](auto c){return c!=0;}),"Attached rectangle crossed the near plane");
    k.real(0xac,0);k.real(0x60,0);
    const auto collapsed=drawShape();
    check(clipped.rgba==collapsed.rgba,"Zero-width affine rectangle drew a pixel");
    controller.keys=retailKeys;
    unsigned visible=0;
    for(int frame=0;frame<60;++frame) {
        ImagePixels canvas{640,384,std::vector<std::uint8_t>(640*384*4)};
        player.draw(canvas);
        visible+=std::any_of(canvas.rgba.begin(),canvas.rgba.end(),[](auto c){return c!=0;});
        advance();
    }
    check(visible>0,"Retail attached rectangle and animation layers drew nothing");
    player.releaseSceneResources();
    check(effects.active.empty()&&effects.objectPool.used.empty()&&effects.animationPool.used.empty(),
        "Retail attached rectangles left effect resources owned");
}
void verifyScreenLogoReveal(const std::filesystem::path& assets) {
    FieldEffectPlayer player(assets,1);
    auto& effects=*player.runtime;
    const auto render=[&] {
        ImagePixels canvas{640,384,std::vector<std::uint8_t>(640*384*4,32)};
        player.draw(canvas);
        return canvas.rgba;
    };
    const auto baseline=render();
    std::vector<std::uint8_t> finalImage;
    for(int entry:{2,74}) {
        FieldEvent event{};
        event.commands={{0,{0x25,7,std::uint8_t(entry),1,3,0,2,1,64,0,150,2,0,0,0,0,5}},
            {17,{0x26,1}},{19,{0x57}}};
        FieldMachine vm({event},0);FieldBanks banks(0);std::vector<FieldTrigger> triggers;
        check(vm.step(banks)==FieldOutcome::service,"logo reveal field command");
        vm.applyEffectService(effects);
        check(vm.waiting()&&effects.observe(1)==0&&effects.active.size()==1,"logo reveal owns its record and wait");
        const auto& controller=effects.controllers.at(effects.active.front());
        check(controller.duration==160&&controller.drawOrder==3&&effects.animationPool.used.size()==4,"logo reveal original resources");
        std::vector<std::uint8_t> flashed,last;
        for(int frame=0;frame<160;++frame) {
            effects.advance([&](int type,int index){triggers.push_back({type,index});});
            auto image=render();
            if(frame==0)check(image==baseline,"logo reveal begins hidden");
            if(frame==130)flashed=std::move(image);
            if(frame==159)last=std::move(image);
        }
        check(flashed!=last&&last!=baseline,"logo reveal must draw the flash and final logo");
        const auto flashPixel=std::size_t(90*640+320)*4;
        // The ARM-backed renderer puts 160 on this gray-background sample.
        check(flashed[flashPixel]>=158&&flashed[flashPixel]<=162&&last[flashPixel]==32,
            "logo reveal flash must use the original colour fan");
        if(entry==2)finalImage=std::move(last);
        else check(last!=finalImage,"logo variants must use their own retail images");
        check(triggers.size()==1&&triggers.front().type==16&&triggers.front().parameter==0&&
            !vm.tickWait(nullptr,&triggers),"logo effect wait follows the original trigger");
        check(vm.step(banks)==FieldOutcome::service,"logo removal field command");
        vm.applyEffectService(effects);
        effects.advance([](int,int){});
        player.releaseSceneResources();
        check(!effects.observe(1)&&effects.controllerPool.used.empty()&&effects.animationPool.used.empty()&&
            effects.objectPool.used.empty()&&effects.textureReferences.empty()&&render()==baseline,"logo reveal release");
    }
}
void verifyScreenLogoFade(const std::filesystem::path& assets) {
    FieldEffectPlayer player(assets,1);
    auto& effects=*player.runtime;
    const auto render=[&] {
        ImagePixels canvas{640,384,std::vector<std::uint8_t>(640*384*4,32)};
        player.draw(canvas);
        return canvas.rgba;
    };
    const auto baseline=render();
    std::vector<std::uint8_t> firstLogo;
    for(int entry:{69,73}) {
        FieldEvent event{};
        event.commands={{0,{0x25,7,std::uint8_t(entry),1,3,0,2,1,64,0,150,2,0,0,0,0,5}},
            {17,{0x26,1}},{19,{0x57}}};
        FieldMachine vm({event},0);
        FieldBanks banks(0);
        check(vm.step(banks)==FieldOutcome::service,"Logo fade field command");
        const auto command=*vm.service()->effect;
        effects.legacyBindingBoundary=fieldEffectBindingBoundary(command);
        bool retained=false;
        try{vm.applyEffectService(effects);}
        catch(const Unsupported& e){retained=effects.legacyBindingBoundary==e.what();}
        check(retained&&fieldScreenLogoLegacyBoundary(effects.legacyBindingBoundary)&&effects.active.empty()&&effects.objectPool.used.empty(),
            "Legacy logo fade must retain its failed input before allocating resources");
        effects.legacyBindingBoundary.clear();
        vm.applyEffectService(effects);
        check(vm.waiting()&&effects.observe(1)==0&&effects.active.size()==1,"Logo fade owns its record and wait");
        const auto& controller=effects.controllers.at(effects.active.front());
        check(controller.duration==30&&controller.drawOrder==3&&effects.animationPool.used.size()==4&&
            effects.objectPool.used.size()==2,"Logo fade original resource ownership");
        std::vector<FieldTrigger> triggers;
        std::vector<std::uint8_t> faded;
        for(int frame=0;frame<=30;++frame) {
            effects.advance([&](int type,int index){triggers.push_back({type,index});});
            if(frame==0)check(render()==baseline,"Logo fade starts transparent");
            if(frame==5)faded=render();
        }
        const auto shown=render();
        check(faded!=baseline&&shown!=baseline&&shown!=faded,"Logo fade renders the intermediate opacity and final pose");
        if(entry==69)firstLogo=shown;
        else check(firstLogo!=shown,"Logo fade records must retain their own artwork");
        check(triggers.size()==1&&triggers.front().type==16&&triggers.front().parameter==0&&
            !vm.tickWait(nullptr,&triggers),"Logo fade wait follows the original trigger");
        check(vm.step(banks)==FieldOutcome::service,"Logo fade removal field command");
        vm.applyEffectService(effects);
        effects.advance([](int,int){});
        player.releaseSceneResources();
        const auto released=[&] {
            return !effects.observe(1)&&effects.active.empty()&&effects.controllerPool.used.empty()&&
                effects.animationPool.used.empty()&&effects.objectPool.used.empty()&&effects.textureReferences.empty()&&render()==baseline;
        };
        check(released(),"Logo fade releases every scene resource after explicit removal");
        if(entry==73){
            check(effects.start(command)==0,"The released logo can be started again");
            effects.advance([](int,int){});
            effects.resetForFieldInit();
            check(released(),"Field initialization releases the previous map's logo resources");
        }
    }
}
void verifyScreenTint(const std::filesystem::path& assets) {
    // Map 1000 event 32: 6/37 holds a full-screen orange quad (0x9a4e006e) under blend mode 6
    // (GL_ONE_MINUS_DST_COLOR, GL_ONE); 6/39 fades it in and 6/38 out.
    FieldEffectPlayer player(assets,1);
    auto& effects=*player.runtime;
    const auto render=[&] {
        ImagePixels canvas{640,384,std::vector<std::uint8_t>(640*384*4,32)};
        player.draw(canvas);
        return canvas.rgba;
    };
    const auto baseline=render();
    FieldEvent event{};
    event.commands={{0,{0x25,6,37,1,4,0,2,0,0,0,0,2,0,0,0,0,4}},{17,{0x26,1}},{19,{0x57}}};
    FieldMachine vm({event},0);
    FieldBanks banks(0);
    check(vm.step(banks)==FieldOutcome::service,"Tint field command");
    const auto command=*vm.service()->effect;
    check(command.bank==6&&command.entry==37&&command.sourceMode==2&&command.targetMode==2,"Tint packet decode");
    effects.legacyBindingBoundary=fieldEffectBindingBoundary(command);
    check(fieldScreenRectLegacyBoundary(effects.legacyBindingBoundary)&&!fieldScreenRectLegacyBoundary("Opening effect binding unavailable for 7/72 variant 0")&&
        !fieldScreenRectLegacyBoundary("Opening effect binding unavailable for 6/37 variant 1"),"Tint legacy boundary predicate");
    bool retained=false;
    try{vm.applyEffectService(effects);}
    catch(const Unsupported& e){retained=effects.legacyBindingBoundary==e.what();}
    check(retained&&effects.active.empty()&&effects.objectPool.used.empty(),"Legacy tint stop retains its failed input before allocating resources");
    effects.legacyBindingBoundary.clear();
    vm.applyEffectService(effects);
    check(effects.active.size()==1&&effects.textureReferences.empty(),"Tint owns one controller and no textures");
    effects.advance([](int,int){});
    const auto tinted=render();
    const std::uint8_t want[3]={167,100,32}; // src*(1-dst)+dst with dst 32/255.
    for(const std::size_t at:{std::size_t(0),std::size_t((640*384-1)*4),std::size_t((192*640+320)*4)})
        for(unsigned c=0;c<3;++c)check(tinted.at(at+c)==want[c],"Tint covers the screen with the screen-blend colour");
    check(tinted!=baseline,"Tint changes the frame");
    // A screen packet whose effect draws images keeps its binding stop.
    FieldEffectCommand encounter=command;encounter.entry=44;
    bool stopped=false;
    try{effects.start(encounter);}catch(const Unsupported& e){stopped=std::string(e.what())==fieldEffectBindingBoundary(encounter);}
    check(stopped,"Non-rectangle screen effect keeps its binding stop");

    // Map 2500 event 0. ARM draws one additive blue rectangle. Its type-0
    // parent owns a transform but emits no geometry or texture references.
    FieldEffectPlayer ice(assets,1);
    const auto iceCommand=fieldEffectCommand(Bytes{{0x25,6,54,1,7,0,2,0,0,0,0,2,0,0,0,0,0x0c}});
    auto& iceEffects=*ice.runtime;
    check(iceEffects.start(iceCommand)==0&&iceEffects.objectPool.used.size()==2&&
        iceEffects.animationPool.used.empty()&&iceEffects.textureReferences.empty(),"Ice tint resource ownership");
    for(int frame=0;frame<=60;++frame)iceEffects.advance([](int,int){});
    const auto& iceController=iceEffects.controllers.at(iceEffects.records[0].controller);
    const auto draws=effectDrawOps(*iceController.data,iceController.keys,{});
    const auto matches=std::count_if(draws.begin(),draws.end(),[](const auto& op){
        return op.name=="rect_fill"&&op.args==std::vector<double>{-800,-400,1600,800,0x00576bff};
    });
    check(matches==1,"Ice tint geometry and color match ARM after the first loop");
    ImagePixels canvas{640,384,std::vector<std::uint8_t>(640*384*4,32)};
    ice.draw(canvas);
    for(const auto pixel:{std::size_t(0),std::size_t((640*384-1)*4)})
        check(canvas.rgba.at(pixel)==32&&canvas.rgba.at(pixel+1)==119&&canvas.rgba.at(pixel+2)==139,
            "Ice tint uses additive blend across the viewport");
    ice.releaseSceneResources();
    iceEffects.releaseFieldManagers();
    check(iceEffects.objectPool.used.empty()&&iceEffects.controllerPool.used.empty(),"Ice tint released with scene");
}

void verifyScreenAnimation(const std::filesystem::path& assets,const std::filesystem::path& armFixture) {
    std::ifstream fixture(armFixture);std::string header;std::getline(fixture,header);
    check(header=="SERAPH_FIELD_SCREEN_ANIMATION_ARM_V1","screen animation fixture version");
    FieldEffectPlayer player(assets,1);
    auto& effects=*player.runtime;
    const FieldEffectCommand command{6,53,1,7,0,2,0,0,2,0,0,0x3004};
    const auto render=[&] {
        ImagePixels canvas{640,384,std::vector<std::uint8_t>(640*384*4,32)};
        player.draw(canvas);
        return canvas.rgba;
    };
    const auto blank=render();
    effects.legacyBindingBoundary=fieldEffectBindingBoundary(command);
    bool retained=false;
    try {effects.start(command);}
    catch(const Unsupported& e){retained=effects.legacyBindingBoundary==e.what();}
    check(retained&&effects.objectPool.used.empty()&&effects.textureReferences.empty(),
        "Archived screen animation stop must come before allocation");
    effects.legacyBindingBoundary.clear();
    check(effects.start(command)==0&&effects.observe(1)==0&&effects.objectPool.used.size()==2,
        "Screen animation has two endpoints and one observed record");
    auto& controller=effects.controllers.at(effects.records[0].controller);
    check(controller.duration==90&&controller.autoRelease==0&&controller.drawOrder==7&&
        effects.animationPool.used.size()==3&&effects.textureReferences.size()==3&&
        std::all_of(effects.textureReferences.begin(),effects.textureReferences.end(),
            [](const auto& key){return key.bank==2&&key.entry==151&&key.variant==0;}),
        "Screen animation owns three controllers and texture references for the held effect");
    EffectDrawControl draw;
    for(int handle:controller.animations)draw.bound.push_back(handle>=0);
    const auto mix=[](std::uint64_t& hash,std::uint8_t byte){hash=(hash^byte)*1099511628211ULL;};
    constexpr std::uint64_t seed=14695981039346656037ULL;
    bool visibleAnimation=false;int animationCalls=0,triggers=0;
    const auto trigger=[&](int type,int index){check(type==16&&index==0,"Wrong screen animation scan trigger");++triggers;};
    for(int tick=1;tick<=98;++tick) {
        try {
            effects.advance(trigger);
            std::uint64_t keys=seed,calls=seed;
            for(const auto& key:controller.keys)for(auto byte:key.bytes)mix(keys,byte);
            int animations=0,rectangles=0;
            for(const auto& op:effectDrawOps(*controller.data,controller.keys,draw)) {
                for(char byte:op.name)mix(calls,std::uint8_t(byte));
                mix(calls,0);mix(calls,std::uint8_t(op.args.size()));
                for(double arg:op.args) {
                    if(arg==0)arg=0.0; // Canonicalize signed zero like the exporter.
                    std::uint64_t bits=0;std::memcpy(&bits,&arg,sizeof(bits));
                    for(int shift=0;shift<64;shift+=8)mix(calls,std::uint8_t(bits>>shift));
                }
                animations+=op.name=="anm";rectangles+=op.name=="rect_fill";
            }
            int expectedTick=0,expectedAnimations=0,expectedRectangles=0;
            std::uint64_t expectedKeys=0,expectedCalls=0;
            fixture>>expectedTick>>std::hex>>expectedKeys>>expectedCalls>>std::dec>>expectedAnimations>>expectedRectangles;
            check(bool(fixture)&&tick==expectedTick,"Missing screen animation tick");
            check(keys==expectedKeys,"Screen animation key state differs from ARM");
            check(calls==expectedCalls&&animations==expectedAnimations&&rectangles==expectedRectangles,
                "Screen animation draw calls differ from ARM");
            animationCalls+=animations;
            const auto composed=render();
            if(tick==16||tick==31||tick==46) {
                const auto handles=controller.animations;
                std::fill(controller.animations.begin(),controller.animations.end(),-1);
                const auto rectanglesOnly=render();
                controller.animations=handles;
                visibleAnimation|=composed!=rectanglesOnly;
            }
        } catch(const std::exception& error) {
            throw std::runtime_error("Screen animation tick "+std::to_string(tick)+": "+error.what());
        }
    }
    check(visibleAnimation&&animationCalls==285&&triggers==1&&effects.observe(1)==0&&effects.state(0)==1,
        "Screen sprites draw and stay held after the nominal duration");
    effects.remove(0);effects.advance(trigger);
    check(!effects.observe(1)&&effects.active.empty()&&effects.animationPool.used.empty()&&
        effects.objectPool.used.empty()&&effects.leakedObjects.empty()&&render()==blank,
        "Screen animation removes the endpoints and all live draw owners");
    player.releaseSceneResources();
    effects.releaseFieldManagers();
    check(effects.textureReferences.empty(),"Scene cleanup releases the screen animation's textures");

    check(effects.start(command)==0,"Screen animation can start again after cleanup");
    effects.advance(trigger);
    const int encounter=player.playEncounter(6,44);
    check(encounter>=0,"Encounter transition owns a separate controller");
    bool rejected=false;
    try {player.releaseSceneResources();}
    catch(const Unsupported& e){rejected=std::string_view(e.what())=="Field effect resource release requires completed controller/object owners";}
    check(rejected&&effects.active.size()==2,"Field teardown leaves a borrowed encounter controller with its owner");
    effects.releaseControlled(encounter);
    player.releaseSceneResources();
    effects.releaseFieldManagers();
    check(!effects.observe(1)&&effects.active.empty()&&effects.controllerPool.used.empty()&&effects.animationPool.used.empty()&&
        effects.objectPool.used.empty()&&effects.leakedObjects.empty()&&effects.textureReferences.empty()&&render()==blank,
        "Field teardown releases a held screen controller through the original managers");
}

void verifyEventOnlyScreenEffect(const std::filesystem::path& assets) {
    // Epilogue Map 1101 event 16 holds a controller with a single event layer.
    FieldEffectPlayer player(assets,1);
    auto& effects=*player.runtime;
    const auto command=fieldEffectCommand(Bytes{{0x25,6,32,2,4,0,2,0,0,0,0,2,0,0,0,0,0x0c}});
    effects.legacyBindingBoundary=fieldEffectBindingBoundary(command);
    bool retained=false;
    try{effects.start(command);}catch(const Unsupported& e){retained=effects.legacyBindingBoundary==e.what();}
    check(retained&&effects.objectPool.used.empty(),"Old event-only effect stops before allocation");
    effects.legacyBindingBoundary.clear();
    check(effects.start(command)==0&&effects.objectPool.used.size()==2&&
        effects.animationPool.used.empty()&&effects.textureReferences.empty(),"Event-only effect owns endpoints and no textures");
    const auto& c=effects.controllers.at(effects.records[0].controller);
    const ImagePixels underlay{16,16,std::vector<std::uint8_t>(16*16*4,73)};
    for(int frame=0;frame<90;++frame) {
        effects.advance([](int,int){});
        auto canvas=underlay;
        player.draw(canvas);
        check(canvas.rgba==underlay.rgba,"Event-only controller emits no geometry or field blend");
    }
    check(c.duration==80&&c.elapsed==90.f&&effects.active.size()==1,"Event-only clock keeps advancing while held");
    player.releaseSceneResources();
    effects.releaseFieldManagers();
    check(effects.objectPool.used.empty()&&effects.controllerPool.used.empty(),"Held event-only effect releases with field scene");
}

void verifyAttachedCreditImage(const std::filesystem::path& assets) {
    const auto constants=Bytes::load(assets/"field_constant.dat");
    FieldResources resources([](const auto&,int,int)->FieldImage {throw std::runtime_error("unexpected actor image load");});
    FieldActors actors(constants,resources,{});
    actor(actors.at(3),5,0,0,0,0,320,192);
    FieldTileMap map;map.start.width=20;map.start.height=12;map.layers.resize(1);
    const std::vector<FieldScrollLayer> scroll(1);
    const std::array<int,16> shake{};
    FieldEffectPlayer player(assets,1);
    auto& effects=*player.runtime;
    effects.field.emplace(EffectFieldScene{actors,map,scroll,shake});
    const auto command=fieldEffectCommand(Bytes{{0x25,7,136,2,7,0,0,0,5,0,0,0,0,5,0,0,0x0c}});
    effects.retainLegacyAttachedAnimationBoundary=true;
    bool retained=false;
    try{effects.start(command);}catch(const Unsupported& e){retained=e.what()==std::string_view(fieldAttachedAnimationLegacyBoundary);}
    check(retained&&effects.objectPool.used.empty(),"Archived credits barrier occurs before allocation");
    effects.retainLegacyAttachedAnimationBoundary=false;
    check(effects.start(command)==0&&effects.textureReferences.size()==2&&
        std::all_of(effects.textureReferences.begin(),effects.textureReferences.end(),
            [](const EffectImageKey& key){return key.bank==3&&key.entry==99&&key.variant==0;}),
        "Both credit layers reference the same atlas and variant");
    auto& c=effects.controllers.at(effects.records[0].controller);
    bool drewImage=false;
    for(int frame=0;frame<240;++frame) {
        effects.advance([](int,int){});
        if(frame%15!=0)continue;
        ImagePixels all{640,384,std::vector<std::uint8_t>(640*384*4,32)};
        auto background=all;
        player.draw(all);
        const auto keys=c.keys;
        for(std::size_t layer=0;layer<c.keys.size();++layer)
            if(c.data->layers[layer].type==1)c.keys[layer].integer(0,0);
        player.draw(background);
        c.keys=keys;
        drewImage|=all.rgba!=background.rgba;
    }
    check(drewImage,"Attached credit images contribute pixels independently of the circle backdrop");
    player.releaseSceneResources();
    check(effects.active.empty()&&effects.objectPool.used.empty()&&effects.controllerPool.used.empty(),
        "Credits controller and endpoints release together");
}

void verifyHeldScreenAnimation(const std::filesystem::path& assets) {
    FieldEffectPlayer player(assets,1);
    auto& effects=*player.runtime;
    // Map 320 event 0 starts a permanent casino decoration at a screen point.
    const auto command=fieldEffectCommand(Bytes{{0x25,7,45,1,4,0,2,0,0,0,0,2,0,0,0,0,4}});
    effects.legacyBindingBoundary=fieldEffectBindingBoundary(command);
    bool retained=false;
    try {effects.start(command);}
    catch(const Unsupported& e){retained=e.what()==effects.legacyBindingBoundary;}
    check(retained&&effects.objectPool.used.empty(),"Held animation must reproduce its archived stop before allocation");
    effects.legacyBindingBoundary.clear();
    check(effects.start(command)==0&&effects.objectPool.used.size()==2&&effects.animationPool.used.size()==4,
        "Held screen animation must own both endpoints and four animation layers");
    const auto id=effects.records.at(0).controller;
    check(player.isScreenCounter(id),"The held origin backdrop belongs to the adaptive counter");
    const auto& controller=effects.controllers.at(id);
    EffectDrawControl draw;
    for(int handle:controller.animations)draw.bound.push_back(handle>=0);
    const auto render=[&] {
        ImagePixels canvas{640,384,std::vector<std::uint8_t>(640*384*4,32)};
        player.draw(canvas);
        return canvas.rgba;
    };
    bool visible=false;
    std::uint64_t keys=14695981039346656037ULL;
    int animations=0;
    for(int tick=0;tick<8;++tick) {
        effects.advance([](int,int){});
        for(const auto& key:controller.keys)for(auto byte:key.bytes)keys=(keys^byte)*1099511628211ULL;
        for(const auto& op:effectDrawOps(*controller.data,controller.keys,draw))animations+=op.name=="anm";
        const auto image=render();
        visible|=std::any_of(image.begin(),image.end(),[](auto value){return value!=32;});
    }
    check(keys==0x9c3fe7f870224a51ULL&&animations==32,"Held screen animation keys and draw counts differ from ARM");
    check(visible&&effects.state(0)==1&&effects.active.size()==1,
        "Screen-only sprites must draw and stay owned past their two-frame duration");
    player.releaseSceneResources();
    effects.releaseFieldManagers();
    check(effects.active.empty()&&effects.objectPool.used.empty()&&effects.animationPool.used.empty()&&effects.textureReferences.empty(),
        "Field teardown did not release the held screen animation");
    check(!player.isScreenCounter(id),"A released backdrop must not leave the adaptive counter visible");

    // The same retail animation also occurs away from the zero origin.
    auto positioned=command;positioned.sourceY=5;positioned.drawOrder=0;
    check(effects.start(positioned)==0&&!player.isScreenCounter(effects.records.at(0).controller),
        "A separately positioned backdrop belongs to the scene");
    player.releaseSceneResources();
}
void verifyCoordinateAnimations(const std::filesystem::path& assets) {
    // Map 808 event 11 blocks 52, 55, 60 and 62. Expected key hashes and
    // animation call counts were captured from the original ARM controller.
    struct Case {int entry,sourceMode,x,y,tx,ty,flags,frames,draws;std::uint64_t keys;};
    const Case cases[]{
        {6,2,0,0,3,8,0x120b,11,10,0x693d4a40bea1be39ULL},
        {121,1,2,8,2,8,0x030f,54,146,0x6b0a4681d5065a2aULL},
        {206,1,12,10,12,10,0x030f,19,39,0x926beb9827b51497ULL},
        {206,1,7,3,7,3,0x030f,19,39,0xf4849f14dc0703f7ULL},
    };
    for(const auto& specimen:cases) {
        FieldEffectPlayer player(assets,1);
        auto& effects=*player.runtime;
        const FieldEffectCommand command{4,specimen.entry,0,4,0,specimen.sourceMode,specimen.x,specimen.y,
            1,specimen.tx,specimen.ty,unsigned(specimen.flags)};
        check(effects.start(command)==0&&effects.objectPool.used.size()==2,"Coordinate effect must own its endpoints");
        const auto& controller=effects.controllers.at(effects.records[0].controller);
        EffectDrawControl draw;
        for(int handle:controller.animations)draw.bound.push_back(handle>=0);
        std::uint64_t keys=14695981039346656037ULL;
        int draws=0,frames=0;
        bool visible=false;
        for(int i=0;i<=specimen.frames;++i) {
            effects.advance([](int,int){});
            if(effects.active.empty())break;
            ++frames;
            for(const auto& key:controller.keys)for(auto byte:key.bytes)keys=(keys^byte)*1099511628211ULL;
            for(const auto& op:effectDrawOps(*controller.data,controller.keys,draw))draws+=op.name=="anm";
            ImagePixels canvas{1280,768,std::vector<std::uint8_t>(1280*768*4,32)};
            player.draw(canvas,-320,-192);
            visible|=std::any_of(canvas.rgba.begin(),canvas.rgba.end(),[](auto channel){return channel!=32;});
        }
        check(frames==specimen.frames&&draws==specimen.draws&&keys==specimen.keys,
            "Coordinate effect keys, draw counts or lifetime differ from original ARM");
        check(effects.active.empty()&&effects.objectPool.used.empty()&&effects.animationPool.used.empty(),
            "Coordinate animation did not auto-release its owners");
        if(!visible)throw std::runtime_error("Coordinate animation 4/"+std::to_string(specimen.entry)+" drew no pixels");
        check(effects.start(command)==0,"Coordinate effect did not restart for teardown");
        player.releaseSceneResources();effects.releaseFieldManagers();
        check(effects.active.empty()&&effects.objectPool.used.empty()&&effects.animationPool.used.empty(),
            "Field teardown did not finalize the live coordinate effect");
    }
}

void verifyMazewoodEffects(const std::filesystem::path& assets) {
    // Map 105 event 3 (Mazewood): 3/0 on actor 7 has a kind-3 layer on bank 0 (the base object), and
    // 4/33 on actor 3 plays 4/279 twice as nested kind-4 layers. Both packets carry flags 0x0e.
    Bytes constants{std::vector<std::uint8_t>(256)};
    FieldResources resources([](const auto&,int,int)->FieldImage {throw std::runtime_error("unexpected actor image load");});
    FieldActors actors(constants,resources,{});
    actor(actors.at(5),7,0,0,0,0,320,192);actor(actors.at(6),3,0,0,0,0,280,192);
    FieldTileMap map;map.start.width=20;map.start.height=12;map.layers.resize(1);
    const std::vector<FieldScrollLayer> scroll(1);
    const std::array<int,16> shake{};
    FieldEffectPlayer player(assets,1);
    player.runtime->field.emplace(EffectFieldScene{actors,map,scroll,shake});
    std::vector<EffectImageKey> acquired;
    std::map<std::tuple<int,int,int>,int> slots; // Like FieldResources: one slot per key while referenced.
    player.runtime->acquireTexture=[&](const EffectImageKey& key){
        acquired.push_back(key);const auto at=slots.emplace(std::tuple{key.bank,key.entry,key.variant},201+int(slots.size()));return at.first->second;};
    const auto flash=fieldEffectCommand(Bytes{{0x25,3,0,1,0,0,0,0,7,0,0,0,0,7,0,0,0x0e}});
    const auto nested=fieldEffectCommand(Bytes{{0x25,4,0x21,1,1,0,0,0,3,0,0,0,0,3,0,0,0x0e}});
    for(const auto& [command,legacy]:{std::pair{flash,fieldBoundObjectImageLegacyBoundary},std::pair{nested,fieldNestedEffectLegacyBoundary}}) {
        bool retained=false;
        player.runtime->retainLegacyBoundObjectBoundary=true;player.runtime->retainLegacyNestedBoundary=true;
        try{player.runtime->start(command);}catch(const Unsupported& e){retained=std::string_view(e.what())==legacy;}
        check(retained&&player.runtime->objectPool.used.empty(),"Archived Mazewood effect stop must come before allocation");
        player.runtime->retainLegacyBoundObjectBoundary=false;player.runtime->retainLegacyNestedBoundary=false;
    }
    check(player.runtime->start(flash)==0,"3/0 with a bound base-object layer did not start");
    const auto& c=player.runtime->controllers.at(player.runtime->records[0].controller);
    check(std::count_if(c.boundObjects.begin(),c.boundObjects.end(),[](int o){return o>=0;})==1,"3/0 binds its base object once");
    check(!acquired.empty()&&player.runtime->textureSlot(acquired.front())==201,"EffectPlay texture references are owned");
    check(player.runtime->start(nested)==1,"4/33 with nested 4/279 did not start");
    const auto& n=player.runtime->controllers.at(player.runtime->records[1].controller);
    check(std::count_if(n.nested.begin(),n.nested.end(),[](int i){return i>=0;})==2,"4/33 plays two nested controllers");
    bool drawn=false;
    for(int frame=0;frame<=60;++frame) {
        player.runtime->advance([](int,int){});
        ImagePixels canvas{640,384,std::vector<std::uint8_t>(640*384*4)};
        player.draw(canvas);
        drawn|=std::any_of(canvas.rgba.begin(),canvas.rgba.end(),[](auto channel){return channel!=0;});
    }
    check(drawn,"Mazewood effects drew nothing");
    // Both packets auto-release; 3/0's bound base object stays allocated, as RemoveEffect leaks it.
    // Auto-release frees the controller first; RemoveEffect then reads its reset layer count and frees
    // both objects (FFOracle effects.md §2.4).
    check(player.runtime->active.empty()&&player.runtime->leakedObjects.empty()&&player.runtime->objectPool.used.empty(),
        "Auto-released Mazewood effects leave no objects");
    // Without auto-release, RemoveEffect (op 0x26) keeps the object a layer is bound to.
    const auto held=fieldEffectCommand(Bytes{{0x25,3,0,1,0,0,0,0,7,0,0,0,0,7,0,0,0x0c}});
    const int k=*player.runtime->start(held);
    for(int frame=0;frame<3;++frame)player.runtime->advance([](int,int){});
    player.runtime->remove(k);player.runtime->advance([](int,int){});
    check(player.runtime->leakedObjects.size()==1&&player.runtime->objectPool.used.size()==1,"RemoveEffect keeps exactly the bound object");
    player.releaseSceneResources();
    player.runtime->releaseFieldManagers();
    check(player.runtime->leakedObjects.empty()&&player.runtime->objectPool.used.empty(),
        "Field scene cleanup finalizes the retained endpoint object");
}
}

void verifyNestedScreenEffect(const std::filesystem::path& assets) {
    // Bank 9, Map 1211, event 2, block 55. Original ARM allocates one root
    // and five children, with two uses of texture reference 0x0500005c.
    const FieldEffectCommand command{6,40,1,4,0,2,320,160,2,320,160,0x300c};
    for(bool detachAtSceneEnd:{false,true}) {
        FieldEffectPlayer player(assets,1);
        auto& effects=*player.runtime;
        check(effects.start(command)==0,"Nested screen effect must start through the normal owner");
        const auto& root=effects.controllers.at(effects.active.front());
        check(root.duration==160&&root.drawOrder==4&&effects.active.size()==1&&effects.controllerPool.used.size()==6&&
            effects.animationPool.used.size()==38&&effects.objectPool.used.size()==2,"ARM nested ownership");
        const auto imageRefs=std::count_if(effects.textureReferences.begin(),effects.textureReferences.end(),[](const auto& key){
            return key.bank==EffectImageKey::characterBank&&key.entry==92&&key.variant==0;
        });
        check(imageRefs==2&&effects.textureReferences.size()==38,"ARM field effect texture bindings");
        bool drawn=false;
        const std::vector<std::uint8_t> baseline(640*384*4,32);
        int triggers=0;
        for(int frame=0;frame<(detachAtSceneEnd?16:164);++frame) {
            effects.advance([&](int type,int index){check(frame==0&&type==16&&index==0,"ARM nested effect trigger");++triggers;});
            ImagePixels framePixels{640,384,baseline};
            player.draw(framePixels);
            drawn|=framePixels.rgba!=baseline;
        }
        check(drawn&&triggers==1,"Nested screen animation and event trigger");
        if(!detachAtSceneEnd){effects.remove(0);effects.advance([](int,int){});}
        player.releaseSceneResources();effects.releaseFieldManagers();
        check(effects.active.empty()&&effects.controllerPool.used.empty()&&effects.animationPool.used.empty()&&
            effects.objectPool.used.empty()&&effects.textureReferences.empty(),"Nested screen teardown clears all owners");
    }

    // The same retail packet family occurs on other maps, without any actor atlases.
    const FieldEffectCommand siblings[]{
        {4,23,1,4,0,2,0,0,2,224,174,0x300e}, // Bank 9, Map 900
        {4,127,1,4,0,2,320,64,2,320,64,0x300e}, // Bank 11, Map 1201
        {4,158,1,3,0,2,0,40,2,0,40,0x300f}, // Bank 4, Map 910
        {4,199,1,3,0,2,0,280,2,0,280,0x300f}, // One of eleven Bank 4 maps
    };
    for(const auto& sibling:siblings){
        FieldEffectPlayer player(assets,1);auto& effects=*player.runtime;
        check(effects.start(sibling)==0&&effects.controllerPool.used.size()>1,"Sibling coordinate effect owns its children");
        for(int frame=0;frame<100;++frame){
            effects.advance([](int,int){});
            ImagePixels framePixels{640,384,std::vector<std::uint8_t>(640*384*4)};
            player.draw(framePixels);
        }
        check(effects.active.empty()&&effects.controllerPool.used.empty()&&effects.animationPool.used.empty()&&
            effects.objectPool.used.empty(),"Sibling coordinate effect auto-releases its children");
    }
}

int main(int argc,char** argv) {
    unsigned count=0;
    try {
        if(argc==4 && std::string(argv[1])=="--screen-animation") {
            verifyScreenAnimation(argv[2],argv[3]);
            verifyNestedScreenEffect(argv[2]);
            std::cout<<"Original screen and nested field animations drew and released\n";
            return 0;
        }
        if(argc==3 && std::string(argv[1])=="--render") {
            verifyCircle(argv[2]);
            verifyAttachedAnimation(argv[2]);
            verifyAttachedRectangles(argv[2]);
            verifyScreenLogoReveal(argv[2]);
            verifyScreenLogoFade(argv[2]);
            verifyScreenTint(argv[2]);
            verifyEventOnlyScreenEffect(argv[2]);
            verifyAttachedCreditImage(argv[2]);
            verifyHeldScreenAnimation(argv[2]);
            verifyCoordinateAnimations(argv[2]);
            verifyMazewoodEffects(argv[2]);
            std::cout<<"Attached torch, Teleport, logo reveals and fades, and the screen tint rendered and released\n";
            return 0;
        }
        check(argc==2,"expected attachment fixture");
        std::ifstream fixture(argv[1]);std::string line;std::getline(fixture,line);
        check(line=="SERAPH_EFFECT_ATTACHMENT_ARM_V1","attachment fixture version");
        while(std::getline(fixture,line)) {std::istringstream row(line);project(row);++count;}
        check(count==90,"attachment fixture inventory");
        std::cout<<count<<" original attached effect projections passed\n";
        return 0;
    } catch(const std::exception& e) {
        std::cerr<<"Attachment case "<<count<<": "<<e.what()<<'\n';
        return 1;
    }
}
