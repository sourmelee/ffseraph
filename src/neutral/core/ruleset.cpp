#include "ruleset.h"
#include <algorithm>
#include <set>
#include <sstream>
#include <stdexcept>

namespace seraph::neutral {
namespace {
[[noreturn]] void refuse(const std::string& why){throw std::runtime_error(why);}
std::string quoted(std::string_view text){return "\""+std::string(text)+"\"";}
// Whole numbers separated by single spaces; nothing else.
std::vector<int> wholeNumbers(const std::string& value,const char* damaged){
    std::vector<int> out;
    std::size_t at=0;
    while(at<value.size()){
        auto end=value.find(' ',at);
        if(end==std::string::npos)end=value.size();
        const auto word=value.substr(at,end-at);
        if(word.empty()||word.size()>5||word.find_first_not_of("0123456789")!=std::string::npos)refuse(damaged);
        out.push_back(std::stoi(word));
        at=end+1;
        if(end<value.size()&&at==value.size())refuse(damaged); // a space at the end
    }
    return out;
}
}

const std::vector<SlotInfo>& slots(){
    static const std::vector<SlotInfo> list{
#define SERAPH_SLOT(name,required,many) {name,required,many},
#define SERAPH_DOOR(name)
#define SERAPH_PROVIDER(slot,name,offers,needs,scale,built)
#define SERAPH_CHEAT(name)
#include "../providers.def"
#undef SERAPH_SLOT
#undef SERAPH_DOOR
#undef SERAPH_PROVIDER
#undef SERAPH_CHEAT
    };
    return list;
}
const std::vector<std::string_view>& doors(){
    static const std::vector<std::string_view> list{
#define SERAPH_SLOT(name,required,many)
#define SERAPH_DOOR(name) name,
#define SERAPH_PROVIDER(slot,name,offers,needs,scale,built)
#define SERAPH_CHEAT(name)
#include "../providers.def"
#undef SERAPH_SLOT
#undef SERAPH_DOOR
#undef SERAPH_PROVIDER
#undef SERAPH_CHEAT
    };
    return list;
}
const std::vector<ProviderInfo>& providers(){
    static const std::vector<ProviderInfo> list{
#define SERAPH_SLOT(name,required,many)
#define SERAPH_DOOR(name)
#define SERAPH_PROVIDER(slot,name,offers,needs,scale,built) {slot,name,offers,needs,scale,built},
#define SERAPH_CHEAT(name)
#include "../providers.def"
#undef SERAPH_SLOT
#undef SERAPH_DOOR
#undef SERAPH_PROVIDER
#undef SERAPH_CHEAT
    };
    return list;
}
const std::vector<std::string_view>& cheats(){
    static const std::vector<std::string_view> list{
#define SERAPH_SLOT(name,required,many)
#define SERAPH_DOOR(name)
#define SERAPH_PROVIDER(slot,name,offers,needs,scale,built)
#define SERAPH_CHEAT(name) name,
#include "../providers.def"
#undef SERAPH_SLOT
#undef SERAPH_DOOR
#undef SERAPH_PROVIDER
#undef SERAPH_CHEAT
    };
    return list;
}
const ProviderInfo* findProvider(std::string_view slot,std::string_view name){
    for(const auto& p:providers())if(p.slot==slot&&p.name==name)return &p;
    return nullptr;
}
std::vector<std::string_view> doorList(std::string_view text){
    std::vector<std::string_view> out;
    while(!text.empty()){
        const auto end=text.find(' ');
        out.push_back(text.substr(0,end));
        text=end==std::string_view::npos?std::string_view():text.substr(end+1);
    }
    return out;
}
std::string listProviders(){
    std::ostringstream out;
    for(const auto& s:slots())out<<"slot "<<s.name<<(s.required?" required":" optional")<<(s.many?" many":" one")<<'\n';
    for(const auto door:doors())out<<"door "<<door<<'\n';
    for(const auto& p:providers())
        out<<"provider "<<p.slot<<' '<<p.name<<" offers ["<<p.offers<<"] needs ["<<p.needs<<"] scale "<<p.scale<<(p.built?" built":" planned")<<'\n';
    for(const auto cheat:cheats())out<<"cheat "<<cheat<<'\n';
    return out.str();
}

std::vector<std::string_view> Ruleset::of(std::string_view slot) const {
    std::vector<std::string_view> out;
    for(const auto& [s,name]:chosen)if(s==slot)out.push_back(name);
    return out;
}
bool Ruleset::offers(std::string_view door) const {
    for(const auto& [slot,name]:chosen)if(const auto* p=findProvider(slot,name)){
        const auto list=doorList(p->offers);
        if(std::find(list.begin(),list.end(),door)!=list.end())return true;
    }
    return false;
}

Ruleset readRuleset(const std::string& cardText){
    constexpr char damaged[]="The module's card is damaged. Build the module again.";
    Ruleset r;
    std::istringstream in(cardText);std::string line;bool party=false,module=false;
    while(std::getline(in,line)){
        if(!line.empty()&&line.back()=='\r')line.pop_back();
        const auto eq=line.find('=');if(eq==std::string::npos)continue;
        const auto key=line.substr(0,eq),value=line.substr(eq+1);
        if(key=="content")module=value==moduleContent;
        else if(key=="ruleset")r.name=value;
        else if(key=="party"){
            const auto n=wholeNumbers(value,damaged);
            if(party||n.size()!=3)refuse(damaged);
            r.active=n[0];r.reserve=n[1];r.parties=n[2];party=true;
        }
        else if(key.rfind("slot.",0)==0){
            if(key.size()==5||value.empty())refuse(damaged);
            r.chosen.emplace_back(key.substr(5),value);
        }
        else if(key=="cheat"){
            if(value.empty())refuse(damaged);
            r.cheats.push_back(value);
        }
        else if(key=="start.party"){
            if(r.hasStartParty)refuse(damaged);
            r.startParty=wholeNumbers(value,damaged);r.hasStartParty=true;
        }
    }
    if(!module)refuse("This is not the card of a game module.");
    if(!party||r.name.empty())refuse(damaged);
    return r;
}

void checkRuleset(const Ruleset& r){
    if(r.name=="ffd")refuse("A module's rules cannot be named ffd: that is Final Fantasy Dimensions' own.");
    if(r.active<1||r.active>8||r.reserve<0||r.reserve>64||r.parties<1||r.parties>4)
        refuse("The module's party is not one this FFSeraph can hold (1 to 8 fight, up to 64 in reserve, 1 to 4 parties).");
    std::set<std::pair<std::string_view,std::string_view>> seen;
    for(const auto& [slot,name]:r.chosen){
        const auto known=std::find_if(slots().begin(),slots().end(),[&](const SlotInfo& s){return s.name==slot;});
        if(known==slots().end())refuse("The module fills a slot this FFSeraph does not know ("+slot+"). It needs a newer FFSeraph.");
        if(!findProvider(slot,name))refuse("The module asks for "+quoted(name)+" in the slot "+slot+", which this FFSeraph does not have. It needs a newer FFSeraph.");
        if(!seen.emplace(slot,name).second)refuse("The module names "+quoted(name)+" twice in the slot "+slot+".");
    }
    for(const auto& s:slots()){
        const auto count=r.of(s.name).size();
        if(s.required&&count==0)refuse("The module's rules leave the slot "+std::string(s.name)+" empty.");
        if(!s.many&&count>1)refuse("The slot "+std::string(s.name)+" takes one provider; the module names "+std::to_string(count)+".");
    }
    // Doors: what one needs, another of the ruleset offers.
    for(const auto& [slot,name]:r.chosen){
        const auto* p=findProvider(slot,name);
        for(const auto door:doorList(p->needs)){
            bool offered=false;
            for(const auto& [otherSlot,otherName]:r.chosen){
                if(otherSlot==slot&&otherName==name)continue;
                const auto list=doorList(findProvider(otherSlot,otherName)->offers);
                offered=offered||std::find(list.begin(),list.end(),door)!=list.end();
            }
            if(!offered)refuse(quoted(name)+" needs "+quoted(door)+", and nothing else in the module's rules offers it.");
        }
    }
    // One scale until the shared middle scale exists.
    std::set<std::string_view> scales;
    for(const auto& [slot,name]:r.chosen){
        const auto scale=findProvider(slot,name)->scale;
        if(scale!="any")scales.insert(scale);
    }
    if(scales.size()>1){
        std::string list;
        for(const auto scale:scales)list+=(list.empty()?"":" and ")+std::string(scale);
        refuse("The module's rules mix the scales of "+list+". That needs the shared middle scale, which this FFSeraph does not have yet.");
    }
    for(const auto& cheat:r.cheats)
        if(std::find(cheats().begin(),cheats().end(),cheat)==cheats().end())
            refuse("The module offers a cheat this FFSeraph does not know ("+cheat+"). It needs a newer FFSeraph.");
    if(std::set<std::string>(r.cheats.begin(),r.cheats.end()).size()!=r.cheats.size())refuse("The module names a cheat twice.");
    if(r.startParty.size()>std::size_t(r.active+r.reserve))refuse("The module begins with more characters than its party holds.");
}

std::vector<std::string_view> notBuilt(const Ruleset& r){
    std::vector<std::string_view> out;
    for(const auto& [slot,name]:r.chosen)if(const auto* p=findProvider(slot,name);p&&!p->built)out.push_back(p->name);
    return out;
}
}
