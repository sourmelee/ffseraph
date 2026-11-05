#include "field_dialog_control.h"
namespace seraph {
void fieldSetMessageSkipMode(bool& mode,unsigned operand){mode=operand!=0;}
void fieldResetMessageMode(bool& mode,bool& shown,FieldMessage& message){
    mode=false;shown=false;message.setNextMode(0);
}
bool fieldMessageSpeakerVisible(bool skip,const FieldMessage& message){return message.active()&&!skip&&!message.speaker.empty();}
int fieldMessageWindowY(const FieldMessage& message){return message.windowPosition()==1?0x124:0;}
std::optional<FieldMoneyPresentation> fieldMessageMoneyPresentation(bool skip,int position,
    std::int32_t money,const std::function<std::string(int)>& systemMessage){
    if(!skip)return {};
    if(!systemMessage)throw Unsupported("Message money window requires localized system messages");
    FieldMoneyPresentation p;p.window[1]=position==1?256:position==0?92:0;p.y=p.window[1]+18;
    auto currency=systemMessage(0xcb);currency=currency.substr(0,currency.find('\0'));
    p.text=std::to_string(money)+" "+currency;return p;
}
}
