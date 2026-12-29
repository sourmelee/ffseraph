#include "menu.h"
#include <algorithm>
#include <stdexcept>

namespace seraph::neutral {
namespace {
std::string padded(std::string s,std::size_t wide){s.append(s.size()<wide?wide-s.size():1,' ');return s;} // never run into what follows
// A name of the tables or of the card as a word on the screen: "magic_attack" is "Magic attack", and a short form such as "hp" is "HP".
std::string capital(std::string s){
    std::replace(s.begin(),s.end(),'_',' ');
    for(std::size_t i=0;i<(s.size()<=2?s.size():1);++i)if(s[i]>='a'&&s[i]<='z')s[i]=char(s[i]-32);
    return s;
}
std::size_t stepped(std::size_t at,int by,std::size_t many){
    if(many==0)return 0;
    const auto n=int(many);
    return std::size_t(((int(at)+by)%n+n)%n);
}
constexpr std::string_view forOne[]={"status","equipment","materia"}; // pages about one of the party
bool aboutOne(std::string_view page){return std::find(std::begin(forOne),std::end(forOne),page)!=std::end(forOne);}
}

Menu::Menu(const Module& module):module_(module),rules_(module.ruleset,module.tables),game_(rules_.newGame()){
    for(const auto name:module.ruleset.of("menus"))entries_.emplace_back(name);
    if(entries_.empty())throw std::runtime_error("The module \""+module.title+"\" names no page for its menu.");
}
bool Menu::cheat(std::string_view name) const {
    const auto& cheats=module_.ruleset.cheats;
    return std::find(cheats.begin(),cheats.end(),name)!=cheats.end();
}
std::vector<int> Menu::members() const {
    std::vector<int> out;
    for(std::size_t i=0;i<game_.party.size();++i)if(game_.party[i]>=0)out.push_back(int(i));
    return out;
}
int Menu::character() const {
    const auto there=members();
    return aboutOne(page_)&&who_<there.size()?game_.party[std::size_t(there[who_])]:-1;
}
std::vector<std::pair<int,Socket>> Menu::sockets() const {
    const int who=character();
    return who<0||!rules_.sockets()?std::vector<std::pair<int,Socket>>{}:rules_.sockets()->sockets(game_.characters[std::size_t(who)]);
}
std::string Menu::named(std::string_view table,long long row,std::string_view otherwise) const {
    if(row<0)return std::string(otherwise);
    const auto name=rules_.name(table,row);
    return name.empty()?std::string(otherwise)+" "+std::to_string(row):name;
}
std::string Menu::help(std::string_view table,long long row) const {
    const auto* t=module_.tables.find(table);
    const auto* column=t?t->find("help"):nullptr;
    return row>=0&&column&&column->kind==ColumnKind::text&&std::size_t(row)<t->rows?column->text(std::size_t(row)):std::string();
}
std::size_t Menu::rows() const {
    if(page_.empty())return entries_.size();
    if(page_=="equipment")return rules_.equipment()->places().size();
    if(page_=="materia")return sockets().size();
    if(page_=="items")return std::size_t(std::count_if(game_.bag.begin(),game_.bag.end(),[](const BagPlace& p){return p.number>=0;}));
    if(page_=="order")return game_.party.size();
    if(page_=="cheats")return std::size_t(cheat("everything"))+std::size_t(cheat("party"));
    return 0;
}
void Menu::enter(const std::string& page){
    const bool built=page=="status"||page=="order"||page=="cheats"||(page=="equipment"&&rules_.equipment())||
        (page=="materia"&&rules_.sockets()&&rules_.stones())||(page=="items"&&rules_.bag());
    if(!built){said_="The page \""+capital(page)+"\" is not built yet.";return;}
    if(aboutOne(page)&&members().empty()){said_="Nobody is in the party.";return;}
    page_=page;cursor_=0;list_=false;
    who_=std::min(who_,members().empty()?0:members().size()-1);
}
void Menu::open(){
    offered_.clear();
    const int who=character();
    if(page_=="equipment"){
        const auto& c=game_.characters[std::size_t(who)];
        const auto& place=rules_.equipment()->places()[cursor_];
        if(place.mayBeEmpty&&c.worn[cursor_]>=0)offered_.push_back(-1);
        for(int row=0;row<int(rules_.equipment()->count(cursor_));++row){
            if(row==c.worn[cursor_]||!rules_.equipment()->mayWear(c.row,cursor_,row))continue;
            if(rules_.bag()?rules_.bag()->count(game_,rules_.bag()->number(place.table,row))>0:!rules_.name(place.table,row).empty())offered_.push_back(row);
        }
        if(offered_.empty()){said_="The bag holds nothing else this character can wear as "+place.name+".";return;}
    }else if(page_=="materia"){
        const auto all=sockets();
        if(all.empty()){said_="Nothing worn has a socket.";return;}
        if(game_.characters[std::size_t(who)].stones[std::size_t(all[cursor_].first)].kind>=0)offered_.push_back(-1);
        for(std::size_t k=0;k<game_.stock.size();++k)if(game_.stock[k].kind>=0)offered_.push_back(int(k));
        if(offered_.empty()){said_="The stock is empty.";return;}
    }else if(page_=="order"){
        const int there=game_.party[cursor_];
        if(cheat("party")){
            for(std::size_t row=0;row<game_.characters.size();++row)if(int(row)!=there)offered_.push_back(int(row));
            if(there>=0&&members().size()>1)offered_.push_back(-1);
        }else for(const int place:members())if(game_.party[std::size_t(place)]!=there)offered_.push_back(game_.party[std::size_t(place)]);
        if(offered_.empty()){said_="There is nobody else.";return;}
    }else if(page_=="items"){
        said_="Using an item is not built yet: it comes with the rules of battle.";return;
    }else if(page_=="cheats"){
        if(rows()==0)return;
        if(cheat("everything")&&cursor_==0){
            const auto [things,stones]=rules_.everything(game_);
            said_="Added: "+std::to_string(things)+" kinds of things to the bag, "+std::to_string(stones)+" stones to the stock.";
        }else{page_="order";cursor_=0;}
        return;
    }else return;
    list_=true;listCursor_=0;
}
void Menu::choose(){
    const int who=character(),what=offered_[listCursor_];
    if(page_=="equipment")said_=rules_.wear(game_,who,cursor_,what);
    else if(page_=="materia"){
        said_=rules_.put(game_,who,std::size_t(sockets()[cursor_].first),what);
    }else if(page_=="order"){
        const auto other=std::find(game_.party.begin(),game_.party.end(),what);
        if(what>=0&&other!=game_.party.end())std::swap(*other,game_.party[cursor_]);
        else game_.party[cursor_]=what;
        who_=0;
    }
    if(said_.empty())list_=false;
}
bool Menu::press(Key key){
    said_.clear();
    if(list_){
        if(key==Key::up)listCursor_=stepped(listCursor_,-1,offered_.size());
        else if(key==Key::down)listCursor_=stepped(listCursor_,1,offered_.size());
        else if(key==Key::ok)choose();
        else if(key==Key::back)list_=false;
        return true;
    }
    auto& at=page_.empty()?entry_:cursor_;
    switch(key){
    case Key::up:at=stepped(at,-1,rows());break;
    case Key::down:at=stepped(at,1,rows());break;
    case Key::previous:case Key::next:
        if(aboutOne(page_)){
            who_=stepped(who_,key==Key::next?1:-1,members().size());
            cursor_=std::min(cursor_,rows()?rows()-1:0);
        }
        break;
    case Key::less:case Key::more:
        // A stone's level is set by hand only with the cheat `everything`.
        if(page_=="materia"&&cheat("everything")&&cursor_<sockets().size()){
            auto& stone=game_.characters[std::size_t(character())].stones[std::size_t(sockets()[cursor_].first)];
            if(stone.kind>=0){
                const auto* stones=rules_.stones();
                stone.points=stones->pointsFor(stone.kind,std::clamp(stones->level(stone.kind,stone.points)+(key==Key::more?1:-1),1,stones->levels(stone.kind)));
            }
        }
        break;
    case Key::order:
        if(const int many=rules_.choices().magicOrder;many>1&&(page_=="status"||page_=="materia"))game_.magicOrder=(game_.magicOrder+1)%many;
        break;
    case Key::ok:
        if(page_.empty())enter(entries_[entry_]);
        else open();
        break;
    case Key::back:
        if(page_.empty())return false;
        page_.clear();cursor_=0;
        break;
    }
    return true;
}

void Menu::party(std::vector<Line>& out) const {
    out.push_back({"Party",false,true});
    for(std::size_t i=0;i<game_.party.size();++i){
        const int who=game_.party[i];
        if(who<0){out.push_back({std::to_string(i+1)+"  -"});continue;}
        const auto& c=game_.characters[std::size_t(who)];
        std::string line=std::to_string(i+1)+"  "+padded(named("characters",who,"Character"),11)+padded("Lv "+std::to_string(c.level),7);
        try{
            const auto w=rules_.worth(game_,who);
            const auto& values=rules_.values();
            for(std::size_t v=0;v<values.size();++v)if(values[v].holds!=Holds::nothing)
                line+=padded(capital(values[v].name)+" "+std::to_string(values[v].holds==Holds::hp?w.hp:w.mp)+"/"+std::to_string(w.values[v]),13);
        }catch(const std::exception&){}
        out.push_back({line});
    }
}
void Menu::person(const Character& c,const Worth& w,std::vector<Line>& L) const {
    const auto& values=rules_.values();
    L.push_back({named("characters",c.row,"Character")+"   ("+std::to_string(who_+1)+" of "+std::to_string(members().size())+")",false,true});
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
}
void Menu::abilities(const Worth& w,std::vector<Line>& R) const {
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
    std::string line;
    for(const auto& command:a.menu)if(command){
        const std::string said=named(a.commands,command->number,"Command")+mark(command->all,0,command->beside,0);
        if(line.size()+said.size()>42){R.push_back({line});line.clear();}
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
            R.push_back({"  "+padded(named(spells.table,spells.first+s->number,capital(spells.name)),18)+padded("MP "+std::to_string(s->cost),8)+mark(s->all,s->fourfold,s->beside,s->turbo)});
            ++shown;
        }
    }
    if(!a.reactions.empty()){
        R.push_back({""});
        R.push_back({"Reactions ("+std::to_string(a.reactions.size())+")",false,true});
    }
    if(const int orders=rules_.choices().magicOrder;orders>1){
        R.push_back({""});
        R.push_back({"Order of spells: "+std::to_string(game_.magicOrder+1)+" of "+std::to_string(orders)});
    }
}

