#include "battle_commands.h"
#include <algorithm>

namespace seraph {
int createMemberSelectAbilityList(BattlePersistentState& game,const std::vector<PassiveRecord>& defs,
    const MemberStatusImage& member,bool commandsOnly) {
    game.selectAbilityCount=0;game.selectAbilities.fill(0);
    const auto owner=game.members.at(member.view().i8(0x30)).view();
    const auto& shared=game.sharedAbilities.at(game.bagSide);
    for(unsigned id=3;id<std::min<std::size_t>(defs.size(),128);++id) {
        const auto& d=defs[id].body;
        if(!((shared[id/8]|owner.u8(0x9c+id/8))&(1U<<(id&7))) || (d[17]&12)) continue;
        bool replaced=false;
        if(d[4]) for(int i=0;i<game.selectAbilityCount;++i) {
            const auto previous=game.selectAbilities[std::size_t(i)];const auto& old=defs.at(std::size_t(previous)).body;
            if(previous==int(id) || (d[4]==old[4] && old[5]<d[5])) {
                game.selectAbilities[std::size_t(i)]=int(id);replaced=true;break;
            }
        }
        // Replacement precedes commandsOnly filtering in the original, even
        // when the higher-priority replacement itself has no command.
        if(!replaced && (!commandsOnly || d[6])) game.selectAbilities[std::size_t(game.selectAbilityCount++)]=int(id);
    }
    return game.selectAbilityCount;
}
void setBattlePlayerAbility(BattlePersistentState& game,const std::vector<PassiveRecord>& defs,BattleImageView a) {
    const auto id=a.i32(0x10);if(id<0) return;
    for(unsigned at=0x2b4;at<0x3b4;at+=4) a.put32(at,UINT32_MAX);
    for(unsigned at=0x3b4;at<0x3f4;++at) a.put8(at,0);
    const auto& member=game.members.at(id);const auto m=member.view();
    auto command=[&](int index,int cmd,bool enabled) {
        if(index<0 || index>=64) throw Unsupported("Battle command list exceeds original actor owner");
        a.put32(0x2b4+4*unsigned(index),cmd);
        // Preserve the signed-command alias when it remains inside the actor.
        // An original out-of-owner write remains an explicit hazard boundary.
        const auto at=std::int64_t(0x3b4)+cmd;
        if(at<0 || at>=std::int64_t(a.size())) throw Unsupported("Battle command enable writes outside actor owner");
        a.put8(std::size_t(at),enabled);
    };
    if(!(a.u32(0xc0)&0x40000000U)) {
        a.put32(0x2b0,0);const int count=m.i16(0x412);
        for(int i=0;i<count;++i) {
            const auto cmd=m.i16(0x414+2*unsigned(i));
            if(cmd && cmd<64) {
                const auto n=a.i32(0x2b0);
                if(n<0 || n>=64) throw Unsupported("Battle command list exceeds original actor owner");
                a.put32(0x2b4+4*unsigned(n),cmd);a.put32(0x2b0,n+1);
                const auto at=std::int64_t(0x3b4)+cmd;
                if(at<0 || at>=std::int64_t(a.size())) throw Unsupported("Battle command enable writes outside actor owner");
                a.put8(std::size_t(at),!(m.u32(0xac)&(1U<<(i&31))));
            }
        }
        return;
    }
    auto abilityCommand=[&](int aid){return int(defs.at(std::size_t(aid)).body[6]);};
    if(!(a.u32(0xc0)&0x20000000U)) {
        createMemberSelectAbilityList(game,defs,member,true);a.put32(0x3f4,0);
        for(unsigned at=0x3f8;at<0x408;at+=4) a.put32(at,UINT32_MAX);
        for(int k=0;k<std::min(game.selectAbilityCount,4);++k) {
            int index,aid;
            do {index=game.random.rand(game.selectAbilityCount);aid=game.selectAbilities.at(std::size_t(index));} while(aid<1);
            const auto count=a.i32(0x3f4);a.put32(0x3f8+4*unsigned(k),aid);a.put32(0x3f4,count+1);
            command(count,abilityCommand(aid),true);game.selectAbilities[std::size_t(index)]=-1;
        }
        a.put32(0xc0,a.u32(0xc0)|0x20000000U);
    } else {
        const int count=a.i32(0x3f4);
        if(count<0 || count>4) throw Unsupported("Memorandom cache exceeds original four cells");
        for(int k=0;k<count;++k) command(k,abilityCommand(a.i32(0x3f8+4*unsigned(k))),true);
    }
    const auto count=a.i32(0x3f4);command(count,3,true);command(count+1,4,true);
    a.put32(0x2b0,count); // Original count excludes Defend and Change.
}
}
