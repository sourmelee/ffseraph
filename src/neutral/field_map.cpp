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
    map.start.layer=m.under-1; // the figures walk on the topmost layer under them
    map.overhead=m.under-1;    // and are drawn after it
    map.images.ids={-1,-1};
    for(std::size_t i=0;i<m.sheets.size();++i){
        map.images.ids[i]=int(i); // a number in memory only: the sheet's place in the map's own list
        out.chips[i].assign(256,FieldChip{15,0}); // every tile lets pass in all four directions
    }
    for(std::size_t l=0;l<m.layers.size();++l){
        FieldTileLayer layer;layer.enabled=true;layer.tiles=m.layers[l];
        // The walls stand on the layer the figures walk on.
        if(l==m.under-1)layer.effects=m.walls;
        map.layers.push_back(std::move(layer));
    }
    return out;
}
bool mayStep(const FieldMap& f,int x,int y,unsigned direction){
    return fieldMapPass(f.map,f.chips,f.map.start.layer,x,y,direction);
}
}
