#include "field_party_reference.h"
#include "field_actors.h"
namespace seraph {
bool fieldSharedMagicLearned(const std::array<std::uint8_t,32>& bank,int magic) {
    if(magic>0xff)return false;
    if(magic<0)throw Unsupported("IsLearnMagicGlobal negative magic id reads outside the shared bank");
    return (bank[std::size_t(magic)>>3]>>(unsigned(magic)&7U))&1U;
}
std::int32_t fieldPartyReference(FieldPartyReferences& w,int parameter,int type,std::int32_t index) {
    const auto call=[&](const char* name,int arg=0) {
        if(!w.game) throw Unsupported("Party reference requires game provider: "+std::string(name));
        return w.game(name,arg);
    };
    const auto word=[](std::uint32_t value){return value<=0x7fffffffU?std::int32_t(value):std::int32_t(std::int64_t(value)-0x100000000LL);};
    switch(type) {
    case 0:if(index==0) return parameter;break;
    case 1:
        if(std::uint32_t(index)<6) {
            if(index==5) {if(!w.map) throw Unsupported("Party map reference needs actual loaded map ID");return *w.map;}
            if(!w.player) throw Unsupported("Party position reference needs actual player actor");
            const auto& a=*w.player;
            if(index==0) return word(std::uint32_t(a[FieldActor::x])|(std::uint32_t(a[FieldActor::y])<<8)|(std::uint32_t(a[FieldActor::layer])<<20));
            return a[index==1?FieldActor::x:index==2?FieldActor::y:index==3?FieldActor::layer:FieldActor::facing];
        }
        break;
    case 2:
        if(std::uint32_t(index)<5) return call("GameClass::GetPartyMemberID",index);
        if(index==5) return call("GameClass::GetPartyMemberID",call("GameClass::GetControlMemberPos"));
        if(index==6) return call("GameClass::GetMemberNum");
        break;
    case 3:return call("GameClass::GetMoney"); // Original ignores parameter/index.
    case 4:
        if(std::uint32_t(index)<4) {
            const auto& words=w.dungeon?*w.dungeon:w.game25348;
            if(!words)throw Unsupported("Party reference needs owned game words25348");
            return words->at(std::size_t(index));
        }
        break;
    case 5:return word(std::uint32_t(call("GameClass::IsLearnJob",index))&1U);
    case 6:return word(std::uint32_t(call("GameClass::IsLearnMagicGlobal",index))&1U);
    case 7:return call("GameClass::GetMemory",index);
    }
    ++w.diagnostics;return 0; // Original invalid-parameter diagnostic, not a missing provider.
}
}
