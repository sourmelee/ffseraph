#pragma once
#include "seraph.h"

namespace seraph {
struct StoryMessage {std::string text,speaker;};
struct StoryMessages {std::vector<StoryMessage> records;std::size_t consumed=0;};
StoryMessages storyMessages(const Bytes&,int language); // Six languages, text/name pair per language.
using SentenceMeasure=std::function<int(const std::string&)>;
// Recovered ASCII English word/newline boundaries. Tags and other scripts stop explicitly.
std::vector<std::string> sentenceLines(const std::string&,int width,const SentenceMeasure&);
struct SentenceCommand {
    int message,enterTicks,holdTicks,mode,alignment,spacing,x,y,width,height;
    bool wait;
    std::uint32_t foreground,background;
};
SentenceCommand sentenceCommand(const Bytes&);
struct SentenceSlot {
    int state=0,nextState=0,elapsed=0,exitTicks=0;
    SentenceCommand command{};
    std::vector<std::string> lines;
};
struct SentenceLine {std::string text;int anchorX,y,alignment;std::uint32_t rgb;};
class FieldSentences {
public:
    std::optional<int> start(const SentenceCommand&,std::vector<std::string>);
    // Returns true only on original all-slots-empty cleanup, which emits trigger10.
    bool advance(bool confirmPressed);
    bool awaitingInput() const;
    bool hasFreeSlot() const;
    bool enabled() const {return enabled_;}
    const std::array<SentenceSlot,16>& slots() const {return slots_;}
    std::vector<SentenceLine> drawLines(int slot) const;
private:
    bool enabled_=false;
    std::array<SentenceSlot,16> slots_{};
};
}
