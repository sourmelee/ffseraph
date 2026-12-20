#include "field_message.h"
#include "field_runtime.h"
#include <algorithm>
namespace seraph {
namespace {
int wrap(std::int64_t n) {auto u=std::uint32_t(n);return u<=0x7fffffffU?int(u):int(std::int64_t(u)-0x100000000LL);}
}
void FieldMessage::set(std::vector<std::string> text,std::string name,int close,int typing,
    std::uint32_t align,int fl,bool defaults,bool append,int showName,const Bytes& c) {
    const int n=c.u8(0x70);
    if(text.size()>0x7fffffffU-unsigned(n)) throw Unsupported("Message line count outside original signed range");
    FieldMessage out;
    if(append) {
        // SetMessage retains the old current page, padded to a whole page, and
        // enters the existing page turn before revealing the appended text.
        const auto first=std::size_t(std::max<int>(0,words[page]))*unsigned(n);
        out.lines.resize(n);
        for(int i=0;i<n&&first+unsigned(i)<lines.size();++i)out.lines[i]=lines[first+unsigned(i)];
        out.lines.reserve(n+text.size());
        // The original shifts parser pointers forward in ascending order.
        // A new message longer than one page repeats the first page's lines.
        for(std::size_t i=0;i<text.size();++i)out.lines.push_back(text[n?i%unsigned(n):i]);
        out.words[mode]=2;out.words[shown]=n;
    }else{
        out.lines=std::move(text);
        // InitMessageInfo clears style before this check. A custom style is assigned afterwards.
        out.words[mode]=c.u8(0x6e)==0?3:1;
        if(out.words[mode]==3) out.words[shown]=std::min(n,int(out.lines.size()));
    }
    out.speaker=std::move(name);out.alignment=align;out.nameShown=showName;
    out.words[next]=out.words[mode];out.words[style]=defaults?c.u8(0x6e):typing;
    out.words[flags]=fl;out.words[automatic]=close;out.words[count]=int(out.lines.size());*this=std::move(out);
}
void FieldMessage::advance(const Bytes& c,FieldMessageInput& input,std::vector<FieldTrigger>& queue) {
    auto& w=words;const int c6c=c.u8(0x6c),c6d=c.u8(0x6d),c6e=c.u8(0x6e),n=c.u8(0x70);
    auto flag=[&](int b){return (w[flags]&b)!=0;};
    auto end=[&]{return wrap(std::int64_t(n)+std::int64_t(n)*w[page]);};
    if(w[next]!=w[mode]) {
        if(w[mode]==2) {
            w[shown]=0;w[page]=wrap(std::int64_t(w[page])+1);
            if(w[style]==c6e) {w[shown]=std::min(n,wrap(std::int64_t(w[count])-std::int64_t(w[page])*n));w[chars]=0;}
        }
        w[mode]=w[next];w[timer]=0;
        if(w[mode]==4 || w[mode]==0) {if(queue.size()<32) queue.push_back({9,0});if(w[mode]==0) w[flags]&=~8;}
    }
    if(w[mode]==0) return;
    w[timer]=wrap(std::int64_t(w[timer])+1);
    if(w[mode]==2) {if(std::uint32_t(w[timer])==unsigned(c6d)) w[next]=w[style]==c6e?3:1;return;}
    if(w[mode]==5) {w[automatic]=wrap(std::int64_t(w[automatic])-1);if(w[automatic]==0) w[next]=flag(2)?0:4;return;}
    if(w[mode]==3) {
        if(flag(8) && end()>=w[count]) {w[next]=4;return;}
        bool go=false;
        if(w[timer]<c6c) {if(!flag(1)) return;}
        else {go=input.key || (input.released && input.tapped) || !flag(4);if(!flag(1) && !go) return;}
        if(!go && end()>=w[count]) return;
        w[next]=end()<w[count]?2:w[automatic]!=0?5:flag(2)?0:4;
        input.tapped=0;input.keys|=0x800000;return;
    }
    if(w[mode]!=1) return;
    w[shown]=std::min(n,wrap(std::int64_t(w[count])-std::int64_t(w[page])*n));
    const int index=std::max(wrap(std::min<int>(wrap(std::int64_t(w[shown])+std::int64_t(w[page])*n),w[count])-1LL),0);
    if(std::size_t(index)>=lines.size()) throw Unsupported("Message typing has no original line owner");
    const auto nul=lines[std::size_t(index)].find('\0');const auto length=int(nul==std::string::npos?lines[std::size_t(index)].size():nul);
    const auto type=[&](int timer){
        switch(w[style]) {
        case 1:w[chars]=length;break;
        case 2:w[chars]=std::min(wrap(std::int64_t(w[chars])+2),length);break;
        case 3:w[chars]=wrap(std::int64_t(w[chars])+1);break;
        case 4:if(timer>=1 && !(timer&1)) w[chars]=wrap(std::int64_t(w[chars])+1);break;
        default:break;
        }
    };
    type(w[timer]);
    // Opt-in assist; original play keeps typingAssist 0.
    if(typingAssist==1 && w[chars]!=length){type(w[timer]+1);if(w[chars]>length)w[chars]=length;}
    if(typingAssist==2) w[chars]=length;
    if(input.key || input.pressed || w[style]==c6e) w[chars]=length;
    if(w[chars]!=length) return;
    w[shown]=wrap(std::int64_t(w[shown])+1);
    if(w[shown]==n || wrap(std::int64_t(w[shown])+std::int64_t(w[page])*n)>=w[count]) w[next]=3;
    w[chars]=0;
}
void FieldYesNo::open(std::vector<std::string> text,int defaultRow,bool cancel,int position,const SentenceMeasure& measure,bool isMultiple) {
    if(text.size()<2 || defaultRow<0 || std::size_t(defaultRow)>=text.size())
        throw Unsupported("Choice cursor outside original option rows");
    int width=80;
    for(const auto& label:text)width=std::max(width,measure(label)+60);
    const int height=std::min(4+48*int(text.size()),288);
    labels=std::move(text);rect={std::max(8,600-width),position==0?92:292-height,width+4,height};
    cursor=defaultRow;allowCancel=cancel;result=-1;first=0;multiple=isMultiple;active=true;
}
bool FieldYesNo::advance(std::uint32_t pressed,bool confirm,FieldMessage& message,std::vector<FieldTrigger>& queue) {
    if(!active)return false;
    const int count=int(labels.size());
    const int step=int(bool(pressed&0x80000U))-int(bool(pressed&0x20000U));
    if(step){
        cursor=(cursor+step+count)%count;
        first=std::clamp(first,cursor-visibleRows()+1,cursor);
    }
    if(pressed&0x400000U) {
        if(!allowCancel)return false;
        result=count;
    }else if(confirm||(pressed&0x100000U))result=cursor;
    else return false;
    if(queue.size()<32)queue.push_back({7,result});
    message.setNextMode(0);active=false;return true;
}
}
