#include "rules.h"
#include <algorithm>

namespace seraph::neutral::ffduse {
namespace {
std::int32_t s32(std::int64_t v){return std::int32_t(std::uint32_t(std::uint64_t(v)));}
bool alive(const Body& b){return !(b.states&(down|stone));}
// A value above 99 counts by half.
int counted(int v){return v<=99?v:100+(v-100)/2;}
int below(const Dice& dice,int n){return n?int((dice()&0x7FFFFFFFU)%std::uint32_t(n)):0;}
void addHp(Body& b,int n){b.hp=std::min(std::max(s32(std::int64_t(b.hp)+n),0),b.hpMost);}
void addMp(Body& b,int n){b.mp=std::min(std::max(s32(std::int64_t(b.mp)+n),0),b.mpMost);}
}
void pay(Body& b,int cost){addMp(b,-cost);}
bool cast(const Spell& spell,std::vector<Body>& party,std::size_t caster,std::size_t target,bool all,const Dice& dice){
    bool done=false;
    const auto each=[&](const auto& what){for(std::size_t i=0;i<party.size();++i)if((all||i==target)&&party[i].here)what(party[i]);};
    if((spell.fills==1||spell.fills==2)&&spell.way==2){
        const auto by=party.at(caster); // as they were before the first of the targets
        std::int32_t much=0;
        bool spread=false;
        if(spell.formula==6)much=s32(std::int64_t(spell.factor)*spell.power);
        else{
            const int of=spell.formula==2?2*counted(by.mind):spell.formula==1?2*counted(by.intellect):2;
            const auto strong=s32(std::int64_t(std::max(spell.factor,1))*spell.power);
            much=s32(std::int64_t(strong)*(s32((std::int64_t(by.level)+of)*256)/9+256))>>8;
            spread=!(spell.flags&steady);
            if(all){
                int wounded=0;
                each([&](const Body& b){if(alive(b)&&b.hp!=b.hpMost)++wounded;});
                if(wounded>1)much=s32(std::int64_t(much)*500)/1000;
            }
        }
        for(std::size_t i=0;i<party.size();++i){
            auto& b=party[i];
            if((!all&&i!=target)||!b.here||!alive(b))continue;
            const auto& of=spell.basis==2?b:party.at(caster);
            int now=much;
            switch(spell.formula){
            case 3:now=s32(std::int64_t(of.hpMost)*spell.power)/100;break;
            case 4:now=s32(std::int64_t(of.hp)*spell.power)/100;break;
            case 5:now=s32(std::int64_t(of.hpMost-of.hp)*spell.power)/100;break;
            case 7:now=below(dice,std::max(spell.power,0))+spell.factor;break;
            default:break;
            }
            if(spread)now=s32(std::int64_t(below(dice,std::max(2,s32(std::int64_t(much)*3)/100)))+now); // also for who is full
            if(spell.fills==2){if(b.mp!=b.mpMost){addMp(b,now);done=true;}}
            else if(b.hp!=b.hpMost){addHp(b,now);done=true;}
        }
    }
    const auto mask=std::uint32_t(std::int32_t(std::int16_t(std::uint16_t(spell.mask))));
    if(spell.states==1){
        const auto turns=mask&(mini|toad); // on, or off again
        each([&](Body& b){
            if(!alive(b))return;
            const auto then=(b.states^turns)|(mask&~std::uint32_t(mini|toad));
            if(then!=b.states)done=true;
            b.states=then;
        });
    }else if(spell.states==2)each([&](Body& b){
        if(b.states&down){
            if(!(mask&down))return;
            const int part=b.hpMost/16;
            addHp(b,std::max(below(dice,std::max(0,part))+part,1));
        }else if((b.states&stone)&&!(mask&stone))return;
        const auto keeps=std::uint32_t(std::int32_t(std::int16_t(std::uint16_t(~std::uint32_t(spell.mask)))));
        if((b.states&keeps)!=b.states)done=true;
        b.states&=keeps;
    });
    each([&](Body& b){
        if(!alive(b))return;
        const bool hurt=b.hp!=b.hpMost,spent=b.mp!=b.mpMost;
        if(spell.special==3&&(hurt||spent)){addHp(b,9999);addMp(b,999);done=true;}
        else if(spell.special==2&&spent){addMp(b,999);done=true;}
        else if(spell.special==1&&hurt){addHp(b,9999);done=true;}
    });
    return done;
}
bool muted(const Spell& spell,std::uint32_t states){
    return (states&(down|stone|silenced))||((states&toad)&&!(spell.states==1&&(spell.mask&toad)));
}
bool able(const Spell& spell,const Body& by){return (spell.marks&fromMenu)&&spell.cost<=by.mp&&!muted(spell,by.states);}

bool worn(const Item& i){return i.kind>=1&&i.kind<=23&&i.kind!=15;}
bool chosen(const Item& i,bool savePoint,bool barred){
    if((i.marks&atSavePoint)&&savePoint)return true;
    if((i.marks&2)&&barred)return false;
    return (i.marks&inField)||worn(i);
}
std::optional<int> raises(const Item& i,const Body& b,int already){
    const int most=i.use==moreMp?999:9999;
    if((b.states&(down|stone))||(i.use==moreMp?b.mpMost:b.hpMost)>=most)return {};
    return std::clamp(already+i.much,0,most)-already;
}
}
