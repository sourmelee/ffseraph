#include "story_play.h"
#include "scenes.h"
#include "speech.h"
#include "../page_frame.h"
#include <algorithm>
#include <cmath>
#include <cstring>

namespace seraph::neutral {
namespace {
using namespace page_frame;
using Asks=StoryField::Asks;
struct Over:PageFrame {
    using PageFrame::PageFrame;
    // A place of the original's window in the page: both have the same middle, and everything keeps its share of the width.
    int across(int x) const {return W*x/640;}
    int down(int y) const {return H*y/384;}
};
}
StoryPlay::StoryPlay(const Module& module,Menu& menu,std::uint32_t chance,int chapter):module_(module),menu_(menu),ways_(module.tables),chance_(chance) {
    field_=std::make_unique<StoryField>(module,menu.rules(),menu.game(),chance);
    quiet();
    field_->begin(chapter);
}
void StoryPlay::quiet() {
    // Said anew for every game that begins or goes on: a game saved by an older build may hold the other answer, and a story has no cheat for it.
    const auto* actions=menu_.rules().actions();
    menu_.game().peace=!actions||!actions->roams();
}
int StoryPlay::countWon() {
    const int formation=field_->encounter().battle;
    field_->finishFight(Battle::End::won);
    return formation;
}
std::vector<std::pair<int,std::string>> StoryPlay::chapters() const {
    std::vector<std::pair<int,std::string>> out;
    const auto* t=module_.tables.find("scenarios");
    const auto* name=t?t->find("name"):nullptr;
    for(const int chapter:field_->chapters())
        out.emplace_back(chapter,name&&std::size_t(chapter)<t->rows?name->text(std::size_t(chapter)):"Chapter "+std::to_string(chapter));
    return out;
}
StoryPlay::Wants StoryPlay::step(std::uint32_t keys,bool confirm) {
    if(open_)return Wants::nothing;
    field_->tick(keys,confirm);
    switch(field_->asks()){
    case Asks::menu:break;
    case Asks::shop:{
        const int row=shopRow();
        if(row<0||!menu_.openShop(std::size_t(row))){field_->answered();return Wants::nothing;}
        break;
    }
    case Asks::lineUp:if(!menu_.openPage("order")){field_->answered();return Wants::nothing;}break;
    case Asks::save:case Asks::chapterEnd:if(!menu_.openPage("save")){field_->answered();return Wants::nothing;}break;
    case Asks::theEnd:return Wants::leave;
    case Asks::battle:return Wants::battle;
    default:return Wants::nothing;
    }
    keep();
    open_=true;
    return Wants::menu;
}
bool StoryPlay::openMenu() {
    if(open_||!field_->mayOpenMenu())return false;
    field_->openMenu();
    return true;
}
void StoryPlay::menuClosed() {
    open_=false;
    field_->answered();
}
void StoryPlay::keep() {
    auto& game=menu_.game();
    const auto saved=field_->saved();
    game.tale=StoryField::bytes(saved);
    game.names.clear();
    for(std::size_t i=0;i<game.characters.size()&&i<field_->names.members.size();++i)
        game.names.push_back(field_->names.members[i]==field_->names.defaults[i]?std::string():field_->names.members[i]);
}
void StoryPlay::goOn() {
    quiet();
    // A field of its own for the game that goes on: nothing of the one before is left in it.
    const auto saved=StoryField::fromBytes(menu_.game().tale);
    auto next=std::make_unique<StoryField>(module_,menu_.rules(),menu_.game(),chance_+field_->frame);
    next->scene.choiceMeasure=field_->scene.choiceMeasure;next->messageLetters=field_->messageLetters;
    next->resume(saved);
    field_=std::move(next);
    open_=false;
}
int StoryPlay::shopRow() const {
    const auto* t=module_.tables.find("shops");
    const auto& shop=field_->shop();
    const auto *title=t?t->find("title"):nullptr,*magic=t?t->find("magic"):nullptr,*goods=t?t->find("goods"):nullptr,*chapter=t?t->find("chapter"):nullptr;
    if(!title||!magic||!goods||!chapter)return -1;
    int any=-1;
    for(std::size_t row=0;row<t->rows;++row){
        if((magic->number(row)!=0)!=(shop.magic!=0)||goods->listSize(row)!=shop.ids.size())continue;
        bool same=true;
        for(std::size_t i=0;same&&i<shop.ids.size();++i)same=goods->listValue(row,i)==shop.ids[i];
        if(!same)continue;
        if(title->number(row)==shop.title&&chapter->number(row)==field_->chapter())return int(row);
        if(any<0)any=int(row);
    }
    return any;
}
int StoryPlay::mapRow() const {
    const auto* t=module_.tables.find("maps");
    const auto* number=t?t->find("number"):nullptr;
    if(!number)return -1;
    // How the builder numbers the maps of a chapter (FFOracle tools/ffd_module.py).
    const auto wanted=field_->chapter()*100000LL+field_->mapId;
    for(std::size_t row=0;row<t->rows;++row)if(number->number(row)==wanted)return int(row);
    return -1;
}
std::string StoryPlay::placeOf(int row) const {return row<0?std::string():ways_.place(row);}
std::string StoryPlay::place() const {
    const int name=field_->work.mapNameId;
    if(name>0&&std::size_t(name)<field_->mapNames.size()&&!field_->mapNames[std::size_t(name)].empty())return field_->mapNames[std::size_t(name)];
    return placeOf(mapRow());
}
Whereabouts StoryPlay::spot() const {
    Whereabouts out;
    const int row=mapRow();
    if(row<0)return out;
    const auto at=field_->spot();
    out.map=ways_.file(row);
    out.x=at.x;out.y=at.y;out.facing=unsigned(at.facing)&3U;
    return out;
}
// ------------------------------------------------------------------ a name
void StoryPlay::type(const std::string& letters) {
    if(!typing()||field_->scene.nameInput.stage!=1)return;
    auto text=field_->scene.nameInput.text;
    for(const char c:letters)if(c>=0x20&&c<0x7f&&text.size()<6)text+=c; // as many as the original takes
    field_->scene.nameInput.edit(text);
}
void StoryPlay::rubOut() {
    auto text=field_->scene.nameInput.text;
    if(!typing()||field_->scene.nameInput.stage!=1||text.empty())return;
    text.pop_back();
    field_->scene.nameInput.edit(text);
}
void StoryPlay::typed(bool kept) {if(typing())field_->scene.nameAction=kept?FieldNameAction::accept:FieldNameAction::restore;}

// ------------------------------------------------------------------ what lies over the map
void StoryPlay::letters(const PartyPageStyle& style) {
    const auto measure=style.measure;
    const int room=std::max(1,speechRoom(style)),width=std::max(1,style.width);
    field_->messageLetters=[measure,room](int asked)->SentenceMeasure {return [measure,room,asked](const std::string& text){return (measure(text)*asked+room-1)/room;};};
    field_->scene.choiceMeasure=[measure,width](const std::string& text){return (measure(text)*640+width-1)/width;};
}
std::vector<FieldMenuPresentation> StoryPlay::pages(const PartyPageStyle& style,Lies lies) const {
    std::vector<FieldMenuPresentation> out;
    const auto& scene=field_->scene;
    // Words in the picture, where the story puts them.
    if(lies==Lies::inPicture){
        Over frame(style);
        for(int slot=0;slot<16;++slot){
            const auto& one=scene.sentences.slots()[std::size_t(slot)];
            if(!one.state)continue;
            const auto& c=one.command;
            for(const auto& line:scene.sentences.drawLines(slot)){
                if(line.y+20<=c.y||line.y>=c.y+c.height)continue;
                const int x=frame.across(line.anchorX),y=frame.down(line.y);
                const int wide=frame.wide(line.text)+4,left=line.alignment==0?x-wide/2:line.alignment==2?x-wide:x;
                frame.put(line.text,{left,y,wide,style.step},line.alignment==0?2:0,(line.rgb<<8)|255);
            }
        }
        if(!frame.p.text.empty())out.push_back(std::move(frame.p));
    }
    if(lies==Lies::inPicture&&field_->banks.timer.ticks>0){
        Over frame(style);
        const auto text=clockWords(field_->banks.timer.ticks);
        const int wide=frame.wide(text)+2*frame.pad+8;
        frame.window({frame.W-wide-4,4,wide,style.step+2*frame.pad});
        frame.put(text,{frame.W-wide-4+frame.pad+4,4+frame.pad,wide,style.step});
        out.push_back(std::move(frame.p));
    }
    if(const auto place=field_->mapName();lies==Lies::inPicture&&!place.empty()&&!scene.message.active()){
        Over frame(style);
        const int wide=std::min(frame.W-8,frame.wide(place)+2*frame.pad+16);
        frame.window({(frame.W-wide)/2,4,wide,style.step+2*frame.pad});
        frame.put(place,{(frame.W-wide)/2,4+frame.pad,wide,style.step},2);
        out.push_back(std::move(frame.p));
    }
    if(lies==Lies::inPicture)return out;
    const auto& message=scene.message;
    if(message.active()){
        const int size=field_->constants().u8(0x70),first=message.words[FieldMessage::page]*size;
        SpeechPage page{message.nameShown?message.speaker:std::string(),{}};
        for(int i=0;i<std::min<int>(size,message.words[FieldMessage::shown]);++i)
            if(first+i>=0&&std::size_t(first+i)<message.lines.size())page.lines.push_back(message.lines[std::size_t(first+i)]);
        const int flags=message.words[FieldMessage::flags];
        const bool waits=message.words[FieldMessage::mode]==3&&(flags&4)&&!(flags&9)&&!message.words[FieldMessage::automatic]&&!scene.yesNo.active;
        // The window keeps its height while the lines come one by one.
        page.lines.resize(std::size_t(std::max(size,int(page.lines.size()))));
        out.push_back(speechWindow(style,page,waits));
    }
    if(scene.yesNo.active){
        std::vector<std::string> rows;
        for(int i=0;i<scene.yesNo.visibleRows();++i)rows.push_back(scene.yesNo.labels.at(std::size_t(scene.yesNo.first+i)));
        out.push_back(questionWindow(style,"",rows,std::size_t(scene.yesNo.cursor-scene.yesNo.first)));
    }
    // The gate before the first chapter: go on, or save first.
    if(field_->mapId==9&&scene.connect&&scene.connect->scenario==0&&scene.connect->type==0&&scene.connect->current==2&&scene.eventMode->current==0x50001)
        out.push_back(questionWindow(style,"",{field_->systemMessage(0x215),field_->systemMessage(0x216)},std::size_t(scene.connect->selection)));
    if(field_->asks()==Asks::name){
        Over frame(style);
        const auto& name=scene.nameInput;
        const auto lines=frame.wrap(name.caption,frame.W/2);
        const int wide=std::min(frame.W-8,std::max(frame.W/2,frame.wide("Enter: this name.  Esc: the name as it was."))+2*frame.pad+8),high=(int(lines.size())+3)*style.step+3*frame.pad;
        const int x=(frame.W-wide)/2;int y=(frame.H-high)/2;
        frame.window({x,y,wide,high});y+=frame.pad;
        for(const auto& line:lines){frame.put(line,{x+frame.pad+4,y,wide,style.step});y+=style.step;}
        frame.put(name.text+"_",{x,y+style.step/2,wide,style.step},2,accent);y+=2*style.step;
        frame.put("Enter: this name.  Esc: the name as it was.",{x+frame.pad+4,y,wide,style.step},0,detail);
        out.push_back(std::move(frame.p));
    }
    if(field_->asks()==Asks::help){
        Over frame(style);
        const auto& help=scene.helpInput;const auto& all=scene.helpCatalog.columns;
        const int rows=std::max(1,(frame.H-8-2*frame.pad)/style.step-2);
        frame.window({4,4,frame.W-8,frame.H-8});
        const int x=4+frame.pad+4,room=frame.W-2*x;int y=4+frame.pad;
        if(help.current==2&&std::size_t(help.column)<all.size()){
            const auto& page=all[std::size_t(help.column)];
            frame.put(page.title,{x,y,room,style.step},0,accent);y+=2*style.step;
            std::vector<std::string> lines;
            for(const auto& line:page.lines){auto broken=frame.wrap(line,room);if(broken.empty())broken.emplace_back();lines.insert(lines.end(),broken.begin(),broken.end());}
            const int top=std::clamp(help.scroll/24,0,std::max(0,int(lines.size())-rows));
            for(int i=top;i<int(lines.size())&&i<top+rows;++i){frame.put(lines[std::size_t(i)],{x,y,room,style.step});y+=style.step;}
        }else{
            frame.put("Help",{x,y,room,style.step},0,accent);y+=2*style.step;
            const int top=std::clamp(help.column-rows/2,0,std::max(0,int(all.size())-rows));
            for(int i=top;i<int(all.size())&&i<top+rows;++i){
                if(i==help.column)frame.p.selections.push_back({x+style.handBody,y,room-style.handBody,style.step});
                frame.put(all[std::size_t(i)].title,{x+style.handBody+style.handTip+2,y,room,style.step});y+=style.step;
            }
        }
        out.push_back(std::move(frame.p));
    }
    if(field_->worldMap){
        Over frame(style);
        const auto& chart=*field_->worldMap;
        const int wide=std::min(frame.W/2-8,frame.wide("MMMMMMMMMMMMMMMM")+2*frame.pad),rows=std::max(1,(frame.H-8-2*frame.pad)/style.step-2);
        frame.window({4,4,wide,frame.H-8});
        const int x=4+frame.pad+2,room=wide-2*frame.pad-4;int y=4+frame.pad;
        frame.put(chart.tab==0?"Towns":"Dungeons",{x,y,room,style.step},0,accent);y+=2*style.step;
        const int top=std::clamp(chart.selection-rows/2,0,std::max(0,int(chart.list.size())-rows));
        for(int i=top;i<int(chart.list.size())&&i<top+rows;++i){
            const auto& place=chart.places.at(std::size_t(chart.list[std::size_t(i)]));
            std::string name=place.message>0?field_->said(place.message):std::string();
            if(name.empty()&&std::size_t(place.event)<field_->local.size())for(const int map:fieldEventDestinations(field_->local[std::size_t(place.event)])){
                const auto* t=module_.tables.find("maps");const auto* number=t?t->find("number"):nullptr;
                for(std::size_t row=0;number&&row<t->rows&&name.empty();++row)if(number->number(row)==field_->chapter()*100000LL+map)name=placeOf(int(row));
                if(!name.empty())break;
            }
            if(i==chart.selection)frame.p.selections.push_back({x+style.handBody,y,room-style.handBody,style.step});
            frame.put(name.empty()?"-":name,{x+style.handBody+style.handTip+2,y,room-style.handBody-style.handTip,style.step});y+=style.step;
        }
        out.push_back(std::move(frame.p));
    }
    return out;
}
ImagePixels StoryPlay::picture(StoryArea area) const {
    if(!field_->worldMap||field_->worldMap->image.rgba.empty())return field_->draw(area);
    // The map of the world at its own size, the chosen place or the party in the middle where there is room.
    const auto& chart=*field_->worldMap;const auto& from=chart.image;
    ImagePixels out{area.width,area.height,std::vector<std::uint8_t>(std::size_t(area.width)*std::size_t(area.height)*4)};
    for(std::size_t i=3;i<out.rgba.size();i+=4)out.rgba[i]=255;
    const auto dot=[&](int x,int y){return std::array<int,2>{18+(from.width-36)*x/std::max(1,chart.mapSize[0]),18+(from.height-36)*y/std::max(1,chart.mapSize[1])};};
    const int chosen=chart.highlighted();
    const auto middle=chosen>=0?dot(chart.places[std::size_t(chosen)].x,chart.places[std::size_t(chosen)].y):dot(chart.player[0],chart.player[1]);
    const auto begin=[](int size,int all,int at){return size>=all?(all-size)/2:std::clamp(at-size/2,0,all-size);};
    // The list lies on the left; the map keeps to the right of it where the window is wide enough.
    const int left=area.width>=from.width+80?from.width-area.width:begin(area.width,from.width,middle[0]),top=begin(area.height,from.height,middle[1]);
    for(int y=0;y<area.height;++y)for(int x=0;x<area.width;++x){
        const int fx=x+left,fy=y+top;
        if(fx>=0&&fy>=0&&fx<from.width&&fy<from.height)std::memcpy(&out.rgba[(std::size_t(y)*std::size_t(area.width)+std::size_t(x))*4],&from.rgba[(std::size_t(fy)*std::size_t(from.width)+std::size_t(fx))*4],3);
    }
    const auto mark=[&](std::array<int,2> at,std::array<std::uint8_t,3> color,int size){
        for(int dy=-size;dy<=size;++dy)for(int dx=-size;dx<=size;++dx){
            const int distance=std::abs(dx)+std::abs(dy),x=at[0]-left+dx,y=at[1]-top+dy;
            if(distance>size||x<0||y<0||x>=area.width||y>=area.height)continue;
            auto* to=&out.rgba[(std::size_t(y)*std::size_t(area.width)+std::size_t(x))*4];
            for(std::size_t i=0;i<3;++i)to[i]=distance==size?0:color[i];
        }
    };
    for(const int place:chart.list){const auto& p=chart.places[std::size_t(place)];mark(dot(p.x,p.y),place==chosen?std::array<std::uint8_t,3>{255,224,96}:std::array<std::uint8_t,3>{240,240,240},place==chosen?6:4);}
    if((chart.frames/8)%2==0)mark(dot(chart.player[0],chart.player[1]),{224,56,56},5);
    return out;
}
}
