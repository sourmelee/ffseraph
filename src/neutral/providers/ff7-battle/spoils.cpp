// What is left of a battle of Final Fantasy VII, and what it brings. Read in
// BATRES.X 801B0000 (the sums, a thing from each), 801B09C0 (HP, MP, limit
// and mood), 801B0EF8 (experience), 801B0D14 (half of it for the others) and
// 801B17CC (limit breaks), and in 8001726C (AP).
#include "fight.h"
#include <algorithm>

namespace seraph::neutral::ff7 {
namespace {
constexpr std::uint32_t outOfIt=status::dead|status::petrified,moods=status::sad|status::furious;
constexpr int masters=0x10,noSpoils=0x20,wholeShare=16,shareMost=32;
std::uint32_t scaleReward(std::uint32_t base,int rate){
    if(rate==1)return base;
    if(rate<=0)return 0;
    return std::uint32_t(std::min<std::uint64_t>(0xFFFFFFFFu,std::uint64_t(base)*std::uint64_t(rate)));
}
}
Spoils Fight::settle(Game& game){
    Spoils out;
    if(end_==End::no||settled_)return out;
    settled_=true;
    for(int i=0;i<placesAll;++i)if(f_[std::size_t(i)].who>=0)script(i,6,6); // some have a last word
    const auto next=[&]{return dice_.next()&7;}; // here the low bits of a throw count
    const auto here=[&](int place)->Character&{return game.characters.at(std::size_t(game.party.at(std::size_t(seat_[std::size_t(place)]))));};
    for(const auto& l:later_)if(l.what==Later::pocket)pocket_.push_back(l.place);
    pocket_.insert(pocket_.begin(),arrives_.begin(),arrives_.end());
    for(const int thing:pocket_)give(thing);
    later_.clear();pocket_.clear();arrives_.clear();
    game.bag=bag_;game.gil=gil_;game.shared=shared_;
    if(end_==End::escaped)++game.fled;
    const bool won=end_==End::won&&!(flags_&noSpoils);
    if(won){
        for(int i=firstBeast;i<placesAll;++i){
            const auto& f=f_[std::size_t(i)];
            if(f.who<0||!(f.statuses&outOfIt)||untouchable_&bit(i))continue;
            const auto& b=beast(i);
            out.experience+=f.experience;out.gil+=f.gil;out.points+=std::uint32_t(b.points);
            if(!f.robbed&&!f.emptied)if(const int thing=spoilOf(b,0,false,256);thing>=0)out.items.push_back(thing);
        }
        int share=wholeShare;
        for(int i=0;i<partySize;++i)if(seat_[std::size_t(i)]>=0)if(const auto& all=party_[std::size_t(i)].worth.abilities.party;!all.empty())share+=all[0];
        out.gil=std::uint32_t(std::uint64_t(out.gil)*std::uint64_t(std::min(shareMost,share&255))>>4);
        out.experience=scaleReward(out.experience,game.boosts.expRate);
        out.points=scaleReward(out.points,game.boosts.apRate);
        out.gil=scaleReward(out.gil,game.boosts.gilRate);
        std::uint64_t purse=game.gil;
        purse+=out.gil;
        game.gil=std::uint32_t(std::min<std::uint64_t>(purse,0xFFFFFFFFu));
        if(doors_.bag)for(const int thing:out.items)doors_.bag->add(game,thing,1);
    }
    for(int i=0;i<partySize;++i){
        if(seat_[std::size_t(i)]<0)continue;
        auto& c=here(i);
        const auto& f=f_[std::size_t(i)];
        auto& m=party_[std::size_t(i)];
        Spoils::Grown grown;
        grown.character=c.row;grown.from=c.level;
        if(won&&f.who>=0&&!(f.statuses&outOfIt)){
            // A mixed ruleset may also award AP for worn equipment and jobs.
            if(doors_.abilities)grown.learnt=doors_.abilities->gain(c,int(out.points));
            if(doors_.jobs)doors_.jobs->gain(c,int(out.points));
            if(doors_.stones){
                const auto kinds=c.stones;
                const auto got=doors_.stones->gain(c,out.points);
                for(std::size_t k=0;k<kinds.size()&&k<32;++k)if(got.rose>>k&1)grown.stones.push_back(kinds[k].kind);
                grown.born=got.born;
                for(const int kind:got.born)if(const auto place=std::find_if(game.stock.begin(),game.stock.end(),[](const Stone& s){return s.kind<0;});place!=game.stock.end())*place=Stone{kind,0};
            }
        }
        if(won&&f.who>=0&&doors_.levels&&doors_.levels->gains()){ // the fallen win nothing, and still rise if they had enough
            const int share=m.worth.values.at(book_.value.experience)&255;
            const auto brings=f.statuses&outOfIt?0:share?std::uint32_t(std::uint64_t(out.experience)*std::uint64_t(share)>>4):out.experience;
            doors_.levels->gain(c,brings,next);
        }
        grown.to=c.level;
        if(doors_.limit){
            c.limits.gauge=people_[std::size_t(i)].limits.gauge;
            if(won&&f.who>=0){
                std::vector<bool> knew;
                for(int level=1;level<=doors_.limit->tiers();++level)for(int p=0;p<doors_.limit->places();++p)knew.push_back(doors_.limit->knows(c,level,p));
                doors_.limit->fought(c,m.beaten,m.limitUses);
                std::size_t at=0;
                for(int level=1;level<=doors_.limit->tiers();++level)for(int p=0;p<doors_.limit->places();++p)if(!knew[at++]&&doors_.limit->knows(c,level,p))grown.breaks.push_back(doors_.limit->at(c.row,level,p));
            }
        }
        if(flags_&masters&&c.row==0&&doors_.limit){ // the last battle leaves the hero every break there is for him
            for(int level=1;level<=doors_.limit->tiers();++level)for(int p=0;p<doors_.limit->places();++p)if(doors_.limit->at(c.row,level,p)>=0)doors_.limit->teach(c,level,p,true);
            doors_.limit->choose(c,doors_.limit->tiers());
            c.limits.gauge=0;
        }
        if(won&&f.who>=0&&m.learned!=m.knew)for(auto& stone:c.stones)if(stone.kind>=0&&book_.stoneKinds.at(std::size_t(stone.kind))==7)stone.points|=m.learned&~m.knew; // each keeps only what is new besides its own
        const int many=std::max(1,bitsOf(transformed_));
        const long long hp=transformed_&bit(i)?whole(false)/many:f.hp;
        c.hp=int(hp==7777?1:hp);
        c.mp=int(transformed_&bit(i)?whole(true)/many:f.mp);
        c.mood=int((std::uint32_t(c.mood)&~moods)|(f.statuses&moods));
        if(won&&game.boosts.healAfter&&f.who>=0){
            c.hp=int(f.hpMost);c.mp=f.mpMost;c.mood=0;
        }
        if(won)out.grown.push_back(std::move(grown));
    }
    if(won&&doors_.levels&&doors_.levels->gains())for(std::size_t who=0;who<game.characters.size();++who){ // those who were not there learn half as much (or full with reserveShare boost)
        if(who<game.known.size()&&!game.known[who])continue;
        bool there=false,carriedOff=false; // who was carried off counts as not there, but keeps the HP and MP of that moment
        for(int i=0;i<partySize;++i)if(seat_[std::size_t(i)]>=0&&game.party[std::size_t(seat_[std::size_t(i)])]==int(who))(f_[std::size_t(i)].who>=0?there:carriedOff)=true;
        if(there)continue;
        auto& c=game.characters[who];
        Spoils::Grown grown;
        grown.character=c.row;grown.from=c.level;
        const int hp=c.own.at(book_.value.hp),mp=c.own.at(book_.value.mp);
        doors_.levels->gain(c,game.boosts.reserveShare?out.experience:out.experience/2,next);
        if(game.boosts.reserveShare){
            if(doors_.abilities)grown.learnt=doors_.abilities->gain(c,int(out.points));
            if(doors_.jobs)doors_.jobs->gain(c,int(out.points));
            if(doors_.stones){
                const auto kinds=c.stones;
                const auto got=doors_.stones->gain(c,out.points);
                for(std::size_t k=0;k<kinds.size()&&k<32;++k)if(got.rose>>k&1)grown.stones.push_back(kinds[k].kind);
                grown.born=got.born;
                for(const int kind:got.born)if(const auto place=std::find_if(game.stock.begin(),game.stock.end(),[](const Stone& s){return s.kind<0;});place!=game.stock.end())*place=Stone{kind,0};
            }
        }
        if(c.hp&&!carriedOff){c.hp+=std::max(0,c.own.at(book_.value.hp)-hp);c.mp+=std::max(0,c.own.at(book_.value.mp)-mp);}
        grown.to=c.level;
        if(grown.to!=grown.from||!grown.learnt.empty()||!grown.stones.empty()||!grown.born.empty())out.grown.push_back(std::move(grown));
    }
    return out;
}
long long Fight::whole(bool magic) const {
    long long sum=0;
    for(int i=0;i<partySize;++i)if(f_[std::size_t(i)].who>=0)sum+=magic?f_[std::size_t(i)].mp:f_[std::size_t(i)].hp;
    return sum;
}
}
