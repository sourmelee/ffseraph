#include "portraits.h"
#include "core/figure.h"
#include "walk.h"
#include <algorithm>
#include <exception>

namespace seraph::neutral {
ImagePixels trimmed(const ImagePixels& from,int x,int y,int width,int height){
    ImagePixels out;
    if(x<0||y<0||width<1||height<1||x+width>from.width||y+height>from.height)return out;
    const auto at=[&](int column,int row){return &from.rgba[(std::size_t(y+row)*std::size_t(from.width)+std::size_t(x+column))*4];};
    int left=width,right=-1,top=height,bottom=-1;
    for(int row=0;row<height;++row)for(int column=0;column<width;++column)if(at(column,row)[3]){
        left=std::min(left,column);right=std::max(right,column);top=std::min(top,row);bottom=std::max(bottom,row);
    }
    if(right<0)return out;
    out.width=right-left+1;out.height=bottom-top+1;
    out.rgba.reserve(std::size_t(out.width)*std::size_t(out.height)*4);
    for(int row=top;row<=bottom;++row)out.rgba.insert(out.rgba.end(),at(left,row),at(left,row)+std::size_t(out.width)*4);
    return out;
}
const ImagePixels* Portraits::of(int character,int job,int mostWidth,int mostHeight,Condition condition){
    const auto* characters=module_.tables.find("characters");
    if(!characters||character<0||std::size_t(character)>=characters->rows)return nullptr;
    int figure=-1;
    try{figure=int(figureRowOf(module_.tables,std::size_t(character),job));}catch(const std::exception&){}
    const auto [at,fresh]=read_.try_emplace(std::pair(character,figure));
    auto& pictures=at->second;
    if(fresh){
        // A picture that is missing or damaged only leaves its place empty: the map said it by name already where it matters.
        const auto row=std::size_t(character);
        if(figure>=0)try{
            const auto sheet=figureSheet(module_.folder,figureOf(module_.tables,std::size_t(figure)).name);
            const int times=FigureSheet::times(sheet.width,sheet.height),size=FigureSheet::cell*times;
            const auto cell=[&](FigureSheet::Cell c){return trimmed(sheet,c.x(times),c.y(times),size,size);};
            pictures.waits=cell(FigureSheet::waits());pictures.kneels=cell(FigureSheet::kneels());pictures.lies=cell(FigureSheet::lies());
            if(pictures.waits.rgba.empty())pictures.waits=cell(FigureSheet::walking(2,0)); // who never fights stands and looks left
        }catch(const std::exception&){}
        if(pictures.waits.rgba.empty())try{
            const auto* face=characters->find("face");
            if(face&&face->kind==ColumnKind::text&&!face->text(row).empty()){
                auto name=face->text(row);
                if(name.size()>4&&name.compare(name.size()-4,4,".png")==0)name.resize(name.size()-4);
                if(validModuleName(name)){
                    const auto image=decodePngPortable(Bytes::load(module_.folder/"faces"/(name+".png")));
                    // Some games keep a strip of all of a person's faces in one file; that is no portrait.
                    if(image.width<=2*image.height)pictures.face=trimmed(image,0,0,image.width,image.height);
                }
            }
        }catch(const std::exception&){}
    }
    const auto* shown=condition==Condition::fallen?&pictures.lies:condition==Condition::weak?&pictures.kneels:&pictures.waits;
    if(shown->rgba.empty())shown=&pictures.waits;
    if(shown->rgba.empty())shown=&pictures.face;
    return !shown->rgba.empty()&&shown->width<=mostWidth&&shown->height<=mostHeight?shown:nullptr;
}
}
