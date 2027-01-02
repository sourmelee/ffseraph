#include "scenes.h"
#include "rules.h"
#include <algorithm>
#include <limits>
#include <stdexcept>

namespace seraph::neutral {
namespace {
using Does=SceneStep::Does;
[[noreturn]] void wrong(const std::string& table,const std::string& what){throw std::runtime_error("The module's table "+table+" "+what+" Build the module again.");}
constexpr const char* names[]{"say","walk","look","stand","leave","pose","all","wait","story","mark","clock","go","battle","join","part","song","sound","shake","flash","fade","view","give","stone","heal","over"};
struct Columns {
    const Table& table;
    std::string name;
    const Column& of(std::string_view column) const {
        const auto* c=table.find(column);
        if(!c)wrong(name,"has no column "+std::string(column)+".");
        if(c->kind==ColumnKind::text||c->kind==ColumnKind::list)wrong(name,"has a column "+std::string(column)+" that holds no numbers.");
        return *c;
    }
    int number(const Column& c,std::size_t row,std::int64_t least,std::int64_t most) const {
        const auto v=c.number(row);
        if(v<least||v>most)wrong(name,"says something in row "+std::to_string(row)+" that cannot be.");
        return int(v);
    }
};
constexpr std::int64_t any=std::numeric_limits<int>::max();
}

Scenes::Scenes(const Tables& tables){
    const auto rowsOf=[&](const char* name){const auto* t=tables.find(name);return t?std::int64_t(t->rows):0;};
    const auto maps=rowsOf("maps"),people=rowsOf("people"),lines=rowsOf("talk");
    if(const auto* t=tables.find("map_changes")){
        const Columns c{*t,"map_changes"};
        const WhenColumns when(*t);
        const auto &map=c.of("map"),&song=c.of("song"),&battle=c.of("battle_song"),&won=c.of("won_song"),&lost=c.of("lost_song"),&peace=c.of("peace");
        for(std::size_t i=0;i<t->rows;++i)
            changes_.push_back({c.number(map,i,0,maps-1),c.number(song,i,-2,any),c.number(battle,i,-2,any),c.number(won,i,-2,any),c.number(lost,i,-2,any),c.number(peace,i,0,1)!=0,when.row(i)});
    }
    const auto *t=tables.find("scenes"),*steps=tables.find("scene_steps");
    if(!t||!steps)return;
    {
        const Columns c{*t,"scenes"};
        const WhenColumns when(*t);
        const auto &map=c.of("map"),&begins=c.of("begins"),&x=c.of("x"),&y=c.of("y"),&wide=c.of("wide"),&high=c.of("high"),&person=c.of("person"),&once=c.of("once");
        for(std::size_t i=0;i<t->rows;++i){
            Scene s;
            s.row=int(i);s.map=c.number(map,i,-1,maps-1);s.begins=Scene::Begins(c.number(begins,i,0,4));
            s.x=c.number(x,i,-4096,4096);s.y=c.number(y,i,-4096,4096);s.wide=c.number(wide,i,0,4096);s.high=c.number(high,i,0,4096);
            s.person=c.number(person,i,-1,people-1);s.when=when.row(i);s.once=c.number(once,i,-1,65535);
            scenes_.push_back(std::move(s));
        }
    }
    const Columns c{*steps,"scene_steps"};
    const auto &scene=c.of("scene"),&who=c.of("who"),&x=c.of("x"),&y=c.of("y"),&a=c.of("a"),&b=c.of("b"),&waits=c.of("waits");
    const auto *does=steps->find("does"),*says=steps->find("says");
    if(!does||does->kind!=ColumnKind::text||!says||says->kind!=ColumnKind::list)wrong("scene_steps","has no columns does and says as the format has them.");
    for(std::size_t i=0;i<steps->rows;++i){
        SceneStep s;
        const auto name=std::find(std::begin(names),std::end(names),does->text(i));
        if(name==std::end(names))wrong("scene_steps","says in row "+std::to_string(i)+" to do \""+does->text(i)+"\", which this FFSeraph does not know.");
        s.does=Does(name-std::begin(names));
        s.who=c.number(who,i,-1,people-1);s.x=c.number(x,i,-4096,4096);s.y=c.number(y,i,-4096,4096);
        s.a=c.number(a,i,std::numeric_limits<int>::min(),any);s.b=c.number(b,i,std::numeric_limits<int>::min(),any);s.waits=c.number(waits,i,0,1)!=0;
        if((s.does==Does::stand||s.does==Does::look)&&(s.a<0||s.a>3))c.number(a,i,0,3);
        if(s.does==Does::pose){c.number(a,i,-1,FigureSheet::cells-1);c.number(b,i,0,1);}
        if(s.does==Does::go){c.number(a,i,0,maps-1);c.number(b,i,0,3);}
        if(s.does==Does::mark)c.number(a,i,0,65535);
        if(s.does==Does::clock)c.number(a,i,0,359999);
        for(std::size_t k=0;k<says->listSize(i);++k){
            const auto line=says->listValue(i,k);
            if(line<0||line>=lines)wrong("scene_steps","says a line in row "+std::to_string(i)+" that is not there.");
            s.says.push_back(int(line));
        }
        scenes_.at(std::size_t(c.number(scene,i,0,std::int64_t(scenes_.size())-1))).steps.push_back(std::move(s));
    }
}
const MapChange* Scenes::change(const Story& story,int map) const {
    for(const auto& c:changes_)if(c.map==map&&c.when.holds(story))return &c;
    return nullptr;
}

StoryStage::StoryStage(const Module& module,Traveller& traveller,Story& story):traveller_(traveller),story_(story),scenes_(module.tables){
    traveller_.setStory(&story_);
    traveller_.refresh(); // it was gathered as for a new game
    triggers(false);
}
void StoryStage::goOn(){
    scene_=nullptr;at_=0;rest_=0;came_=traveller_.arrivals();over_=false;
    sent_.clear();asked_.clear();log_.clear();
}
void StoryStage::note(const std::string& what){if(!log_.empty())log_+=';';log_+=what;}
template<class F> const Scene* StoryStage::first(Begins begins,F more) const {
    for(const auto& s:scenes_.all())
        if(s.begins==begins&&(s.map==traveller_.map()||(begins==Begins::clock&&s.map<0))&&(s.once<0||!story_.marked(s.once))&&s.when.holds(story_)&&more(s))return &s;
    return nullptr;
}
const Scene* StoryStage::first(Begins begins) const {return first(begins,[](const Scene&){return true;});}
void StoryStage::begin(const Scene& s){
    if(s.once>=0)story_.mark(s.once);
    scene_=&s;at_=0;rest_=0;sent_.clear();
    note("scene "+std::to_string(s.row));
}
void StoryStage::triggers(bool arrived){
    const auto& w=traveller_.walker();
    if(scene_||over_||w.walking()||traveller_.changing())return;
    if(story_.clock==0){
        story_.clock=-1;
        if(const auto* s=first(Begins::clock)){begin(*s);return;}
    }
    if(came_!=traveller_.arrivals()){
        came_=traveller_.arrivals();
        if(const auto* s=first(Begins::come)){begin(*s);return;}
    }
    if(arrived)if(const auto* s=first(Begins::step,[&](const Scene& one){return one.holds(w.x(),w.y());}))begin(*s);
}
Traveller::Answer StoryStage::address(){
    log_.clear();asked_.clear();
    if(scene_||over_)return {};
    const auto of=[this](int row){return first(Begins::person,[row](const Scene& s){return s.person==row;});};
    auto found=traveller_.address([&](const Person& p){return of(p.row)!=nullptr;},[&](int i,int j){
        const auto& w=traveller_.walker();
        const auto* s=first(Begins::asked,[&](const Scene& one){return one.holds(w.x(),w.y())||one.holds(i,j);});
        if(s)begin(*s);
        return s!=nullptr;
    });
    if(found.person)if(const auto* s=of(found.person->row)){traveller_.people().forget();begin(*s);found.scene=true;}
    return found;
}
void StoryStage::tick(std::optional<unsigned> direction,bool dash){
    log_.clear();asked_.clear();
    if(over_)return;
    passes();
    if(scene_){
        act();
        if(over_)return;
        if(scene_){traveller_.staged(sent_);return;}
    }
    traveller_.tick(direction,dash);
    triggers(traveller_.arrived());
}
void StoryStage::act(){
    if(rest_&&--rest_)return;
    if(traveller_.changing()&&traveller_.darkness()<=Traveller::fade)return;
    auto& party=traveller_.party();
    auto& people=traveller_.people();
    const auto where=[&](int who)->std::optional<Crowd::Where>{return who<0?std::optional(Crowd::Where{party.x(),party.y(),party.walking()}):people.where(who);};
    for(auto at=sent_.begin();at!=sent_.end();){ // whoever has arrived, or is not there
        const auto is=where(at->first);
        at=!is||(is->x==at->second.x&&is->y==at->second.y&&!is->walking)?sent_.erase(at):std::next(at);
    }
    const auto& steps=scene_->steps;
    if(at_&&steps[at_-1].does==Does::walk&&steps[at_-1].waits&&sent_.count(steps[at_-1].who))return;
    while(at_<steps.size()){
        const auto& s=steps[at_];
        if(s.does==Does::all&&!sent_.empty())return;
        ++at_;
        switch(s.does){
        case Does::all:continue;
        case Does::walk:{
            const auto is=where(s.who);
            if(!is||(is->x==s.x&&is->y==s.y&&!is->walking))continue;
            sent_[s.who]={s.x,s.y,s.b!=0,s.a>0?s.a:walkSteps};
            if(s.waits)return;
            continue;
        }
        case Does::look:if(s.who<0)party.look(unsigned(s.a));else people.look(s.who,unsigned(s.a));continue;
        case Does::stand:
            sent_.erase(s.who);
            if(s.who<0)party.place(s.x,s.y,unsigned(s.a));else people.stand(s.who,s.x,s.y,unsigned(s.a));
            continue;
        case Does::leave:sent_.erase(s.who);people.leave(s.who);continue;
        case Does::pose:
            if(const auto is=where(s.who);!is||is->walking)continue;
            if(s.who<0)party.pose(s.a,s.b!=0);else people.pose(s.who,s.a,s.b!=0);
            note("pose "+std::to_string(s.who)+" "+std::to_string(s.a)+" "+std::to_string(s.b));
            continue;
        case Does::wait:rest_=s.a;if(rest_)return;continue;
        case Does::story:story_.number=s.a;continue;
        case Does::mark:story_.mark(s.a,!s.b);continue;
        case Does::clock:story_.clock=s.a?s.a*30:-1;continue;
        case Does::go:
            sent_.clear();
            party.place(party.x(),party.y(),party.facing());
            traveller_.go(s.a,s.x,s.y,unsigned(s.b));
            return;
        case Does::say:{
            std::string lines;
            for(const int line:s.says)lines+=(lines.empty()?"":",")+std::to_string(line);
            note("say "+lines);asked_.push_back(s);
            return;
        }
        default:break;
        }
        note(std::string(names[std::size_t(s.does)])+" "+std::to_string(s.a)+" "+std::to_string(s.b)+(s.does==Does::view?" "+std::to_string(s.x)+" "+std::to_string(s.y):""));
        asked_.push_back(s);
        if(s.does==Does::over){over_=true;scene_=nullptr;return;}
        if(s.does==Does::battle)return;
        if(s.waits&&s.a>0&&(s.does==Does::shake||s.does==Does::flash||s.does==Does::fade||s.does==Does::view)){rest_=s.a;return;}
    }
    if(!sent_.empty())return; // whoever was sent arrives before the scene is over
    scene_=nullptr;
    traveller_.refresh();
}

bool fulfil(Game& game,const Rules& rules,const SceneStep& s){
    const auto somebody=[&]{return s.a>=0&&std::size_t(s.a)<game.characters.size();};
    const auto fight=game.party.begin()+std::ptrdiff_t(rules.fighting(game));
    switch(s.does){
    case Does::join:{
        if(!somebody())return true;
        rules.join(game,s.a);
        if(std::find(game.party.begin(),game.party.end(),s.a)!=game.party.end())return true;
        if(const auto place=std::find_if(game.party.begin(),fight,[](int who){return who<0;});place!=fight)*place=s.a; // a full party stays as it is
        return true;
    }
    case Does::part:{
        const auto at=std::find(game.party.begin(),game.party.end(),s.a);
        const auto others=std::count_if(game.party.begin(),game.party.end(),[&](int who){return who>=0&&who!=s.a;});
        if(somebody()&&at!=game.party.end()&&others)*at=-1; // somebody always walks
        return true;
    }
    case Does::give:if(rules.bag()&&rules.bag()->kindOf(s.a))rules.bag()->add(game,s.a,s.b);return true;
    case Does::stone:
        if(rules.stones()&&s.a>=0&&std::size_t(s.a)<rules.stones()->count())
            if(const auto place=std::find_if(game.stock.begin(),game.stock.end(),[](const Stone& one){return one.kind<0;});place!=game.stock.end())*place={s.a,0};
        return true;
    case Does::heal:rules.heal(game,s.a);return true;
    default:return false;
    }
}

void Effects::ask(const SceneStep& s){
    switch(s.does){
    case Does::shake:shaken_=std::max(0,s.a);far_=std::max(0,s.b);steps_=0;break;
    case Does::flash:flashed_=flashing_=std::max(0,s.a);colour_=s.b&0xFFFFFF;break;
    case Does::fade:dark_=s.b!=0;fading_=std::max(0,s.a);faded_=0;break;
    case Does::view:
        viewing_=std::max(0,s.a);viewed_=0;
        if(s.a<0){viewing_=viewed_=0;view_=View::party;}
        else{x_=s.x;y_=s.y;view_=View::there;}
        break;
    default:break;
    }
}
void Effects::tick(){
    ++steps_;
    if(shaken_)--shaken_;
    if(flashing_)--flashing_;
    if(faded_<fading_)++faded_;
    if(viewed_<viewing_)++viewed_;
}
std::optional<std::array<int,2>> Effects::middle(int partyX,int partyY,int dots) const {
    if(view_!=View::there)return std::nullopt;
    const int x=x_*dots+dots/2,y=y_*dots+dots/2;
    return viewing_?std::array{partyX+(x-partyX)*viewed_/viewing_,partyY+(y-partyY)*viewed_/viewing_}:std::array{x,y};
}
std::array<int,2> Effects::trembles() const {
    if(!shaken_)return {0,0};
    constexpr int across[]{1,-1,0,1,0,-1},down[]{0,1,-1,1,1,-1};
    return {across[steps_%6]*far_,down[steps_%6]*far_};
}
Effects::Cover Effects::flash() const {
    if(!flashed_||!flashing_)return {};
    return {std::uint8_t(colour_>>16),std::uint8_t(colour_>>8),std::uint8_t(colour_),std::uint8_t(255*flashing_/flashed_)};
}
int Effects::dark() const {
    const int come=fading_?255*faded_/fading_:255;
    return dark_?come:fading_?255-come:0;
}
std::string clockWords(int steps){
    const int seconds=(std::max(0,steps)+29)/30,left=seconds%60;
    return std::to_string(seconds/60)+":"+(left<10?"0":"")+std::to_string(left);
}
}
