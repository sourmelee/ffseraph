#pragma once
#include "typed_text.h"
#include <vector>

namespace seraph {
struct DialogueLayout {
    using Box=std::array<int,4>;
    Box message{},name{};
    std::string speaker;
    std::vector<std::string> lines;
    int pitch=0;
    static constexpr int padX=12,padY=7,namePad=9;
};

// Scripted battle dialogue stores a "Name:" line in the text itself.
// Keep plain system messages, including colons in prose, untouched.
inline std::string battleSpeaker(std::vector<std::string>& lines){
    if(lines.size()<2||lines.front().size()<2||lines.front().back()!=':')return {};
    auto name=lines.front().substr(0,lines.front().size()-1);
    lines.erase(lines.begin());
    return name;
}

// Measure the whole page before revealing any letters so that its edges stay
// still. Retain authored line breaks, including deliberate blank lines.
template<class Measure>
DialogueLayout dialogueLayout(int center,int bottom,int maxWidth,int pitch,int namePitch,
                              std::string speaker,const std::vector<std::string>& page,Measure measure){
    DialogueLayout d;
    d.speaker=std::move(speaker);
    d.pitch=pitch;
    const int room=std::max(1,maxWidth-2*d.padX);
    int widest=0;
    const auto append=[&](const std::string& line){
        widest=std::max(widest,measure(line,12));
        d.lines.push_back(line);
    };
    for(const auto& line:page){
        std::size_t start=0;
        while(start<line.size()&&measure(line.substr(start),12)>room){
            std::size_t end=start,space=start;
            // Cut at UTF-8 boundaries. Prefer words, then fall back to
            // complete code points for unspaced scripts and long names.
            do{
                auto next=end+1;
                while(next<line.size()&&!TypedText::starts(line[next]))++next;
                if(line[end]==' ')space=end;
                if(end>start&&measure(line.substr(start,next-start),12)>room)break;
                end=next;
            }while(end<line.size());
            if(space>start)end=space;
            append(line.substr(start,end-start));
            start=end;
            while(start<line.size()&&line[start]==' ')++start;
        }
        if(start<line.size()||line.empty())append(line.substr(start));
    }
    const int w=std::min(maxWidth,widest+2*d.padX);
    const int h=int(d.lines.size())*pitch+2*d.padY;
    d.message={center-w/2,bottom-h,w,h};
    if(!d.speaker.empty()){
        const int nw=std::min(maxWidth,measure(d.speaker,11)+2*d.namePad);
        const int nh=namePitch+10;
        d.name={std::min(d.message[0],center+maxWidth/2-nw),d.message[1]-nh-2,nw,nh};
    }
    return d;
}
}
