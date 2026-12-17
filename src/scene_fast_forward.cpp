#include "scene_fast_forward.h"
#include "file_replace.h"
#include <fstream>
#include <sstream>

namespace seraph {
namespace {
constexpr char header[]="FFSeraph seen text 1";
struct Hash {
    std::uint64_t value=1469598103934665603ULL;
    void text(const std::string& s){for(unsigned char c:s){value^=c;value*=1099511628211ULL;}value^=0xffU;value*=1099511628211ULL;}
};
}
bool SceneFastForward::load() {
    seen_.clear();dirty_=false;
    if(file.empty())return true;
    std::ifstream in(file,std::ios::binary);if(!in)return true;
    std::string line;
    if(!std::getline(in,line))return true;
    if(!line.empty()&&line.back()=='\r')line.pop_back();
    if(line!=header)return false;
    while(std::getline(in,line)) {
        if(!line.empty()&&line.back()=='\r')line.pop_back();
        if(line.empty())continue;
        if(line.size()!=16||line.find_first_not_of("0123456789abcdef")!=std::string::npos){seen_.clear();return false;}
        seen_.insert(std::stoull(line,nullptr,16));
    }
    return true;
}
void SceneFastForward::flush() {
    if(!dirty_||file.empty())return;
    std::ostringstream out;out<<header<<'\n';
    char buffer[17];
    for(const auto value:seen_){std::snprintf(buffer,sizeof buffer,"%016llx",static_cast<unsigned long long>(value));out<<buffer<<'\n';}
    replaceFileContents(file,out.str(),ReplaceOptions{},"Seen scenes");
    dirty_=false;
}
bool SceneFastForward::sceneRunning(const FieldStoryRuntime& s) {
    return s.battleGame.current==3&&!s.worldMap&&s.loop&&s.loop->synchronousActive();
}
bool SceneFastForward::decisionOpen(const FieldStoryRuntime& s) {
    return s.scene.yesNo.active||s.scene.nameInput.active||s.scene.helpInput.active||s.fieldMenu.active()||
        s.fieldShopOpen()||s.saveSceneOpen()||s.clearSave||s.pendingService||s.retainedBoundary||
        (s.loop&&(!s.loop->choiceWaitingRoots().empty()||!s.loop->multiChoiceWaitingRoots().empty()));
}
std::optional<std::uint64_t> SceneFastForward::shownText(const FieldStoryRuntime& s) {
    Hash h;bool any=false;
    if(s.scene.message.active()&&!s.scene.message.lines.empty()) {
        h.text("message");h.text(s.scene.message.speaker);
        for(const auto& line:s.scene.message.lines)h.text(line);
        any=true;
    }
    if(s.scene.sentences.awaitingInput()) {
        for(const auto& slot:s.scene.sentences.slots()) {
            if(slot.state==0||slot.lines.empty())continue;
            h.text("sentence");for(const auto& line:slot.lines)h.text(line);any=true;
        }
    }
    if(!any)return std::nullopt;
    return h.value;
}
bool SceneFastForward::available(const FieldStoryRuntime& s) const {
    if(!sceneRunning(s)||decisionOpen(s))return false;
    const auto text=shownText(s);
    return !text||seen(*text);
}
bool SceneFastForward::start(const FieldStoryRuntime& s) {
    active_=available(s);phase_=idle_=0;
    return active_;
}
SceneFastForward::Step SceneFastForward::advance(const FieldStoryRuntime& s) {
    Step result;
    const auto text=shownText(s);
    if(active_) {
        if(s.battleGame.current!=3)result.stop=Stop::battle;
        else if(decisionOpen(s))result.stop=Stop::choice;
        else if(text&&!seen(*text))result.stop=Stop::newText;
        else if(!text&&!sceneRunning(s)&&(s.canOpenFieldMenu()||++idle_>=30))result.stop=Stop::ended;
        if(text||sceneRunning(s))idle_=0;
        if(result.stop!=Stop::none)active_=false;
        // Press on alternate steps: FieldMessage and the key waits accept an edge.
        else if(text||s.loop->awaitingKey())result.confirm=(phase_++&1)==0;
        else phase_=0;
    }
    if(text&&seen_.insert(*text).second)dirty_=true;
    return result;
}
}
