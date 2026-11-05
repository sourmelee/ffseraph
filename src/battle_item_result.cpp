#include "battle_item_result.h"

namespace seraph {
void stepBattleItemResult(BattleState& b,const std::function<void(int,int)>& addItem) {
    auto v=b.view();const auto step=v.i32(0x6df4);
    if(step==100) v.put32(0x6dec,4);
    else if(step==2) {
        const auto old=v.i32(0x6df8);v.put32(0x6df8,v.u32(0x6df8)+24U);
        if(old>231){v.put32(0x6df4,100);v.put32(0x6df8,255);}
    } else if(step==0) {
        for(unsigned k=0;k<10;++k)if(v.i32(0x7e30+4*k)>0 && v.i32(0x7e58+4*k)>0 && !addItem)
            throw Unsupported("BattleResult requires original AddItem ownership");
        for(unsigned k=0;k<10;++k) {
            const int id=v.i32(0x7e30+4*k),count=v.i32(0x7e58+4*k);
            if(id>0 && count>0)addItem(id,count);
        }
        v.put8(0x38,1);v.put32(0x3c,0x01100020);v.put32(0x40,6);
        v.put32(0x7df4,v.u32(0x7df4)|1U);v.put32(0x6df4,2);
    }
}
bool battleItemResultLegacyBoundary(const std::string& text) {
    return text.rfind("BattleScene retained BattleScaduleWin item drops require original item-result ownership: formation ",0)==0;
}
std::optional<BattleItemResultPresentation> battleItemResultPresentation(const BattleState& b,
    const std::function<std::string(int)>& message,const std::function<std::pair<std::string,int>(int)>& item) {
    const auto v=b.view();if(v.i32(0x6de8)!=3)return {};
    if(!message || !item)throw Unsupported("BattleResultDraw requires original message/item owners");
    BattleItemResultPresentation out;out.title=message(0x108);
    for(int k=0;k<10;++k) {
        const int id=v.i32(0x7e30+4*k),count=v.i32(0x7e58+4*k);
        if(id>0 && id<640 && count>0) {
            const auto data=item(id);const int kind=data.second;
            out.rows.push_back({k,id,count,(k&1)?344:72,(k>>1)*39+72,kind<24?kind*2+58:-1,data.first});
        }
    }
    if(v.i32(0x6df8)>0)out.fade=v.u32(0x6df8); // Original GetColor packs raw alpha.
    return out;
}
}
