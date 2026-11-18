#include "field_sentence.h"
#include <algorithm>
#include <limits>

namespace seraph {
StoryMessages storyMessages(const Bytes& b,int language) {
    if(language<0 || language>=6) throw Unsupported("Story language outside original six slots");
    const auto count=b.sbe16(0);if(count<0) throw Unsupported("Negative original story record count");
    StoryMessages out;std::size_t at=2;
    for(int i=0;i<count;++i) {
        StoryMessage record;
        for(int lang=0;lang<6;++lang) for(int field=0;field<2;++field) {
            const auto length=b.sbe16(at);at+=2;
            if(length<0) throw Unsupported("Negative original message byte length");
            b.require(at,std::size_t(length)+1);
            if(b.u8(at+length)!=0) throw std::runtime_error("Story string lacks its NUL terminator");
            if(lang==language) {
                std::string value(b.data.begin()+at,b.data.begin()+at+length);
                if(value.find('\0')!=std::string::npos) throw Unsupported("Embedded NUL in story message");
                (field==0 ? record.text : record.speaker)=std::move(value);
            }
            at+=std::size_t(length)+1;
        }
        out.records.push_back(std::move(record));
    }
    out.consumed=at;return out; // Original count governs parsing; trailing bytes are not extra records.
}
std::vector<std::string> sentenceLines(const std::string& text,int width,const SentenceMeasure& measure,bool retainAsciiBoundary) {
    for(std::size_t i=0;i<text.size();) {
        const unsigned char c=text[i];
        if((c<32 && c!='\n') || c==127 || c=='<' || (c>127 && retainAsciiBoundary))
            throw Unsupported(sentenceAsciiLegacyBoundary);
        // GetUTF8Size: 0xC2..0xDF two bytes, 0xE0..0xEF three, 0xF0..0xF4 four (Unicode range).
        const std::size_t n=c<0x80?1:c>=0xc2&&c<=0xdf?2:c>=0xe0&&c<=0xef?3:c>=0xf0&&c<=0xf4?4:0;
        if(!n||i+n>text.size())throw Unsupported("Sentence holds malformed UTF-8");
        for(std::size_t k=1;k<n;++k)if((static_cast<unsigned char>(text[i+k])&0xc0)!=0x80)throw Unsupported("Sentence holds malformed UTF-8");
        i+=n;
    }
    std::vector<std::string> lines;std::size_t start=0,cursor=0;
    auto emit=[&](std::size_t end) {
        if(end-start>=1024) throw Unsupported("Sentence line exceeds original 1024-byte buffer");
        lines.push_back(text.substr(start,end-start));
    };
    while(start<text.size()) {
        if(cursor==start && width>=0) {while(start<text.size() && text[start]==' ') ++start;cursor=start;}
        if(start==text.size()) break;
        auto end=cursor;
        if(text[end]=='\n' || text[end]==' ') ++end;
        else {
            ++end;
            while(end<text.size() && text[end]!='\n' && text[end]!=' ') {
                if(text[end]=='-') {++end;break;}
                ++end;
            }
        }
        if(text[start]=='\n') {emit(start+1);start=cursor=end;continue;}
        if(end-start>=1024) throw Unsupported("Sentence word scan exceeds original buffer");
        if(width>0 && measure(text.substr(start,end-start))>width) {
            if(cursor==start) throw Unsupported("Oversized sentence word would stall original wrap loop");
            emit(cursor);start=cursor;continue;
        }
        if(end==text.size() || text[end]=='\n') {
            emit(end);start=cursor=end+(end<text.size() ? 1 : 0);
        } else cursor=end;
    }
    return lines;
}
SentenceCommand sentenceCommand(const Bytes& b) {
    b.require(0,25);if(b.u8(0)!=1) throw std::runtime_error("Not a sentence packet");
    auto rgb=[&](std::size_t at){return (std::uint32_t(b.u8(at))<<16)|(std::uint32_t(b.u8(at+1))<<8)|b.u8(at+2);};
    return {b.sbe16(1),b.sbe16(3),b.sbe16(5),b.u8(7),b.u8(8),b.u8(9),b.sbe16(10),b.sbe16(12),b.sbe16(14),b.sbe16(16),b.u8(18)!=0,rgb(19),rgb(22)};
}
bool FieldSentences::hasFreeSlot() const {return std::any_of(slots_.begin(),slots_.end(),[](const SentenceSlot& s){return s.state==0;});}
std::optional<int> FieldSentences::start(const SentenceCommand& command,std::vector<std::string> lines) {
    if(lines.size()>32767) throw Unsupported("Native sentence line-count bound exceeded");
    enabled_=true;
    for(std::size_t i=0;i<slots_.size();++i) if(slots_[i].state==0) {
        auto& s=slots_[i];s={};s.command=command;s.lines=std::move(lines);
        s.exitTicks=command.mode==2 ? (s.lines.empty() ? 0 : command.enterTicks/int(s.lines.size())) : command.enterTicks;
        s.state=s.nextState=command.enterTicks<1 ? 2 : 1;return int(i);
    }
    return std::nullopt;
}
bool FieldSentences::advance(bool confirm) {
    if(!enabled_) return false;
    bool hadActive=false;
    for(auto& s:slots_) if(s.state!=0) {
        hadActive=true;
        if(s.state!=s.nextState) {
            s.state=s.nextState;s.elapsed=0;if(s.state==0) s.lines.clear();
        }
        s.elapsed=s.elapsed==std::numeric_limits<int>::max() ? std::numeric_limits<int>::min() : s.elapsed+1;
        if(s.state==1 && s.elapsed==s.command.enterTicks) s.nextState=2;
        else if(s.state==2 && (s.command.holdTicks==0 ? confirm : s.elapsed==s.command.holdTicks)) s.nextState=s.exitTicks>0 ? 3 : 0;
        else if(s.state==3 && s.elapsed==s.exitTicks) s.nextState=0;
    }
    if(hadActive) return false;
    slots_={};enabled_=false;return true;
}
bool FieldSentences::awaitingInput() const {
    return std::any_of(slots_.begin(),slots_.end(),[](const SentenceSlot& s){return s.state==2 && s.nextState==2 && s.command.holdTicks==0;});
}
std::vector<SentenceLine> FieldSentences::drawLines(int index) const {
    if(index<0 || index>=16) throw Unsupported("Sentence slot outside original array");
    const auto& s=slots_[std::size_t(index)];const auto& c=s.command;std::vector<SentenceLine> out;
    if(s.state==0) return out;
    if(c.mode<0 || c.mode>2 || c.alignment>2 || c.width<0 || c.height<0)
        throw Unsupported("Sentence drawing needs modes0..2 with valid clip rectangle");
    const auto count=int(s.lines.size());
    int top=c.y;
    if(c.mode==1) {
        const auto distance=std::max(c.height,(20+c.spacing)*count-c.spacing);
        if(s.state==1) top=c.y+c.height-int(c.enterTicks ? std::int64_t(s.elapsed)*distance/c.enterTicks : 0);
        else if(s.state==2) top=c.y+c.height-distance;
        else if(s.state==3) top=c.y+c.height-distance-int(s.exitTicks ? std::int64_t(s.elapsed)*c.height/s.exitTicks : 0);
    }
    for(int i=0;i<count;++i) {
        int numerator=1,denominator=1;auto from=c.foreground,to=c.foreground;
        if(c.mode==0 && s.state==1) {numerator=s.elapsed;denominator=c.enterTicks;from=c.background;}
        else if(c.mode==0 && s.state==3) {numerator=s.elapsed;denominator=s.exitTicks;to=c.background;}
        else if(c.mode==2 && s.state==1) {
            const auto progress=std::min(s.elapsed-(c.enterTicks*i)/(count ? count : 1),count ? c.enterTicks/count : 0);
            if(progress<0) continue;
            numerator=count*progress;denominator=c.enterTicks;from=c.background;to=c.foreground;
        } else if(c.mode==2 && s.state==3) {numerator=s.elapsed;denominator=s.exitTicks;from=c.foreground;to=c.background;}
        std::uint32_t color=0;
        for(auto shift:{16,8,0}) {
            const auto a=int((from>>shift)&255),b=int((to>>shift)&255);
            const auto value=a+(denominator ? (std::int64_t(numerator)*(b-a))/denominator : 0);
            color|=std::uint32_t(value&255)<<shift;
        }
        const auto y=top+i*(20+c.spacing);if(y+20<c.y) continue;if(y>=c.y+c.height) break;
        out.push_back({s.lines[std::size_t(i)],c.x+(c.alignment==0 ? c.width/2 : c.alignment==2 ? c.width : 0),y,c.alignment,color});
    }
    return out;
}
}
