#include "field_map.h"
#include <stdexcept>

namespace seraph::neutral {
FieldMap fieldMap(const ModuleMap& m){
    if(m.dots!=32)throw std::runtime_error("The module's map has squares of "+std::to_string(m.dots)+" dots; the field walks squares of 32.");
    FieldMap out;
    auto& map=out.map;
    map.start.width=m.width;map.start.height=m.height;map.start.x=m.startX;map.start.y=m.startY;
    map.start.direction=m.facing;
    map.overhead=0;map.images.ids={-1,-1};
    // The walls are the field's one layer, and the figures stand on it.
    // The field asks a square two things: the effect on it (its own table: 1 blocked, 2 open whatever the sides say)
    // and the sides its chip lets pass. So a square's chip here is one of sixteen, the number of each its open sides;
    // they take the first sixteen places of the first list of chips, which nothing else is asked.
    out.chips[0].assign(256,FieldChip{15,0});
    for(std::uint32_t sides=0;sides<16;++sides)out.chips[0][sides]=FieldChip{sides,0};
    FieldTileLayer walls;walls.enabled=true;
    walls.tiles.reserve(m.walls.size());walls.effects.reserve(m.walls.size());
    for(int y=0;y<m.height;++y)for(int x=0;x<m.width;++x){
        const auto mark=m.mark(x,y);
        walls.tiles.push_back(std::uint16_t(m.sides(x,y)));
        walls.effects.push_back(mark==ModuleMap::wallBlocked||mark==ModuleMap::wallOpen?mark:std::uint8_t(0));
    }
    map.start.layer=0;
    map.layers.push_back(std::move(walls));
    return out;
}
bool mayStep(const FieldMap& f,int x,int y,unsigned direction){
    return fieldMapPass(f.map,f.chips,f.map.start.layer,x,y,direction);
}
}
