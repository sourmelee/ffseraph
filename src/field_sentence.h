#pragma once
#include "seraph.h"

namespace seraph {
struct StoryMessage {std::string text,speaker;};
struct StoryMessages {std::vector<StoryMessage> records;std::size_t consumed=0;};
StoryMessages storyMessages(const Bytes&,int language); // Six languages, text/name pair per language.
using SentenceMeasure=std::function<int(const std::string&)>;
// Recovered ASCII English word/newline boundaries. Tags and other scripts stop explicitly.
inline constexpr char sentenceAsciiLegacyBoundary[]="Sentence needs unimplemented tag or non-ASCII font layout";
// UTF-8 text (the msd strings) laid out as DrawStringR: words end at a space, a newline or after a
// hyphen, which never fall inside a multibyte character. Controls other than newline, DEL,
// malformed UTF-8 and unparsed '<' tags stay explicit. retainAsciiBoundary keeps the archived
// pre-0.1.248 stop for any byte above 0x7e.
std::vector<std::string> sentenceLines(const std::string&,int width,const SentenceMeasure&,bool retainAsciiBoundary=false);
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
