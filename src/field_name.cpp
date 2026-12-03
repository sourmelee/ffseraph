#include "field_name.h"
#include <cctype>
#include <limits>
namespace seraph {
namespace {int increment(int v){const auto u=std::uint32_t(v)+1U;return u<=0x7fffffffU?int(u):int(std::int64_t(u)-0x100000000LL);}}
namespace {
std::size_t tagEnd(const std::string& text,std::size_t start,bool allowNestedTail) {
    unsigned depth=1;
    for(auto i=start;i<text.size();++i) {
        if(text[i]=='<') ++depth;
        else if(text[i]=='>' && --depth==0) return i;
    }
    // StrGetTagEnd returns the end of the line. StrParseWords can still
    // expand a closed inner tag and discard the missing outer tag's suffix.
    if(allowNestedTail && text.find('<',start)!=std::string::npos)return text.size();
    throw Unsupported("Member-name text has an unterminated tag");
}
int nameIndex(const std::string& text) {
    std::size_t at=3;while(at<text.size() && std::isspace(static_cast<unsigned char>(text[at]))) ++at;
    bool negative=false;if(at<text.size() && (text[at]=='+' || text[at]=='-')) negative=text[at++]=='-';
    std::int64_t index=0;
    while(at<text.size() && text[at]>='0' && text[at]<='9') {
        index=index*10+text[at++]-'0';
        if(index>std::int64_t(INT32_MAX)+int(negative)) throw Unsupported("Member-name index exceeds original signed32 range");
    }
    return int(negative?-index:index); // Original ATOI: empty/partial suffix is allowed.
}
int regularIndex(const std::string& word) {
    std::uint32_t value=0;
    for(std::size_t i=3;i<word.size()&&word[i]>='0'&&word[i]<='9';++i)
        value=value*10+unsigned(word[i]-'0');
    return value<=0x7fffffffU?int(value):int(std::int64_t(value)-0x100000000LL);
}
std::string nameWord(const std::string& text,std::size_t start,const FieldNames& names,
    const FieldSystemTextReferences* refs,const FieldTemporaryText& temporary,const FieldItemNameText& item,
    const BattleVariableText* battleVariable,const BattleResultTextReferences* result) {
    const auto end=tagEnd(text,start,result!=nullptr),nested=text.find('<',start);
    // StrParseWords keeps the prefix and first nested result, discarding any
    // suffix before the outer close. Returned names are not recursively parsed.
    const auto word=nested<end ? text.substr(start,nested-start)+nameWord(text,nested+1,names,refs,temporary,item,battleVariable,result) : text.substr(start,end-start);
    constexpr std::array<const char*,12> types={"tmp","cha","par","ite","job","abc","abp","mag","blv","bsv","usv","usm"};
    int type=-1;for(unsigned i=0;i<types.size();++i) if(word.find(types[i])!=std::string::npos) {type=int(i);break;}
    if(type==8&&battleVariable)return std::to_string((*battleVariable)(regularIndex(word)));
    if(result&&type==9&&result->scriptValue)return std::to_string(result->scriptValue(regularIndex(word)));
    if(result&&type==3&&result->item)return result->item(regularIndex(word));
    if(type==0&&temporary)return std::to_string(temporary(regularIndex(word)));
    if(type==-1&&(refs||battleVariable))return {}; // StrParseRegular resolves an unknown token to empty.
    if(type==3&&item)return item(regularIndex(word));
    if(type==3&&refs)return refs->item(regularIndex(word));
    if(type!=1) throw Unsupported("Text needs original regular-name provider: "+word);
    const auto index=refs?regularIndex(word):nameIndex(word);
    if(index<0 || std::size_t(index)>=names.members.size()) throw Unsupported("Member-name text index outside owned status records");
    return names.members[std::size_t(index)];
}
std::string parseText(const std::string& text,const FieldNames& names,const FieldSystemTextReferences* refs,
    const FieldTemporaryText& temporary={},const FieldItemNameText& item={},
    const BattleVariableText* battleVariable=nullptr,const BattleResultTextReferences* battleResult=nullptr) {
    if(text.find('\0')!=std::string::npos) throw Unsupported("Embedded NUL in member-name text");
    std::string result;std::size_t at=0;
    while(at<text.size()) {
        const auto begin=text.find('<',at);
        if(begin==std::string::npos) {result.append(text,at,std::string::npos);break;}
        result.append(text,at,begin-at);result+=nameWord(text,begin+1,names,refs,temporary,item,battleVariable,battleResult);at=tagEnd(text,begin+1,battleResult!=nullptr)+1;
    }
    return result;
}
}
std::string fieldNameText(const std::string& text,const FieldNames& names,const FieldTemporaryText& temporary,
    const FieldItemNameText& item) {
    return parseText(text,names,nullptr,temporary,item);
}
std::string fieldSystemText(const std::string& text,const FieldNames& names,const FieldSystemTextReferences& refs) {
    return parseText(text,names,&refs,refs.temporary);
}
std::string fieldBattleText(const std::string& text,const FieldNames& names,const BattleVariableText& battleVariable,
    const BattleResultTextReferences& result) {
    return parseText(text,names,nullptr,{},{},&battleVariable,result.scriptValue||result.item?&result:nullptr);
}
std::vector<std::string> fieldMemberNames(const Bytes& b,int language) {
    if(language<0 || language>=6) throw Unsupported("Member name language outside original six slots");
    std::size_t at=b.le32(0x14);const auto end=b.le32(0x18);if(at>=end || end>b.data.size()) throw Unsupported("Member names section bounds");
    const auto count=b.sbe16(at);at+=2;if(count<0) throw Unsupported("Negative member name record count");std::vector<std::string> names;
    for(int i=0;i<count;++i) for(int lang=0;lang<6;++lang) {
        const auto n=b.sbe16(at);at+=2;if(n<0 || at+std::size_t(n)+1>end) throw Unsupported("Member name record bounds");
        if(b.u8(at+n)!=0) throw Unsupported("Member name lacks original NUL terminator");
        if(lang==language) {std::string text(b.data.begin()+at,b.data.begin()+at+n);if(text.find('\0')!=std::string::npos || text.size()>=48) throw Unsupported("Member name outside status buffer");names.push_back(std::move(text));}
        at+=std::size_t(n)+1;
    }
    return names;
}
void FieldNameInput::set(int title,int name,int target,int flags,FieldNames& names,const std::function<std::string(int,const FieldNames&)>& parse) {
    if(!parse || target<0 || std::size_t(target)>=names.defaults.size() || names.members.size()!=names.defaults.size()) throw Unsupported("Name entry requires original text and member-name owners");
    FieldNameInput next=*this;next.caption=parse(title,names);next.text=parse(name,names);
    auto updated=names;updated.members[std::size_t(target)]=updated.defaults[std::size_t(target)];next.backup=parse(name,updated);
    if(next.text.size()>=37 || next.backup.find('\0')!=std::string::npos || next.text.find('\0')!=std::string::npos) throw Unsupported("Name input string outside original buffer");
    next.member=target;next.option=flags;next.prepared=true;names=std::move(updated);*this=std::move(next);
    if(names.memberChanged) names.memberChanged(target,names.members.at(std::size_t(target)));
}
void FieldNameInput::open() {
    if(!prepared || active) throw Unsupported("Name menu initialization requires prepared unowned input");
    active=true;stage=elapsed=frames=inputMode=0;
}
bool FieldNameInput::action(FieldNameAction button,FieldNames& names,const std::function<void(int)>& sound) {
    if(inputMode==1) throw Unsupported("Native name entry awaits its platform text-control result");
    if(inputMode!=0 || button==FieldNameAction::none) return false;
    if(!sound || member<0 || std::size_t(member)>=names.members.size()) throw Unsupported("Name input requires member/sound owners");
    if(button==FieldNameAction::restore) {if(backup.size()>=37) throw Unsupported("Name backup outside original buffer");sound(1);text=backup;return false;}
    if(text.empty()) {sound(3);return false;}
    if(text.size()>=48) throw Unsupported("Accepted name outside member buffer");sound(2);names.members[std::size_t(member)]=text;
    if(names.memberChanged) names.memberChanged(member,text);return true;
}
void FieldNameInput::edit(const std::string& value) {
    if(!active || stage!=1) throw Unsupported("Name text input outside active menu");
    for(unsigned char ch:value) if(ch<32 || ch>=127) throw Unsupported("Name text requires a non-ASCII platform character contract");
    // Original text-control result longer than six characters retains old text.
    if(value.size()<7) text=value;
}
bool FieldNameInput::tick(FieldNameAction button,FieldNames& names,const std::function<void(int)>& sound) {
    if(!active) throw Unsupported("Name menu tick without ownership");bool done=false;
    if(stage==2) done=elapsed>4;
    else if(stage==1) {if(action(button,names,sound)) {stage=2;elapsed=0;}}
    else if(stage==0 && elapsed>4) {stage=1;elapsed=increment(elapsed);}
    frames=increment(frames);elapsed=increment(elapsed);if(done) active=false;return done;
}
}
