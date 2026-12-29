#include "bench.h"
#include <algorithm>
#include <stdexcept>

namespace seraph::neutral {
namespace {
std::string padded(std::string s,std::size_t wide){s.append(s.size()<wide?wide-s.size():1,' ');return s;} // never run into what follows
// A name of the tables as a word on the screen: "magic_attack" is "Magic attack", and a short form such as "hp" is "HP".
std::string capital(std::string s){
    std::replace(s.begin(),s.end(),'_',' ');
    for(std::size_t i=0;i<(s.size()<=2?s.size():1);++i)if(s[i]>='a'&&s[i]<='z')s[i]=char(s[i]-32);
    return s;
}
}

Bench::Bench(const Module& module):module_(module),rules_(module.ruleset,module.tables){
    if(!rules_.equipment()||!rules_.sockets()||!rules_.stones())
        throw std::runtime_error("The test bench needs rules for equipment and for what goes into its sockets; this module's ruleset has none this FFSeraph can run.");
    const auto& cheats=module.ruleset.cheats;
    const auto cheat=[&](const char* name){return std::find(cheats.begin(),cheats.end(),name)!=cheats.end();};
    everything_=cheat("everything");
    const auto many=module.tables.table("characters").rows;
    if(cheat("party"))for(std::size_t row=0;row<many;++row)party_.push_back(rules_.begin(int(row)));
    else for(const int row:module.ruleset.startParty)party_.push_back(rules_.begin(row));
    if(party_.empty())throw std::runtime_error("The module \""+module.title+"\" begins with nobody.");
    for(const auto& c:party_)put_.push_back(c.stones);
    for(who_=0;who_<party_.size();++who_)tidy();
    who_=0;
    if(!module.ruleset.startParty.empty())
        for(std::size_t i=0;i<party_.size();++i)if(party_[i].row==module.ruleset.startParty.front()){who_=i;break;}
}
bool Bench::named(std::string_view table,long long row) const {
    const auto* t=module_.tables.find(table);
    const auto* column=t?t->find("name"):nullptr;
    return !column||column->kind!=ColumnKind::text||(row>=0&&std::size_t(row)<t->rows&&!column->text(std::size_t(row)).empty());
}
std::string Bench::name(std::string_view table,long long row,std::string_view otherwise) const {
    const auto* t=module_.tables.find(table);
    const auto* column=t?t->find("name"):nullptr;
    if(row>=0&&column&&column->kind==ColumnKind::text&&std::size_t(row)<t->rows&&!column->text(std::size_t(row)).empty())return column->text(std::size_t(row));
    return row<0?std::string(otherwise):std::string(otherwise)+" "+std::to_string(row);
}
std::string Bench::help(std::string_view table,long long row) const {
    const auto* t=module_.tables.find(table);
    const auto* column=t?t->find("help"):nullptr;
    return row>=0&&column&&column->kind==ColumnKind::text&&std::size_t(row)<t->rows?column->text(std::size_t(row)):std::string();
}
std::vector<std::pair<int,Socket>> Bench::sockets() const {return rules_.sockets()->sockets(party_[who_]);}
std::size_t Bench::rows() const {return rules_.equipment()->places().size()+sockets().size();}
void Bench::tidy(){
    auto& c=party_[who_];
    std::vector<bool> there(c.stones.size(),false);
    for(const auto& s:sockets())there[std::size_t(s.first)]=true;
    for(std::size_t k=0;k<c.stones.size();++k)c.stones[k]=there[k]?put_[who_][k]:Stone{};
    cursor_=std::min(cursor_,rows()-1);
}
void Bench::move(int by){
    const auto many=int(rows());
    cursor_=std::size_t(((int(cursor_)+by)%many+many)%many);
}
void Bench::who(int by){
    const auto many=int(party_.size());
    who_=std::size_t(((int(who_)+by)%many+many)%many);
    cursor_=std::min(cursor_,rows()-1);
}
void Bench::order(int by){
    const int many=rules_.choices().magicOrder;
    if(many>0)choices_.magicOrder=((choices_.magicOrder+by)%many+many)%many;
}
void Bench::change(int by){
    if(!everything_)return;
    auto& c=party_[who_];
    const auto& places=rules_.equipment()->places();
    const int step=by<0?-1:1;
    // The next of `many` rows that fits, going round by way of "nothing" (-1); where none fits, what was there stays.
    const auto next=[&](int from,int many,const auto& fits){
        int row=from;
        for(int tried=0;tried<=many;++tried){
            row+=step;
            if(row>=many)row=-1;else if(row<-1)row=many-1;
            if(fits(row))return row;
        }
        return from;
    };
    if(cursor_<places.size()){
        // What this character may wear there, by the rules; rows without a name are no pieces of the game.
        c.worn[cursor_]=next(c.worn[cursor_],int(rules_.equipment()->count(cursor_)),[&](int row){
            return rules_.equipment()->mayWear(c.row,cursor_,row)&&(row<0||named(places[cursor_].table,row));});
        tidy();
        return;
    }
    const auto at=std::size_t(sockets()[cursor_-places.size()].first);
    auto& stone=c.stones[at];
    const int kind=next(stone.kind,int(rules_.stones()->count()),[&](int row){return row<0||named(rules_.stones()->table(),row);});
    if(kind!=stone.kind)stone=kind<0?Stone{}:Stone{kind,0};
    put_[who_][at]=stone;
}
void Bench::level(int by){
    if(!everything_)return;
    auto& c=party_[who_];
    const auto& places=rules_.equipment()->places();
    if(cursor_<places.size())return;
    const auto at=std::size_t(sockets()[cursor_-places.size()].first);
    auto& stone=c.stones[at];
    if(stone.kind<0)return;
    const int most=rules_.stones()->levels(stone.kind);
    const int now=std::clamp(rules_.stones()->level(stone.kind,stone.points)+(by<0?-1:1),1,most);
    stone.points=rules_.stones()->pointsFor(stone.kind,now);
    put_[who_][at]=stone;
}

Bench::Screen Bench::screen() const {
    Screen out;
    const auto& c=party_[who_];
    const auto& places=rules_.equipment()->places();
    const auto& values=rules_.values();
    auto& L=out.left;
    auto& R=out.right;
    L.push_back({name("characters",c.row,"Character")+"   ("+std::to_string(who_+1)+" of "+std::to_string(party_.size())+")",false,true});
    Worth w;
    try{w=worth();}
    catch(const std::exception& error){
        L.push_back({"The rules refuse this character:"});
        L.push_back({error.what()});
        out.keys="Q E: the next character";
        return out;
    }
    L.push_back({"Level "+std::to_string(c.level)+"   Experience "+std::to_string(c.experience)});
    {std::string held; // what the character has now of the values that are a most
     for(std::size_t i=0;i<values.size();++i)if(values[i].holds!=Holds::nothing)
         held+=capital(values[i].name)+" "+std::to_string(values[i].holds==Holds::hp?w.hp:w.mp)+" / "+std::to_string(w.values[i])+"   ";
     if(!held.empty())L.push_back({held});}
    // Every value the rules bring, three to a line, in their own order and under their own names.
    std::string line;
    int on=0;
    for(std::size_t i=0;i<values.size();++i){
        if(values[i].holds!=Holds::nothing)continue;
        line+=padded(capital(values[i].name)+" "+std::to_string(w.values[i]),17);
        if(++on%3==0){L.push_back({line});line.clear();}
    }
    if(!line.empty())L.push_back({line});
    L.push_back({""});
    for(std::size_t place=0;place<places.size();++place)
        L.push_back({padded(capital(places[place].name),11)+name(places[place].table,c.worn[place],c.worn[place]<0?"-":places[place].name),cursor_==place});
    if(cursor_<places.size())out.note=help(places[cursor_].table,c.worn[cursor_]);
    const auto all=sockets();
    std::vector<int> counted(places.size(),0); // sockets are numbered within what carries them
    for(std::size_t i=0;i<all.size();++i){
        const auto& socket=all[i].second;
        const auto& stone=c.stones[std::size_t(all[i].first)];
        // A pair is two sockets joined by a bracket.
        std::string said=padded(std::string(socket.partner<0?" ":int(i)<socket.partner?"/":"\\")+capital(places[std::size_t(socket.place)].name).substr(0,1)+std::to_string(++counted[std::size_t(socket.place)]),5);
        if(stone.kind<0)said+="-";
        else{
            const int level=rules_.stones()->level(stone.kind,stone.points),most=rules_.stones()->levels(stone.kind);
            said+=padded(name(rules_.stones()->table(),stone.kind,capital(std::string(rules_.stones()->table()))),22)+(level>=most?"Master":"Lv "+std::to_string(level)+"/"+std::to_string(most));
        }
        L.push_back({said,cursor_==places.size()+i});
        if(cursor_==places.size()+i)out.note=help(rules_.stones()->table(),stone.kind);
    }

    const auto& a=w.abilities;
    const auto mark=[](int all,int fourfold,int beside,int turbo){
        std::string s;
        if(all)s+=" All x"+std::to_string(all==255?0:all);
        if(fourfold)s+=" x4";
        if(turbo)s+=" Turbo "+std::to_string(turbo);
        if(beside)s+=" +"+std::to_string(beside);
        return s;
    };
    R.push_back({"Commands",false,true});
    line.clear();
    for(const auto& command:a.menu)if(command){
        const std::string said=name(a.commands,command->number,"Command")+mark(command->all,0,command->beside,0);
        if(line.size()+said.size()>44){R.push_back({line});line.clear();}
        line+=(line.empty()?"":", ")+said;
    }
    if(!line.empty())R.push_back({line});
    // Each list of spells, in its own order; the first is given the most room.
    std::size_t room=10;
    for(const auto& spells:a.lists){
        const std::size_t most=room;
        room=4;
        std::size_t there=0;
        for(const auto& s:spells.places)there+=bool(s);
        if(!there)continue;
        R.push_back({""});
        R.push_back({capital(spells.name)+" ("+std::to_string(there)+")",false,true});
        std::size_t shown=0;
        for(const auto& s:spells.places)if(s){
            if(shown==most){R.push_back({"  and "+std::to_string(there-shown)+" more"});break;}
            R.push_back({"  "+padded(name(spells.table,spells.first+s->number,capital(spells.name)),18)+padded("MP "+std::to_string(s->cost),8)+mark(s->all,s->fourfold,s->beside,s->turbo)});
            ++shown;
        }
    }
    if(!a.reactions.empty()){
        R.push_back({""});
        R.push_back({"Reactions ("+std::to_string(a.reactions.size())+")",false,true});
    }
    R.push_back({""});
    const int orders=rules_.choices().magicOrder;
    if(orders>1)R.push_back({"Order of spells: "+std::to_string(choices_.magicOrder+1)+" of "+std::to_string(orders)});
    out.keys=std::string(everything_?"Up Down: choose   Left Right: change   Z X: level   ":"")+(party_.size()>1?"Q E: character   ":"")+(orders>1?"O: order of spells   ":"")+"Tab: close";
    return out;
}
}
