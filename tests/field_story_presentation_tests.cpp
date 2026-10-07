#include "field_story_render.h"
#include <algorithm>
#include <iostream>
#include <set>
using namespace seraph;
namespace {
void require(bool ok,const char* message) {if(!ok) throw std::runtime_error(message);}
void sentenceFormats() {
    SentenceCommand c{60,4,3,0,0,5,0,16,640,100,true,0x80c8ff,0x000080};
    FieldSentences f;f.start(c,{"one","two"});f.advance(false);auto lines=f.drawLines(0);
    require(lines.size()==2 && lines[0].rgb==0x20329f && lines[1].rgb==0x20329f,"Mode0 must fade all lines together");
    require(lines[0].y==16 && lines[1].y==41 && lines[1].anchorX==320,"Mode0 coordinates/alignment");
    for(int i=0;i<3;++i) f.advance(false);
    require(f.drawLines(0)[0].rgb==0x80c8ff,"Mode0 entrance completion");
    for(int i=0;i<4;++i) f.advance(false);
    require(f.slots()[0].state==3 && f.slots()[0].exitTicks==4,"Mode0 keeps full exit duration");
    lines=f.drawLines(0);require(lines.size()==2 && lines[0].rgb==0x6096e0 && lines[1].rgb==0x6096e0,"Mode0 integer exit color");
    c.mode=1;c.spacing=0;c.y=10;c.height=40;FieldSentences scroll;scroll.start(c,{"one","two","three"});
    require(scroll.drawLines(0).empty(),"Scrolling sentence starts below its clip");
    scroll.advance(false);lines=scroll.drawLines(0);
    require(lines.size()==1 && lines[0].y==35 && lines[0].rgb==0x80c8ff,"Scrolling entrance uses total text height, retaining foreground");
    scroll.advance(false);lines=scroll.drawLines(0);require(lines.size()==2 && lines[0].y==20 && lines[1].y==40,"Scrolling entrance integer positions");
    for(int i=0;i<3;++i) scroll.advance(false);
    lines=scroll.drawLines(0);require(lines.size()==3 && lines[0].y==-10 && lines[2].y==30,"Scrolling hold admits the original clip-touching line");
    for(int i=0;i<3;++i) scroll.advance(false);
    lines=scroll.drawLines(0);require(lines.size()==2 && lines[0].y==0 && lines[1].y==20 && lines[0].rgb==0x80c8ff,"Scrolling exit uses viewport height rather than total height");
    c.mode=0;c.enterTicks=0;FieldSentences instant;instant.start(c,{"one"});
    require(instant.drawLines(0)[0].rgb==0x80c8ff,"Zero entrance duration draws foreground without division");
}
void tombstone(FieldStoryRuntime& s,const Bytes& constants) {
    using A=FieldActor;require(s.mapId==200 && s.map.overhead==1,"Real cemetery map provenance");
    const auto& knight=s.actors->at(2);const auto& grave=s.actors->at(3);
    require(knight[A::id]==3 && knight[A::layer]==0 && knight[A::x]==13 && knight[A::y]==10 &&
            grave[A::id]==4 && grave[A::layer]==1 && grave[A::x]==13 && grave[A::y]==9,"Actual knight/tombstone actors moved");
    const auto actors=s.actors->slots();const auto draws=s.randomDraws;const auto full=renderFieldStory(s,constants);
    const auto stone=std::find(full.actors.begin(),full.actors.end(),3U),chara=std::find(full.actors.begin(),full.actors.end(),2U);
    require(stone!=full.actors.end() && chara!=full.actors.end() && stone<chara,"FFL grave must draw before the nearer knight across actor layers");
    // Isolated presentation control from this real frame. Restore exact words;
    // this comparison does not advance the story or create a destination scene.
    s.actors->at(3)[A::flags]&=~0xc00;const auto control=renderFieldStory(s,constants).pixels;s.actors->at(3).words=actors[3].words;
    const auto& b=s.characterAnimations[2];const auto& sequence=b.data->sequences.at(std::size_t(b.clock.sequence));
    const auto& key=sequence.keys.at(animationKeyAt(sequence,b.clock.tick()));const auto& camera=s.scroll.at(0).presented;
    const int x=knight[A::pixelX]+knight[A::offsetX]-camera[0],y=knight[A::pixelY]+16+knight[A::offsetY]-knight[A::z]-camera[1];unsigned opaque=0;
    for(const auto& part:key.parts) if(part.sprite>=0) {
        const auto& rect=b.data->frames.at(std::size_t(part.sprite));
        const auto& texture=s.resources.characters().at(std::size_t(b.textures.at(rect.texture)-44)).asset->pixels;
        for(unsigned j=0;j<rect.height;++j) for(unsigned i=0;i<rect.width;++i) {
            const auto sx=rect.x+((part.flip&1)?rect.width-1-i:i),sy=rect.y+((part.flip&2)?rect.height-1-j:j);
            if(texture.rgba.at((std::size_t(sy)*texture.width+sx)*4+3)!=255) continue;
            const int dx=x+part.x+int(i),dy=y+part.y+int(j);if(dx<0 || dy<0 || dx>=640 || dy>=384) continue;
            const auto at=(std::size_t(dy)*640+dx)*4;
            for(unsigned c=0;c<3;++c) require(full.pixels.rgba[at+c]==control.rgba[at+c],"Tombstone covers an opaque knight pixel");++opaque;
        }
    }
    require(opaque>0,"Knight pixel comparison had no coverage");
    for(unsigned i=0;i<64;++i) require(s.actors->at(i).words==actors[i].words,"Presentation comparison changed actor state");
    require(s.randomDraws==draws,"Presentation comparison consumed RNG");
    std::cout<<"CEMETERY frame="<<s.frame<<" grave_actor4/layer1/y9 before knight_actor3/layer0/y10; "<<opaque<<" opaque knight pixels preserved\n";
}
}
int main(int argc,char** argv) {
    try {
        if(argc!=2) throw std::runtime_error("Expected original assets");
        sentenceFormats();const auto root=std::filesystem::path(argv[1]);const auto version=Bytes::load(root/"ver.txt");
        require(version.data.size()>=3 && version.u8(0)=='F' && version.u8(1)=='F' && version.u8(2)=='L',"Expected actual FFL edition0 assets");
        FieldStoryRuntime s(root);const auto constants=Bytes::load(root/"field_constant.dat"),messagesData=Bytes::load(root/"msg0.msd");const auto messages=storyMessages(messagesData,1);
        s.scene.sentenceLayout=[&](int id,int width){return sentenceLines(fieldNameText(messages.records.at(std::size_t(id)).text,s.names),width,[](const auto& t){return int(t.size())*10;});};
        s.scene.messageLayout=[&](int bank,int id,int width) {
            if(bank!=0) throw std::runtime_error("Actual opening message bank");const auto& text=messages.records.at(std::size_t(id));
            return FieldMessageContent{sentenceLines(fieldNameText(text.text,s.names),width,[](const auto& t){return int(t.size())*10;}),fieldNameText(text.speaker,s.names)};
        };
        const std::set<unsigned> inputs{533,700,800,1360,2000,2200,3000,3200,3600,3800,4000,4200};
        unsigned sentenceDraws=0,mode0Draws=0;bool stopped=false;
        for(unsigned tick=0;tick<5000;++tick) {
            const bool key=inputs.count(tick)!=0;
            try {const auto result=s.tick(key?0x100000U:0U,key);require(!result.service,"Unexpected pending field service");}
            catch(const Unsupported& e) {require(std::string(e.what()).find("BattleScene retained before CalcBattleFieldParam")!=std::string::npos,"Unexpected live boundary");stopped=true;}
            if(s.frame==1800) tombstone(s,constants);
            for(int i=0;i<16;++i) {
                const auto& slot=s.scene.sentences.slots()[std::size_t(i)];if(!slot.state) continue;const auto elapsed=slot.elapsed,state=slot.state,next=slot.nextState;
                s.scene.sentences.drawLines(i);++sentenceDraws;
                if(slot.command.mode==0) {
                    require(s.mapId==300 && slot.command.message==60,"Actual mode0 naming caption provenance");++mode0Draws;
                    if(mode0Draws==1) {const auto& c=slot.command;std::cout<<"CAPTION frame="<<s.frame<<" map="<<s.mapId<<" message="<<c.message<<" mode="<<c.mode<<" clip="<<c.x<<','<<c.y<<','<<c.width<<','<<c.height<<" enter="<<c.enterTicks<<" hold="<<c.holdTicks<<'\n';}
                }
                require(slot.elapsed==elapsed && slot.state==state && slot.nextState==next,"Caption drawing changed sentence timing");
            }
            if(stopped) break;
        }
        require(stopped && s.frame==4353 && s.mapId==300 && s.mapGeneration==9 && s.battleGame.current==4 && s.battleFade.frames==10 && s.battleFade.groupPreparations==10 && !s.battleFade.mainPending && s.battleMain.completedFrames==68 && s.battleMain.schedulerPending && s.battle.view().i32(0x6de8)==2 && s.battle.view().i32(0x6dec)==2 && s.battle.view().u32(0x7dbc)==79 && !s.battle.view().u64(0x6df0) && !s.battle.view().u32(0x6df8),"Drawing changed actual completed fade/caller boundary");require(mode0Draws>0,"Live caption regression was not exercised");
        require(s.battleModels[0].clock.phase==3 && s.battleModels[5].clock.phase==3 && !s.battle.view().u32(0x7df8) && !s.battle.view().u32(0x7df4) && s.battle.view().i32(0x816c)==48 && s.battle.view().i32(0x8170)==1 && s.battle.view().u64(0x8198)==21 && s.battlePersistent.random.used()==0,"Caption drawing advanced battle timing or changed enemy/cached item ownership");
        std::cout<<sentenceDraws<<" active sentence-slot draws, including "<<mode0Draws<<" mode0; retained4353/Map300/generation9/game4\n";
        std::cout<<"3 grouped caption/order/live cases, 0 failures\n";
        return 0;
    } catch(const std::exception& e) {std::cerr<<e.what()<<'\n';return 1;}
}
