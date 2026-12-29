#include "rules.h"
#include <algorithm>
#include <stdexcept>
#include <string>

namespace seraph::neutral::ffd {
bool canGain(const Job& job,const Progress& at){
    return job.levels()&&at.level<topJobLevel&&at.level<at.most&&job.cost(at.level)>0;
}
Gained gain(const Job& job,Progress& at,int points,const Learned& knows){
    Gained out;
    if(!job.levels()||job.cost(at.level)<=0)return out;
    at.points=std::int16_t(at.points+points);
    const int from=at.level;
    while(at.level<topJobLevel&&at.level<at.most){
        const auto& lesson=job.lessons[std::size_t(at.level)];
        if(at.points<lesson.cost){out.rose=at.level!=from;return out;} // what is left is kept
        if((lesson.kind==teachesAbility||lesson.kind==teachesSpell)&&lesson.what<0)throw std::runtime_error("A job teaches something with a number below nothing: "+std::to_string(lesson.what)+".");
        if(lesson.kind==teachesAbility){
            if(!knows.ability(lesson.what)){out.learned.emplace_back(lesson.kind,lesson.what);knows.learnAbility(lesson.what);}
        }else if(lesson.kind==teachesSpell){
            if(!knows.spell(lesson.what)){out.learned.emplace_back(lesson.kind,lesson.what);knows.learnSpell(lesson.what);}
        }else if(lesson.kind==teachesOther)out.learned.emplace_back(lesson.kind,lesson.what);
        ++at.level;++out.levels;
        at.points=std::int16_t(at.points-lesson.cost);
    }
    at.points=0; // at the last level there is, or may be, nothing is kept
    out.rose=at.level!=from;
    return out;
}
int slotsOf(const Job& job,int number,int level){
    int slots=job.slots;
    if(number==freelancer&&level>=topJobLevel)slots+=2;
    if(job.levels())for(int i=0;i<std::min(level,topJobLevel);++i){
        const auto& lesson=job.lessons[std::size_t(i)];
        if(lesson.kind==teachesOther&&lesson.what==oneSlot&&slots<mostSlots)++slots;
    }
    return slots;
}
int worth(int row,int share,int jobLevel,int own,int most){
    const auto whole=[](std::int64_t v){return std::int32_t(std::uint32_t(v));}; // as the machine keeps it
    const int base=std::max(1,whole(std::int64_t(row)*256*share)/100);
    const int sum=whole(std::int64_t(own)*256+base+whole(std::int64_t(base)*jobLevel)/100);
    return std::clamp(sum>>8,1,most);
}
std::vector<int> innate(const Job& job,const std::vector<Ability>& all,const std::function<bool(int)>& learned){
    std::vector<int> out;
    for(const int a:job.innate)if(a)out.push_back(a);
    for(int u=0;u<int(std::min<std::size_t>(all.size(),128));++u){
        const auto& better=all[std::size_t(u)];
        if(!(better.flags&upgrades)||!learned(u))continue;
        for(int& has:out)if(all.at(std::size_t(has)).family==better.family&&all[std::size_t(has)].step<better.step)has=u;
    }
    return out;
}
std::vector<int> menu(const std::vector<Job>& jobs,const std::function<bool(int)>& known,int side){
    std::vector<int> out;
    for(int i=1;i<int(std::min<std::size_t>(jobs.size(),heldJobs));++i)if(known(i)&&(jobs[std::size_t(i)].side&side))out.push_back(i);
    for(std::size_t i=0;i<out.size();++i)for(std::size_t k=i+1;k<out.size();++k)
        if(jobs[std::size_t(out[k])].order<jobs[std::size_t(out[i])].order)std::swap(out[i],out[k]);
    return out;
}
bool allMastered(const std::vector<Job>& jobs,const std::function<int(int)>& level,int side){
    for(int i=0;i<int(std::min<std::size_t>(jobs.size(),heldJobs));++i)
        if(jobs[std::size_t(i)].levels()&&(jobs[std::size_t(i)].side&side)&&level(i)<topJobLevel)return false;
    return true;
}
}
