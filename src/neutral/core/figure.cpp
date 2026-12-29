#include "figure.h"
#include "map.h"
#include <stdexcept>

namespace seraph::neutral {
Figure figureOf(const Tables& tables,std::size_t row){
    const auto& t=tables.table("figures");
    if(row>=t.rows)throw std::runtime_error("The module has no figure "+std::to_string(row)+" in its table \"figures\".");
    Figure f;
    f.name=t.column("name",ColumnKind::text).text(row);
    f.cellWidth=int(t.column("cell_w",ColumnKind::u16).number(row));f.cellHeight=int(t.column("cell_h",ColumnKind::u16).number(row));
    f.footX=int(t.column("foot_x",ColumnKind::u16).number(row));f.footY=int(t.column("foot_y",ColumnKind::u16).number(row));
    f.ticks=int(t.column("ticks",ColumnKind::u8).number(row));
    const auto& walk=t.column("walk",ColumnKind::list);
    if(walk.element!=ColumnKind::u8)throw std::runtime_error("The column \"walk\" of the module's table \"figures\" must hold lists of u8.");
    for(std::size_t i=0;i<walk.listSize(row);++i)f.walk.push_back(int(walk.listValue(row,i)));
    if(!validModuleName(f.name)||f.cellWidth<1||f.cellHeight<1||f.footX>f.cellWidth||f.footY>f.cellHeight||f.ticks<1||f.walk.empty())
        throw std::runtime_error("Row "+std::to_string(row)+" of the module's table \"figures\" does not describe a figure.");
    return f;
}
Figure figureOfCharacter(const Tables& tables,std::size_t character){
    const auto& t=tables.table("characters");
    const auto& figure=t.column("figure",ColumnKind::ref);
    if(character>=t.rows)throw std::runtime_error("The module has no character "+std::to_string(character)+".");
    if(figure.number(character)==noRow)throw std::runtime_error("Character "+std::to_string(character)+" of the module has no figure to walk with.");
    return figureOf(tables,std::size_t(figure.number(character)));
}
}
