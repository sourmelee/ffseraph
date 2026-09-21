#include "seraph.h"

namespace seraph {
std::optional<EnemyWaitAppearance> enemyWaitAppearance(const EnemyWaitState& state) {
    if(state.locked) return std::nullopt;
    int sequence=state.baseSequence;
    if(state.flagsB8&0x20000) sequence=(state.flagsB4&0x30) ? 0 : 10;
    if(!state.actionActive) {
        if(state.flagsB4&0x80) sequence=9;
        else if((state.flagsB4&0x594f) || (state.flagsB8&0x20000001)) sequence=3;
        else if((state.flagsB8&0x13900000) || (state.flagsC0&0x100)) sequence=1;
    }
    return EnemyWaitAppearance{sequence,bool((state.flagsBC&0x8000) || (state.flagsB4&0x400)),bool(state.flagsB8&2)};
}
std::array<int,2> animatedEnemyBasePosition(const std::array<int,2>& position) {
    for(auto value:position) if(value<-32768 || value>32767)
        throw Unsupported("Formation coordinate outside signed 16-bit source range");
    // SetBtlEnemyModel gives animated controllers a 32x48 box. SetBtlEnemyParam
    // adds half that box after CopyAnimeData; these are not the sprite's 48x48 dimensions.
    return {position[0]+16,position[1]+24};
}
std::array<int,4> battleBackgroundRect(int width,int height) {
    if(width<=0 || height<=0 || width>32767 || height>32767)
        throw Unsupported("Background dimensions outside supported texture range");
    // DrawBtlBg adds four destination pixels horizontally; negative halves truncate toward zero.
    return {(640-(width+4))/2,(384-height)/2,width+4,height};
}
}
