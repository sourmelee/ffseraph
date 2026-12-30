#include "battle_art.h"
#include "walk.h"
#include <exception>

namespace seraph::neutral {
ImagePixels BattlePictures::read(const char* folder,const std::string& name) const {
    if(!validModuleName(name))return {};
    try{return decodePngPortable(Bytes::load(module_.folder/folder/(name+".png")));}catch(const std::exception&){return {};}
}
std::string BattlePictures::named(std::string_view table,std::string_view column,int number) const {
    const auto* t=module_.tables.find(table);
    const auto *by=t?t->find(column):nullptr,*picture=t?t->find("picture"):nullptr;
    if(!by||!picture||picture->kind!=ColumnKind::text||by->kind==ColumnKind::text)return {};
    for(std::size_t i=0;i<t->rows;++i)if(by->number(i)==number)return std::string(picture->text(i));
    return {};
}
const ImagePixels* BattlePictures::pose(int character,int job,FigureSheet::Cell cell){
    const auto* characters=module_.tables.find("characters");
    if(!characters||character<0||std::size_t(character)>=characters->rows)return nullptr;
    int figure=-1;
    try{figure=int(figureRowOf(module_.tables,std::size_t(character),job));}catch(const std::exception&){return nullptr;}
    const auto [sheet,fresh]=sheets_.try_emplace(figure);
    if(fresh)try{sheet->second=figureSheet(module_.folder,figureOf(module_.tables,std::size_t(figure)).name);}catch(const std::exception&){}
    const auto& from=sheet->second;
    const int times=FigureSheet::times(from.width,from.height),size=FigureSheet::cell*times;
    if(!times)return nullptr;
    const auto [at,first]=cells_.try_emplace({figure,cell.row,cell.column});
    auto& out=at->second;
    if(first){
        const int x=cell.x(times),y=cell.y(times);
        out.width=out.height=size;
        bool any=false;
        for(int row=0;row<size;++row){
            const auto* line=&from.rgba[(std::size_t(y+row)*std::size_t(from.width)+std::size_t(x))*4];
            out.rgba.insert(out.rgba.end(),line,line+std::size_t(size)*4);
            for(int k=0;k<size&&!any;++k)any=line[k*4+3]!=0;
        }
        if(!any)out={}; // a pose this figure does not have
    }
    if(!out.rgba.empty())return &out;
    const auto waits=FigureSheet::waits();
    return cell.row==waits.row&&cell.column==waits.column?(cell.row==2?nullptr:pose(character,job,FigureSheet::walking(2,0))):cell.row==2&&cell.column==0?nullptr:pose(character,job,waits);
}
const ImagePixels* BattlePictures::monster(int monster){
    const auto [at,fresh]=monsters_.try_emplace(monster);
    if(fresh)if(const auto name=named("monster_pictures","monster",monster);!name.empty())at->second=read("monsters",name);
    return at->second.rgba.empty()?nullptr:&at->second;
}
const ImagePixels* BattlePictures::ground(int ground){
    const auto [at,fresh]=grounds_.try_emplace(ground);
    if(fresh&&ground>=0)if(const auto name=named("backdrops","ground",ground);!name.empty())at->second=read("backdrops",name);
    return at->second.rgba.empty()?nullptr:&at->second;
}
BattleArt BattlePictures::art(){
    BattleArt out;
    out.pose=[this](int character,int job,FigureSheet::Cell cell){return pose(character,job,cell);};
    out.monster=[this](int row){return monster(row);};
    out.ground=[this](int number){return ground(number);};
    return out;
}
}
