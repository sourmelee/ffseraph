#include "menu.h"
#include <algorithm>
#include <ctime>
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
// The cell above, below or beside another of `many` cells that stand `columns` side by side.
std::size_t cell(std::size_t at,Menu::Key key,std::size_t many,int columns){
    if(key==Menu::Key::left)return stepped(at,-1,many);
    if(key==Menu::Key::right)return stepped(at,1,many);
    if(many==0)return 0;
    const auto wide=std::size_t(std::max(1,columns)),rows=(many+wide-1)/wide,column=at%wide;
    std::size_t row=at/wide;
    do row=stepped(row,key==Menu::Key::up?-1:1,rows);while(row*wide+column>=many);
    return row*wide+column;
}
constexpr int cheatPoints=20;
constexpr std::string_view forOne[]={"status","equipment","materia","magic","jobs","junction","limit","abilities"}; // pages about one of the party
bool aboutOne(std::string_view page){return std::find(std::begin(forOne),std::end(forOne),page)!=std::end(forOne);}
}

Menu::Menu(const Module& module,std::uint32_t chance):module_(module),rules_(module.ruleset,module.tables),game_(rules_.newGame(chance)){
    for(const auto name:module.ruleset.of("menus"))entries_.emplace_back(name);
    if(entries_.empty())throw std::runtime_error("The module \""+module.title+"\" names no page for its menu.");
    for(std::size_t i=0;i<game_.characters.size()&&!byCommand_;++i)try{byCommand_=rules_.worth(game_,int(i)).abilities.listsByCommand;break;}catch(const std::exception&){} // the page of the one who is wrong says so
    game_.savePoint=cheat("everything"); // the maps have no save points yet: what needs one can be tried with the cheat
    if(const auto* actions=rules_.actions();actions&&cheat("everything"))for(std::size_t i=0;i<actions->battles();++i)if(!actions->about(i).empty())battles_.push_back(i);
    // The page of battles begins where the module has the most to show: with the longest row of battles it has every
    // picture for, of those who wait there and of the place. Those are the battles of its chapter.
    const auto pictured=[&](std::string_view table,std::string_view column,int number){
        const auto* t=module.tables.find(table);const auto* whose=t?t->find(column):nullptr;
        for(std::size_t k=0;whose&&k<t->rows;++k)if(whose->number(k)==number)return true;
        return false;
    };
    for(std::size_t i=0,longest=0,row=0;i<battles_.size();++i){
        const auto who=rules_.actions()->waiting(battles_[i]);
        const bool whole=pictured("backdrops","ground",rules_.actions()->ground(battles_[i]))&&std::all_of(who.begin(),who.end(),[&](int monster){return pictured("monster_pictures","monster",monster);});
        row=whole?row+1:0;
        if(row>longest){longest=row;fought_=i+1-row;}
    }
}
std::string Menu::word(std::string name){return capital(std::move(name));}
std::string_view Menu::eventName(Event event){
    switch(event){
    case Event::move:return "move";
    case Event::ok:return "ok";
    case Event::refused:return "refused";
    case Event::back:return "back";
    case Event::used:return "used";
    case Event::worn:return "worn";
    case Event::none:break;
    }
    return {};
}
std::vector<Menu::Cheat> Menu::cheats() const {
    std::vector<Cheat> out;
    if(cheat("everything")){
        out.push_back(Cheat::everything);
        if(rules_.guardians())out.push_back(Cheat::teach);
        if(rules_.cells()&&rules_.jobs())out.push_back(Cheat::abilities);
        out.push_back(Cheat::halve);
        if(rules_.refining()||makesThings())out.push_back(Cheat::room);
        if(rules_.levels()&&rules_.levels()->gains())out.push_back(Cheat::level);
        if(rules_.jobs())out.push_back(Cheat::jobLevel);
        if(rules_.limit())out.push_back(Cheat::limits);
        if(rules_.shops()){out.push_back(Cheat::gil);out.push_back(Cheat::shops);}
        if(rules_.remodel())out.push_back(Cheat::remodel);
        if(rules_.abilities())out.push_back(Cheat::points);
        if(!battles_.empty())out.push_back(Cheat::battles);
        if(rules_.encounters())out.push_back(Cheat::peace);
        if(setThroughWalls)out.push_back(Cheat::throughWalls);
        if(jukebox&&!jukebox->songs().empty())out.push_back(Cheat::songs);
        if(harbour&&!harbour->vehicles().empty())out.push_back(Cheat::vehicles);
    }
    if(cheat("party")){
        if(rules_.parties()){out.push_back(Cheat::lead);out.push_back(Cheat::unite);}
        out.push_back(Cheat::party);
    }
    return out;
}
std::string_view Menu::cheatName(Cheat cheat){
    switch(cheat){
    case Cheat::everything:return "Everything";
    case Cheat::teach:return "Teach the guardians";
    case Cheat::abilities:return "Teach abilities";
    case Cheat::halve:return "Halve HP and MP";
    case Cheat::room:return "Make room";
    case Cheat::level:return "Level up";
    case Cheat::jobLevel:return "Job level up";
    case Cheat::limits:return "Limits";
    case Cheat::gil:return "Gil";
    case Cheat::shops:return "Shops";
    case Cheat::remodel:return "Remodel";
    case Cheat::points:return "Learn from what is worn";
    case Cheat::battles:return "Battles";
    case Cheat::peace:return "Battles on the way";
    case Cheat::throughWalls:return "Walk through walls";
    case Cheat::songs:return "Songs";
    case Cheat::vehicles:return "Vehicles";
    case Cheat::lead:return "The other party";
    case Cheat::unite:return "Both parties together";
    case Cheat::party:break;
    }
    return "Party";
}
std::string Menu::cheatHelp(Cheat cheat) const {
    switch(cheat){
    case Cheat::everything:
        return std::string("Fills the bag with every item")+(rules_.stones()?", and the stock with one stone of each kind":"")+
            (rules_.jobs()?"; every job can be taken"+(rules_.jobs()->raises().empty()?std::string():", with "+std::string(rules_.jobs()->raises())+" to raise them"):"")+
            (rules_.guardians()?"; every guardian comes, and everybody holds spells":"")+(rules_.refining()?"; every card is there, and every shop can be called":"")+".";
    case Cheat::teach:return "Every guardian you have learns all it can come to.";
    case Cheat::abilities:return "Everybody in the party learns the abilities of all their jobs and every spell.";
    case Cheat::halve:return "Leaves the party half its HP and MP, so that there is something to heal.";
    case Cheat::room:return rules_.refining()?"Leaves half of every thing, spell and card, so that there is room for what is refined.":"Leaves half of every thing in the bag, so that there is room for what is bought and made.";
    case Cheat::level:return "Everybody in the party gains the experience for their next level.";
    case Cheat::jobLevel:return "Everybody in the party gains the "+std::string(rules_.jobs()->gathers())+" for the next level of the job they have.";
    case Cheat::limits:return "Teaches everybody all their limit breaks and fills every gauge.";
    case Cheat::gil:return "Fills the purse.";
    case Cheat::shops:return "Lists every shop of the game; each can be opened from here.";
    case Cheat::remodel:return "Opens the shop that makes what is worn into another, from things of the bag.";
    case Cheat::points:return "Everybody in the party gains "+std::to_string(cheatPoints)+" "+std::string(rules_.abilities()->gathers())+", as after a battle: each thing worn gives them to what it teaches.";
    case Cheat::battles:return "Lists every battle of the game; each can be fought from here.";
    case Cheat::peace:return game_.peace?"None come now while the party walks. OK lets them come again.":"They come while the party walks. OK keeps them away; what waits at a place still waits.";
    case Cheat::throughWalls:return throughWalls&&throughWalls()?"Walls do not stop the party now. OK lets walls stop you again.":"Walls stop the party. OK lets you walk through walls; the map's edge still stops you.";
    case Cheat::songs:return "Lists the songs of the game that can be heard; each can be played from here.";
    case Cheat::vehicles:return "Lists what the party can ride, sail and fly in this game; each can be called to where one stands.";
    case Cheat::lead:{
        const int next=waitingParty();
        return next<0?"Nobody is in another party.":"Leads "+named(rules_.parties()->table(),next,"party")+", with a bag of their own, as the story does from chapter to chapter.";
    }
    case Cheat::unite:return "As late in the story: everybody goes along, all bags become one, and what a party has learned together everybody knows.";
    case Cheat::party:break;
    }
    return "Opens Order, where anybody can take any place.";
}
const BagPlace* Menu::lying() const {
    std::size_t at=0;
    for(const auto& place:game_.bag)if(place.number>=0&&at++==cursor_)return &place;
    return nullptr;
}
std::vector<SpellList> Menu::spellLists() const {
    const int who=character();
    try{if(who>=0)return rules_.worth(game_,who).abilities.lists;}catch(const std::exception&){} // the status page says what the rules refuse
    return {};
}
std::vector<Menu::Known> Menu::spells() const {
    std::vector<Known> out;
    const int who=character();
    if(who<0)return out;
    if(byCommand()){
        const auto lists=spellLists();
        if(command_<lists.size())for(const auto& s:lists[command_].places)out.push_back({lists[command_].table,s?lists[command_].first+s->number:-1,s.value_or(Spell{})});
        return out;
    }
    try{
        const auto w=rules_.worth(game_,who);
        for(const auto& list:w.abilities.lists)for(const auto& s:list.places)if(s)out.push_back({list.table,list.first+s->number,*s});
    }catch(const std::exception&){} // the status page says what the rules refuse
    return out;
}
bool Menu::spreads() const {
    if(page_!="magic"||!rules_.uses())return false;
    const auto all=spells();
    return cursor_<all.size()&&all[cursor_].spell.all&&rules_.uses()->spreads(all[cursor_].row);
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
std::size_t Menu::places() const {
    std::size_t n=game_.party.size();
    while(n>rules_.fighting(game_)&&game_.party[n-1]<0)--n;
    return n;
}
int Menu::character() const {
    if(page_=="refine"||page_=="remodel"){const auto all=takers();return taker_<all.size()?all[taker_]:-1;}
    const auto there=members();
    return aboutOne(page_)&&who_<there.size()?game_.party[std::size_t(there[who_])]:-1;
}
std::vector<std::pair<int,Socket>> Menu::sockets() const {
    const int who=character();
    return who<0||!rules_.sockets()?std::vector<std::pair<int,Socket>>{}:rules_.sockets()->sockets(game_.characters[std::size_t(who)]);
}
std::string Menu::named(std::string_view table,long long row,std::string_view otherwise) const {
    if(row<0)return std::string(otherwise);
    if(table=="characters")if(auto own=game_.called(std::size_t(row));!own.empty())return own; // what the player calls them
    const auto name=rules_.name(table,row);
    return name.empty()?std::string(otherwise)+" "+std::to_string(row):name;
}
std::string Menu::help(std::string_view table,long long row) const {
    const auto* t=module_.tables.find(table);
    const auto* column=t?t->find("help"):nullptr;
    return row>=0&&column&&column->kind==ColumnKind::text&&std::size_t(row)<t->rows?column->text(std::size_t(row)):std::string();
}
std::string Menu::taught(const Lesson& lesson) const {
    const auto* door=rules_.jobs();
    switch(lesson.kind){
    case Lesson::Kind::ability:return named(door->abilities(),lesson.row,"Ability");
    case Lesson::Kind::spell:return named(door->spells(),lesson.row,"Spell");
    case Lesson::Kind::slot:return "Ability cell";
    case Lesson::Kind::other:return "Unknown ("+std::to_string(lesson.row)+")";
    case Lesson::Kind::nothing:break;
    }
    return {};
}
std::size_t Menu::rows() const {
    if(choosing_)return members().size();
    if(page_.empty())return entries_.size();
    if(page_=="equipment")return rules_.equipment()->places().size();
    if(page_=="materia")return sockets().size();
    if(page_=="items")return std::size_t(std::count_if(game_.bag.begin(),game_.bag.end(),[](const BagPlace& p){return p.number>=0;}));
    if(page_=="order")return arrangesPlaces()?places():game_.party.size();
    if(page_=="cheats")return cheats().size();
    if(page_=="magic")return onCommands()?spellLists().size():spells().size();
    if(page_=="config")return options.size();
    if(page_=="jobs")return jobs().size();
    if(onCells())return cells().size();
    if(page_=="gf")return guardians().size();
    if(page_=="junction"){
        if(leaf_==0)return guardians().size();
        if(leaf_==2)return stands().size();
        const auto open=rules_.junction()->opened(game_,character());
        return open.commands+open.abilities;
    }
    if(page_=="limit")return std::size_t(rules_.limit()->tiers());
    if(page_=="shops")return shops().size();
    if(page_=="songs")return jukebox?jukebox->songs().size():0;
    if(page_=="vehicles")return harbour?harbour->vehicles().size():0;
    if(page_=="battles")return battles_.size();
    if(page_=="ability")return services().size();
    if(page_=="refine")return recipes().size();
    if(page_=="remodel")return remodels().size();
    if(page_=="shop")return wares().size();
    if(page_=="abilities")return learnables().size();
    if(page_=="save")return slots_.size();
    return 0;
}
int Menu::columns() const {
    if(byCommand()&&!list_&&!choosing_){
        const auto lists=onCommands()?std::vector<SpellList>{}:spellLists();
        return command_<lists.size()?std::max(1,lists[command_].columns):1;
    }
    return list_||choosing_?1:page_.empty()?std::max(1,entryColumns):page_=="jobs"?4:page_=="items"||page_=="magic"||(page_=="abilities"&&!onCells())||page_=="ability"||(page_=="shop"&&shopping_.selling)?2:1;
}
bool Menu::stand(std::size_t line){
    if(page_=="shop"){ // a pointer goes from the bar into the list, but not past a question
        if(shopping_.asking||line>=rows())return false;
        shopping_.bar=-1;cursor_=line;
        return true;
    }
    if((page_=="refine"&&refining_.asking)||line>=(list_?offered_.size():rows()))return false;
    if(!list_&&onCells()&&cells()[line].kind==CellsDoor::Place::Kind::covered)return false; // it belongs to the one above it
    if(!list_&&onCommands()){command_=line;return true;}
    (list_?listCursor_:choosing_?who_:page_.empty()?entry_:cursor_)=line;
    if(!list_)bar_=false; // a pointer went into the page
    return true;
}
bool Menu::onCells() const {return page_=="abilities"&&rules_.cells();}
bool Menu::built(std::string_view page) const {
    return page=="status"||page=="order"||page=="cheats"||(page=="equipment"&&rules_.equipment())||
        (page=="materia"&&rules_.sockets()&&rules_.stones())||(page=="items"&&rules_.bag())||(page=="magic"&&rules_.uses())||(page=="jobs"&&rules_.jobs())||(page=="config"&&!options.empty())||(page=="abilities"&&(rules_.cells()||rules_.abilities()))||
        (page=="limit"&&rules_.limit())||(page=="gf"&&rules_.guardians())||(page=="junction"&&rules_.junction()&&rules_.stocks())||(page=="save"&&saves)||(page=="ability"&&rules_.refining());
}
int Menu::leaves() const {
    if(page_=="junction")return rules_.guardians()?3:1;
    if(page_=="status")return rules_.junction()&&rules_.guardians()?3:2;
    return 1;
}
std::vector<int> Menu::guardians() const {
    std::vector<int> out;
    for(std::size_t i=0;i<game_.guardians.size();++i)if(game_.guardians[i].here)out.push_back(int(i));
    return out;
}
std::vector<int> Menu::stands() const {
    std::vector<int> out;
    const auto* door=rules_.junction();
    if(!door||character()<0)return out;
    const auto open=door->opened(game_,character()).places;
    for(const int place:door->order())if(open[std::size_t(place)])out.push_back(place);
    if(!out.empty())for(std::size_t i=0;i<door->wishes().size();++i)out.push_back(-1-int(i));
    return out;
}
std::size_t Menu::spellPlace() const {
    std::size_t at=0;
    const auto& all=game_.characters.at(std::size_t(character())).heldSpells;
    for(std::size_t i=0;i<all.size();++i)if(all[i].spell>=0&&at++==cursor_)return i;
    return all.size();
}
std::string Menu::change(Game& game,int what) const {
    const int who=character();
    if(page_=="equipment")return rules_.wear(game,who,cursor_,what);
    return leaf_==1?rules_.set(game,who,cursor_,what,before_):rules_.junction(game,who,std::size_t(stands()[cursor_]),what,before_);
}
std::optional<Character> Menu::tried() const {
    if(!list_||listCursor_>=offered_.size()||(page_!="equipment"&&page_!="junction"))return std::nullopt;
    Game game=game_;
    if(!change(game,offered_[listCursor_]).empty())return std::nullopt;
    return game.characters[std::size_t(character())];
}
bool Menu::usable(const BagPlace& place) const {
    const auto* uses=rules_.uses();
    const auto* kind=uses&&rules_.bag()?rules_.bag()->kindOf(place.number):nullptr;
    if(kind&&kind->table=="items"&&rules_.remodel()&&!rules_.remodel()->shows(place.number-kind->first).empty())return true; // a magazine
    return kind&&kind->table==uses->table()&&uses->offers(place.number-kind->first)&&uses->lacks(place.number-kind->first).empty();
}
void Menu::enter(const std::string& page){
    event_=Event::refused;
    if(!built(page)){said_="The page \""+capital(page)+"\" is not built yet.";return;}
    if(aboutOne(page)&&members().empty()){said_="Nobody is in the party.";return;}
    event_=Event::ok;
    who_=std::min(who_,members().empty()?0:members().size()-1);
    // Whose? Asked on the first page, where the party stands.
    if(aboutOne(page)&&!choosing_&&members().size()>1){choosing_=true;return;}
    page_=page;cursor_=0;leaf_=0;list_=choosing_=calling_=anybody_=false;
    if(page_=="junction"){
        before_=game_.characters[std::size_t(character())];
        if(!rules_.guardians())leaf_=2; // direct spell junctions have no guardian or command pages
    }
    if(page_=="jobs"){bar_=true;jobAct_=JobAct::change;look();}
    if(page_=="equipment"){bar_=false;wearOrder_=0;}
    if(byCommand()){bar_=true;command_=0;}
    newJob_=false;
    if(onCells())toCells();
    if(page_=="save"){
        readSlots();
        // On the place used last; else on the newest save.
        std::uint64_t newest=0;
        if(slot_>=slots_.size()||!slots_[slot_].there)for(std::size_t i=0;i<slots_.size();++i)
            if(slots_[i].card&&slots_[i].card->savedAt>newest){newest=slots_[i].card->savedAt;slot_=i;}
        cursor_=slot_<slots_.size()?slot_:0;
    }
}
void Menu::readSlots(){slots_=saves->slots();}
bool Menu::openPage(const std::string& page){
    if(!built(page)||(aboutOne(page)&&members().empty()))return false;
    list_=choosing_=false;asks_=Asks::nothing;said_.clear();
    enter(page);
    alone_=page_==page;
    if(alone_)choosing_=false;
    return alone_;
}
void Menu::toLoad(){
    if(!saves)return;
    list_=choosing_=false;asks_=Asks::nothing;said_.clear();
    enter("save");
    loads_=true;
}
std::string Menu::deed(int offered) const {
    switch(Deed(offered)){
    case Deed::save:return "Save over it";
    case Deed::load:return "Load";
    case Deed::erase:return "Delete";
    case Deed::keep:return "Keep it";
    case Deed::sure:return "Delete it for good";
    }
    return {};
}
std::string Menu::clock(std::uint32_t seconds){
    const auto minutes=seconds/60;
    return std::to_string(minutes/60)+":"+(minutes%60<10?"0":"")+std::to_string(minutes%60);
}
std::string Menu::date(std::uint64_t savedAt){
    const auto at=std::time_t(savedAt);
    std::tm there{};
#ifdef _WIN32
    if(localtime_s(&there,&at)!=0)return {};
#else
    if(!localtime_r(&at,&there))return {};
#endif
    char text[32];
    return std::strftime(text,sizeof text,"%Y-%m-%d %H:%M",&there)?text:"";
}
void Menu::store(Deed deed){
    event_=Event::refused;
    if(deed==Deed::keep){list_=false;event_=Event::back;return;}
    if(deed==Deed::erase){ // it cannot be undone, so it is asked again
        offered_={int(Deed::keep),int(Deed::sure)};
        listCursor_=0;event_=Event::ok;
        return;
    }
    const auto number=std::to_string(cursor_+1);
    said_=deed==Deed::save?saves->save(cursor_,rules_,game_):deed==Deed::load?saves->load(cursor_,rules_,game_):saves->erase(cursor_);
    const bool done=said_.empty();
    if(done&&deed==Deed::load){ // the game goes on from there
        loads_=alone_=false;
        slot_=cursor_;list_=false;left_=true;page_.clear();cursor_=0;who_=0;leaf_=0;bar_=false;asks_=Asks::nothing;partner_=-1;
        event_=Event::used;
        return;
    }
    readSlots();
    list_=false;
    if(!done)return;
    slot_=cursor_;
    said_=deed==Deed::save?"Saved in slot "+number+".":"Deleted.";
    event_=Event::used;
}
std::vector<std::pair<int,OwnAbility>> Menu::learnables() const {
    const int who=page_=="abilities"&&rules_.abilities()?character():-1;
    return who<0?std::vector<std::pair<int,OwnAbility>>{}:rules_.abilities()->list(game_.characters[std::size_t(who)]);
}
int Menu::freeCurrency() const {
    const int who=character();
    if(who<0||!rules_.abilities())return 0;
    try{return rules_.abilities()->left(game_.characters[std::size_t(who)],rules_.worth(game_,who));}catch(const std::exception&){return 0;}
}
std::vector<CellsDoor::Place> Menu::cells() const {
    const int who=onCells()?character():-1;
    return who<0?std::vector<CellsDoor::Place>{}:rules_.cells()->places(game_.characters[std::size_t(who)]);
}
void Menu::toCells(){
    const auto all=cells();
    cursor_=0;
    while(cursor_<all.size()&&all[cursor_].kind!=CellsDoor::Place::Kind::open)++cursor_;
    if(cursor_>=all.size())cursor_=0;
    lets_=character()<0?CellsDoor::Lets{}:rules_.cells()->lets(game_.characters[std::size_t(character())]);
}
bool Menu::leaveCells(){
    if(!rules_.equipment()||!rules_.equipment()->changes()||character()<0)return false;
    const bool taken=newJob_;
    if(!taken&&rules_.cells()->lets(game_.characters[std::size_t(character())])==lets_)return false;
    newJob_=false;
    dress(taken?"Equipment optimized for the new job.":"Equipment updated for the new abilities.");
    return page_=="equipment"; // else the card has no page for it: the cells are left as always
}
void Menu::dress(const std::string& said){
    said_=rules_.strongest(game_,character());
    event_=said_.empty()?Event::worn:Event::refused;
    if(said_.empty())said_=said;
    if(std::find(entries_.begin(),entries_.end(),"equipment")==entries_.end())return;
    page_="equipment";cursor_=0;wearOrder_=0;leaf_=0;list_=bar_=false;
}
std::string Menu::wearOrder() const {
    const auto all=arranges()?rules_.equipment()->orders(cursor_):std::vector<std::string_view>{};
    return all.empty()?std::string():std::string(all[std::size_t(wearOrder_)%all.size()]);
}
bool Menu::press(WearAct act){
    if(!arranges()||(list_&&act!=WearAct::order))return true;
    said_.clear();event_=Event::worn;
    wearAct_=act;
    if(act==WearAct::order){
        event_=Event::move;
        wearOrder_=int(stepped(std::size_t(wearOrder_),1,std::max<std::size_t>(1,rules_.equipment()->orders(cursor_).size())));
        if(list_){offered_=offers();listCursor_=offered_.size()>1&&offered_[0]<0?1:0;}
        return true;
    }
    said_=act==WearAct::strongest?rules_.strongest(game_,character()):rules_.undress(game_,character());
    if(said_.empty())said_=act==WearAct::strongest?"Equipment optimized.":"Equipment removed.";
    else event_=Event::refused;
    return true;
}
void Menu::sortCells(){
    cellOrder_=int(stepped(std::size_t(cellOrder_),1,rules_.cells()->orders().size()));
    event_=Event::move;
    if(!list_)return;
    offered_=rules_.cells()->offers(game_.characters[std::size_t(character())],cellOrder_);
    offered_.insert(offered_.begin(),-1);
    listCursor_=0;
}
void Menu::setCell(int ability){
    const auto* door=rules_.cells();
    const int who=character();
    const auto& c=game_.characters[std::size_t(who)];
    event_=Event::refused;
    if(ability<0&&cells()[cursor_].ability<0){said_="This cell is empty.";return;}
    if(ability>=0&&door->active(c,ability)){said_="This ability or a stronger rank is already active.";return;}
    Game tried=game_;
    const int at=rules_.place(tried,who,cursor_,ability);
    if(at<0){said_="This ability does not fit.";return;}
    // Something else may be worn with it, so all that is worn must be able to come off.
    if(rules_.equipment()&&!(door->lets(tried.characters[std::size_t(who)])==door->lets(c))&&!rules_.equipment()->canHoldAll(game_,who)){said_="The bag has no room for what is worn now.";return;}
    game_=std::move(tried);
    event_=Event::worn;
    cursor_=std::size_t(at);
    list_=false;
}
std::vector<int> Menu::jobs() const {
    const int who=page_=="jobs"&&rules_.jobs()?character():-1;
    return who<0?std::vector<int>{}:rules_.jobs()->offers(game_,game_.characters[std::size_t(who)]);
}
int Menu::job() const {
    const auto all=jobs();
    return cursor_<all.size()?all[cursor_]:-1;
}
void Menu::look(){
    auto& c=game_.characters[std::size_t(character())];
    if(!rules_.jobs()->changes(c))said_="This character cannot change jobs.";
    else said_=rules_.jobs()->mastered(c);
}
bool Menu::press(JobAct act){
    if(page_!="jobs"||(act==JobAct::raise&&rules_.jobs()->raises().empty()))return true;
    said_.clear();event_=Event::ok;
    jobAct_=act;list_=false;bar_=true;
    if(jobs().empty())look();
    else bar_=false;
    return true;
}
int Menu::waitingParty() const {
    if(rules_.parties())for(std::size_t i=1;i<game_.parties.size();++i){
        const auto at=(std::size_t(game_.led)+i)%game_.parties.size();
        const auto& there=game_.parties[at];
        if(std::any_of(there.begin(),there.end(),[](int who){return who>=0;}))return int(at);
    }
    return -1;
}
void Menu::leadOther(){
    const int next=waitingParty();
    if(next<0){said_="Nobody is in another party.";event_=Event::refused;return;}
    rules_.lead(game_,std::size_t(next));
    if(std::size_t(next)<rules_.parties()->bags())rules_.carry(game_,std::size_t(next));
    who_=0;
    std::string there;
    for(const int place:members())there+=(there.empty()?"":", ")+named("characters",game_.party[std::size_t(place)],"Character");
    said_=named(rules_.parties()->table(),next,"Party")+": "+there+".";
}
// As the story brings them together: the first party is led, the bags become one, and the others come in the order they are counted.
void Menu::uniteParties(){
    if(waitingParty()<0){said_="They are together already.";event_=Event::refused;return;}
    rules_.lead(game_,0);
    rules_.unite(game_);
    std::size_t left=0;
    for(std::size_t i=1;i<game_.parties.size();++i){
        std::vector<int> come;
        for(const int who:game_.parties[i])if(who>=0)come.push_back(who);
        std::sort(come.begin(),come.end());
        for(int& who:game_.parties[i])who=-1;
        for(const int who:come){
            rules_.join(game_,who);
            if(!rules_.parties()->join(game_,{who,-1})){game_.parties[i][std::size_t(std::find(game_.parties[i].begin(),game_.parties[i].end(),-1)-game_.parties[i].begin())]=who;++left;}
        }
    }
    who_=0;
    said_="They go on together, "+std::to_string(members().size())+" of them, with one bag."+(left?" "+std::to_string(left)+" found no place and wait.":"")+" Order says who fights.";
}
void Menu::gain(Cheat what){
    std::string told;
    int risen=0;
    for(const int place:members()){
        const int who=game_.party[std::size_t(place)];
        auto& c=game_.characters[std::size_t(who)];
        if(what==Cheat::level){
            const auto* levels=rules_.levels();
            if(c.level>=levels->topLevel())continue;
            const auto next=levels->experience(c.row,c.level);
            if(!levels->gain(c,next>c.experience?next-c.experience:0,[&]{return game_.throwDice(8);}))continue;
            told+=(risen++?", ":"")+named("characters",who,"Character")+" "+std::to_string(c.level);
        }else if(what==Cheat::points){
            const auto before=rules_.abilities()->list(c);
            const auto learnt=rules_.gather(game_,who,cheatPoints);
            const auto after=rules_.abilities()->list(c);
            bool more=false;
            for(std::size_t i=0;i<before.size();++i)more|=before[i].second.points!=after[i].second.points;
            if(!more)continue;
            told+=(risen++?"; ":"")+named("characters",who,"Character");
            bool first=true;
            for(const auto& [at,ability]:after)if(std::find(learnt.begin(),learnt.end(),at)!=learnt.end()){told+=(first?" learned ":", ")+named(ability.table,ability.row,"ability");first=false;}
        }else{
            const auto* door=rules_.jobs();
            if(c.job<0||std::size_t(c.job)>=c.jobs.size()||!door->hasLevels(c.job))continue;
            const auto& state=c.jobs[std::size_t(c.job)];
            const auto got=door->gain(c,std::max(0,door->cost(c.job,state.level)-state.points));
            if(!got.levels)continue;
            told+=(risen++?"; ":"")+named("characters",who,"Character")+": "+named(door->table(),c.job,"job")+" "+std::to_string(state.level);
            for(const auto& lesson:got.learned)if(const auto name=lesson.kind==Lesson::Kind::ability?named(door->abilities(),lesson.row,"ability"):
                lesson.kind==Lesson::Kind::spell?named(door->spells(),lesson.row,"spell"):std::string();!name.empty())told+=", learned "+name;
        }
    }
    said_=risen?what==Cheat::points?"+"+std::to_string(cheatPoints)+" "+std::string(rules_.abilities()->gathers())+": "+told+".":told+".":what==Cheat::level?"Nobody can rise further.":what==Cheat::points?"Nobody wears something with more to teach.":"Nobody has a job that can rise: take one, or raise its cap, on the page Jobs.";
    event_=risen?Event::used:Event::refused;
}
std::vector<int> Menu::offers() const {
    std::vector<int> out;
    const int who=character();
    if(page_=="equipment"){
        const auto& c=game_.characters[std::size_t(who)];
        const auto& place=rules_.equipment()->places()[cursor_];
        const auto* door=rules_.equipment();
        if(door->changes()){
            std::vector<int> there;
            for(const auto& one:game_.bag)if(one.number>=0&&one.count>0)if(const auto* kind=rules_.bag()->kindOf(one.number);kind&&kind->table==place.table)there.push_back(one.number-kind->first);
            there=door->among(c,cursor_,there);
            door->sort(there,cursor_,wearOrder_);
            if(c.worn[cursor_]>=0&&door->mayWearNow(c,cursor_,-1))out.push_back(-1);
            out.insert(out.end(),there.begin(),there.end());
            return out;
        }
        if(place.mayBeEmpty&&c.worn[cursor_]>=0)out.push_back(-1);
        for(int row=0;row<int(rules_.equipment()->count(cursor_));++row){
            if(row==c.worn[cursor_]||!door->mayWearNow(c,cursor_,row))continue;
            if(!rules_.equipment()->fromBag()?cheat("everything")&&!rules_.name(place.table,row).empty():rules_.bag()?rules_.bag()->count(game_,rules_.bag()->number(place.table,row))>0:!rules_.name(place.table,row).empty())out.push_back(row);
        }
    }else if(page_=="junction"){
        const auto& c=game_.characters[std::size_t(who)];
        if(cursor_>=rows())return out;
        if(leaf_==1){
            const auto open=rules_.junction()->opened(game_,who);
            if((cursor_<open.commands?c.setCommands[cursor_]:c.setAbilities[cursor_-open.commands])>=0)out.push_back(-1);
            for(const int one:rules_.junction()->offers(game_,who,cursor_))out.push_back(one);
        }else if(const int place=leaf_==2?stands()[cursor_]:-1;place>=0){
            if(c.junctions[std::size_t(place)]>=0)out.push_back(-1);
            for(const auto& held:c.heldSpells)if(held.spell>=0&&held.spell!=c.junctions[std::size_t(place)]&&rules_.junction()->fits(held.spell,std::size_t(place)))out.push_back(held.spell);
        }
    }else if(page_=="gf"){
        if(const auto all=guardians();cursor_<all.size())for(const auto& one:rules_.guardians()->list(game_,all[cursor_]))out.push_back(one.ability);
    }else if(page_=="materia"){
        const auto all=sockets();
        if(all.empty())return out;
        if(game_.characters[std::size_t(who)].stones[std::size_t(all[cursor_].first)].kind>=0)out.push_back(-1);
        for(std::size_t k=0;k<game_.stock.size();++k)if(game_.stock[k].kind>=0)out.push_back(int(k));
    }else if(arrangesPlaces()){
        for(std::size_t i=0;i<places();++i)out.push_back(int(i));
    }else if(page_=="order"){
        const int there=game_.party[cursor_];
        if(cheat("party")){
            for(std::size_t row=0;row<game_.characters.size();++row)if(int(row)!=there)out.push_back(int(row));
            if(there>=0&&members().size()>1)out.push_back(-1);
        }else for(const int place:members())if(game_.party[std::size_t(place)]!=there)out.push_back(game_.party[std::size_t(place)]);
    }
    return out;
}
void Menu::open(){
    const int who=character();
    offered_=offers();everybody_=false;asks_=Asks::nothing;
    event_=Event::refused;
    if(page_=="equipment"){
        if(said_=rules_.equipment()->closed(game_.characters[std::size_t(who)],cursor_);!said_.empty())return;
        if(offered_.empty()){
            said_=rules_.equipment()->fromBag()?"The bag holds nothing else this character can wear as "+rules_.equipment()->places()[cursor_].name+".":
                rules_.remodel()?"Another "+rules_.equipment()->places()[cursor_].name+" is made in a junk shop.":
                "Another "+rules_.equipment()->places()[cursor_].name+" comes from a shop"+(rules_.shops()?".":", and shops are not built yet.");
            return;
        }
    }else if(page_=="junction"){
        if(!rows()){said_=leaf_==0?"There is no guardian yet.":"No guardian with this character opens a place.";return;}
        if(leaf_==0){
            said_=rules_.give(game_,who,guardians()[cursor_],before_);
            if(said_.empty())event_=Event::worn;
            return;
        }
        if(leaf_==2)if(const int place=stands()[cursor_];place<0){
            said_=rules_.automatic(game_,who,std::size_t(wish(place)),before_);
            if(said_.empty()){said_="Chosen automatically: "+rules_.junction()->wishes()[std::size_t(wish(place))]+".";event_=Event::worn;}
            return;
        }
        if(offered_.empty()){said_=leaf_==1?"No guardian with this character knows anything to set here.":"No spell this character holds gives anything here.";return;}
    }else if(page_=="gf"){
        if(offered_.empty()){said_=rows()?"It knows nothing yet.":"There is no guardian yet.";return;}
        const int learns=game_.guardians[std::size_t(guardians()[cursor_])].learning;
        event_=Event::ok;list_=true;
        listCursor_=std::size_t(std::find(offered_.begin(),offered_.end(),learns)-offered_.begin())%offered_.size();
        return;
    }else if(page_=="materia"){
        if(sockets().empty()){said_="Nothing worn has a socket.";return;}
        if(offered_.empty()){said_="The stock is empty.";return;}
    }else if(page_=="order"){
        if(offered_.empty()){said_="There is nobody else.";return;}
    }else if(page_=="config"){
        auto& option=options[cursor_];
        option.at=stepped(option.at,1,option.values.size());
        event_=Event::move;
        return;
    }else if(page_=="items"){
        const auto* place=lying();
        if(!place){said_="The bag is empty.";return;}
        const auto* uses=rules_.uses();
        if(!uses){said_="Using an item is not built for these rules yet.";return;}
        if(const auto* kind=rules_.bag()->kindOf(place->number);kind&&kind->table==uses->table())if(auto why=uses->lacks(place->number-kind->first);!why.empty()){said_=why;return;}
        if(!usable(*place)){said_="That cannot be used here.";return;}
        if(const int fresh=rules_.read(game_,place->number);fresh>=0){ // a magazine stays in the bag
            said_="It shows how to make:";
            const auto shown=rules_.remodel()->shows(place->number-rules_.bag()->kindOf(place->number)->first);
            for(const int row:shown)said_+=(row==shown.front()?" ":", ")+named(rules_.equipment()->places()[rules_.remodel()->place()].table,row,"something");
            said_+=fresh?".":". You knew that.";
            event_=Event::ok;
            return;
        }
        const int row=place->number-rules_.bag()->kindOf(place->number)->first;
        offered_=uses->onCharacters(row)?members():std::vector<int>{};everybody_=uses->forAll(row);
        if(uses->onGuardians(row))for(const int one:guardians())offered_.push_back(-2-one);
        if(offered_.empty()){said_=uses->onCharacters(row)?"Nobody is in the party.":"There is no guardian yet.";return;}
    }else if(page_=="magic"){
        const auto all=spells();
        if(onCommands()){ // into the list that is shown
            if(all.empty()){said_=spellLists().empty()?"There is no command of magic.":"No spell is known.";return;}
            bar_=false;cursor_=0;event_=Event::ok;
            return;
        }
        if(all.empty()){said_="No spell is known.";return;}
        if(byCommand()){
            if(all[cursor_].row<0){said_="There is no spell here.";return;}
            said_=rules_.stops(game_,character(),all[cursor_].spell,all[cursor_].row);
            if(!said_.empty())return;
        }
        if(!rules_.uses()->casts(all[cursor_].row)){said_="That spell is for battle only.";return;}
        offered_=members();
    }else if(onCells()){
        const auto all=cells();
        if(all.empty()){said_="There are no abilities or cells here.";return;}
        if(all[cursor_].kind!=CellsDoor::Place::Kind::open){said_="The job brings this ability. Choose a cell that can be changed.";return;}
        offered_=rules_.cells()->offers(game_.characters[std::size_t(character())],cellOrder_);
        offered_.insert(offered_.begin(),-1);
    }else if(page_=="jobs"){
        // A look at the job, taken with a second press; or the question whether it is worth a point.
        const auto* door=rules_.jobs();
        const int who=character(),wanted=job();
        auto& c=game_.characters[std::size_t(who)];
        if(wanted<0){look();return;}
        if(jobAct_==JobAct::change){
            if(wanted==c.job){said_="This character already has that job.";return;}
            offered_={wanted};leaf_=0;
        }else{
            auto tried=c;
            if(!door->raise(tried,wanted)){said_="This cap requires 1 "+std::string(door->raises())+" and a job with a cap below "+std::to_string(door->topLevel())+".";return;}
            offered_={1,0};
        }
    }else if(page_=="limit"){
        if(breaks(int(cursor_)+1).empty()){said_="No limit break of that level is known.";return;}
        offered_={int(cursor_)+1,-1};
    }else if(page_=="shops"){
        const auto all=shops();
        if(cursor_>=all.size()||!openShop(all[cursor_]))return;
        shopping_.alone=false;
        event_=Event::ok;
        return;
    }else if(page_=="ability"){
        const auto all=services();
        if(all.empty()){said_="No guardian has learned anything for the party yet.";return;}
        const auto& service=all[cursor_];
        if(service.kind==Service::Kind::itself){said_="It works by itself.";return;}
        if(service.kind==Service::Kind::remodels){remodelling("ability");return;}
        if(service.kind==Service::Kind::callsShops){
            calling_=true;
            if(shops().empty()){calling_=false;said_="The party has not been to a shop yet.";return;}
            page_="shops";cursor_=0;event_=Event::ok;
            return;
        }
        refining_={service.ability,false,1};
        page_="refine";cursor_=0;event_=Event::ok;
        const auto all_=takers();
        const auto leader=std::find(all_.begin(),all_.end(),members().empty()?-1:game_.party[std::size_t(members().front())]);
        taker_=leader==all_.end()?0:std::size_t(leader-all_.begin());
        return;
    }else if(page_=="battles"){
        const auto who=members();
        if(cursor_>=battles_.size()||std::none_of(who.begin(),who.end(),[&](int p){return game_.characters[std::size_t(game_.party[std::size_t(p)])].hp>0;})){said_="Nobody of the party can fight.";return;}
        wanted_=battles_[cursor_];fought_=cursor_;event_=Event::ok;
        return;
    }else if(page_=="songs"){
        if(jukebox&&cursor_<jukebox->songs().size())jukebox->play(cursor_); // without a sound of the menu over it
        return;
    }else if(page_=="vehicles"){
        if(harbour&&cursor_<harbour->vehicles().size()){said_=harbour->call(cursor_);event_=harbour->vehicles()[cursor_].here?Event::ok:Event::refused;}
        return;
    }else if(page_=="refine"){
        const auto all=recipes();
        if(all.empty()){said_="There is nothing here that it makes something of.";return;}
        Game tried=game_; // what stands in the way is said before it is asked how often
        said_=rules_.refine(tried,refining_.ability,all[cursor_],1,character());
        if(!said_.empty())return;
        refining_.asking=true;refining_.quantity=1;event_=Event::ok;
        return;
    }else if(page_=="remodel"){
        const auto all=remodels();
        if(all.empty()){said_="Nobody knows how to make anything for this character: a magazine shows it, or everything for it has to be there.";return;}
        Game tried=game_;
        said_=rules_.remodel(tried,character(),all[cursor_].row);
        if(!said_.empty())return;
        offered_={all[cursor_].row,-1};
    }else if(page_=="abilities"){ // set, or taken off, at once
        const auto all=learnables();
        if(all.empty()){said_="There is nothing to learn.";return;}
        const auto& [place,ability]=all[cursor_];
        if(!ability.settable){said_=ability.here()?"It can be used as it is; nothing has to be set.":"It is not learnt, and nothing worn gives it.";return;}
        said_=rules_.turn(game_,character(),place);
        if(said_.empty())event_=Event::worn;
        return;
    }else if(page_=="save"){
        if(slots_.empty())return;
        const auto& slot=slots_[cursor_];
        if(loads_){ // nothing of this game is to be kept
            if(slot.card)store(Deed::load);else{said_=slot.there?slot.problem:"Nothing is saved here.";event_=Event::refused;}
            return;
        }
        if(!slot.there){store(Deed::save);return;}
        offered_={int(Deed::save)};
        if(slot.card)offered_.push_back(int(Deed::load));
        offered_.push_back(int(Deed::erase));
    }else if(page_=="cheats"){
        const auto all=cheats();
        if(all.empty())return;
        event_=Event::ok;
        if(all[cursor_]==Cheat::everything){
            const auto [things,stones]=rules_.everything(game_);
            said_="Added: "+std::to_string(things)+" kinds of things to the bag";
            if(rules_.stones())said_+=", "+std::to_string(stones)+" stones to the stock";
            if(rules_.guardians())said_+=", "+std::to_string(rules_.everyGuardian(game_))+" guardians";
            if(rules_.stocks())said_+=", "+std::to_string(rules_.everySpell(game_))+" spells for everybody";
            if(rules_.jobs())said_+="; every job can be taken";
            if(rules_.refining())said_+=", "+std::to_string(rules_.everyCard(game_))+" cards";
            said_+=".";
        }else if(all[cursor_]==Cheat::teach){
            said_="Learned by the guardians: "+std::to_string(rules_.everyAbility(game_))+" abilities.";
        }else if(all[cursor_]==Cheat::abilities){
            int fresh=0;
            for(const int place:members())fresh+=rules_.teachAll(game_,game_.party[std::size_t(place)]);
            said_="Learned by the party: "+std::to_string(fresh)+" abilities and spells.";
        }else if(all[cursor_]==Cheat::halve){
            for(const int place:members()){
                auto& c=game_.characters[std::size_t(game_.party[std::size_t(place)])];
                try{const auto w=rules_.worth(game_,game_.party[std::size_t(place)]);c.hp=w.hp/2;c.mp=w.mp/2;}catch(const std::exception&){}
            }
            for(auto& g:game_.guardians)g.hp=(g.hp+1)/2;
            said_="HP and MP of the party are halved.";
        }else if(all[cursor_]==Cheat::room){
            rules_.leaveHalf(game_);
            said_=rules_.refining()?"Half of every thing, spell and card is left.":"Half of every thing is left.";
        }else if(all[cursor_]==Cheat::level||all[cursor_]==Cheat::jobLevel||all[cursor_]==Cheat::points)gain(all[cursor_]);
        else if(all[cursor_]==Cheat::limits){
            const int learned=rules_.everyLimit(game_);
            said_="Every limit gauge is full; "+std::to_string(learned)+(learned==1?" break was":" breaks were")+" learned.";
        }else if(all[cursor_]==Cheat::gil){
            game_.gil=std::max<std::uint32_t>(game_.gil,9999999);
            said_="The purse holds "+std::to_string(game_.gil)+" gil.";
        }else if(all[cursor_]==Cheat::shops){page_="shops";cursor_=0;calling_=false;
        }else if(all[cursor_]==Cheat::remodel){event_=Event::refused;remodelling("cheats");
        }else if(all[cursor_]==Cheat::battles){page_="battles";cursor_=std::min(fought_,battles_.size()-1);
        }else if(all[cursor_]==Cheat::peace){
            game_.peace=!game_.peace;
            said_=game_.peace?"No battle comes on the way now.":"Battles come on the way again.";
        }else if(all[cursor_]==Cheat::throughWalls){
            const bool next=!(throughWalls&&throughWalls());
            if(setThroughWalls)setThroughWalls(next);
            said_=next?"Walls no longer stop the party.":"Walls stop the party again.";
        }else if(all[cursor_]==Cheat::songs){page_="songs";cursor_=0;
        }else if(all[cursor_]==Cheat::vehicles){page_="vehicles";cursor_=0;
        }else if(all[cursor_]==Cheat::lead)leadOther();
        else if(all[cursor_]==Cheat::unite)uniteParties();
        else{page_="order";cursor_=0;anybody_=true;}
        return;
    }else return;
    event_=Event::ok;
    list_=true;listCursor_=arrangesPlaces()?cursor_:arranges()&&offered_.size()>1&&offered_[0]<0?1:0;
}
void Menu::choose(){
    if(page_=="save"){store(Deed(offered_[listCursor_]));return;}
    const int who=character(),what=offered_[listCursor_];
    if(asks_==Asks::whom){
        partner_=what;asks_=Asks::where;event_=Event::ok;
        const auto& theirs=game_.characters[std::size_t(partner_)].heldSpells;
        offered_.assign(1,-1); // all there are
        listCursor_=0;
        for(std::size_t i=0;i<theirs.size();++i)if(theirs[i].spell>=0)offered_.push_back(int(i));
        for(std::size_t i=0;i<theirs.size();++i)if(theirs[i].spell<0){offered_.push_back(int(i));listCursor_=offered_.size()-1;break;} // and one empty place
        return;
    }
    if(asks_==Asks::where){
        said_=what<0?rules_.giveAll(game_,who,partner_):rules_.exchange(game_,who,spellPlace(),partner_,std::size_t(what));
        event_=said_.empty()?Event::worn:Event::refused;
        if(said_.empty()){list_=false;asks_=Asks::nothing;cursor_=std::min(cursor_,rows()?rows()-1:0);}
        return;
    }
    if(page_=="gf"){
        const int one=guardians()[cursor_];
        event_=Event::refused;
        if(game_.guardians[std::size_t(one)].knows[std::size_t(what)]){said_="It knows that already.";return;}
        said_=rules_.learn(game_,one,what);
        if(said_.empty()){event_=Event::worn;list_=false;said_="It learns that now: "+named(rules_.guardians()->abilities(),what,"Ability")+".";}
        return;
    }
    if(page_=="items"||page_=="magic"){ // the list stays open: often one is not enough
        if(page_=="items"){
            const auto thing=*lying();
            said_=what<0?rules_.useOnGuardian(game_,thing.number,guardian(what)):rules_.use(game_,thing.number,std::size_t(what));
            if(said_.empty()){
                const int left=rules_.bag()->count(game_,thing.number);
                said_=left?"Used; "+std::to_string(left)+" left.":"Used; that was the last.";
                event_=Event::used;
                if(!left){list_=false;cursor_=std::min(cursor_,rows()?rows()-1:0);}
            }else event_=Event::refused;
        }else{
            const auto spell=spells()[cursor_];
            const auto caster=std::size_t(members()[who_]);
            said_=rules_.cast(game_,caster,spell.spell,spell.row,std::size_t(what),everybody_);
            event_=said_.empty()?Event::used:Event::refused;
            if(said_.empty()){
                said_=named(spell.table,spell.row,"The spell")+" is cast.";
                // With the last of a spell that is held by number its line is gone.
                if(const auto left=spells();cursor_>=left.size()||left[cursor_].row!=spell.row){list_=false;cursor_=std::min(cursor_,rows()?rows()-1:0);}
                else if(byCommand()&&!rules_.stops(game_,character(),spell.spell,spell.row).empty())list_=false; // not once more
            }
        }
        return;
    }
    if(page_=="limit"){
        list_=false;
        if(what<0){event_=Event::back;return;}
        rules_.limit()->choose(game_.characters[std::size_t(who)],what);
        event_=Event::worn;
        said_="Limit level "+std::to_string(what)+" is set; the gauge is empty.";
        return;
    }
    if(onCells()){setCell(what);return;}
    event_=Event::worn;
    if(page_=="remodel"){
        list_=false;
        if(what<0){event_=Event::back;return;}
        said_=rules_.remodel(game_,who,what);
        if(!said_.empty()){event_=Event::refused;return;}
        said_=named("characters",who,"This character")+" has now: "+named(rules_.equipment()->places()[rules_.remodel()->place()].table,what,"something new")+".";
        cursor_=std::min(cursor_,rows()?rows()-1:0);
        return;
    }
    if(page_=="jobs"){
        const auto* door=rules_.jobs();
        const int wanted=job();
        const auto called=named(door->table(),wanted,"Job");
        if(jobAct_==JobAct::change){
            said_=rules_.change(game_,who,what);
            if(!said_.empty()){event_=Event::refused;return;}
            said_=named("characters",who,"Character")+" is now: "+called+".";
            // The cells are empty now: on to them, as Dimensions does, where the card has their page.
            if(rules_.cells()&&std::find(entries_.begin(),entries_.end(),"abilities")!=entries_.end()&&
               rules_.cells()->places(game_.characters[std::size_t(who)]).size()>0){
                page_="abilities";list_=bar_=false;leaf_=0;toCells();
                newJob_=rules_.equipment()&&rules_.equipment()->changes();
                said_+=newJob_?" Set abilities, then go back to equip.":" Set abilities now.";
                return;
            }
            if(rules_.equipment()&&rules_.equipment()->changes()){dress(said_);list_=false;return;}
        }else if(what){
            auto& c=game_.characters[std::size_t(who)];
            if(door->raise(c,wanted))said_=called+" can now be mastered to level "+std::to_string(c.jobs[std::size_t(wanted)].most)+".";
        }else event_=Event::back;
        list_=false;
        return;
    }
    if(page_=="equipment"||page_=="junction")said_=change(game_,what);
    else if(page_=="materia"){
        said_=rules_.put(game_,who,std::size_t(sockets()[cursor_].first),what);
    }else if(arrangesPlaces()){ // equal to the original's FormationFunc: rows go with who stands in them
        auto &there=game_.party[std::size_t(what)],&picked=game_.party[cursor_];
        if(there<0&&picked<0){event_=Event::refused;return;} // the first place stays picked
        if(&there==&picked)game_.characters[std::size_t(there)].back=!game_.characters[std::size_t(there)].back;
        else std::swap(there,picked);
        cursor_=std::min(std::size_t(what),places()-1);who_=0;event_=Event::ok;
    }else if(page_=="order"){
        event_=Event::ok;
        const auto other=std::find(game_.party.begin(),game_.party.end(),what);
        if(what>=0&&other!=game_.party.end())std::swap(*other,game_.party[cursor_]);
        else game_.party[cursor_]=what;
        who_=0;
        if(what>=0&&rules_.join(game_,what)){
            said_=named("characters",what,"Somebody")+" joins at level "+std::to_string(game_.characters[std::size_t(what)].level)+".";
            list_=false;
            return;
        }
    }
    if(said_.empty())list_=false;
    else event_=Event::refused;
}
// Whom to exchange spells with: everybody else the player knows.
void Menu::exchangeWith(){
    const bool again=asks_==Asks::where;
    event_=Event::refused;list_=false;
    if(!rows()){said_="No spell is held.";return;}
    offered_.clear();
    for(std::size_t i=0;i<game_.characters.size();++i)if(int(i)!=character()&&i<game_.known.size()&&game_.known[i])offered_.push_back(int(i));
    if(offered_.empty()){said_="There is nobody else.";return;}
    listCursor_=again?std::size_t(std::find(offered_.begin(),offered_.end(),partner_)-offered_.begin())%offered_.size():0;
    asks_=Asks::whom;list_=true;everybody_=false;event_=Event::ok;
}
std::vector<int> Menu::breaks(int level) const {
    std::vector<int> out;
    const auto* door=rules_.limit();
    const int who=character();
    if(door&&who>=0)for(int place=0;place<door->places();++place){
        const auto& c=game_.characters[std::size_t(who)];
        if(door->knows(c,level,place))out.push_back(door->at(c.row,level,place));
    }
    return out;
}
bool Menu::openShop(std::size_t shop){
    if(!rules_.shops()||shop>=rules_.shops()->count())return false;
    page_="shop";cursor_=0;list_=choosing_=false;
    if(shop<game_.visited.size())game_.visited[shop]=true;
    shopping_=Shopping{};shopping_.shop=shop;shopping_.alone=true;
    return true;
}
std::vector<Menu::Ware> Menu::wares() const {
    std::vector<Ware> out;
    if(!rules_.shops())return out;
    if(!shopping_.selling)for(const auto& good:rules_.shops()->goods(game_,shopping_.shop))out.push_back({good});
    else{
        for(const auto& place:game_.bag)if(place.number>=0)out.push_back({{false,place.number},place.count});
        for(std::size_t k=0;k<game_.stock.size();++k)if(game_.stock[k].kind>=0)out.push_back({{true,game_.stock[k].kind},1,int(k)});
    }
    return out;
}
std::string Menu::wareName(const Ware& ware) const {
    if(ware.good.stone)return named(rules_.stones()?rules_.stones()->table():"materia",ware.good.number,"Stone");
    if(ware.good.spell)return named(rules_.jobs()?rules_.jobs()->spells():"magic",ware.good.number,"Spell");
    const auto* kind=rules_.bag()->kindOf(ware.good.number);
    return kind?named(kind->table,ware.good.number-kind->first,capital(kind->table)):"Thing "+std::to_string(ware.good.number);
}
std::string Menu::wareHelp(const Ware& ware) const {
    if(ware.good.stone)return help(rules_.stones()?rules_.stones()->table():"materia",ware.good.number);
    if(ware.good.spell)return help(rules_.jobs()?rules_.jobs()->spells():"magic",ware.good.number);
    const auto* kind=rules_.bag()->kindOf(ware.good.number);
    return kind?help(kind->table,ware.good.number-kind->first):std::string();
}
long long Menu::warePrice(const Ware& ware) const {
    const auto& shops=*rules_.shops();
    return !shopping_.selling?(long long)shops.price(game_,ware.good):ware.good.stone?shops.worth(game_.stock[std::size_t(ware.place)]):shops.worth(game_,ware.good.number);
}
bool Menu::makes() const {return rules_.shops()&&rules_.shops()->makes(shopping_.shop);}
bool Menu::makesThings() const {
    if(rules_.shops())for(std::size_t i=0;i<rules_.shops()->count();++i)if(rules_.shops()->makes(i)&&rules_.shops()->there(i))return true;
    return false;
}
int Menu::mostWares() const {
    const auto all=wares();
    if(cursor_>=all.size())return 0;
    return shopping_.selling?all[cursor_].count:rules_.shops()->most(game_,all[cursor_].good);
}
bool Menu::trade(Key key){
    auto& s=shopping_;
    const auto leave=[&]{
        event_=Event::back;
        if(s.alone){page_.clear();cursor_=0;return false;}
        page_="shops";
        {const auto all=this->shops();cursor_=std::size_t(std::find(all.begin(),all.end(),s.shop)-all.begin())%std::max<std::size_t>(1,all.size());}
        return true;
    };
    if(s.asking){
        const int most=mostWares(),by=key==Key::up?10:key==Key::down?-10:key==Key::right?1:key==Key::left?-1:0;
        if(by){
            const int then=std::clamp(s.quantity+by,1,std::max(1,most));
            if(then!=s.quantity)event_=Event::move;
            s.quantity=then;
        }else if(key==Key::back){s.asking=false;event_=Event::back;}
        else if(key==Key::ok){
            const auto ware=wares()[cursor_];
            said_=!s.selling?rules_.buy(game_,ware.good,s.quantity):ware.good.stone?rules_.sellStone(game_,ware.place):rules_.sell(game_,ware.good.number,s.quantity);
            event_=said_.empty()?Event::used:Event::refused;
            s.asking=false;
            if(said_.empty())said_=s.selling?"Sold.":makes()?"Made: "+std::to_string(s.quantity)+" x "+wareName(ware)+".":"Thank you!";
            if(s.selling){
                const auto left=wares().size();
                cursor_=std::min(cursor_,left?left-1:0);
                if(!left)s.bar=1;
            }
        }
        return true;
    }
    if(s.bar>=0){
        switch(key){
        case Key::left:case Key::right:
            s.bar=makes()?2-s.bar:int(stepped(std::size_t(s.bar),key==Key::left?-1:1,3));
            if(s.bar<2&&s.selling!=(s.bar==1)){s.selling=s.bar==1;cursor_=0;}
            event_=Event::move;
            break;
        case Key::down:case Key::ok:
            if(s.bar==2)return key==Key::ok?leave():true;
            event_=Event::refused;
            if(wares().empty()){said_=s.selling?"There is nothing to sell.":"This shop has nothing.";break;}
            s.bar=-1;event_=Event::ok;
            break;
        case Key::back:return leave();
        default:break;
        }
        return true;
    }
    switch(key){
    case Key::up:case Key::down:case Key::left:case Key::right:
        if(!rows())break;
        cursor_=cell(cursor_,key,rows(),columns());
        event_=Event::move;
        break;
    case Key::back:s.bar=s.selling?1:0;event_=Event::back;break;
    case Key::order:if(makes())break;s.selling=!s.selling;cursor_=0;event_=Event::ok;if(wares().empty())s.bar=s.selling?1:0;break;
    case Key::ok:{
        const auto all=wares();
        if(cursor_>=all.size())break;
        event_=Event::refused;
        if(warePrice(all[cursor_])<0){said_="No shop takes that.";break;}
        if(mostWares()<1){
            Game tried=game_; // the rules say what stands in the way
            said_=s.selling?"The bag does not hold so many.":rules_.buy(tried,all[cursor_].good,1);
            break;
        }
        s.asking=true;s.quantity=1;event_=Event::ok;
        break;}
    default:break;
    }
    return true;
}
// --- What the party can do, refining, and making what is worn into another ----
std::vector<std::size_t> Menu::shops() const {
    std::vector<std::size_t> out;
    if(rules_.shops())for(std::size_t i=0;i<rules_.shops()->count();++i)if(rules_.shops()->there(i)&&(!calling_||rules_.shops()->calls(game_,i)))out.push_back(i);
    return out;
}
std::vector<Service> Menu::services() const {return rules_.refining()?rules_.refining()->services(game_):std::vector<Service>{};}
std::vector<int> Menu::takers() const {
    std::vector<int> out;
    for(std::size_t i=0;i<game_.characters.size();++i)if(i<game_.known.size()&&game_.known[i]&&(page_!="remodel"||rules_.remodel()->serves(game_.characters[i].row)))out.push_back(int(i));
    return out;
}
std::vector<std::size_t> Menu::recipes() const {
    std::vector<std::size_t> out;
    const auto* door=rules_.refining();
    const int who=character();
    if(!door||page_!="refine"||who<0)return out;
    const auto& all=door->recipes(refining_.ability);
    for(std::size_t i=0;i<all.size();++i)if(door->held(game_,all[i].from,who)>0)out.push_back(i);
    return out;
}
const Recipe* Menu::recipe() const {
    const auto all=recipes();
    return cursor_<all.size()?&rules_.refining()->recipes(refining_.ability)[all[cursor_]]:nullptr;
}
bool Menu::aboutSpells() const {
    if(page_!="refine")return false;
    const auto& all=rules_.refining()->recipes(refining_.ability);
    return std::any_of(all.begin(),all.end(),[](const Recipe& r){return r.from.kind==Stuff::Kind::spell||r.to.kind==Stuff::Kind::spell;});
}
int Menu::mostTimes() const {const auto* one=recipe();return one?rules_.refining()->times(game_,*one,character()):0;}
std::string Menu::stuffName(const Stuff& stuff) const {
    if(stuff.kind==Stuff::Kind::thing)return wareName({{false,stuff.number}});
    return stuff.kind==Stuff::Kind::spell?named(rules_.stocks()->table(),stuff.number,"Spell"):named(rules_.refining()->cards(),stuff.number,"Card");
}
std::string Menu::stuffHelp(const Stuff& stuff) const {
    return stuff.kind==Stuff::Kind::thing?wareHelp({{false,stuff.number}}):help(stuff.kind==Stuff::Kind::spell?rules_.stocks()->table():rules_.refining()->cards(),stuff.number);
}
std::vector<RemodelDoor::Offer> Menu::remodels() const {
    const int who=page_=="remodel"?character():-1;
    return who<0?std::vector<RemodelDoor::Offer>{}:rules_.remodel()->offers(game_,who);
}
bool Menu::remodelling(const std::string& from){
    const auto before=page_;
    if(!rules_.remodel()||!rules_.equipment())return false;
    page_="remodel";
    const auto all=takers();
    if(all.empty()){page_=before;said_="Nobody is here for whom anything is made.";event_=Event::refused;return false;}
    from_=from;cursor_=0;list_=choosing_=false;event_=Event::ok;
    rules_.remodel()->learn(game_);
    // On the leader when they are served, else on the first of the party who is.
    taker_=0;
    for(const int place:members())if(const auto at=std::find(all.begin(),all.end(),game_.party[std::size_t(place)]);at!=all.end()){taker_=std::size_t(at-all.begin());break;}
    return true;
}
bool Menu::openRemodel(){return remodelling({});}
bool Menu::work(Key key){
    const int most=mostTimes(),by=key==Key::up?10:key==Key::down?-10:key==Key::right?1:key==Key::left?-1:0;
    if(by){
        const int then=std::clamp(refining_.quantity+by,1,std::max(1,most));
        if(then!=refining_.quantity)event_=Event::move;
        refining_.quantity=then;
    }else if(key==Key::back){refining_.asking=false;event_=Event::back;}
    else if(key==Key::ok){
        const auto made=*recipe();
        const int before=rules_.refining()->held(game_,made.to,character());
        said_=rules_.refine(game_,refining_.ability,recipes()[cursor_],refining_.quantity,character());
        event_=said_.empty()?Event::used:Event::refused;
        refining_.asking=false;
        if(said_.empty())said_="Made: "+std::to_string(rules_.refining()->held(game_,made.to,character())-before)+" x "+stuffName(made.to)+".";
        cursor_=std::min(cursor_,rows()?rows()-1:0);
    }
    return true;
}
bool Menu::press(Key key){
    said_.clear();event_=Event::none;left_=false;
    if(page_=="shop")return trade(key);
    if(page_=="refine"&&refining_.asking)return work(key);
    if(list_){
        if(key==Key::up||key==Key::down)event_=Event::move;
        if(key==Key::up)listCursor_=stepped(listCursor_,-1,offered_.size());
        else if(key==Key::down)listCursor_=stepped(listCursor_,1,offered_.size());
        else if(key==Key::ok)choose();
        else if(key==Key::back){
            event_=Event::back;
            if(asks_==Asks::where){exchangeWith();event_=Event::back;return true;}
            list_=false;asks_=Asks::nothing;
        }
        else if(key==Key::order&&onCells())sortCells();
        else if(key==Key::order&&arranges())return press(WearAct::order);
        else if(key==Key::order&&spreads()){everybody_=!everybody_;event_=Event::ok;}
        else if((key==Key::left||key==Key::right)&&page_=="jobs"){ // the other half of what a job is, or the other answer
            if(jobAct_==JobAct::change)leaf_=1-leaf_;else listCursor_=1-listCursor_;
            event_=Event::move;
        }else if((key==Key::left||key==Key::right)&&page_=="remodel"){listCursor_=1-listCursor_;event_=Event::move;}
        return !left_;
    }
    if(bar_&&page_=="jobs"&&key!=Key::previous&&key!=Key::next){
        if(key==Key::back){event_=Event::back;page_.clear();cursor_=0;bar_=false;}
        else if(key==Key::ok)return press(jobAct_);
        else if(key!=Key::order&&!rules_.jobs()->raises().empty()){jobAct_=jobAct_==JobAct::change?JobAct::raise:JobAct::change;event_=Event::move;}
        return true;
    }
    if(arranges()&&key!=Key::previous&&key!=Key::next){ // the bar stands above the first place and below the last
        if(bar_&&key==Key::ok)return press(wearAct_);
        if(bar_&&(key==Key::left||key==Key::right)){wearAct_=WearAct(stepped(std::size_t(wearAct_),key==Key::left?-1:1,3));event_=Event::move;return true;}
        if(bar_&&(key==Key::up||key==Key::down)){bar_=false;cursor_=key==Key::up?rows()-1:0;event_=Event::move;return true;}
        if(key==Key::order)return press(WearAct::order);
        if((key==Key::up&&cursor_==0)||(key==Key::down&&cursor_+1==rows())){bar_=true;wearAct_=WearAct::strongest;event_=Event::move;return true;}
        if(key==Key::back)bar_=false;
    }
    if(onCells()&&(key==Key::back||key==Key::previous||key==Key::next)){
        if(newJob_&&key!=Key::back)return true; // first to the equipment
        if(leaveCells())return true;
    }
    auto& at=choosing_?who_:page_.empty()?entry_:onCommands()?command_:cursor_;
    switch(key){
    case Key::up:case Key::down:
        if(rows())event_=Event::move;
        at=cell(at,key,rows(),columns());
        if(onCells()&&!choosing_)for(const auto all=cells();all[at].kind==CellsDoor::Place::Kind::covered;)at=cell(at,key,rows(),columns());
        break;
    case Key::left:case Key::right:
        if(page_=="config"){
            auto& option=options[cursor_];
            option.at=stepped(option.at,key==Key::left?-1:1,option.values.size());
        }else if(page_=="battles"){ // a long list: ten at a time
            cursor_=key==Key::left?cursor_-std::min<std::size_t>(cursor_,10):std::min(cursor_+10,std::max<std::size_t>(1,battles_.size())-1);
        }else if(arrangesPlaces()){ // to the front row, to the back row
            const int who=game_.party[cursor_];
            if(who<0||game_.characters[std::size_t(who)].back==(key==Key::right))break;
            game_.characters[std::size_t(who)].back=key==Key::right;
        }else if(leaves()>1){leaf_=int(stepped(std::size_t(leaf_),key==Key::left?-1:1,std::size_t(leaves())));cursor_=0;}
        else if(columns()>1&&rows())at=cell(at,key,rows(),columns());
        else break;
        event_=Event::move;
        break;
    case Key::previous:case Key::next:
        if(page_=="battles"){ // or a hundred
            cursor_=key==Key::previous?cursor_-std::min<std::size_t>(cursor_,100):std::min(cursor_+100,std::max<std::size_t>(1,battles_.size())-1);
            event_=Event::move;
            break;
        }
        if(page_=="remodel"||aboutSpells()){
            const auto many=takers().size();
            taker_=stepped(taker_,key==Key::next?1:-1,many);
            if(many>1)event_=Event::move;
            cursor_=std::min(cursor_,rows()?rows()-1:0);
        }
        if(aboutOne(page_)){
            if(page_=="junction")rules_.leave(game_,character());
            who_=stepped(who_,key==Key::next?1:-1,members().size());
            if(page_=="junction")before_=game_.characters[std::size_t(character())];
            event_=Event::move;
            cursor_=std::min(cursor_,rows()?rows()-1:0);
            if(page_=="jobs"){look();if(jobs().empty())bar_=true;}
            if(onCells())toCells();
            if(byCommand()){command_=bar_?std::min(command_,std::max<std::size_t>(1,spellLists().size())-1):0;bar_=true;cursor_=0;}
        }
        break;
    case Key::less:case Key::more:
        // An ability is learnt or forgotten by hand, and a stone's level set, only with the cheat `everything`.
        if(page_=="abilities"&&!onCells()&&cheat("everything")){
            const auto all=learnables();
            if(cursor_<all.size()&&all[cursor_].second.need>0&&all[cursor_].second.learnt!=(key==Key::more)){rules_.teach(game_,character(),all[cursor_].first,key==Key::more);event_=Event::move;}
            break;
        }
        if(page_=="materia"&&cheat("everything")&&cursor_<sockets().size()){
            auto& stone=game_.characters[std::size_t(character())].stones[std::size_t(sockets()[cursor_].first)];
            if(stone.kind>=0){
                const auto* stones=rules_.stones();
                stone.points=stones->pointsFor(stone.kind,std::clamp(stones->level(stone.kind,stone.points)+(key==Key::more?1:-1),1,stones->levels(stone.kind)));
                event_=Event::move;
            }
        }else if(page_=="limit"&&cheat("everything")){ // and so is a break: the next one is learned, or the last forgotten
            auto& c=game_.characters[std::size_t(character())];
            const auto* door=rules_.limit();
            const int level=int(cursor_)+1,many=int(breaks(level).size());
            int seen=0;
            for(int place=0;place<door->places();++place)if(door->at(c.row,level,place)>=0){
                if(seen++!=(key==Key::more?many:many-1))continue;
                door->teach(c,level,place,key==Key::more);
                event_=Event::move;
            }
        }
        break;
    case Key::order:
        if(onCells()){sortCells();break;}
        if(page_=="order"&&hasRows()&&cursor_<game_.party.size()&&game_.party[cursor_]>=0){
            auto& c=game_.characters[std::size_t(game_.party[cursor_])];
            c.back=!c.back;event_=Event::ok;
            said_=named("characters",c.row,"Somebody")+(c.back?" stands in the back row now.":" stands in the front row now.");
            break;
        }
        if(page_=="magic"&&rules_.stocks()){exchangeWith();break;}
        if(const int many=rules_.choices().magicOrder;many>1&&(page_=="status"||page_=="materia"||page_=="magic")){game_.magicOrder=(game_.magicOrder+1)%many;event_=Event::ok;}
        break;
    case Key::ok:
        if(page_.empty())enter(entries_[entry_]);
        else open();
        break;
    case Key::back:
        event_=Event::back;
        if(choosing_){choosing_=false;break;}
        if(page_.empty())return false;
        if(loads_||alone_){loads_=alone_=false;page_.clear();cursor_=0;return false;}
        if(page_=="jobs"){bar_=true;break;} // to the bar first
        if(byCommand()&&!bar_){bar_=true;cursor_=0;break;} // to the commands first
        if(byCommand())bar_=false;
        if(page_=="junction")rules_.leave(game_,character());
        if(const bool songs=page_=="songs",vehicles=page_=="vehicles";songs||vehicles||page_=="battles"){
            if(songs&&jukebox)jukebox->stop();
            const auto all=cheats();
            page_="cheats";cursor_=std::size_t(std::find(all.begin(),all.end(),songs?Cheat::songs:vehicles?Cheat::vehicles:Cheat::battles)-all.begin())%std::max<std::size_t>(1,all.size());
            break;
        }
        // Behind the page of cheats, or behind that of what the party can do: back to the line that opened it.
        if(const bool made=page_=="remodel";(page_=="shops"&&!calling_)||(made&&from_=="cheats")){
            const auto all=cheats();
            page_="cheats";cursor_=std::size_t(std::find(all.begin(),all.end(),made?Cheat::remodel:Cheat::shops)-all.begin());
            break;
        }else if(page_=="shops"||page_=="refine"||(made&&from_=="ability")){
            const auto kind=made?Service::Kind::remodels:page_=="shops"?Service::Kind::callsShops:Service::Kind::refines;
            page_="ability";calling_=false;
            const auto all=services();
            cursor_=std::size_t(std::find_if(all.begin(),all.end(),[&](const Service& s){return s.kind==kind&&(kind!=Service::Kind::refines||s.ability==refining_.ability);})-all.begin())%std::max<std::size_t>(1,all.size());
            break;
        }else if(made){page_.clear();cursor_=0;return false;} // a script opened it
        page_.clear();cursor_=0;
        break;
    }
    return !left_;
}

std::string Menu::held(const Game& game,int who) const {
    std::string line;
    try{
        const auto w=rules_.worth(game,who);
        const auto& values=rules_.values();
        for(std::size_t v=0;v<values.size();++v)if(values[v].holds!=Holds::nothing)
            line+=padded(capital(values[v].name)+" "+std::to_string(values[v].holds==Holds::hp?w.hp:w.mp)+"/"+std::to_string(w.values[v]),13);
    }catch(const std::exception&){}
    if(rules_.uses())for(const auto& mood:rules_.uses()->moods(game.characters[std::size_t(who)]))line+=mood+" ";
    return line;
}
void Menu::targets(std::vector<Line>& out) const {
    out.push_back({everybody_?"For everybody":"For whom",false,true});
    for(std::size_t i=0;i<offered_.size();++i){
        if(const int being=guardian(offered_[i]);being>=0){
            out.push_back({padded(named(rules_.guardians()->table(),being,"Guardian"),10)+"HP "+std::to_string(game_.guardians[std::size_t(being)].hp)+"/"+std::to_string(rules_.guardians()->hpMost(game_,being)),everybody_||i==listCursor_});
            continue;
        }
        const int who=game_.party[std::size_t(offered_[i])];
        out.push_back({padded(named("characters",who,"Character"),10)+held(game_,who),everybody_||i==listCursor_});
    }
}
void Menu::party(std::vector<Line>& out) const {
    out.push_back({"Party",false,true});
    for(std::size_t i=0;i<game_.party.size();++i){
        const int who=game_.party[i];
        if(who<0){out.push_back({std::to_string(i+1)+"  -"});continue;}
        const auto& c=game_.characters[std::size_t(who)];
        std::string line=std::to_string(i+1)+"  "+padded(named("characters",who,"Character"),10)+padded("Lv "+std::to_string(c.level),6)+held(game_,who);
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
     if(rules_.uses())for(const auto& mood:rules_.uses()->moods(c))held+=mood+" ";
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
            R.push_back({"  "+padded(named(spells.table,spells.first+s->number,capital(spells.name)),18)+padded(s->held>=0?"x "+std::to_string(s->held):"MP "+std::to_string(s->cost),8)+mark(s->all,s->fourfold,s->beside,s->turbo)});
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

void Menu::junctions(Screen& out) const {
    const int who=character();
    const auto& c=game_.characters[std::size_t(who)];
    const auto& door=*rules_.junction();
    auto &L=out.left,&R=out.right;
    L.push_back({named("characters",who,"Character")+"   ("+std::to_string(who_+1)+" of "+std::to_string(members().size())+")",false,true});
    L.push_back({held(game_,who)});
    L.push_back({leaf_==0?"Guardians":leaf_==1?"Commands and abilities":"Spells and places",false,true});
    if(leaf_==0){
        const auto all=guardians();
        for(std::size_t i=0;i<all.size();++i){
            const int with=rules_.guardians()->with(game_,all[i]);
            L.push_back({padded(named(rules_.guardians()->table(),all[i],"Guardian"),14)+(with<0?"-":named("characters",with,"Character")),i==cursor_});
        }
        if(all.empty())L.push_back({"There is no guardian yet."});
    }else if(leaf_==1){
        const auto open=door.opened(game_,who);
        for(std::size_t i=0;i<open.commands+open.abilities;++i){
            const int one=i<open.commands?c.setCommands[i]:c.setAbilities[i-open.commands];
            L.push_back({padded(i<open.commands?"Command "+std::to_string(i+1):"Ability "+std::to_string(i-open.commands+1),12)+named(door.abilities(),one,"-"),i==cursor_});
            if(i==cursor_&&!list_)out.note=help(door.abilities(),one);
        }
    }else{
        const auto all=stands();
        for(std::size_t i=0;i<all.size();++i){
            if(all[i]<0){L.push_back({"Auto: "+door.wishes()[std::size_t(wish(all[i]))],i==cursor_});continue;}
            const int spell=c.junctions[std::size_t(all[i])];
            L.push_back({padded(capital(door.places()[std::size_t(all[i])].name),18)+(spell<0?"-":padded(named(rules_.stocks()->table(),spell,"Spell"),14)+"x "+std::to_string(rules_.stocks()->held(c,spell))),i==cursor_});
        }
        if(all.empty())L.push_back({"No guardian with this character opens a place."});
    }
    if(list_){
        const std::string table(leaf_==1?door.abilities():rules_.stocks()->table());
        R.push_back({leaf_==1?"Known":"Held",false,true});
        for(std::size_t i=0;i<offered_.size();++i)
            R.push_back({offered_[i]<0?"(take out)":padded(named(table,offered_[i],"-"),20)+(leaf_==2?"x "+std::to_string(rules_.stocks()->held(c,offered_[i])):""),i==listCursor_});
        out.note=help(table,offered_[listCursor_]);
    }
    try{ // every value, and what the pointed-at line would make of it
        const auto now=rules_.worth(game_,who);
        const auto then=tried();
        const auto after=then?rules_.worth(*then):now;
        R.push_back({""});
        for(std::size_t v=0;v<rules_.values().size();++v)
            R.push_back({padded(capital(rules_.values()[v].name),12)+std::to_string(now.values[v])+(after.values[v]!=now.values[v]?" -> "+std::to_string(after.values[v]):"")});
    }catch(const std::exception& error){R.push_back({error.what()});}
    out.keys=list_?"Up Down: choose   Enter: take   Backspace: close the list":"Up Down: choose   Enter: change   "+std::string(leaves()>1?"Left Right: leaf   ":"")+(members().size()>1?"Q E: character   ":"")+"Backspace: back";
}
void Menu::beings(Screen& out) const {
    const auto& door=*rules_.guardians();
    const auto all=guardians();
    out.left.push_back({"Guardians ("+std::to_string(all.size())+")",false,true});
    for(std::size_t i=0;i<all.size();++i){
        const auto& g=game_.guardians[std::size_t(all[i])];
        const int with=door.with(game_,all[i]);
        out.left.push_back({padded(named(door.table(),all[i],"Guardian"),14)+padded("Lv "+std::to_string(door.level(all[i],g.experience)),8)+
            padded("HP "+std::to_string(g.hp)+"/"+std::to_string(door.hpMost(game_,all[i])),14)+(with<0?"":named("characters",with,"Character")),i==cursor_});
    }
    if(all.empty())out.left.push_back({"There is no guardian yet."});
    else{
        const int one=all[cursor_];
        const auto& g=game_.guardians[std::size_t(one)];
        out.right.push_back({"Abilities",false,true});
        const auto known=door.list(game_,one);
        for(std::size_t i=0;i<known.size();++i){
            const int a=known[i].ability;
            out.right.push_back({padded(named(door.abilities(),a,"Ability"),18)+(known[i].known?"known":std::to_string(door.gathered(game_,one,a))+"/"+std::to_string(door.price(a)))+(a==g.learning&&!known[i].known?"  learning":""),list_&&i==listCursor_,false,known[i].known});
            if(list_&&i==listCursor_)out.note=help(door.abilities(),a);
        }
    }
    out.keys=list_?"Up Down: choose   Enter: learn   Backspace: close the list":"Up Down: choose   Enter: what it learns   Backspace: back";
}

void Menu::screenOfCells(Screen& out) const {
    const auto* door=rules_.cells();
    const int who=character();
    const auto& c=game_.characters[std::size_t(who)];
    const auto called=[&](int ability){return named(door->table(),ability,"Ability");};
    out.left.push_back({named("characters",who,"Character")+"   ("+std::to_string(who_+1)+" of "+std::to_string(members().size())+")",false,true});
    const auto all=cells();
    int about=-1;
    for(std::size_t i=0;i<all.size();++i){
        using Kind=CellsDoor::Place::Kind;
        out.left.push_back({all[i].kind==Kind::covered?"  |":all[i].ability<0?"Empty":padded(called(all[i].ability),24)+(all[i].kind==Kind::fixed?"Innate":""),i==cursor_,false,all[i].ability<0});
        if(i==cursor_)about=all[i].ability;
    }
    if(all.empty())out.left.push_back({"No abilities or cells."});
    out.right.push_back({"Sorted by "+std::string(door->orders()[std::size_t(cellOrder_)]),false,true});
    const auto offered=list_?offered_:door->offers(c,cellOrder_);
    for(std::size_t i=0;i<offered.size();++i)
        out.right.push_back({offered[i]<0?"Remove":padded(called(offered[i]),24)+std::to_string(door->cost(offered[i])),list_&&i==listCursor_,false,offered[i]>=0&&(!list_||door->active(c,offered[i]))});
    if(list_)about=offered[listCursor_];
    out.note=help(door->table(),about);
    out.keys=list_?"Up Down: choose   Enter: set   O: sort   Backspace: back":"Up Down: choose   Enter: change   O: sort   Q E: character   Backspace: back";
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
        if(rules_.shops())R.push_back({"Gil "+std::to_string(game_.gil)});
        if(choosing_)out.note="Choose a character: "+named("characters",game_.party[std::size_t(members()[who_])],"Character");
        out.keys="Up Down: choose   Enter: open   Tab: close";
    }else if(page_=="items"){
        L.push_back({"Bag ("+std::to_string(rows())+")",false,true});
        std::size_t at=0;
        for(const auto& place:game_.bag)if(place.number>=0){
            const auto* kind=rules_.bag()->kindOf(place.number);
            L.push_back({padded(named(kind->table,place.number-kind->first,capital(kind->table)),24)+"x "+std::to_string(place.count),at==cursor_,false,!usable(place)});
            if(at==cursor_)out.note=help(kind->table,place.number-kind->first);
            ++at;
        }
        if(list_)targets(R);
        else party(R);
        out.keys=list_?"Up Down: choose   Enter: use   Backspace: close the list":"Up Down: choose   Enter: use"+back;
    }else if(page_=="magic"){
        const int who=character();
        const auto all=spells();
        L.push_back({named("characters",who,"Character")+"   ("+std::to_string(who_+1)+" of "+std::to_string(members().size())+")",false,true});
        L.push_back({held(game_,who)});
        L.push_back({""});
        if(byCommand()){
            const auto lists=spellLists();
            for(std::size_t i=0;i<lists.size();++i)L.push_back({named(rules_.worth(game_,who).abilities.commands,lists[i].command,"Command"),onCommands()&&i==command_,false,!lists[i].on||(!onCommands()&&i!=command_)});
            if(onCommands()&&command_<lists.size())out.note=help(rules_.worth(game_,who).abilities.commands,lists[command_].command);
            L.push_back({""});
        }
        if(all.empty())L.push_back({"No spell is known."});
        for(std::size_t i=0;i<all.size();++i){
            const auto& s=all[i].spell;
            if(all[i].row<0){L.push_back({"-",!onCommands()&&i==cursor_,false,true});continue;}
            L.push_back({padded(named(all[i].table,all[i].row,"Spell"),20)+padded(s.held>=0?"x "+std::to_string(s.held):"MP "+std::to_string(s.cost),8)+(s.all?byCommand()?"one or all":"All x"+std::to_string(s.all==255?0:s.all):""),!onCommands()&&i==cursor_,false,s.closed||!rules_.uses()->casts(all[i].row)});
            if(!onCommands()&&i==cursor_)out.note=help(all[i].table,all[i].row);
        }
        if(asks_==Asks::whom){
            R.push_back({"Exchange with whom",false,true});
            for(std::size_t i=0;i<offered_.size();++i)R.push_back({named("characters",offered_[i],"Character"),i==listCursor_});
        }else if(asks_==Asks::where){
            R.push_back({"For what of "+named("characters",partner_,"Character"),false,true});
            const auto& theirs=game_.characters[std::size_t(partner_)].heldSpells;
            for(std::size_t i=0;i<offered_.size();++i){
                const int at=offered_[i];
                const auto held=at<0?HeldSpell{}:theirs[std::size_t(at)];
                R.push_back({at<0?"(give all spells)":held.spell<0?"(an empty place)":padded(named(rules_.stocks()->table(),held.spell,"Spell"),20)+"x "+std::to_string(held.count),i==listCursor_});
            }
        }else if(list_)targets(R);
        else party(R);
        if(rules_.stocks())out.keys=asks_!=Asks::nothing?"Up Down: choose   Enter: exchange   Backspace: back":list_?"Up Down: choose   Enter: cast   Backspace: close the list":
            "Up Down: choose   Enter: cast   O: exchange   "+std::string(members().size()>1?"Q E: character   ":"")+"Backspace: back";
        else out.keys=list_?"Up Down: choose   Enter: cast   "+std::string(spreads()?"O: one or everybody   ":"")+"Backspace: close the list":
            "Up Down: choose   Enter: cast   "+std::string(members().size()>1?"Q E: character   ":"")+(rules_.choices().magicOrder>1?"O: order   ":"")+"Backspace: back";
    }else if(onCells())screenOfCells(out);
    else if(page_=="abilities"){
        const auto* door=rules_.abilities();
        const int who=character();
        const auto all=learnables();
        L.push_back({named("characters",who,"Character")+"   ("+std::to_string(who_+1)+" of "+std::to_string(members().size())+")",false,true});
        L.push_back({capital(std::string(door->currency()))+" "+std::to_string(freeCurrency())+" left"});
        L.push_back({""});
        for(std::size_t i=0;i<all.size();++i){
            const auto& a=all[i].second;
            L.push_back({padded(std::string(a.set?"* ":"  ")+named(a.table,a.row,"Ability"),22)+padded(a.settable?std::to_string(a.cost):"",4)+(a.learnt?"learned":std::string(door->gathers())+" "+std::to_string(a.points)+"/"+std::to_string(a.need)),i==cursor_,false,!a.here()});
            if(i==cursor_)out.note=help(a.table,a.row);
        }
        if(all.empty())L.push_back({"There is nothing to learn."});
        party(R);
        out.keys="Arrows: choose   Enter: set, take off   "+std::string(cheat("everything")?"Z X: forget, learn   ":"")+(members().size()>1?"Q E: character   ":"")+"Backspace: back";
    }else if(page_=="jobs"){
        const auto* door=rules_.jobs();
        const int who=character(),wanted=job();
        const auto& c=game_.characters[std::size_t(who)];
        const auto of=[&](int job){return named(door->table(),job,"Job");};
        const auto level=[&](int job){
            if(job<0||std::size_t(job)>=c.jobs.size()||!door->hasLevels(job))return std::string();
            const auto& state=c.jobs[std::size_t(job)];
            return "Lv "+std::to_string(state.level)+"/"+std::to_string(state.most);
        };
        L.push_back({named("characters",who,"Character")+"   ("+std::to_string(who_+1)+" of "+std::to_string(members().size())+")",false,true});
        L.push_back({padded(of(c.job),14)+padded(level(c.job),9)+(door->raises().empty()?std::string():std::string(door->raises())+" "+std::to_string(c.jobPoints))});
        L.push_back({"Change job",bar_&&jobAct_==JobAct::change,false,!bar_&&jobAct_!=JobAct::change});
        if(!door->raises().empty())L.push_back({"Raise a job's cap",bar_&&jobAct_==JobAct::raise,false,!bar_&&jobAct_!=JobAct::raise});
        L.push_back({""});
        const auto all=jobs();
        for(std::size_t i=0;i<all.size();++i)L.push_back({padded(of(all[i]),14)+level(all[i]),!bar_&&i==cursor_});
        if(!bar_&&wanted>=0)out.note=help(door->table(),wanted);
        if(list_&&jobAct_==JobAct::raise)out.note="Spend 1 "+std::string(door->raises())+" to raise "+of(wanted)+"'s cap?   "+(offered_[listCursor_]?"[Yes]  No":"Yes  [No]");
        else if(list_){
            // What the change would do, by the rules themselves, and what the job teaches.
            R.push_back({of(c.job)+" -> "+of(wanted),false,true});
            Game tried=game_;
            const auto refused=rules_.change(tried,who,wanted);
            if(!refused.empty())R.push_back({refused});
            else try{
                // Both as the job by itself makes them: what is worn and set goes with the old one.
                const auto now=rules_.worth(rules_.bare(game_.characters[std::size_t(who)])),after=rules_.worth(rules_.bare(tried.characters[std::size_t(who)]));
                for(std::size_t i=0;i<rules_.values().size();++i)
                    R.push_back({padded(capital(rules_.values()[i].name),16)+std::to_string(now.values[i])+" -> "+std::to_string(after.values[i])});
            }catch(const std::exception& error){R.push_back({error.what()});}
            for(const auto& lesson:door->lessons(wanted))if(const auto what=taught(lesson);!what.empty())
                R.push_back({padded(std::to_string(lesson.level),4)+what,false,false,lesson.level>c.jobs[std::size_t(wanted)].level});
        }else party(R);
        out.keys=list_&&jobAct_==JobAct::change?"Enter: take this job   Backspace: back":list_?"Left Right: choose   Enter: answer":
            bar_?"Left Right: choose   Enter: open"+back:"Arrows: choose   Enter: "+std::string(jobAct_==JobAct::change?"look at it":"raise its cap")+back;
    }else if(arrangesPlaces()){
        L.push_back({named(rules_.parties()->table(),game_.led,"Party"),false,true});
        for(std::size_t i=0;i<places();++i){
            const int who=game_.party[i];
            L.push_back({padded(std::to_string(i+1)+"  "+named("characters",who,"-"),16)+(i>=rules_.fighting(game_)?"Reserve":who<0?"":game_.characters[std::size_t(who)].back?"Back":"Front"),
                i==(list_?listCursor_:cursor_),false,list_&&i==cursor_});
        }
        party(R);
        out.keys=list_?"Up Down: choose   Enter: change places   Backspace: leave it":"Up Down: choose   Enter: pick   Left Right: front, back row"+back;
    }else if(page_=="order"){
        L.push_back({"Party",false,true});
        for(std::size_t i=0;i<game_.party.size();++i)
            L.push_back({std::to_string(i+1)+"  "+named("characters",game_.party[i],"-")+(hasRows()&&game_.party[i]>=0&&game_.characters[std::size_t(game_.party[i])].back?"  (back row)":""),i==cursor_});
        R.push_back({list_?"Who stands there":cheat("party")?"Everybody (cheat)":"The party",false,true});
        if(list_)for(std::size_t i=0;i<offered_.size();++i)R.push_back({named("characters",offered_[i],"(nobody)"),i==listCursor_});
        else for(std::size_t row=0;row<game_.characters.size();++row)
            if(cheat("party")||std::find(game_.party.begin(),game_.party.end(),int(row))!=game_.party.end())
                R.push_back({padded(named("characters",(long long)row,"Character"),12)+"Lv "+std::to_string(game_.characters[row].level)});
        out.keys=list_?"Up Down: choose   Enter: take   Backspace: close the list":std::string("Up Down: choose   Enter: change")+(hasRows()?"   O: row":"")+back;
    }else if(page_=="config"){
        L.push_back({"Config",false,true});
        for(std::size_t i=0;i<options.size();++i)
            L.push_back({padded(options[i].name,16)+(options[i].at<options[i].values.size()?options[i].values[options[i].at]:std::string()),i==cursor_});
        out.note=options[cursor_].help;
        party(R);
        out.keys="Up Down: choose   Left Right: change"+back;
    }else if(page_=="junction")junctions(out);
    else if(page_=="gf")beings(out);
    else if(page_=="limit"){
        const auto* door=rules_.limit();
        const int who=character();
        const auto& c=game_.characters[std::size_t(who)];
        L.push_back({named("characters",who,"Character")+"   ("+std::to_string(who_+1)+" of "+std::to_string(members().size())+")",false,true});
        L.push_back({"Limit level "+std::to_string(c.limits.level)+"   Gauge "+std::to_string(c.limits.gauge)+"/"+std::to_string(door->full())});
        L.push_back({""});
        for(int level=1;level<=door->tiers();++level){
            const auto known=breaks(level);
            std::string said;
            for(const int row:known)said+=(said.empty()?"":", ")+named(door->table(),row,"Limit");
            L.push_back({"Level "+std::to_string(level)+"  "+(said.empty()?"-":said),std::size_t(level-1)==cursor_,false,known.empty()});
            if(std::size_t(level-1)==cursor_&&!known.empty())out.note=help(door->table(),known.back());
        }
        if(list_)for(std::size_t i=0;i<offered_.size();++i)R.push_back({offered_[i]<0?"Leave it":"Set level "+std::to_string(offered_[i])+"; the gauge will be empty",i==listCursor_});
        else party(R);
        out.keys=list_?"Up Down: choose   Enter: do it   Backspace: leave it":"Up Down: choose   Enter: set the level   "+std::string(cheat("everything")?"Z X: learn   ":"")+(members().size()>1?"Q E: character   ":"")+"Backspace: back";
    }else if(page_=="shops"){
        const auto& shops=*rules_.shops();
        L.push_back({"Shops",false,true});
        const auto all=this->shops();
        for(std::size_t i=0;i<all.size();++i)L.push_back({padded(std::to_string(all[i]),4)+padded(shops.name(all[i]),18)+shops.place(all[i]),i==cursor_});
        if(cursor_<all.size())for(const auto& good:shops.goods(game_,all[cursor_]))R.push_back({padded(wareName({good}),24)+std::to_string(shops.price(game_,good))});
        out.keys="Up Down: choose   Enter: open"+back;
    }else if(page_=="battles"){
        L.push_back({"Battles",false,true});
        for(std::size_t i=0;i<battles_.size();++i)L.push_back({padded(std::to_string(battles_[i]),6)+rules_.actions()->about(battles_[i]),i==cursor_});
        out.keys="Up Down: choose   Left Right: ten on   Q E: a hundred on   Enter: fight"+back;
    }else if(page_=="songs"){
        L.push_back({"Songs",false,true});
        const auto all=jukebox?jukebox->songs():std::vector<Jukebox::Entry>{};
        for(std::size_t i=0;i<all.size();++i)L.push_back({padded(all[i].name,30)+(all[i].plays?"plays":""),i==cursor_});
        out.keys="Up Down: choose   Enter: play   Backspace: the song of the map again";
    }else if(page_=="vehicles"){
        L.push_back({"Vehicles",false,true});
        const auto all=harbour?harbour->vehicles():std::vector<Harbour::Entry>{};
        for(std::size_t i=0;i<all.size();++i)L.push_back({padded(all[i].name,30)+all[i].where,i==cursor_});
        out.keys="Up Down: choose   Enter: call it"+back;
    }else if(page_=="shop"){
        const auto& s=shopping_;
        L.push_back({rules_.shops()->name(s.shop)+"   Gil "+std::to_string(game_.gil),false,true});
        if(makes())L.push_back({std::string(s.bar==0?"[Synthesize]":"Synthesize")+(s.bar==2?"  [Exit]":"  Exit")});
        else L.push_back({std::string(s.bar==0?"[Buy]":"Buy")+(s.bar==1?"  [Sell]":"  Sell")+(s.bar==2?"  [Exit]":"  Exit")+(s.selling?"   selling":"   buying")});
        const auto all=wares();
        for(std::size_t i=0;i<all.size();++i){
            const auto price=warePrice(all[i]);
            L.push_back({padded(wareName(all[i]),24)+padded(s.selling?"x "+std::to_string(all[i].count):"",6)+(price<0?"--":std::to_string(price)),s.bar<0&&i==cursor_,false,price<0});
        }
        if(s.bar<0&&cursor_<all.size())out.note=wareHelp(all[cursor_]);
        if(s.bar<0&&cursor_<all.size())for(const auto& part:rules_.shops()->takes(all[cursor_].good))
            R.push_back({padded(wareName({{false,part.number}}),24)+std::to_string(rules_.bag()->count(game_,part.number))+" / "+std::to_string(part.count*s.quantity),false,false,rules_.bag()->count(game_,part.number)<part.count*s.quantity});
        if(s.asking)R.push_back({std::string(s.selling?"Sell ":makes()?"Make ":"Buy ")+std::to_string(s.quantity)+" for "+std::to_string(warePrice(all[cursor_])*s.quantity)+" gil"});
        else party(R);
        out.keys=s.asking?"Left Right: one   Up Down: ten   Enter: do it   Backspace: back":s.bar>=0?"Left Right: choose   Enter: do it"+back:"Up Down: choose   Enter: how many"+std::string(makes()?"":"   O: buy or sell")+back;
    }else if(page_=="save"){
        L.push_back({"Saved games",false,true});
        for(std::size_t i=0;i<slots_.size();++i){
            const auto& slot=slots_[i];
            L.push_back({padded(std::to_string(i+1),4)+(!slot.there?"-":!slot.card?"cannot be loaded":
                padded(slot.card->leader.empty()?"Somebody":slot.card->leader,12)+padded(slot.card->level?"Lv "+std::to_string(slot.card->level):"",7)+padded(clock(slot.card->seconds),8)+date(slot.card->savedAt)),
                i==cursor_,false,!slot.there});
        }
        if(cursor_<slots_.size())out.note=slots_[cursor_].problem;
        if(list_)for(std::size_t i=0;i<offered_.size();++i)R.push_back({deed(offered_[i]),i==listCursor_});
        else party(R);
        out.keys=list_?"Up Down: choose   Enter: do it   Backspace: close the list":"Up Down: choose   Enter: save, load or delete"+back;
    }else if(page_=="ability"){
        const auto all=services();
        L.push_back({"What the party can do",false,true});
        for(std::size_t i=0;i<all.size();++i)L.push_back({named(rules_.refining()->abilities(),all[i].ability,"Ability"),i==cursor_,false,all[i].kind==Service::Kind::itself});
        if(all.empty())L.push_back({"No guardian has learned anything for the party yet."});
        else out.note=help(rules_.refining()->abilities(),all[cursor_].ability);
        party(R);
        out.keys="Up Down: choose   Enter: do it"+back;
    }else if(page_=="refine"){
        const auto& door=*rules_.refining();
        const auto lines=recipes();
        const auto& all=door.recipes(refining_.ability);
        const int who=character();
        L.push_back({named(door.abilities(),refining_.ability,"Refining")+(aboutSpells()?" - "+named("characters",who,"Character"):""),false,true});
        for(std::size_t i=0;i<lines.size();++i){
            const auto& r=all[lines[i]];
            const int held=door.held(game_,r.from,who);
            L.push_back({padded(stuffName(r.from),20)+"x "+std::to_string(held),i==cursor_,false,held<r.need});
        }
        if(lines.empty())L.push_back({"There is nothing here that it makes something of."});
        if(const auto* r=recipe()){
            out.note=std::to_string(r->need)+" x "+stuffName(r->from)+" makes "+std::to_string(r->gives)+" x "+stuffName(r->to)+".";
            R.push_back({stuffName(r->to)+": "+std::to_string(door.held(game_,r->to,who))+" now"});
            if(r->level>1)R.push_back({"Needs a guardian of level "+std::to_string(r->level)+"; the best has "+std::to_string(door.level(game_,refining_.ability))});
            if(refining_.asking)R.push_back({"How often: "+std::to_string(refining_.quantity)+" of "+std::to_string(mostTimes())});
        }
        out.keys=refining_.asking?"Left Right: one   Up Down: ten   Enter: do it   Backspace: back":"Up Down: choose   Enter: how often   "+std::string(aboutSpells()&&takers().size()>1?"Q E: character   ":"")+"Backspace: back";
    }else if(page_=="remodel"){
        const auto& door=*rules_.remodel();
        const auto& place=rules_.equipment()->places()[door.place()];
        const auto& c=game_.characters[std::size_t(character())];
        const auto all=remodels();
        L.push_back({named("characters",character(),"Character")+": "+named(place.table,c.worn[door.place()],"-")+"   Gil "+std::to_string(game_.gil),false,true});
        for(std::size_t i=0;i<all.size();++i)L.push_back({padded(named(place.table,all[i].row,"-"),18)+std::to_string(door.cost(game_,all[i].row)),i==cursor_,false,!all[i].now||all[i].row==c.worn[door.place()]});
        if(all.empty())L.push_back({"Nobody knows how to make anything for this character."});
        else for(const auto& part:door.parts(all[cursor_].row))R.push_back({padded(wareName({{false,part.number}}),20)+std::to_string(rules_.bag()->count(game_,part.number))+"/"+std::to_string(part.count)});
        if(list_){R.push_back({"Make it?",false,true});for(std::size_t i=0;i<offered_.size();++i)R.push_back({offered_[i]<0?"Leave it":"Yes",i==listCursor_});}
        out.keys=list_?"Up Down: choose   Enter: do it   Backspace: back":"Up Down: choose   Enter: make it   "+std::string(takers().size()>1?"Q E: character   ":"")+"Backspace: back";
    }else if(page_=="cheats"){
        L.push_back({"Cheats",false,true});
        const auto all=cheats();
        for(std::size_t at=0;at<all.size();++at)
            L.push_back({std::string(cheatName(all[at])),at==cursor_});
        if(cursor_<all.size())out.note=cheatHelp(all[cursor_]);
        if(all.empty())L.push_back({"This module switches no cheat on."});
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
        if(taken&&page_=="status"&&leaf_==2&&rules_.junction()){
            const auto shares=[&](const std::string& title,const std::vector<std::string>& names,const std::vector<int>& all){
                L.push_back({title,false,true});
                for(std::size_t i=0;i<names.size()&&i<all.size();++i)if(all[i])L.push_back({"  "+padded(names[i],14)+std::to_string(all[i])+"%"});
            };
            shares("Kept off, elements",rules_.junction()->elements(),w.elements);shares("Kept off, statuses",rules_.junction()->statuses(),w.statuses);
        }
        const bool wears=page_=="equipment";
        if(arranges()){
            const auto said=[&](WearAct act,const std::string& name){return bar_&&wearAct_==act?"["+name+"]":" "+name+" ";};
            L.push_back({said(WearAct::strongest,"Optimize")+said(WearAct::nothing,"Remove all")+said(WearAct::order,"Sort: "+wearOrder())});
        }
        for(std::size_t place=0;place<places.size();++place){
            L.push_back({padded(capital(places[place].name),11)+named(places[place].table,c.worn[place],"-"),wears&&!bar_&&cursor_==place,false,wears&&!rules_.equipment()->closed(c,place).empty()});
            if(wears&&!bar_&&!list_&&cursor_==place)out.note=help(places[place].table,c.worn[place]);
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
                wears?(bar_?"Left Right: choose   Enter: do it   ":"Up Down: choose   Enter: change   ")+one+"Backspace: back":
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
