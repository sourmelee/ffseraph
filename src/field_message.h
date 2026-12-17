#pragma once
#include "field_sentence.h"
#include <algorithm>
namespace seraph {
struct FieldTrigger;
inline constexpr char fieldYesNoLegacyPrefix[]="Unimplemented field opcode 59 at event ";
inline constexpr char fieldSystemMessageLegacyBoundary[]="Message outside the loaded story table";
struct FieldMessageContent {std::vector<std::string> lines;std::string speaker;};
struct FieldMessageInput {bool key=false;int released=0,pressed=0,tapped=0;std::uint32_t keys=0;};
struct FieldMessage {
    enum Word {mode,next,style,flags,page,shown,chars,timer,automatic,count};
    std::array<std::int32_t,10> words{};
    std::vector<std::string> lines;
    std::string speaker;
    std::uint32_t alignment=0;
    int nameShown=0; // Historical name: original +0x368 is the window-position argument.
    int typingAssist=0; // Player assist: 0 original, 1 double typing speed, 2 whole line at once.
    int windowPosition() const {return nameShown;}
    void setNextMode(int value){words[next]=value;}
    // Original SetMessage arguments after the bank/id lookup and font layout seam.
    void set(std::vector<std::string>,std::string,int autoClose,int typingStyle,
        std::uint32_t align,int messageFlags,bool defaultStyle,bool append,int showName,const Bytes&);
    void advance(const Bytes&,FieldMessageInput&,std::vector<FieldTrigger>&);
    bool active() const {return words[mode]!=0;}
    bool scriptActive() const {return (std::uint32_t(words[mode])&~4U)!=0;}
};
struct FieldYesNo {
    std::vector<std::string> labels;
    std::array<int,4> rect{};
    int cursor=0,result=-1,first=0;
    bool active=false,allowCancel=false,multiple=false;
    void open(std::vector<std::string>,int defaultRow,bool cancel,int position,const SentenceMeasure&,bool multiple=false);
    int visibleRows() const {return std::min(6,int(labels.size()));}
    // The original widget receives touch input. This maps desktop key edges to its indices.
    bool advance(std::uint32_t pressed,bool confirm,FieldMessage&,std::vector<FieldTrigger>&);
};
}