Menu::Screen Menu::screen() const {
    Screen out;
    auto& L=out.left;
    auto& R=out.right;
    const std::string back="   Backspace: back";
    if(page_.empty()){
        L.push_back({module_.title,false,true});
        for(std::size_t i=0;i<entries_.size();++i)L.push_back({capital(entries_[i]),i==entry_});
        party(R);
        out.keys="Up Down: choose   Enter: open   Tab: close";
    }else if(page_=="items"){
        L.push_back({"Bag ("+std::to_string(rows())+")",false,true});
        std::size_t at=0;
        for(const auto& place:game_.bag)if(place.number>=0){
            const auto* kind=rules_.bag()->kindOf(place.number);
            L.push_back({padded(named(kind->table,place.number-kind->first,capital(kind->table)),24)+"x "+std::to_string(place.count),at==cursor_});
            if(at==cursor_)out.note=help(kind->table,place.number-kind->first);
            ++at;
        }
        party(R);
        out.keys="Up Down: choose"+back;
    }else if(page_=="order"){
        L.push_back({"Party",false,true});
        for(std::size_t i=0;i<game_.party.size();++i)
            L.push_back({std::to_string(i+1)+"  "+named("characters",game_.party[i],"-"),i==cursor_});
        R.push_back({list_?"Who stands there":cheat("party")?"Everybody (cheat)":"The party",false,true});
        if(list_)for(std::size_t i=0;i<offered_.size();++i)R.push_back({named("characters",offered_[i],"(nobody)"),i==listCursor_});
        else for(std::size_t row=0;row<game_.characters.size();++row)
            if(cheat("party")||std::find(game_.party.begin(),game_.party.end(),int(row))!=game_.party.end())
                R.push_back({padded(named("characters",(long long)row,"Character"),12)+"Lv "+std::to_string(game_.characters[row].level)});
        out.keys=list_?"Up Down: choose   Enter: take   Backspace: close the list":"Up Down: choose   Enter: change"+back;
    }else if(page_=="cheats"){
        L.push_back({"Cheats",false,true});
        std::size_t at=0;
        if(cheat("everything"))L.push_back({"Everything: fill the bag and the stock",at++==cursor_});
        if(cheat("party"))L.push_back({"Party: choose from everybody",at++==cursor_});
        if(at==0)L.push_back({"This module switches no cheat on."});
        party(R);
        out.keys="Up Down: choose   Enter: do it"+back;
    }else{
        const int who=character();
        const auto& c=game_.characters[std::size_t(who)];
        const auto& places=rules_.equipment()?rules_.equipment()->places():std::vector<Place>{};
        Worth w;
        bool taken=true;
        try{w=rules_.worth(game_,who);}
        catch(const std::exception& error){
            taken=false;
            L.push_back({named("characters",c.row,"Character"),false,true});
            L.push_back({"The rules refuse this character:"});
            L.push_back({error.what()});
        }
        if(taken)person(c,w,L);
        const bool wears=page_=="equipment";
        for(std::size_t place=0;place<places.size();++place){
            L.push_back({padded(capital(places[place].name),11)+named(places[place].table,c.worn[place],"-"),wears&&cursor_==place});
            if(wears&&!list_&&cursor_==place)out.note=help(places[place].table,c.worn[place]);
        }
        const auto all=sockets();
        std::vector<int> counted(places.size(),0); // sockets are numbered within what carries them
        for(std::size_t i=0;i<all.size();++i){
            const auto& socket=all[i].second;
            const auto& stone=c.stones[std::size_t(all[i].first)];
            // A pair is two sockets joined by a bracket.
            std::string said=padded(std::string(socket.partner<0?" ":int(i)<socket.partner?"/":"\\")+capital(places[std::size_t(socket.place)].name).substr(0,1)+
                std::to_string(++counted[std::size_t(socket.place)]),5);
            if(stone.kind<0)said+="-";
            else{
                const int level=rules_.stones()->level(stone.kind,stone.points),most=rules_.stones()->levels(stone.kind);
                said+=padded(named(rules_.stones()->table(),stone.kind,capital(std::string(rules_.stones()->table()))),22)+(level>=most?"Master":"Lv "+std::to_string(level)+"/"+std::to_string(most));
            }
            const bool chosen=page_=="materia"&&cursor_==i;
            L.push_back({said,chosen});
            if(chosen&&!list_)out.note=help(rules_.stones()->table(),stone.kind);
        }
        const std::string one=members().size()>1?"Q E: character   ":"";
        if(!list_){
            if(taken)abilities(w,R);
            out.keys=page_=="status"?one+(rules_.choices().magicOrder>1?"O: order of spells":"")+back:
                wears?"Up Down: choose   Enter: change   "+one+"Backspace: back":
                "Up Down: choose   Enter: change   "+std::string(cheat("everything")?"Z X: level   ":"")+one+"Backspace: back";
        }else if(wears){
            const auto& place=places[cursor_];
            R.push_back({capital(place.name)+": in the bag",false,true});
            for(std::size_t i=0;i<offered_.size();++i){
                const int row=offered_[i];
                const int held=row>=0&&rules_.bag()?rules_.bag()->count(game_,rules_.bag()->number(place.table,row)):0;
                R.push_back({padded(named(place.table,row,"(nothing)"),24)+(held?"x "+std::to_string(held):""),i==listCursor_});
            }
            const int row=offered_[listCursor_];
            out.note=help(place.table,row);
            // What the change would do, by the rules themselves.
            Game tried=game_;
            const auto refused=rules_.wear(tried,who,cursor_,row);
            L.push_back({""});
            L.push_back({"With "+named(place.table,row,"nothing")+":",false,true});
            if(!refused.empty())L.push_back({refused});
            else if(taken)try{
                const auto after=rules_.worth(tried,who);
                const auto& values=rules_.values();
                std::size_t changes=0;
                for(std::size_t i=0;i<values.size();++i)if(after.values[i]!=w.values[i]){
                    L.push_back({"  "+padded(capital(values[i].name),16)+std::to_string(w.values[i])+" -> "+std::to_string(after.values[i])});
                    ++changes;
                }
                const auto now=all.size(),then=rules_.sockets()?rules_.sockets()->sockets(tried.characters[std::size_t(who)]).size():0;
                if(now!=then){L.push_back({"  "+padded("Sockets",16)+std::to_string(now)+" -> "+std::to_string(then)});++changes;}
                const auto carried=[](const Character& x){return std::count_if(x.stones.begin(),x.stones.end(),[](const Stone& s){return s.kind>=0;});};
                if(const auto loose=carried(c)-carried(tried.characters[std::size_t(who)]);loose>0){L.push_back({"  "+std::to_string(loose)+" go back to the stock"});++changes;}
                if(!changes)L.push_back({"  the same values"});
            }catch(const std::exception& error){L.push_back({error.what()});}
            out.keys="Up Down: choose   Enter: wear   Backspace: close the list";
        }else{
            const auto table=rules_.stones()->table();
            R.push_back({"Stock",false,true});
            for(std::size_t i=0;i<offered_.size();++i){
                const int place=offered_[i];
                if(place<0){R.push_back({"(take out)",i==listCursor_});continue;}
                const auto& stone=game_.stock[std::size_t(place)];
                const int level=rules_.stones()->level(stone.kind,stone.points),most=rules_.stones()->levels(stone.kind);
                R.push_back({padded(named(table,stone.kind,capital(std::string(table))),22)+(level>=most?"Master":"Lv "+std::to_string(level)+"/"+std::to_string(most)),i==listCursor_});
                if(i==listCursor_)out.note=help(table,stone.kind);
            }
            out.keys="Up Down: choose   Enter: put in   Backspace: close the list";
        }
    }
    if(!said_.empty())out.note=said_;
    return out;
}
}
