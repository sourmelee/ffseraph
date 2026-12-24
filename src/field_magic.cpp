#include "field_magic.h"
#include "battle_spells.h"
#include <algorithm>

namespace seraph {
std::vector<bool> fieldMagicKnowledge(const BattlePersistentState& g,const BattleMemberTables& t,int id){
    const auto m=g.members.at(id).view(),owner=g.members.at(m.i8(0x30)).view();std::array<std::uint8_t,32> bits{};
    for(unsigned i=0;i<32;++i)bits[i]=owner.u8(0x5c+i);
    return resolvedMagicKnowledge(t.initial.categories,t.initial.links,g.sharedMagic.at(g.bagSide),bits);
}
void refreshFieldMagicMember(BattlePersistentState& g,const BattleMemberTables& t,int id){
    auto& member=g.members.at(id);refreshBattleMemberEquipment(g,member,t);setMemberMagicStatus(member,t,fieldMagicKnowledge(g,t,id));
}
void fieldMagicCommands(FieldMagicList& out,const BattlePersistentState& g,const BattleMemberTables& t,int id){
    const auto m=g.members.at(id).view();const unsigned count=unsigned(g.commands.size());
    out.commands.clear();out.commandEnabled.assign(count,0);std::uint32_t every=0,current=0,known=0;
    auto categories=[&](int ability){const auto& a=t.initial.passives.at(ability).body;const unsigned command=a[6],on=(unsigned(a[7])<<8)|a[8];return command&&on?g.commands.at(command).view().u32(0x20):0U;};
    const int innate=m.i16(0x2f4),slots=m.i16(0x302);if(innate<0||innate>6||slots<0||slots>6)throw Unsupported("Field magic abilities exceed their original slots");
    for(int i=0;i<innate;++i)every|=categories(m.i16(0x2f6+2*i));
    for(int i=0;i<slots;++i)if(const int a=m.i16(0x304+2*i);a>0)every|=categories(a);current=every;
    const auto owner=g.members.at(m.i8(0x30)).view();const auto& shared=g.sharedAbilities.at(g.bagSide);
    for(unsigned a=0;a<std::min<std::size_t>(128,t.initial.passives.size());++a){const auto& d=t.initial.passives[a].body;
        if(((shared[a/8]|owner.u8(0x9c+a/8))&(1U<<(a&7)))&&!(d[17]&12)&&d[6])every|=g.commands.at(d[6]).view().u32(0x20);
    }
    const auto magic=fieldMagicKnowledge(g,t,id);for(unsigned sid=0;sid<g.magicCount;++sid)if(sid<magic.size()&&magic[sid])known|=1U<<(g.magic.at(sid).view().u8(0x10)&31);
    std::vector<std::int64_t> keys;
    for(unsigned command=0;command<count;++command){const auto c=g.commands.at(command).view();const auto flags=c.u8(0x2c),side=c.u8(0x2a);const auto cats=c.u32(0x20);
        if(!(flags&1)||(side&&!(side&m.u8(0x32))))continue;
        if(!(((flags&2)&&(cats&every))||((flags&4)&&(cats&known))))continue;
        out.commandEnabled[command]=(cats&current)!=0;out.commands.push_back(int(command));keys.push_back(c.u8(0x2b));
    }
    // Native QuickSort is intentionally unstable for equal keys.
    std::vector<std::array<int,2>> stack;if(!keys.empty())stack.push_back({0,int(keys.size())-1});
    while(!stack.empty()){const auto range=stack.back();stack.pop_back();const int low=range[0],high=range[1];if(low>=high)continue;
        const auto pivot=(keys[low+(high-low)/2]+keys[low]+keys[high])/3;int i=low,j=high,ai=0,steps=0;
        for(;;){ai=i;while(keys[ai]<pivot)++ai;int bj=j;while(pivot<keys[bj])--bj;steps=ai-i+1;
            if(bj<=ai||keys[ai]==keys[bj])break;std::swap(keys[ai],keys[bj]);std::swap(out.commands[ai],out.commands[bj]);i=ai;j=bj;
        }
        if(high<=low+1||(low+1)-i==steps)continue;if(ai-1!=low&&low<=ai-1)stack.push_back({low,ai-1});if(high>ai)stack.push_back({ai,high});
    }
}
bool fieldMagicSelectable(ConstBattleImageView member,ConstBattleImageView spell,int id,bool field,bool teleport,bool freeMp){
    if(id<0||id>=512)throw Unsupported("Field spell exceeds its original castable owner");
    if(!(member.u8(0x2b4+id/8)&(1U<<(id&7)))||!(spell.u8(0x20)&1)||(!freeMp&&spell.u8(0x19)>member.i32(0x11c))||(member.u32(0x120)&0xc8))return false;
    if((member.u32(0x120)&0x20)&&!(spell.u8(0x3e)==1&&(spell.u16(0x40)&0x20)))return false;
    return spell.i16(0x34)!=7||(field&&teleport);
}
void fieldMagicSpells(FieldMagicList& out,const BattlePersistentState& g,const BattleMemberTables& t,int member,int command,const FieldItemInventory& bag,bool field,bool teleport){
    out.cursor=0;out.columns=2;out.spells.clear();out.icons.clear();out.selectable.clear();if(!command)return;
    out.spells=battleSpellCommandList(g,t,member,command,bag.slots.at(bag.activeBag),[&](int id){return bag.counts.at(bag.activeBag).at(id);},true);
    out.selectable.assign(out.spells.size(),0);out.icons.assign(out.spells.size(),0);if(out.spells.empty())return;
    const auto c=g.commands.at(command).view();const auto cats=c.u32(0x20);int icon=0;
    if(cats&2)icon=0x6a;else if(cats&4)icon=0x6c;else if(cats&8)icon=0x6e;else if(cats&1)return;
    out.columns=c.u16(0x1e)&4?3:2;const auto m=g.members.at(member).view();
    for(unsigned i=0;i<out.spells.size();++i){const int id=out.spells[i];out.icons[i]=icon;out.selectable[i]=fieldMagicSelectable(m,g.magic.at(id).view(),id,field,teleport,g.boosts.on(StoryBoosts::freeMagic));}
    // MakeListToCommand already pads normal spell categories to the column count.
    while(out.spells.size()%out.columns){out.spells.push_back(0);out.icons.push_back(0);out.selectable.push_back(0);}
}
std::string fieldMagicUnavailable(const BattlePersistentState& g,int spell,bool teleportOwned){
    if(spell<=0||!g.magic.count(spell))return "No spell in this slot.";const auto m=g.magic.at(spell).view();
    if(teleportOwned&&m.i16(0x34)==7&&m.u8(0x3c)==4)return {};
    if(m.u8(0x3c)||m.i16(0x34)<0||m.i16(0x34)>3)return "This spell is not available yet.";
    return {};
}
}
