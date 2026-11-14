#include "field_map_name.h"
#include "battle_controls.h"
namespace seraph {
std::vector<std::string> fieldMapNames(const Bytes& systemMessages,int language) {
    std::vector<std::string> names;
    for(const auto& row:battleLocalizedSection(systemMessages,0x2c,1,language))names.push_back(row.at(0));
    return names;
}
std::string fieldMapName(const std::vector<std::string>& names,int nameId) {
    if(nameId<=0||std::size_t(nameId)>=names.size())return {};
    const auto& text=names[std::size_t(nameId)];
    return text.substr(0,text.find('\n'));
}
int fieldMapHeaderName(const Bytes& header) {return header.sbe16(6);}
void fieldShowMapName(bool& shown,int& currentId,bool replace,int id){if(replace)currentId=id;shown=true;}
void fieldMoveMapName(bool& shown,unsigned keys,bool ended,int steps,unsigned closeAt){if(shown)shown=!(keys&0xdf0174U)&&!(ended&&steps==int(closeAt));}
std::optional<FieldMapNamePresentation> fieldMapNamePresentation(bool shown,int id,const std::function<std::string(int)>& lookup){
    if(!shown||id<=0)return {};
    if(!lookup)throw Unsupported("Map name requires its loaded localized table");
    FieldMapNamePresentation p;p.text=lookup(id);p.text=p.text.substr(0,p.text.find('\n'));return p;
}
}
