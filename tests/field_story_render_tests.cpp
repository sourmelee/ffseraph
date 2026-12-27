#include "field_story_render.h"
#include "field_frame.h"
#include "tile_palette.h"
#include "field_minimap.h"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <fstream>
#include <iostream>
#include <set>
#include <sstream>
using namespace seraph;
namespace {
void require(bool ok,const char* message) {if(!ok) throw std::runtime_error(message);}
void tilePalette(){
    PaletteColor c;
    c.multiply={1.4f,0.65f,0.9f,1.25f};
    c.add={-0.1f,0.5f,0.3f,1.f};
    const TilePalette table(c);
    for(unsigned a=0;a<256;++a)for(unsigned i=0;i<256;++i){
        using Byte=std::uint8_t;
        const Byte src[]{Byte(i),Byte(255-i),Byte(i^85),Byte(a)};
        Byte dst[]{113,220,1,77};
        const auto alpha=unsigned(std::clamp(a*c.multiply[3],0.f,255.f))*255*255/65025;
        table.blend(dst,src);
        const Byte initial[]{113,220,1};
        for(int k=0;k<3;++k){
            const auto ink=unsigned(std::clamp(src[k]*c.multiply[k]+255*c.add[k],0.f,255.f));
            require(dst[k]==(ink*alpha+initial[k]*(255-alpha)+127)/255,"Tinted tile blend");
        }
        require(dst[3]==77,"Tile changed destination alpha");
    }
}
void filterPackets(std::istream& row) {
    std::string hex;row>>hex;
    require(hex.size()==44,"Screen-filter packet length");
    FieldEvent event{};
    std::vector<std::uint8_t> packet;
    for(std::size_t i=0;i<hex.size();i+=2)packet.push_back(std::uint8_t(std::stoi(hex.substr(i,2),nullptr,16)));
    event.commands={{0,std::move(packet)},{0,{0x57}}};
    Bytes constants;constants.data.resize(256);
    FieldBanks banks(0);FieldSceneServices scene(constants);FieldMachine vm({event},0);
    require(vm.step(banks)==FieldOutcome::service && vm.service() && scene.apply(*vm.service()),"Screen-filter service dispatch");
    vm.completeService();
    require(vm.location().block==1 && !vm.waiting() && vm.step(banks)==FieldOutcome::finished,"Screen filter continues in the same VM tick");
    FieldScreenFilter expected;
    row>>expected.kind>>expected.color>>expected.strengthBits>>expected.flags[0]>>expected.flags[1]>>expected.flags[2]>>expected.word>>expected.floatBits;
    const auto& f=*scene.screenFilter;
    require(f.kind==expected.kind && f.color==expected.color && f.strengthBits==expected.strengthBits && f.flags==expected.flags &&
            f.word==expected.word && f.floatBits==expected.floatBits,"Screen-filter state differs from ARM");
}
void filterDraws(std::istream& row) {
    FieldScreenFilter filter;std::size_t count=0;
    row>>filter.kind>>filter.color>>filter.strengthBits>>count;
    const auto draws=fieldScreenFilterDraws(filter);
    require(draws.size()==count,"Screen-filter pass count differs from ARM");
    for(const auto& d:draws) {
        FieldFilterDraw expected;row>>expected.x>>expected.endX>>expected.startColor>>expected.endColor;
        require(d.x==expected.x && d.endX==expected.endX && d.startColor==expected.startColor && d.endColor==expected.endColor,
                "Screen-filter draw differs from ARM");
    }
}
void filterFixture(const char* path) {
    std::ifstream in(path);std::string line;
    require(bool(std::getline(in,line)) && line=="SERAPH_SCREEN_FILTER_ARM_V1","Missing screen-filter fixture");
    unsigned packets=0,draws=0,geometry=0;
    while(std::getline(in,line)) {
        std::istringstream row(line);char kind=0;row>>kind;
        if(kind=='P') {filterPackets(row);++packets;}
        else if(kind=='D') {filterDraws(row);++draws;}
        else if(kind=='G') {
            for(const auto& vertex:fieldVignetteRim()) for(float axis:vertex) {
                std::uint32_t expected=0,bits=0;row>>expected;
                std::memcpy(&bits,&axis,sizeof(bits));
                require(bits==expected,"Screen-filter vignette vertex differs from ARM");
            }
            ++geometry;
        } else throw std::runtime_error("Invalid screen-filter fixture row");
        std::string suffix;require(bool(row) && !(row>>suffix),"Truncated screen-filter fixture or extra columns");
    }
    require(packets==18 && draws==100 && geometry==1,"Incomplete screen-filter fixture");
    std::cout<<packets<<" ARM packet writes and "<<draws<<" ARM draw cases passed, including 16 exact rim vertices\n";
}
void filterPixels() {
    // Non-black endpoints use the reference double-precision raster.
    // Their zero green and blue components have exactly the black shading.
    for(unsigned alpha:{3U,63U,127U,191U,255U}){
        ImagePixels black{640,384,std::vector<std::uint8_t>(640*384*4)};
        for(std::size_t i=0;i<black.rgba.size();++i)black.rgba[i]=std::uint8_t(i*43+i/4);
        auto tinted=black;
        drawFieldVignette(black,0,0,0,alpha);
        drawFieldVignette(tinted,0,0,0xff000000,0xff000000|alpha);
        for(std::size_t i=0;i<black.rgba.size();i+=4)
            require(black.rgba[i+1]==tinted.rgba[i+1]&&black.rgba[i+2]==tinted.rgba[i+2]&&black.rgba[i+3]==tinted.rgba[i+3],
                    "Black vignette preserves reference rounding and alpha");
    }
    const auto canvas=[](int width,int height){return ImagePixels{width,height,std::vector<std::uint8_t>(std::size_t(width)*height*4,255)};};
    const auto shade=[](const ImagePixels& p,int x,int y){return p.rgba[(std::size_t(y)*p.width+x)*4];};
    auto image=canvas(640,384);
    FieldScreenFilter f{2,0xff,0x3f800000};
    drawFieldScreenFilter(image,f,{});
    require(shade(image,320,192)==255 && shade(image,10,10)<shade(image,160,192),"Vignette shades the edge and preserves its transparent center");
    auto cropped=canvas(40,20);
    drawFieldScreenFilter(cropped,f,{-20,-10,40,20});
    // Since 3c1490a (adaptive presentation) the surround outside the original 640x384 frame takes the
    // rim colour instead of staying unfiltered; pixels inside the frame are unchanged.
    require(shade(cropped,0,0)<255 && shade(cropped,39,19)==shade(image,19,9),"Vignette uses viewport coordinates and continues over the surround");
    f.kind=1;f.strengthBits=0x3f000000;
    image=canvas(640,384);
    drawFieldScreenFilter(image,f,{});
    require(shade(image,319,192)==255 && shade(image,0,192)<shade(image,40,192) && shade(image,639,192)<shade(image,600,192),"Both curtains shade toward the screen edge");
    const auto once=shade(image,0,192);
    f.strengthBits=0x3fc00000;
    image=canvas(640,384);
    drawFieldScreenFilter(image,f,{});
    require(shade(image,0,192)<=once && shade(image,100,192)<shade(image,220,192),"Curtain second pass and width follow the original strength");
}
void fade() {
    Bytes c;c.data.resize(0x100);c.data[0x69]=1;
    FieldFade f;f.state=2;f.type=0;f.color=0x000000ff;f.progress=5;f.duration=10;
    require(fieldFadeLayers(f,c)==std::vector<std::uint32_t>{0x0000007f},"Original fade integer alpha");
    ImagePixels image{1,1,{100,100,100,255}};drawFieldFade(image,f,c);
    require(image.rgba==std::vector<std::uint8_t>{50,50,50,255},"Fade raster alpha");
    f.flashCount=1;f.flashColor=0xff0000ff;drawFieldFade(image,f,c);
    require(image.rgba==std::vector<std::uint8_t>{255,0,0,255},"Flash order/mask");
    f.flashCount=2;require(fieldFadeLayers(f,c).size()==1,"Original flash count mask");
}
void background(const std::filesystem::path& root) {
    FieldStoryRuntime s(root);const auto c=Bytes::load(root/"field_constant.dat");
    // Isolated presentation fixture: remove coverage to observe the map fill.
    for(auto& plane:s.map.layers) plane.enabled=false;
    for(unsigned i=0;i<64;++i) s.actors->at(i)[FieldActor::flags]=0;
    s.map.images.farEnabled=false;s.map.color=0xff123456U;
    auto image=renderFieldStory(s,c).pixels;
    require(image.rgba[0]==0x12 && image.rgba[1]==0x34 && image.rgba[2]==0x56 && image.rgba[3]==255,"Map fill ignored serialized ARGB owner");
    s.map.color=0x000000ffU;image=renderFieldStory(s,c).pixels;
    require(image.rgba[0]==0 && image.rgba[1]==0 && image.rgba[2]==0,"Transparent map fill became opaque blue");
    s.actors->at(0)[FieldActor::flags]|=0xc00;s.characterAnimations[0].clock.sequence=100000;
    image=renderFieldStory(s,c).pixels;require(image.rgba[0]==0,"Original invalid-sequence drawing guard failed");
}
void spriteOrientations(const std::filesystem::path& root) {
    FieldStoryRuntime s(root);const auto c=Bytes::load(root/"field_constant.dat");
    const ImagePixels sprite{2,3,{10,0,0,255,20,0,0,255,30,0,0,255,40,0,0,255,50,0,0,255,60,0,0,255}};
    s.resources=FieldResources([&](const std::string&,int,int){return FieldImage{sprite};});
    s.resources.setCharacterImage(0,0,0);
    for(auto& plane:s.map.layers)plane.enabled=false;
    for(unsigned i=0;i<64;++i)s.actors->at(i)[FieldActor::flags]=0;
    s.map.images.farEnabled=false;s.map.images.backgroundAnimationEnabled=false;s.map.color=0xff000000U;
    s.chipAttributes={};s.scroll.at(0).base={0,0};
    auto& a=s.actors->at(0);a[FieldActor::flags]=0xc00;a[FieldActor::image]=0;a[FieldActor::layer]=0;
    a[FieldActor::pixelX]=320;a[FieldActor::pixelY]=176;a[FieldActor::offsetX]=a[FieldActor::offsetY]=a[FieldActor::z]=0;
    a[FieldActor::alpha]=c.u8(0x58);a[FieldActor::drawBias]=0;
    auto animation=std::make_shared<BattleAnimation>();
    animation->frames.push_back({0,0,0,2,3});
    animation->sequences.push_back({{{1,{{0,0,0,0,0xffffffffU,0}}}},{}});
    s.characterAnimations[0].data=animation;s.characterAnimations[0].textures={44};
    s.characterAnimations[0].clock.sequence=0;s.characterAnimations[0].clock.phase=0;
    s.lookActorSlot=0;s.work.selection[12]=0;s.work.selection[17]=4096;
    require(fieldPerspectiveAvailable(s),"Synthetic actor must exercise the perspective billboard renderer");
    const std::array<std::vector<int>,8> expected{{
        {10,20,30,40,50,60},{20,10,40,30,60,50},{50,60,30,40,10,20},{60,50,40,30,20,10},
        {20,40,60,10,30,50},{10,30,50,20,40,60},{60,40,20,50,30,10},{50,30,10,60,40,20}}};
    for(int flip:{0,1,2,3,4,5,6,7,8,9,12,-1,-4}) {
        const int effective=flip>=0&&flip<=7?flip:0;
        animation->sequences[0].keys[0].parts[0].flip=flip;
        const auto flat=renderFieldStory(s,c).pixels;
        const auto perspective=renderFieldPerspective(s,c,{}).pixels;
        const int width=effective&4?3:2,height=effective&4?2:3;
        for(int y=0;y<height;++y)for(int x=0;x<width;++x) {
            const auto at=(std::size_t(192+y)*640+320+x)*4;
            require(flat.rgba[at]==expected[effective][y*width+x],"Field sprite orientation differs from original DrawImageEx");
            require(perspective.rgba[at]==flat.rgba[at],"Perspective billboard orientation differs from flat rendering");
        }
        require(flat.rgba[(std::size_t(192)*640+320+width)*4]==0&&flat.rgba[(std::size_t(192+height)*640+320)*4]==0,
            "Field sprite orientation changed the destination extent");
        a[FieldActor::flags]|=0x20;s.work.selection[17]=2304;
        const auto scaled=renderFieldPerspective(s,c,{}).pixels;
        for(int y=0;y<height*2;++y)for(int x=0;x<width*2;++x)
            require(scaled.rgba[(std::size_t(192+y)*640+320+x)*4]==expected[effective][(y/2)*width+x/2],
                "Scaled perspective billboard orientation or dimensions differ");
        a[FieldActor::flags]&=~0x20;s.work.selection[17]=4096;
    }
    animation->sequences[0].keys[0].parts[0].flip=4;
    const auto clipped=renderFieldStoryArea(s,c,{321,193,2,1}).pixels;
    require(clipped.rgba[0]==30&&clipped.rgba[4]==50,"Clipped rotated sprite has incorrect source pixels");
    auto& part=animation->sequences[0].keys[0].parts[0];
    part.flip=1;
    part.rotation=90;
    part.x=5;
    part.y=-3;
    const auto rotated=renderFieldStoryArea(s,c,{322,189,3,2}).pixels;
    const auto projected=renderFieldPerspective(s,c,{322,189,3,2}).pixels;
    const std::array<int,6> rotatedExpected{60,40,20,50,30,10};
    for(unsigned i=0;i<rotatedExpected.size();++i) {
        require(rotated.rgba[i*4]==rotatedExpected[i],"Rotation must pivot at the part offset and preserve its flip");
        require(projected.rgba[i*4]==rotated.rgba[i*4],"Rotated billboard must match the flat view at unit scale");
    }

}
void live(const std::filesystem::path& root) {
    FieldStoryRuntime s(root);const auto c=Bytes::load(root/"field_constant.dat");const auto messages=storyMessages(Bytes::load(root/"msg0.msd"),1);
    s.scene.sentenceLayout=[&](int id,int width){return sentenceLines(fieldNameText(messages.records.at(std::size_t(id)).text,s.names),width,[](const auto& t){return int(t.size())*10;});};
    s.scene.messageLayout=[&](int bank,int id,int width) {
        require(bank==0,"Actual opening message bank");const auto& text=messages.records.at(std::size_t(id));
        return FieldMessageContent{sentenceLines(fieldNameText(text.text,s.names),width,[](const auto& t){return int(t.size())*10;}),fieldNameText(text.speaker,s.names)};
    };
    const std::set<unsigned> inputs{533,700,800,1360,2000,2200,3000,3200,3600,3800,4000,4200};
    std::set<int> maps,perspectiveMaps;unsigned renders=0;bool stopped=false;
    // DrawChara subtracts the layer's scroll base; the presented origin (automatic layer scroll,
    // map shake) moves the chips only. Map 2603's helm stands on an automatically scrolling layer.
    bool scrollBaseChecked=false;
    auto actorBox=[&](unsigned slot) {
        auto& a=s.actors->at(slot);const auto with=renderFieldView(s,c).pixels;
        const auto alpha=a[FieldActor::alpha];a[FieldActor::alpha]=0;const auto without=renderFieldView(s,c).pixels;a[FieldActor::alpha]=alpha;
        std::array<int,4> box{with.width,with.height,-1,-1};
        for(int y=0;y<with.height;++y)for(int x=0;x<with.width;++x) {
            const auto at=(std::size_t(y)*with.width+x)*4;
            if(!std::equal(with.rgba.begin()+at,with.rgba.begin()+at+4,without.rgba.begin()+at))
                box={std::min(box[0],x),std::min(box[1],y),std::max(box[2],x),std::max(box[3],y)};
        }
        return box;
    };
    auto checkScrollBase=[&] {
        if(scrollBaseChecked||s.battleGame.current==4||s.mapId!=100)return;
        const auto& player=s.actors->at(0);
        if(player[FieldActor::image]<0||player[FieldActor::alpha]<=0)return;
        const auto before=actorBox(0);if(before[2]<0)return;
        auto& scroll=s.scroll.at(std::size_t(player[FieldActor::layer]));
        const auto chips=renderFieldView(s,c).pixels;const auto kept=scroll.presented;
        scroll.presented[0]+=7;scroll.presented[1]+=5;
        const auto after=actorBox(0);const auto shifted=renderFieldView(s,c).pixels;scroll.presented=kept;
        require(before==after&&shifted.rgba!=chips.rgba,"Actors follow the scroll base while chips follow the presented origin");
        scrollBaseChecked=true;
    };
    auto render=[&] {
        checkScrollBase();
        const auto frame=s.frame,generation=s.mapGeneration,draws=s.randomDraws;const auto battle=s.battle.words;
        const auto actors=s.actors->slots();const auto triggers=s.scene.nextFrameTriggers;const auto* loop=s.loop.get();
        std::array<float,64> phases{};for(unsigned i=0;i<64;++i) phases[i]=s.characterAnimations[i].clock.phase;
        const auto image=renderFieldStory(s,c);
        if((s.mapId==1||s.mapId==100||s.mapId==101) && fieldPerspectiveAvailable(s) && perspectiveMaps.insert(s.mapId).second) {
            const auto flat=renderFieldView(s,c).pixels;
            const auto view=renderFieldPerspective(s,c,{});
            require(view.pixels.rgba!=flat.rgba&&view.layers==image.layers,"Perspective uses the current retail layers with a different projection");
            require(view.pixels.rgba==renderFieldPerspective(s,c,{}).pixels.rgba,"Perspective redraw changed the raster");
            const auto crop=renderFieldPerspective(s,c,{200,90,240,200}).pixels;
            for(int y=0;y<crop.height;++y){
                const auto start=crop.rgba.begin()+std::size_t(y)*crop.width*4;
                const auto row=view.pixels.rgba.begin()+(std::size_t(y+90)*640+200)*4;
                require(std::equal(start,start+crop.width*4,row),"Perspective crop must keep camera coordinates");
            }
        }
        for(unsigned i=0;i<16;++i) s.scene.sentences.drawLines(int(i));
        require(image.pixels.width==640 && image.pixels.height==384 && image.pixels.rgba.size()==640*384*4,"Live canvas dimensions");
        require(s.frame==frame && s.mapGeneration==generation && s.randomDraws==draws && s.battle.words==battle && s.loop.get()==loop && s.scene.nextFrameTriggers.size()==triggers.size(),"Drawing advanced live game ownership");
        for(unsigned i=0;i<64;++i) require(s.actors->at(i).words==actors[i].words && s.characterAnimations[i].clock.phase==phases[i],"Drawing mutated actors/animation phase");
        if(maps.insert(s.mapId).second) {
            if(s.mapId==1){
                const auto expanded=renderFieldStoryArea(s,c,{-160,-96,960,576}).pixels;
                require(expanded.width==960 && expanded.height==576,"Expanded map dimensions");
                for(int y=0;y<384;++y)for(int x=0;x<640;++x)for(int k=0;k<4;++k)
                    require(expanded.rgba[((y+96)*960+x+160)*4+k]==image.pixels.rgba[(y*640+x)*4+k],"Expanding map changed the central view");
                const auto mode=s.work.miniMapMode;const auto zoom=s.work.selection[17];
                s.work.miniMapMode=1;s.work.selection[17]=3000;
                require(renderFieldView(s,c).pixels.rgba==image.pixels.rgba,"Fractional world zoom did not snap to 1x");
                auto scratch=image;
                std::fill(scratch.pixels.rgba.begin(),scratch.pixels.rgba.end(),77);
                auto* allocation=scratch.pixels.rgba.data();
                scratch=renderFieldFrame(s,c,{120,72,400,240},std::move(scratch));
                require(scratch.pixels.rgba.data()==allocation,"Reused field frame storage");
                const unsigned step=(640U<<16)/400;
                for(int p=0;p<400;++p){
                    const int sampled=int((step/2+p*step)>>16);
                    require(sampled==p/5*8+compactSamples[p%5],"Compact nearest sample");
                    if(p>=240)continue;
                    const auto first=image.pixels.rgba.begin()+((p+72)*640+120)*4;
                    require(std::equal(first,first+400*4,scratch.pixels.rgba.begin()+p*400*4),"Cropped world field row");
                }
                scratch=renderFieldFrame(s,c,{},std::move(scratch));
                require(scratch.pixels.rgba==image.pixels.rgba&&scratch.actors==image.actors&&scratch.layers==image.layers,
                        "Full field after compact draw");
                s.work.selection[17]=1800;const auto enlarged=renderFieldView(s,c).pixels;
                for(int y=0;y<384;++y)for(int x=0;x<640;++x)for(int k=0;k<4;++k)
                    require(enlarged.rgba[(y*640+x)*4+k]==image.pixels.rgba[((y/2+96)*640+x/2+160)*4+k],"World pixels are not exact 2x blocks");
                require(s.work.selection[17]==1800,"Presentation mutated original zoom owner");
                s.work.miniMapMode=mode;s.work.selection[17]=zoom;
                std::cout<<"Expanded Map1 central crop and integer world zoom pass\n";
            }
            std::cout<<"RENDER frame="<<s.frame<<" map="<<s.mapId<<" layers="<<image.layers.size()<<" actors="<<image.actors.size()<<" far="<<image.farBindings<<'\n';
        }
        ++renders;
    };
    render();
    for(unsigned i=0;i<5000;++i) {
        const bool key=inputs.count(i)!=0;
        try {const auto result=s.tick(key?0x100000U:0U,key);require(!result.service,"Renderer path reached an unimplemented field service");}
        catch(const Unsupported& e) {require(std::string(e.what()).find("pre-damage prefix")!=std::string::npos,"Unexpected live gameplay boundary");stopped=true;}
        render();if(s.frame==4369) stopped=true;if(stopped) break;
    }
    require(stopped && s.frame==4369 && s.mapId==300 && s.battleGame.current==4 && s.mapGeneration==9 && s.battleFade.frames==10 && s.battleFade.groupPreparations==10 && !s.battleFade.mainPending && s.battleMain.completedFrames==84 && !s.battleMain.schedulerPending && s.battle.view().i32(0x6de8)==2 && s.battle.view().i32(0x6dec)==2 && s.battle.view().u32(0x7dbc)==94 && !s.battle.view().u64(0x6df0) && !s.battle.view().u32(0x6df8),"Rendering changed the actual completed fade/caller boundary");
    require(maps==std::set<int>{0,1,100,101,200,300},"Rendered a synthetic or missing map");
    require(scrollBaseChecked,"Actor scroll-base case did not run");
    require(perspectiveMaps.count(1)&&perspectiveMaps.size()>1,"Perspective exercised both the world and a local retail map");
    const auto image=renderFieldStory(s,c);require(image.pixels.rgba==renderFieldStory(s,c).pixels.rgba,"Repeated retained-boundary drawing differs");
    require(!image.layers.empty() && s.battlePersistent.members.size()==21,"Retained Map300 scene or member provenance lost");
    require(s.battleOpeningStage && s.battleScene.initialized && !s.resources.chips()[0] && !s.resources.palette.controllers.texture(108).valid,"Stop raster must survive original shared texture release");
    require(image.pixels.rgba==s.battleOpeningStage->pixels.rgba,"Stop raster differs from actual captured field stage");
    require(!fieldPerspectiveAvailable(s)&&renderFieldPerspective(s,c,{}).pixels.rgba==renderFieldView(s,c).pixels.rgba,
        "Perspective must fall back to the retained battle stage");
    require(s.battleModels[0].clock.phase==19 && s.battleModels[5].clock.phase==1 && s.battleInit.playerBeforeModel->executions==85 && s.battleEnemies.objects[0]->executions==85 && s.battle.view().i32(0x816c)==48 && s.battle.view().i32(0x8170)==1 && s.battle.view().u64(0x8198)==21 && !s.battle.view().u32(0x7df8) && !s.battle.view().u32(0x7df4) && s.battlePersistent.random.used()==5,"Field painting changed live fade ownership, grouping, waits or RNG");
    std::cout<<renders<<" read-only live frame render calls; historical prefix4369/Map300 retained\n";
}
void perspectiveCamera() {
    // 640x384 specimens from the ARM view3d vectors in FFOracle's
    // field_view_vectors.json. Distance, clipped depth and fog end are f32 outputs.
    const auto a=fieldPerspective(16,20,4096,60,1);
    const auto b=fieldPerspective(0,30,6294,30,3.40028381347656);
    for(const auto& row:std::vector<std::pair<FieldPerspective,std::array<double,2>>>{{a,{545.2415,629.5291}},{b,{680.3135,559.5291}}}) {
        const auto& p=row.first;
        require(std::abs(p.distance-463.529)<0.001&&std::abs(p.farDepth-row.second[0])<0.004&&
            std::abs(p.fogEnd-row.second[1])<0.001,"Android camera distance, far depth or fog endpoint differs from ARM");
        const auto at=p.project(232,175,0),ground=p.groundAt(at[0],at[1]);
        require(std::abs(ground[0]-232)<1e-8&&std::abs(ground[1]-175)<1e-8&&std::abs(ground[2]-at[2])<1e-8,
            "Camera and ground sampler disagree");
    }
    const auto target=a.project(320,192,-16/a.scale);
    require(std::abs(target[0]-320)<1e-8&&std::abs(target[1]-192)<1e-8,"Camera looks at the original height");
}
void minimapGeometry() {
    FieldMiniMapImage texture;texture.width=80;texture.height=80;texture.wrapX=true;
    texture.pixels={80,80,std::vector<std::uint8_t>(80*80*4,255)};
    for(int y=0;y<80;++y)for(int x=0;x<80;++x)texture.pixels.rgba[(y*80+x)*4]=std::uint8_t(x);
    const auto wrapped=fieldMiniMapView(texture,1,40);
    require(wrapped.start==std::array<int,2>{-29,10}&&wrapped.end==std::array<int,2>{31,70},
        "60-cell crop follows the camera cell through the world seam");
    Bytes constants;constants.data.resize(0x140);constants.data[0xbf+3]=255;
    const auto picture=drawFieldMiniMap(texture,wrapped,100,{{1,1,40,1,1}},constants);
    const auto pixel=[&](int x,int y,int c){return picture.rgba[(y*120+x)*4+c];};
    require(pixel(0,0,0)==51&&pixel(58,0,0)==0,"Two floor rectangles draw across the wrapped X edge");
    require(pixel(58,58,0)==255&&pixel(61,61,1)==0&&pixel(62,62,0)==2,
        "The original one-cell-before rule makes a 4 px player mark");
    texture.wrapX=false;
    const auto edge=drawFieldMiniMap(texture,fieldMiniMapView(texture,1,40),62,{},constants);
    require(edge.rgba[3]==110&&edge.rgba[58*4+3]>110,"Non-looping map has a translucent backing outside its edge");
    // The palette lookup applies only to opaque cells. Partially transparent
    // inputs still composite over the original backing.
    const auto sample=10*80*4;
    texture.pixels.rgba[sample]=137;
    texture.pixels.rgba[sample+3]=103;
    const auto translucent=drawFieldMiniMap(texture,fieldMiniMapView(texture,1,40),62,{},constants);
    require(translucent.rgba[58*4]==59&&translucent.rgba[58*4+3]==146,"Partial minimap alpha remains exact");
}
}
int main(int argc,char** argv) {
    try {
        tilePalette();
        if(argc==3 && std::string(argv[1])=="--filter") {filterFixture(argv[2]);filterPixels();return 0;}
        require(argc==2,"Expected original assets");fade();background(argv[1]);spriteOrientations(argv[1]);minimapGeometry();perspectiveCamera();live(argv[1]);
        std::cout<<"6 grouped presentation/live corridor cases, 0 failures\n";return 0;
    }
    catch(const std::exception& e) {std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}
}
