// What the scripts of Final Fantasy VII's battles see and change.
//
// Their language names places by bits: from 0 the script's own bytes, from
// 2000h the battle's words, from 4000h a fighter's record. The records are
// kept here as fields with names; a script reads and writes them through a
// picture of the bytes. Read in BATTLE.X 800B13B0, 800B2A2C (the words as a
// script finds them), 800B2B5C (an order), 800B2CFC (one for another),
// 800AE764 (who answers how).
#include "fight.h"
#include <algorithm>

namespace seraph::neutral::ff7 {
namespace {
constexpr int battleFrom=0x2000,fightersFrom=0x4000,firstText=0x100;
constexpr std::size_t textsMost=0x8000;
template<class Bytes> void keep(Bytes& to,std::size_t at,int size,std::uint64_t v){for(int i=0;i<size;++i)to[at+std::size_t(i)]=std::uint8_t(v>>8*i);}
template<class Bytes> std::uint32_t get(const Bytes& from,std::size_t at,int size){std::uint32_t v=0;for(int i=0;i<size;++i)v|=std::uint32_t(from[at+std::size_t(i)])<<8*i;return v;}
struct Spot {std::size_t at;int size,bit;}; // where a place lies: the wider ones only at their own steps
Spot spotOf(int place,int width){
    if(width==0)return {std::size_t(place>>3),1,place&7};
    const int bytes=width==1?1:width==2?2:4;
    return {std::size_t(place/(8*bytes)*bytes),bytes,-1};
}
template<class Bytes> std::int64_t readAt(const Bytes& b,int place,int width){
    const auto s=spotOf(place,width);
    if(s.at+std::size_t(s.size)>b.size())return 0;
    const auto v=get(b,s.at,s.size);
    return s.bit<0?v:v>>s.bit&1;
}
template<class Bytes> void writeAt(Bytes& b,int place,int width,std::int64_t v){
    const auto s=spotOf(place,width);
    if(s.at+std::size_t(s.size)>b.size())return;
    if(s.bit>=0)b[s.at]=std::uint8_t((b[s.at]&~(1<<s.bit))|(v?1<<s.bit:0));
    else keep(b,s.at,s.size,std::uint64_t(v));
}
}

// --- A fighter's record -------------------------------------------------------------------
std::array<std::uint8_t,0x68> Fight::picture(int place) const {
    auto b=rest_[std::size_t(place)];
    const auto& f=f_[std::size_t(place)];
    keep(b,0,4,f.statuses);keep(b,4,4,f.marks);
    keep(b,8,1,std::uint64_t(f.who));keep(b,9,1,std::uint64_t(f.level));keep(b,0xB,1,std::uint64_t(f.answer));keep(b,0xC,1,std::uint64_t(f.figure));
    keep(b,0xD,1,std::uint64_t(f.strength));keep(b,0xE,1,std::uint64_t(f.magic));keep(b,0xF,1,std::uint64_t(f.evade));
    keep(b,0x10,1,std::uint64_t(f.idle));keep(b,0x11,1,std::uint64_t(f.hurt));keep(b,0x12,1,std::uint64_t(f.backDamage));keep(b,0x13,1,std::uint64_t(f.size));
    keep(b,0x14,1,std::uint64_t(f.dexterity));keep(b,0x15,1,std::uint64_t(f.luck));
    keep(b,0x18,2,f.lastOrder);keep(b,0x1A,2,f.lastBy);keep(b,0x1C,2,f.lastBlow);keep(b,0x1E,2,f.lastMagic);
    keep(b,0x20,2,std::uint64_t(f.defence));keep(b,0x22,2,std::uint64_t(f.magicDefence));keep(b,0x24,2,std::uint64_t(place<4?0:f.who));keep(b,0x26,2,f.takesIn);
    keep(b,0x28,2,std::uint64_t(f.mp));keep(b,0x2A,2,std::uint64_t(f.mpMost));keep(b,0x2C,4,std::uint64_t(f.hp));keep(b,0x30,4,std::uint64_t(f.hpMost));
    keep(b,0x4D,1,std::uint64_t(f.magicEvade));keep(b,0x4E,1,std::uint64_t(f.row));
    keep(b,0x50,2,f.hidden);keep(b,0x52,2,std::uint64_t(f.taken));keep(b,0x54,2,f.nothingFrom);
    keep(b,0x58,4,f.gil);keep(b,0x5C,4,f.experience);
    return b;
}
void Fight::changed(int place,const std::array<std::uint8_t,0x68>& before,const std::array<std::uint8_t,0x68>& now){
    auto& f=f_[std::size_t(place)];
    const auto differs=[&](std::size_t at,int size){return get(before,at,size)!=get(now,at,size);};
    const auto number=[&](std::size_t at,int size,int& to){if(differs(at,size))to=int(get(now,at,size));};
    const auto mask=[&](std::size_t at,int size,std::uint32_t& to){if(differs(at,size))to=get(now,at,size);};
    const auto large=[&](std::size_t at,long long& to){if(differs(at,4))to=std::int32_t(get(now,at,4));};
    mask(0,4,f.statuses);mask(4,4,f.marks);
    number(9,1,f.level);number(0xB,1,f.answer);number(0xC,1,f.figure);number(0xD,1,f.strength);number(0xE,1,f.magic);number(0xF,1,f.evade);
    number(0x10,1,f.idle);number(0x11,1,f.hurt);number(0x12,1,f.backDamage);number(0x13,1,f.size);number(0x14,1,f.dexterity);number(0x15,1,f.luck);
    mask(0x18,2,f.lastOrder);mask(0x1A,2,f.lastBy);mask(0x1C,2,f.lastBlow);mask(0x1E,2,f.lastMagic);
    number(0x20,2,f.defence);number(0x22,2,f.magicDefence);mask(0x26,2,f.takesIn);
    number(0x28,2,f.mp);number(0x2A,2,f.mpMost);large(0x2C,f.hp);large(0x30,f.hpMost);
    number(0x4D,1,f.magicEvade);number(0x4E,1,f.row);mask(0x54,2,f.nothingFrom);mask(0x58,4,f.gil);mask(0x5C,4,f.experience);
    rest_[std::size_t(place)]=now;
}

// --- The battle's words ----------------------------------------------------------------------
void Fight::words(int who){
    const auto& s=f_[std::size_t(who)].statuses;
    const bool turned=((who<4)+(s&status::confused?1:0)+(s&status::manipulated?1:0))&1;
    std::uint32_t members=0,beasts=0;
    for(int i=0;i<placesAll;++i)if(f_[std::size_t(i)].who>=0)(i<4?members:beasts)|=bit(i);
    const auto ours=thereNow_&members&~deadNow_,oursDown=thereNow_&members&deadNow_,theirs=thereNow_&beasts&~deadNow_,theirsDown=thereNow_&beasts&deadNow_;
    chosen_=(turned?theirs:ours)&~petrified_;
    keep(words_,0x00,1,std::uint64_t(lastCommand_));keep(words_,0x01,1,std::uint64_t(lastWhat_));
    keep(words_,0x04,1,std::uint64_t(meeting_.kind));keep(words_,0x07,1,std::uint64_t(form_));
    keep(words_,0x0A,2,present_);keep(words_,0x0C,2,bit(who));keep(words_,0x0E,2,chosen_);
    keep(words_,0x10,2,turned?ours:theirs);keep(words_,0x12,2,turned?oursDown:theirsDown);
    keep(words_,0x14,2,chosen_);keep(words_,0x16,2,turned?theirsDown:oursDown);
    keep(words_,0x18,2,members);keep(words_,0x1A,2,beasts);keep(words_,0x1C,2,aimable_&present_);
    keep(words_,0x22,2,std::uint64_t(ended_));keep(words_,0x24,2,lastElements_);keep(words_,0x28,2,std::uint64_t(battle_));
    keep(words_,0x2A,2,std::uint64_t(lastAttack_));keep(words_,0x2C,2,std::uint64_t(flags_));keep(words_,0x2E,2,lastSpecial_);
    keep(words_,0x38,4,gil_);
}
// The words that are the battle's own numbers and not a copy for a script. The battle's scripts are run with the other words as the last fighter's left them.
void Fight::wordsThatLive(){
    keep(words_,0x07,1,std::uint64_t(form_));keep(words_,0x0A,2,present_);keep(words_,0x22,2,std::uint64_t(ended_));
    keep(words_,0x2C,2,std::uint64_t(flags_));keep(words_,0x38,4,gil_);
}
void Fight::heard(){
    form_=words_[7];
    present_=get(words_,0x0A,2);chosen_=get(words_,0x0E,2);
    ended_=int(get(words_,0x22,2));flags_=int(get(words_,0x2C,2));
    gil_=get(words_,0x38,4);
}
std::int64_t Fight::read(int who,int place,int width) const {
    if(who<0||who>=placesAll)return 0;
    if(place<battleFrom)return readAt(own_[std::size_t(who)],place,width);
    if(place<fightersFrom)return readAt(words_,place-battleFrom,width);
    return readAt(picture(who),place-fightersFrom,width);
}
void Fight::write(int who,int place,int width,std::int64_t v){
    if(who<0||who>=placesAll)return;
    if(place<battleFrom)writeAt(own_[std::size_t(who)],place,width,v);
    else if(place<fightersFrom){writeAt(words_,place-battleFrom,width,v);heard();}
    else{
        const auto before=picture(who);
        auto now=before;
        writeAt(now,place-fightersFrom,width,v);
        changed(who,before,now);
    }
}

// --- What a script does --------------------------------------------------------------------------
void Fight::order(int,int command,int what){
    int who=0; // whom the battle's word names, which a script may have changed
    for(auto m=get(words_,0x0C,2);m>1;m>>=1)++who;
    if(who>=placesAll)return;
    if(command==3)what-=0x38;
    else if(command==0xD)what-=0x48;
    f_[std::size_t(who)].lastOrder=chosen_;
    put(Waiting{scriptRow_,who,command,what&0xFFFF,chosen_,false,{}});
}
int Fight::costs(int attack) const {const auto* d=deal(attack);return d?d->mp:0;}
void Fight::stands(int newcomer,int old){
    auto& to=f_[std::size_t(newcomer)];
    auto& from=f_[std::size_t(old)];
    from.standsFor=newcomer;from.keepsOut|=status::dead;
    to.hp=from.hp;to.mp=from.mp;to.statuses=from.statuses;to.before=from.before; // nothing new comes to him
    to.wear=from.wear;to.lifted=from.lifted;to.mirror=from.mirror;
    to.robbed=from.robbed;to.counters=from.counters;to.changed=from.changed;to.emptied=from.emptied;
    quicken(newcomer);drifts(newcomer);
}
void Fight::answers(std::uint32_t who,std::uint32_t elements){
    std::uint32_t found=0;
    for(int i=0;i<placesAll;++i){
        auto& f=f_[std::size_t(i)];
        f.answer=3;
        if(!(who>>i&1))continue;
        const auto all=answersOf(i,elements,0,false,false);
        for(int k=0;k<8;++k)if(all[std::size_t(k)]){if(k!=3){f.answer=k;found|=bit(i);}break;}
    }
    chosen_=found;keep(words_,0x0E,2,found);
}
void Fight::shared(bool store,int place){
    if(place<0||place>255)return;
    if(shared_.size()<=std::size_t(place))shared_.resize(std::size_t(place)+1,0);
    if(store)shared_[std::size_t(place)]=words_[2];
    else words_[2]=shared_[std::size_t(place)];
}
void Fight::say(int who,const std::vector<std::uint8_t>& said,const std::vector<std::int64_t>&){
    if(texts_.size()>=textsMost)return;
    texts_.push_back(textOf(said));
    f_[std::size_t(who)].lastOrder=chosen_;
    put(Waiting{scriptRow_,who,33,firstText+int(texts_.size())-1,chosen_,false,{}}); // it waits its turn like a deed
}
// The game's own row of letters, as far as its battles use it.
std::string Fight::textOf(const std::vector<std::uint8_t>& said) const {
    std::string out;
    for(std::size_t i=0;i<said.size();++i){
        const int c=said[i];
        if(c<0x5F)out+=char(c+0x20);
        else if(c==0xA9)out+="...";
        else if(c==0xB2||c==0xB3)out+='"';
        else if(c==0xB4||c==0xB5)out+='\'';
        else if(c==0xE0)out+="          ";
        else if(c==0xE1)out+="    ";
        else if(c==0xE2)out+=", ";
        else if(c==0xE3)out+=".\"";
        else if(c==0xE4)out+="...\"";
        else if(c==0xE7||c==0xE8)out+=' ';
        else if(c>=0xEA&&c<=0xF1)i+=2; // a name or a number that stands elsewhere
    }
    while(!out.empty()&&out.back()==' ')out.pop_back();
    return out;
}
Fight::State Fight::state() const {
    State out;
    for(int i=0;i<placesAll;++i){
        const auto& f=f_[std::size_t(i)];
        if(f.who<0)continue;
        auto& to=out.fighters[std::size_t(i)];
        to={(long long)f.statuses,(long long)(f.marks&0x7FFF),f.hp,f.hpMost,f.mp,f.mpMost,f.gauge,f.step,f.drift&0xFFFF,f.beat,f.strength,f.magic,f.evade,f.dexterity,f.luck,f.defence,f.magicDefence,f.magicEvade,
            (long long)f.keepsOut,(long long)f.hidden,f.taken,(long long)f.lastOrder,(long long)f.lastBy,(long long)f.lastBlow,(long long)f.lastMagic};
        for(std::size_t k=0;k<12;++k)to.push_back(f.wear[k]);
        for(std::size_t k=0;k<6;++k)to.push_back(f.lifted[k]);
    }
    for(int row=0;row<8;++row)for(const auto& w:orders_)if(w.row==row)out.waiting.push_back({w.row,w.who&0xFF,w.command<0?0xFF:w.command|(w.again?0x40:0),w.command==33&&w.what>=firstText?firstText:w.what&0xFFFF,(long long)w.at});
    out.rest={ended_,(long long)gil_,(long long)aimable_,(long long)thereNow_,(long long)deadNow_,(long long)front_};
    for(int i=0;i<partySize;++i)out.rest.push_back(people_[std::size_t(i)].limits.gauge);
    for(const auto& m:party_)out.rest.push_back(m.beaten);
    for(const auto& m:party_)out.rest.push_back(m.limitUses);
    for(const auto& m:party_)out.rest.push_back(m.controls);
    for(const int n:dice_.where())out.rest.push_back(n);
    return out;
}
void Fight::message(int what){
    if(what<firstText||std::size_t(what-firstText)>=texts_.size())return;
    Happening h;h.kind=Happening::Kind::words;h.who=d_.who;h.text=texts_[std::size_t(what-firstText)];
    if(!h.text.empty())tell(h);
}
void Fight::standsThere(){
    const auto now=thereNow_&beastSide;
    for(int i=firstBeast;i<placesAll;++i)if((now^told_)&bit(i)){
        if(!(now&bit(i))&&f_[std::size_t(i)].statuses&status::dead)continue; // that was told: it fell
        Happening h;h.kind=now&bit(i)?Happening::Kind::joins:Happening::Kind::leaves;h.whom=i;tell(h);
    }
    told_=now;
}
}
