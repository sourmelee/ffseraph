#include "field_help.h"
#include <algorithm>
namespace seraph {
namespace {
int add(int a,int b) {const auto u=std::uint32_t(a)+std::uint32_t(b);return u<=INT32_MAX?int(u):int(std::int64_t(u)-0x100000000LL);}
}
int FieldHelpCatalog::pageCount(int column) const {return int((columns.at(column).lines.size()+16)/17);}
FieldHelpCatalog fieldHelpCatalog(const Bytes& b,int language) {
    if(language<0 || language>=6) throw Unsupported("Help language outside original six slots");
    std::size_t at=b.le32(0xc);const auto end=b.le32(0x10);std::vector<std::string> messages;
    const auto require=[&](std::size_t n){if(at>end || n>end-at || end>b.data.size()) throw Unsupported("Help message section bounds");};
    require(2);const auto count=b.sbe16(at);at+=2;if(count<0) throw Unsupported("Negative help message count");
    for(int i=0;i<count;++i) for(int lang=0;lang<6;++lang) {
        require(2);const auto n=b.sbe16(at);at+=2;if(n<0) throw Unsupported("Negative help message length");require(std::size_t(n)+1);
        if(b.u8(at+n)) throw Unsupported("Help message lacks original NUL terminator");
        if(lang==language) {std::string text(b.data.begin()+at,b.data.begin()+at+n);if(text.find('\0')!=std::string::npos) throw Unsupported("Embedded NUL in help message");messages.push_back(std::move(text));}
        at+=std::size_t(n)+1;
    }
    at=b.le32(0x38);const auto rangesEnd=b.le32(0x3c);b.require(at,2);const auto columns=b.sbe16(at);at+=2;
    if(columns<0 || rangesEnd>b.data.size() || at>rangesEnd || std::size_t(columns)*4>rangesEnd-at) throw Unsupported("Help column ranges outside section");
    FieldHelpCatalog result;
    for(int i=0;i<columns;++i,at+=4) {
        const auto first=b.sbe16(at),last=b.sbe16(at+2);
        if(first<0 || last<first || std::size_t(last)>=messages.size()) throw Unsupported("Help column outside localized message owner");
        int trimmed=last;while(trimmed>=first && messages[trimmed].empty()) --trimmed;
        FieldHelpColumn column;column.title=messages[first];
        // Original stores title + non-trailing body + one empty sentinel. Its
        // GetHelpTotalLineCount includes that sentinel in the displayed body.
        for(int line=first+1;line<=trimmed;++line) column.lines.push_back(messages[line]);
        if(trimmed>=first) column.lines.emplace_back();
        result.columns.push_back(std::move(column));
    }
    return result;
}
void FieldHelpInput::resetWidget() {
    ++widgetResets;
    if(current==2) {columnScroll=scroll;scroll=0;}
    else if(current==1) scroll=columnScroll;
}
void FieldHelpInput::set(int col,int pg,bool fromTop,const FieldHelpCatalog& catalog) {
    if(active) throw Unsupported("Help dialog already owns the menu");
    const int target=fromTop?0:col;
    if(catalog.columns.empty() || target<0 || std::size_t(target)>=catalog.columns.size() ||
        (!fromTop && (pg<0 || pg>=catalog.pageCount(col)))) throw Unsupported("Help dialog column/page outside owned catalog");
    current=fromTop?1:2;next=current;column=target;page=fromTop?0:pg;returnMode=-1;topStart=fromTop?1:0;top=std::max(0,add(target,-6));
    resetWidget();prepared=true;
}
void FieldHelpInput::open() {
    if(!prepared || active) throw Unsupported("Help menu requires prepared unowned dialog");
    stage=elapsed=frames=scroll=columnScroll=0;active=true;resetWidget();
}
bool FieldHelpInput::action(const FieldHelpKeys& k,const FieldHelpCatalog& catalog,const std::function<void(int)>& sound) {
    if(!sound) throw Unsupported("Help menu requires sound reservation ownership");
    soft={0,1};
    if(current!=next) {current=next;page=0;resetWidget();}
    if(current==2) {
        bool leave=false;
        if(k.repeat&0x150070U) {
            const int delta=(k.repeat&0x10010U)?-1:1,n=catalog.pageCount(column);
            if((k.repeat&0x100020U) && add(page,delta)==n) leave=true;
            else if(n>1) {page=add(add(n,delta),page)%n;sound(1);}
        } else leave=(k.trigger&0x400000U) || k.widget==0x186;
        if(leave) {sound(1);next=topStart&1;return !(topStart&1);}
        return false;
    }
    if(current==1) {
        if((k.trigger&0x100020U) || k.widget==add(column,20000)) {
            if(column==14) throw Unsupported("Help privacy policy requires an external-link provider");
            next=2;sound(1);return false;
        }
        if(k.repeat&0xa0104U) {const int n=int(catalog.columns.size()),delta=(k.repeat&0x20004U)?-1:1;column=n?add(add(n,delta),column)%n:0;sound(1);}
        else if((k.trigger&0x400000U) || k.widget==0x186) {
            if(returnMode!=-1) throw Unsupported("Help return requires its original parent menu owner");
            sound(1);next=0;return true;
        } else if(k.hover>=20000) {
            const int col=k.hover-20000;if(std::size_t(col)>=catalog.columns.size()) throw Unsupported("Help widget outside column owner");column=col;
        }
        return false;
    }
    if(current==0) throw Unsupported("Help start requires its parent config menu owner");
    return true;
}
bool FieldHelpInput::tick(const FieldHelpKeys& keys,const FieldHelpCatalog& catalog,const std::function<void(int)>& sound) {
    if(!active) throw Unsupported("Help menu tick without ownership");bool done=false;
    if(stage==2) done=elapsed>4;
    else if(stage==1) {if(action(keys,catalog,sound)) {stage=2;elapsed=0;}}
    else if(stage==0 && elapsed>4) {stage=1;elapsed=add(elapsed,1);}
    frames=add(frames,1);elapsed=add(elapsed,1);if(done) active=false;return done;
}
void FieldHelpInput::scrollBy(int pixels,const FieldHelpCatalog& catalog) {
    const int rows=current==2?int(catalog.columns.at(column).lines.size()):int(catalog.columns.size());
    const int height=current==2?24:44;
    scroll=int(std::clamp(std::int64_t(scroll)+pixels,std::int64_t(0),std::int64_t(std::max(0,rows*height-308))));
}
}
