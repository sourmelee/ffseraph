#include "field_map.h"
#include <stdexcept>

namespace seraph::neutral {
FieldMap fieldMap(const ModuleMap& m){
    if(m.dots!=32)throw std::runtime_error("The module's map has squares of "+std::to_string(m.dots)+" dots; the field walks squares of 32.");
    if(m.sheets.size()>fieldSheetLimit)
        throw std::runtime_error("The module's map names "+std::to_string(m.sheets.size())+" sheets of tiles; the field holds "+
            std::to_string(fieldSheetLimit)+" a map.");
    FieldMap out;
    auto& map=out.map;
    map.start.width=m.width;map.start.height=m.height;map.start.x=m.startX;map.start.y=m.startY;
    map.start.direction=m.facing;
    map.overhead=m.under-1;    // the figures are drawn after the topmost layer under them
    map.images.ids={-1,-1};
    for(std::size_t i=0;i<m.sheets.size();++i){
        map.images.ids[i]=int(i); // a number in memory only: the sheet's place in the map's own list
        out.chips[i].assign(256,FieldChip{15,0}); // a tile says nothing of walls: they are marks on squares
    }
    for(std::size_t l=0;l<m.layers.size();++l){
        FieldTileLayer layer;layer.enabled=true;layer.tiles=m.layers[l];
        map.layers.push_back(std::move(layer));
    }
    // The walls are a layer of their own in memory, after the layers that are drawn, and the figures stand on it.
    // The field asks a square two things: the effect on it (its own table: 1 blocked, 2 open whatever the sides say)
    // and the sides its chip lets pass. So a square's chip here is one of sixteen, the number of each its open sides;
    // they take the first sixteen places of the first list of chips, which nothing else is asked.
    if(out.chips[0].empty())out.chips[0].assign(256,FieldChip{15,0});
    for(std::uint32_t sides=0;sides<16;++sides)out.chips[0][sides]=FieldChip{sides,0};
    FieldTileLayer walls;walls.enabled=true;
    walls.tiles.reserve(m.walls.size());walls.effects.reserve(m.walls.size());
    for(int y=0;y<m.height;++y)for(int x=0;x<m.width;++x){
        const auto mark=m.mark(x,y);
        walls.tiles.push_back(std::uint16_t(m.sides(x,y)));
        walls.effects.push_back(mark==ModuleMap::wallBlocked||mark==ModuleMap::wallOpen?mark:std::uint8_t(0));
    }
    map.start.layer=int(map.layers.size());
    map.layers.push_back(std::move(walls));
    return out;
}
bool mayStep(const FieldMap& f,int x,int y,unsigned direction){
    return fieldMapPass(f.map,f.chips,f.map.start.layer,x,y,direction);
}
}
