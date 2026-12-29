#include "figure.h"
#include "map.h"
#include <stdexcept>

namespace seraph::neutral {
Figure figureOf(const Tables& tables,std::size_t row){
    const auto& t=tables.table("figures");
    if(row>=t.rows)throw std::runtime_error("The module has no figure "+std::to_string(row)+" in its table \"figures\".");
    Figure f;
    f.name=t.column("name",ColumnKind::text).text(row);
    f.ticks=int(t.column("ticks",ColumnKind::u8).number(row));
    const auto& walk=t.column("walk",ColumnKind::list);
    if(walk.element!=ColumnKind::u8)throw std::runtime_error("The column \"walk\" of the module's table \"figures\" must hold lists of u8.");
    for(std::size_t i=0;i<walk.listSize(row);++i)f.walk.push_back(int(walk.listValue(row,i)));
    bool columns=!f.walk.empty();
    for(const int column:f.walk)columns=columns&&column<FigureSheet::walkColumns;
    if(!validModuleName(f.name)||f.ticks<1||!columns)
        throw std::runtime_error("Row "+std::to_string(row)+" of the module's table \"figures\" does not describe a figure.");
    return f;
}
std::size_t figureRowOf(const Tables& tables,std::size_t character,int job){
    if(const auto* outfits=job>=0?tables.find("outfits"):nullptr){
        const auto &who=outfits->column("character",ColumnKind::ref),&in=outfits->column("job",ColumnKind::ref),&worn=outfits->column("figure",ColumnKind::ref);
        for(std::size_t row=0;row<outfits->rows;++row)
            if(who.number(row)==std::int64_t(character)&&in.number(row)==job&&worn.number(row)!=noRow)return std::size_t(worn.number(row));
    }
    const auto& t=tables.table("characters");
    const auto& figure=t.column("figure",ColumnKind::ref);
    if(character>=t.rows)throw std::runtime_error("The module has no character "+std::to_string(character)+".");
    if(figure.number(character)==noRow)throw std::runtime_error("Character "+std::to_string(character)+" of the module has no figure to walk with.");
    return std::size_t(figure.number(character));
}
Figure figureOfCharacter(const Tables& tables,std::size_t character,int job){return figureOf(tables,figureRowOf(tables,character,job));}
}
