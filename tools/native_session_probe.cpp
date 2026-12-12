// Restore a native session, optionally advance normal input,
// and preserve any next unsupported boundary without replaying from New Game.
#include "story_save.h"
#include "field_story_render.h"
#include <chrono>
#include <fstream>
#include <iostream>
using namespace seraph;
int main(int argc,char** argv){try{
    if(argc<4||argc>6)throw std::runtime_error("Expected assets, checkpoint.ffsave, NEW output directory, optional tick budget and text widths file");
    const std::filesystem::path root=argv[1],directory=argv[3];
    if(std::filesystem::exists(directory))throw std::runtime_error("Output directory already exists; choose a fresh directory");
    std::size_t used=0;const std::string requested=argc>=5?argv[4]:"0";
    const auto limit=std::stoull(requested,&used);
    if(used!=requested.size()||limit>StorySuspend::maxInputs)throw std::runtime_error("Probe budget exceeds the bounded session limit");
    const unsigned budget=unsigned(limit);
    std::function<void(FieldStoryRuntime&)> configure=configureStoryFixedWidth10;
    auto layout=storyFixedWidth10Layout;
    if(argc==6){
        std::ifstream metrics(argv[5]);
        std::array<int,256> widths{};
        if(!(metrics>>layout))throw std::runtime_error("Missing text layout fingerprint");
        for(auto& width:widths)
            if(!(metrics>>width)||width<0||width>1000)throw std::runtime_error("Invalid text width table");
        configure=[widths](FieldStoryRuntime& r) {
            r.setFieldTextLayout([widths](const std::string& text){
                int width=0;
                for(unsigned char c:text)if(c!='\n')width+=widths[c];
                return width;
            });
        };
    }
    const auto data=storyReplayDataFingerprint(root);const auto start=std::chrono::steady_clock::now();
    auto file=readNativeSave(argv[2]);StorySuspend recording;std::unique_ptr<FieldStoryRuntime> r;
    if(file.suspend){
        StorySuspendReplay replay(storySuspendFromNativeSave(std::move(file)),root,configure,data,layout);
        while(!replay.step()){}r=replay.take();recording=replay.releaseSave();
    }else{
        recording.anchor=std::move(file);recording.layout=layout;r=loadStorySuspendAnchor(recording,root,configure,data);
        recording.state=storyStateFingerprint(*r);recording.frame=r->frame;recording.map=r->mapId;
    }
    unsigned actions=0;for(const auto& input:recording.journal.inputs)actions+=input.repeat;
    if(budget>StorySuspend::maxInputs-actions)throw std::runtime_error("Continuation would exceed the session input limit");
    std::filesystem::create_directories(directory);
    std::cout<<"RESTORED frame="<<r->frame<<" map="<<r->mapId<<" state="<<storyStateFingerprint(*r)<<" RNG="<<r->randomDraws
        <<" ms="<<std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now()-start).count()<<std::endl;
    const auto constants=Bytes::load(root/"field_constant.dat");bool presentation=true;
    const auto render=[&](const char* name){try{
        const auto state=storyStateFingerprint(*r);const auto image=renderFieldStory(*r,constants);
        if(storyStateFingerprint(*r)!=state)throw std::runtime_error("Rendering mutated the restored state");
        std::ofstream out(directory/name,std::ios::binary);
        out.write(reinterpret_cast<const char*>(image.pixels.rgba.data()),std::streamsize(image.pixels.rgba.size()));
        if(!out)throw std::runtime_error("Could not write restored image");
        std::cout<<"RENDER "<<image.pixels.width<<'x'<<image.pixels.height<<std::endl;
    }catch(const Unsupported& e){presentation=false;std::cout<<"RENDER BOUNDARY "<<e.what()<<std::endl;}};
    render("restored.rgba");int cameraDelay=-1;bool sawCamera=r->map.scriptCameraClampChanged;unsigned idle=0;
    std::vector<std::string> message;
    const auto saveSession=[&]{recording.state=storyStateFingerprint(*r);recording.frame=r->frame;recording.map=r->mapId;
        writeNativeStorySuspend(directory/"continued-session.ffsave",recording);};
    for(unsigned n=0;n<budget;++n){
        StoryInput input;input.confirm=n%30==29;input.keys=input.confirm?0x100000U:0;
        if(r->menuHostReady())throw Unsupported("Probe needs an explicit menu-host decision");
        try{
            if(applyStoryInput(*r,input).service)throw Unsupported("Probe reached an unowned field service");
            recording.journal.append(input);
        }catch(const Unsupported& e){
            StorySuspendReplay prefix(recording,root,configure,data,layout);while(!prefix.step()){}const auto good=prefix.take(false);
            recording.state=storyStateFingerprint(*good);recording.frame=good->frame;recording.map=good->mapId;
            writeNativeStorySuspend(directory/"stopped-session.ffsave",recording);
            std::cout<<"STOP "<<e.what()<<" prefix frame="<<recording.frame<<" state="<<recording.state
                <<" retry keys="<<input.keys<<" confirm="<<input.confirm<<std::endl;
            return 3;
        }
        if(r->scene.message.active()&&r->scene.message.lines!=message){message=r->scene.message.lines;
            std::cout<<"MESSAGE "<<r->scene.message.speaker<<":";for(const auto& line:message)std::cout<<' '<<line;std::cout<<std::endl;}
        if(!sawCamera&&r->map.scriptCameraClampChanged){sawCamera=true;cameraDelay=2;}
        if(cameraDelay>=0&&!--cameraDelay)render("camera-changed.rgba");
        idle=r->canOpenFieldMenu()&&nativeSaveBlocker(*r).empty()?idle+1:0;
        // Automatic boot events can follow a one-frame return to the field.
        if(idle>=30){
            const auto saved=captureNativeFieldResume(*r,NativeSaveKind::normal,data,storyAssetFingerprint(root),0);
            writeNativeSave(directory/"continued.ffsave",saved);
            saveSession();
            std::cout<<"FIELD frame="<<r->frame<<" map="<<r->mapId<<" persistent="<<nativeRuntimeFingerprint(*r)<<std::endl;
            render("continued.rgba");return presentation?0:4;
        }
    }
    if(budget)saveSession();
    std::cout<<"BUDGET END frame="<<r->frame<<" state="<<storyStateFingerprint(*r)<<std::endl;
    return presentation?0:4;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<std::endl;return 1;}}
