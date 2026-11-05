#pragma once
#include "field_message.h"
namespace seraph {
// FieldClass byte 0x5b0: historically called SkipMode; it gates speaker/money drawing.
void fieldSetMessageSkipMode(bool& mode,unsigned operand);
void fieldResetMessageMode(bool& mode,bool& mapNameShown,FieldMessage&);
bool fieldMessageSpeakerVisible(bool skipMode,const FieldMessage&);
int fieldMessageWindowY(const FieldMessage&);
struct FieldMoneyPresentation {
    std::array<int,4> window{40,0,168,36};
    int alpha=200,x=184,y=0,flags=0x14;
    std::string text;
};
std::optional<FieldMoneyPresentation> fieldMessageMoneyPresentation(bool skipMode,int position,
    std::int32_t money,const std::function<std::string(int)>& systemMessage);
}
