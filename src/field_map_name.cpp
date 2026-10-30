#include "field_map_name.h"
namespace seraph {
void fieldShowMapName(bool& shown,int& currentId,bool replace,int id){if(replace)currentId=id;shown=true;}
void fieldMoveMapName(bool& shown,unsigned keys,bool ended,int steps,unsigned closeAt){if(shown)shown=!(keys&0xdf0174U)&&!(ended&&steps==int(closeAt));}
std::optional<FieldMapNamePresentation> fieldMapNamePresentation(bool shown,int id,const std::function<std::string(int)>& lookup){
    if(!shown||id<=0)return {};
    if(!lookup)throw Unsupported("Map name requires its loaded localized table");
    FieldMapNamePresentation p;p.text=lookup(id);p.text=p.text.substr(0,p.text.find('\n'));return p;
}
}
