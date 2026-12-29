#include "provider.h"
#include <algorithm>
#include <stdexcept>

namespace seraph::neutral {
namespace {
struct Listed {std::string_view provider,table,column,kind;};
const std::vector<Listed>& listed(){
    static const std::vector<Listed> list{
#define SERAPH_SLOT(name,required,many)
#define SERAPH_DOOR(name)
#define SERAPH_PROVIDER(slot,name,offers,needs,scale,built)
#define SERAPH_CHEAT(name)
#define SERAPH_COLUMN(provider,table,column,kind) {provider,table,column,kind},
#include "../providers.def"
#undef SERAPH_SLOT
#undef SERAPH_DOOR
#undef SERAPH_PROVIDER
#undef SERAPH_CHEAT
#undef SERAPH_COLUMN
    };
    return list;
}
ColumnKind kindOf(std::string_view word){
    for(const auto kind:{ColumnKind::u8,ColumnKind::i8,ColumnKind::u16,ColumnKind::i16,ColumnKind::u32,ColumnKind::i32,ColumnKind::text})
        if(word==columnKindName(kind))return kind;
    throw std::logic_error("providers.def names a kind of column this FFSeraph does not know: "+std::string(word));
}
}

int ValueList::add(ValueRule rule){
    if(find(rule.name)>=0)throw std::runtime_error("Two providers of this game's rules bring the value \""+rule.name+"\".");
    rules_.push_back(std::move(rule));
    return int(rules_.size())-1;
}
int ValueList::find(std::string_view name) const {
    for(std::size_t i=0;i<rules_.size();++i)if(rules_[i].name==name)return int(i);
    return -1;
}
int ValueList::need(std::string_view name,std::string_view provider) const {
    const int at=find(name);
    if(at<0)throw std::runtime_error("This game's rules do not fit together: "+std::string(provider)+" needs the value \""+std::string(name)+
                                     "\", which no provider of the ruleset brings.");
    return at;
}

const Column& reads(const Tables& tables,std::string_view provider,std::string_view table,std::string_view column){
    for(const auto& l:listed())if(l.provider==provider&&l.table==table&&l.column==column){
        if(l.kind.substr(0,4)=="ref:"){
            const auto& found=tables.table(table).column(column,ColumnKind::ref);
            if(found.target<0||tables.all()[std::size_t(found.target)].name!=l.kind.substr(4))
                throw std::runtime_error("The module's column \""+std::string(column)+"\" of \""+std::string(table)+"\" does not lead to the table \""+std::string(l.kind.substr(4))+"\", which "+std::string(provider)+" reads.");
            return found;
        }
        const bool list=l.kind.substr(0,5)=="list:";
        const auto& found=tables.table(table).column(column,list?ColumnKind::list:kindOf(l.kind));
        if(list&&found.element!=kindOf(l.kind.substr(5)))
            throw std::runtime_error("The module's table \""+std::string(table)+"\" has the column \""+std::string(column)+"\" as a list of "+
                                     columnKindName(found.element)+"; "+std::string(provider)+" reads "+std::string(l.kind)+".");
        return found;
    }
    throw std::logic_error(std::string(provider)+" reads "+std::string(table)+"."+std::string(column)+", which providers.def does not list for it");
}
std::string listColumns(){
    std::string out;
    for(const auto& l:listed())out+=std::string(l.provider)+" "+std::string(l.table)+" "+std::string(l.column)+" "+std::string(l.kind)+"\n";
    return out;
}
int levelOfKnowing(const GuardiansDoor& door,const Game& game,int ability){
    int most=0;
    for(std::size_t i=0;i<game.guardians.size();++i)if(game.guardians[i].here&&game.guardians[i].knows[std::size_t(ability)])
        for(const auto& one:door.list(game,int(i),false))if(one.ability==ability)most=std::max(most,door.level(int(i),game.guardians[i].experience));
    return most;
}
}
