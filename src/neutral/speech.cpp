#include "speech.h"
#include "../page_frame.h"
#include <algorithm>

namespace seraph::neutral {
namespace {
using namespace page_frame;
struct Speech:PageFrame {
    using PageFrame::PageFrame;
    int wideWindow=std::min(W-8,tall?W-8:480),rows=small?3:4;
    int room=wideWindow-2*pad-8;
    std::vector<std::string> broken(const std::string& text) const {
        std::vector<std::string> out;
        std::string line,word;
        const auto letters=[&]{ // a word that fits no line, letter by letter
            std::string piece;
            for(std::size_t i=0;i<word.size();){
                std::size_t n=1;
                while(i+n<word.size()&&(std::uint8_t(word[i+n])&0xC0)==0x80)++n;
                const auto letter=word.substr(i,n);
                if(!piece.empty()&&wide(piece+letter)>room){out.push_back(piece);piece.clear();}
                piece+=letter;i+=n;
            }
            line=piece;
        };
        const auto place=[&]{
            if(word.empty())return;
            const auto longer=line.empty()?word:line+' '+word;
            if(wide(longer)<=room)line=longer;
            else{
                if(!line.empty())out.push_back(line);
                line.clear();
                if(wide(word)<=room)line=word;else letters();
            }
            word.clear();
        };
        for(const char c:text){
            if(c==' '||c=='\n')place();else word+=c;
            if(c=='\n'){out.push_back(line);line.clear();}
        }
        place();
        if(!line.empty()||out.empty())out.push_back(line);
        return out;
    }
};
}
std::vector<SpeechPage> speechPages(const PartyPageStyle& style,const std::vector<Line>& said){
    const Speech frame(style);
    std::vector<SpeechPage> out;
    for(const auto& one:said){
        const auto lines=frame.broken(one.text);
        const auto rows=std::size_t(frame.rows-(one.speaker.empty()?0:1));
        for(std::size_t at=0;at<lines.size();at+=rows)
            out.push_back({one.speaker,{lines.begin()+std::ptrdiff_t(at),lines.begin()+std::ptrdiff_t(std::min(lines.size(),at+rows))}});
    }
    return out;
}
int speechRoom(const PartyPageStyle& style){return Speech(style).room;}
FieldMenuPresentation speechWindow(const PartyPageStyle& style,const SpeechPage& page,bool more){
    Speech frame(style);
    frame.rows=std::max(frame.rows,int(page.lines.size())+(page.speaker.empty()?0:1)); // a story says how many lines it shows at once
    const int high=frame.rows*style.step+2*frame.pad+2;
    const Rect at{(frame.W-frame.wideWindow)/2,frame.H-high-4,frame.wideWindow,high};
    frame.window(at);
    int y=at[1]+frame.pad+1;
    const auto line=[&](const std::string& text,std::uint32_t color){frame.put(text,{at[0]+frame.pad+4,y,frame.room+4,style.step},0,color);y+=style.step;};
    if(!page.speaker.empty())line(page.speaker,accent);
    for(const auto& text:page.lines)line(text,ink);
    if(more)frame.p.scrollArrows.push_back({{at[0]+at[2]-18,at[1]+at[3]-14,8,8},true});
    return std::move(frame.p);
}
FieldMenuPresentation questionWindow(const PartyPageStyle& style,const std::string& question,const std::vector<std::string>& answers,std::size_t cursor){
    Speech frame(style);
    frame.confirm(question,answers,int(cursor),false);
    for(std::size_t i=0;i<frame.p.answers.size();++i)frame.p.members.push_back({int(i),frame.p.answers[i]});
    frame.p.answers.clear();
    return std::move(frame.p);
}
FieldMenuPresentation middleWords(const PartyPageStyle& style,const std::string& words){
    Speech frame(style);
    frame.put(words,{0,(frame.H-style.step)/2,frame.W,style.step},2,ink);
    return std::move(frame.p);
}
}
