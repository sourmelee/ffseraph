#pragma once
#include "seraph.h"
namespace seraph {
std::vector<std::string> fieldMapNames(const Bytes& systemMessages,int language);
std::string fieldMapName(const std::vector<std::string>& names,int nameId);
int fieldMapHeaderName(const Bytes& header);
void fieldShowMapName(bool& shown,int& currentId,bool replace,int id);
void fieldMoveMapName(bool& shown,unsigned keyTriggers,bool stepEnded,int steps,unsigned closeAt);
struct FieldMapNamePresentation {
    std::array<int,4> window{0,8,640,36};
    int alpha=200,x=320,y=26,flags=0x12;
    std::uint32_t color=0xffffffffU;
    std::string text;
};
std::optional<FieldMapNamePresentation> fieldMapNamePresentation(bool shown,int id,const std::function<std::string(int)>& lookup);
}
