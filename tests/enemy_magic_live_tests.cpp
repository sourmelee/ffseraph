#define NOMINMAX
#include <windows.h>
#include <gdiplus.h>
#include "field_story.h"
#include "story_save.h"
#include <fstream>
#include <iostream>
#include <set>

using namespace seraph;
namespace {
void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
struct DesktopLayout {
    ULONG_PTR token=0;
    std::unique_ptr<Gdiplus::Font> font;
    std::unique_ptr<Gdiplus::Bitmap> image;
    std::unique_ptr<Gdiplus::Graphics> graphics;
    std::unique_ptr<Gdiplus::StringFormat> format;
    DesktopLayout(){
        Gdiplus::GdiplusStartupInput input;check(Gdiplus::GdiplusStartup(&token,&input,nullptr)==Gdiplus::Ok,"GDI+ startup");
        font=std::make_unique<Gdiplus::Font>(L"Segoe UI",16.0f,Gdiplus::FontStyleRegular,Gdiplus::UnitPixel);
        image=std::make_unique<Gdiplus::Bitmap>(1,1,PixelFormat32bppARGB);graphics=std::make_unique<Gdiplus::Graphics>(image.get());
        format=std::make_unique<Gdiplus::StringFormat>(Gdiplus::StringFormat::GenericTypographic());
        format->SetFormatFlags(format->GetFormatFlags()|Gdiplus::StringFormatFlagsMeasureTrailingSpaces);
    }
    ~DesktopLayout(){format.reset();graphics.reset();image.reset();font.reset();Gdiplus::GdiplusShutdown(token);}
    int width(const std::string& text)const {
        int result=0;for(unsigned char c:text)if(c!='\n'){const wchar_t wc=c;Gdiplus::RectF bounds;
            check(graphics->MeasureString(&wc,1,font.get(),Gdiplus::PointF(0,0),format.get(),&bounds)==Gdiplus::Ok,"Desktop glyph width");result+=int(bounds.Width);}
        return result;
    }
    std::uint64_t fingerprint()const {std::uint64_t value=14695981039346656037ULL;for(int c=33;c<127;++c)value=(value^std::uint64_t(width(std::string(1,char(c)))))*1099511628211ULL;return value;}
    void configure(FieldStoryRuntime& s,const std::shared_ptr<StoryMessages>& messages)const {
        const auto measure=[this](const std::string& text){return width(text);};s.fieldStringWidth=measure;
        s.scene.sentenceLayout=[&s,messages,measure](int id,int w){return sentenceLines(fieldNameText(messages->records.at(id).text,s.names),w,measure);};
        s.scene.messageLayout=[&s,messages,measure](int bank,int id,int w){check(bank==0,"Original message bank");const auto& m=messages->records.at(id);return FieldMessageContent{sentenceLines(fieldNameText(m.text,s.names),w,measure),fieldNameText(m.speaker,s.names)};};
    }
};
}
int main(int argc,char** argv){try{
    check(argc==4,"Expected retail assets, captured reports and isolated output");
    const std::filesystem::path root=argv[1],reports=argv[2],out=argv[3];std::filesystem::create_directories(out);
    DesktopLayout layout;const auto assets=storyAssetFingerprint(root),layoutHash=layout.fingerprint();
    check(layoutHash==3088041598417776957ULL,"Captured desktop font layout");
    const auto messages=std::make_shared<StoryMessages>(storyMessages(Bytes::load(root/"msg0.msd"),1));
    const auto configure=[&](auto& s){layout.configure(s,messages);};
    const auto old=readStoryCheckpoint(reports/"enemy-magic-original-stop-123.ffs");
    const auto before=readStoryCheckpoint(reports/"enemy-magic-original-before-123.ffs");
    check(old.runtime=="0.1.122"&&old.state==14370297907672911380ULL&&before.state==1651717501926982646ULL,"Actual captured stop identities");
    StoryReplay load(old,assets,layoutHash,root,configure);while(!load.step()){}
    const auto restored=load.checkpoint();auto s=load.take();auto journal=restored.journal;
    check(restored.runtime==checkpointRuntime&&restored.boundary.empty(),"Old failed tick validated before migration");
    check(storyStateFingerprint(*s)==before.state&&s->frame==before.frame,"Exact independently captured successful prefix rebuilt");
    // Rejecting a changed old partial state proves the compatibility path did
    // not merely drop the old failure and trust its journal.
    auto tampered=old;tampered.state^=1;bool rejected=false;
    try{StoryReplay wrong(tampered,assets,layoutHash,root,configure);while(!wrong.step()){}}catch(const std::exception&){rejected=true;}
    check(rejected,"Tampered failed-state fingerprint must reject");
    const auto checkpoint=[&](){StoryCheckpoint c;c.assets=assets;c.layout=layoutHash;c.seed=restored.seed;c.frame=s->frame;c.map=s->mapId;c.generation=s->mapGeneration;c.state=storyStateFingerprint(*s);c.journal=journal;return c;};
    const auto save=[&](const char* name){writeStoryCheckpoint(out/name,checkpoint());};
    save("enemy-magic-before-123.ffs");
    const auto rngBefore=s->battlePersistent.random.used();std::array<int,5> hpBefore{};for(unsigned i=0;i<5;++i)hpBefore[i]=s->battle.actor(i).i32(0x30);
    bool active=false,effect=false,damage=false,returned=false;std::set<int> actions;int target=-1;unsigned elapsed=0;
    const auto historyStart=s->battleEffects.history.size();
    for(;elapsed<300&&!returned;){StoryInput input;journal.append(input);check(!applyStoryInput(*s,input).service,"Unhandled live service");++elapsed;
        const auto a=s->battle.actor(6);if(a.i32(0x46c)==336&&a.u8(0x504)){
            active=true;const int depth=a.i32(0x608);for(int d=0;d<=depth;++d)actions.insert(a.i32(0x508+32*unsigned(d)));
        }
        if(active){for(std::size_t h=historyStart;h<s->battleEffects.history.size();++h){const auto e=s->battleEffects.history[h];if(e[0]==4&&e[1]==0&&!effect){effect=true;save("enemy-magic-effect-123.ffs");}}
            for(unsigned i=0;i<5;++i)if(s->battle.actor(i).i32(0xc8)<0||s->battle.actor(i).i32(0x30)<hpBefore[i]){damage=true;target=int(i);}
            returned=!a.u8(0x504)&&a.i32(0x608)==-1;
        }
    }
    check(active&&actions.count(2)&&actions.count(11)&&actions.count(12),"Actual Goblin Punch casting/use/effect stack");
    check(effect&&damage&&target>=0&&returned,"Actual target effect, HP damage and action return");
    save("enemy-magic-return-123.ffs");
    // Every new checkpoint reconstructs the entire live runtime, including the
    // active effect and the original seed, without replacing any player slot.
    for(const auto* name:{"enemy-magic-before-123.ffs","enemy-magic-effect-123.ffs","enemy-magic-return-123.ffs"}){
        const auto c=readStoryCheckpoint(out/name);StoryReplay verify(c,assets,layoutHash,root,configure);while(!verify.step()){}
        check(storyStateFingerprint(*verify.take())==c.state&&verify.checkpoint().seed==restored.seed,"Full new checkpoint replay");
    }
    std::ofstream json(out/"enemy-magic-live-123.json");check(bool(json),"Live evidence report");
    json<<"{\"runtime\":\""<<checkpointRuntime<<"\",\"original_frame\":"<<old.frame<<",\"return_frame\":"<<s->frame<<",\"elapsed_frames\":"<<elapsed
        <<",\"map\":"<<s->mapId<<",\"generation\":"<<s->mapGeneration<<",\"seed\":"<<restored.seed<<",\"layout\":"<<layoutHash
        <<",\"spell\":336,\"actor\":6,\"target\":"<<target<<",\"hp_before\":"<<hpBefore[unsigned(target)]<<",\"hp_after\":"<<s->battle.actor(unsigned(target)).i32(0x30)
        <<",\"rng_before\":"<<rngBefore<<",\"rng_after\":"<<s->battlePersistent.random.used()<<",\"effect_bank\":4,\"effect_entry\":0,\"full_replays\":3,\"tampered_old_state_rejected\":true}\n";
    check(bool(json),"Write live evidence report");
    std::cout<<"Actual122 stop verified and upgraded; Goblin Punch336 actor6 -> "<<target<<" HP "<<hpBefore[unsigned(target)]<<" -> "<<s->battle.actor(unsigned(target)).i32(0x30)
        <<"; actions2/11/12, bank4 entry0, returned at "<<s->frame<<";3 full replays and tamper rejection\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
