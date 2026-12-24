#include "battle_victory.h"
#include "battle_members.h"
#include "battle_message.h"
#include <algorithm>

namespace seraph {
namespace {
std::int32_t wrap(std::int64_t n) {
    const auto word=std::uint32_t(n);
    return word<=INT32_MAX?std::int32_t(word):std::int32_t(std::int64_t(word)-0x100000000LL);
}
const MemberStatusImage& member(ConstBattleImageView a,const BattlePersistentState& game) {
    const auto h=a.u64(8);
    if(!h || h>std::uint64_t(INT32_MAX)+1) throw Unsupported("BattleScaduleWin requires persistent member ownership");
    const auto found=game.members.find(int(h-1));
    if(found==game.members.end()) throw Unsupported("BattleScaduleWin requires its persistent member record");
    return found->second;
}
std::int32_t bonus(std::int32_t pool,std::int32_t percent) {
    return wrap(std::int64_t(wrap(std::int64_t(percent)*pool)/100)+pool);
}
}
bool checkBattleEnd(BattleState& b,const BattleEndCheckServices& s) {
    unsigned party=0,enemy=0;
    for(unsigned slot=0;slot<13;++slot) {
        const auto a=b.actor(slot);
        if(a.u8(0) && !(a.u8(0xb4)&0xc0U)) {
            if(a.i32(0x14)==0) ++party;else ++enemy;
        }
    }
    if(party && enemy) return false;
    auto v=b.view();v.put8(0x7c4c,0);
    if(!s.cancelMenu) throw Unsupported("CheckBattleEnd requires EndBattleMenu");
    s.cancelMenu();v.put8(0x6e0c,0);
    v.put32(0x7dec,v.u32(0x7dec)|(party?0x100U:0x200U));
    v.put64(0x6e04,0);v.put64(0x6dfc,party?3:4);
    if(party) for(int slot=0;slot<s.activePartyCount;++slot) {
        if(slot>=13) throw Unsupported("CheckBattleEnd party count exceeds native actor ownership");
        if(!s.hideStatus) throw Unsupported("CheckBattleEnd requires SetChrStatusNoDisp");
        s.hideStatus(unsigned(slot));
    }
    return true;
}
void stepBattleVictoryEntry(BattleState& b,const BattleVictoryServices& s) {
    auto v=b.view();
    if(v.i32(0x6e00)!=0)
        throw Unsupported("BattleScaduleWin phase "+std::to_string(v.i32(0x6e00))+" requires victory-pose and reward ownership");
    if(v.u8(0x6e7b)) {
        if(!(v.u8(0x7dd4)&4U) && !(v.u8(0x7de9)&1U)) {
            if(!s.reserveBgm) throw Unsupported("BattleScaduleWin requires ReserveBGM");
            s.reserveBgm(0x25,false);
        }
        for(int slot=0;slot<s.activePartyCount;++slot) {
            if(slot>=13) throw Unsupported("BattleScaduleWin party count exceeds native actor ownership");
            const auto a=b.actor(unsigned(slot));
            if(a.u8(0) && !(a.u32(0xb4)&0xc0U) && !(a.u8(0xb9)&0xcU)) {
                if(!s.moveHome) throw Unsupported("BattleScaduleWin requires original MovePos");
                s.moveHome(unsigned(slot));
            }
        }
        v.put32(0x7df4,v.u32(0x7df4)|4U);
        v.put32(0x7df8,std::max(v.i32(0x7df8),10));
        v.put32(0x7df4,v.u32(0x7df4)|2U);
    }
    v.put32(0x6e00,1);
}
void prepareBattleVictoryRewards(BattleState& b,const BattlePersistentState& game,
    const BattleMemberTables& tables,const BattleVictoryRewardServices& s) {
    auto v=b.view();if(v.i32(0x6e00)!=1) throw Unsupported("Victory reward preparation requires original phase1");
    const int count=s.activePartyCount;
    if(count>13) throw Unsupported("BattleScaduleWin party count exceeds native actor ownership");
    if(v.u8(0x6e7b)) for(int slot=0;slot<count;++slot) {
        const auto a=b.actor(unsigned(slot));
        if(a.u8(0) && !(a.u8(0xb4)&0xc0U) && !(a.u8(0xb9)&0xcU)) {
            if(!s.pose) throw Unsupported("BattleScaduleWin requires original victory animation");
            s.pose(unsigned(slot));
        }
    }
    v.put32(0x7e28,0);v.put64(0x7e20,0);v.put64(0x7e18,0);
    for(int slot=0;slot<count;++slot) {
        const auto a=b.actor(unsigned(slot));
        if(a.u8(0) && a.i32(0x14)==0 && !(a.u8(0xb4)&0xc0U)) {
            const auto m=member(a,game).view();
            for(const auto& p:std::array<std::array<unsigned,2>,5>{{{0x7e18,0x164},{0x7e1c,0x160},{0x7e20,0x168},{0x7e24,0x16c},{0x7e28,0x170}}})
                v.put32(p[0],wrap(std::int64_t(v.i32(p[0]))+m.i32(p[1])));
        }
    }
    const int gil=v.i32(0x7e08);
    if(gil<1) v.put32(0x7e08,0);
    else {
        const auto amount=bonus(gil,v.i32(0x7e1c));v.put32(0x7e08,amount);
        if(!s.addMoney) throw Unsupported("BattleScaduleWin requires original AddMoney");
        s.addMoney(amount);
    }
    const int exp=v.i32(0x7e04);
    if(exp<1) v.put32(0x7e04,0);
    else {
        int amount=bonus(exp,v.i32(0x7e18)),survivors=0;
        for(int slot=0;slot<count;++slot) {
            const auto a=b.actor(unsigned(slot));
            if(a.u8(0) && !(a.u8(0xb4)&0xc0U)) ++survivors;
        }
        if(survivors) amount=std::max(1,amount/survivors);
        v.put32(0x7e04,amount);
    }
    bool eligible=false;
    for(int slot=0;slot<count;++slot) {
        const auto a=b.actor(unsigned(slot));
        if(a.u8(0) && !(a.u8(0xb4)&0xc0U) && canBattleMemberReceiveAp(member(a,game).view(),tables)) {
            eligible=true;break;
        }
    }
    const auto ap=v.i32(0x7e0c);v.put32(0x7e0c,eligible && ap>0?bonus(ap,v.i32(0x7e20)):0);
    if(v.i32(0x7e08)>0 || v.i32(0x7e04)>0 || v.i32(0x7e0c)>0) v.put32(0x6e00,2);
    else {
        if(!(v.u8(0x7ded)&8U)) {
            const auto duration=v.i32(0x7e2c)<1?16U:8U,alpha=v.i32(0x7e2c)<1?255U:128U;
            v.put32(0xbc,duration);v.put32(0xc0,duration);v.put32(0xb4,0);v.put32(0xb8,alpha);
            v.put64(0xac,0xff000000ffULL);v.put32(0xa8,(v.u32(0xa8)&0xfffffff0U)|3U);
            v.put32(0x7df4,v.u32(0x7df4)|0x20U);
        }
        v.put32(0x6e00,300);
    }
}
void stepBattleVictoryContinuation(BattleState& b,const BattleVictoryContinuationServices& s) {
    auto v=b.view();const int phase=v.i32(0x6e00);
    const auto wait=[&](unsigned mode,int frames){v.put8(0x38,1);v.put32(0x3c,mode);v.put32(0x40,frames);v.put32(0x7df4,v.u32(0x7df4)|1U);};
    const auto summary=[&]{wait(0x1100020,8);v.put32(0x6e00,200);};
    const auto fade=[&](unsigned duration,unsigned alpha){if(!(v.u8(0x7ded)&8U)) {
        v.put32(0xb4,0);v.put32(0xb8,alpha);v.put32(0xbc,duration);v.put32(0xc0,duration);
        v.put64(0xac,0xff000000ffULL);v.put32(0xa8,(v.u32(0xa8)&0xfffffff0U)|3U);v.put32(0x7df4,v.u32(0x7df4)|0x20U);
    }};
    if(phase==200) {if(v.i32(0x7e2c)>0){v.put8(0x7c6c,0);fade(8,128);}else fade(16,255);v.put32(0x6e00,201);return;}
    if(phase==201 || phase==300) {v.put8(0x7c6c,0);if(v.i32(0x7e2c)>0 && s.retainItemResultBoundary) throw Unsupported("BattleScaduleWin item drops require original item-result ownership");v.put32(0x6dec,v.i32(0x7e2c)>0?3:4);return;}
    if(phase==2) {if(v.i32(0x7e04)>0){v.put64(0x6e00,3);return;}v.put32(0x6e00,100);if(v.i32(0x7e0c)>0)return;summary();return;}
    int slot=v.i32(0x6e04);
    if(phase==102) {
        if(slot<0||slot>=13||!s.jobText||!s.learnedEntries)
            throw Unsupported("BattleScaduleWin job message requires its job and learning owners");
        startBattleTopMessage(b,s.jobText(unsigned(slot)),-1);
        wait(0x1100020,6);v.put32(0x6e00,s.learnedEntries->empty()?104:103);return;
    }
    if(phase==103) {
        if(!s.learnedEntries||!s.learnedText)throw Unsupported("BattleScaduleWin requires learned ability and magic text");
        auto index=v.u32(0x6e08);
        while(index<s.learnedEntries->size()) {
            const auto [kind,id]=(*s.learnedEntries)[index++];
            v.put32(0x6e08,index);
            if(kind<1||kind>3)continue;
            startBattleTopMessage(b,s.learnedText(kind,id),-1);v.put32(0x7d74,0);wait(0x1100020,6);
            if(index<s.learnedEntries->size())return;
            break;
        }
        v.put32(0x6e00,104);return;
    }
    const bool distribute=phase==3 || phase==5 || phase==104;
    if(distribute) {
        if(phase!=3) {slot=wrap(std::int64_t(slot)+1);v.put32(0x6e04,slot);}
        if(slot>=s.activePartyCount){summary();return;}
        if(slot<0 || slot>=13) throw Unsupported("BattleScaduleWin member index outside original actor ownership");
        const auto a=b.actor(unsigned(slot));
        if(!a.u8(0) || (a.u8(0xb4)&0xc0U)){v.put32(0x6e00,5);return;}
        if(!s.addExp || !s.levelUp) throw Unsupported("BattleScaduleWin requires original EXP and LevelUp owners");
        s.addExp(a.i32(4),v.i32(0x7e04));
        if(s.levelUp(a.i32(4))) {
            v.put32(0x87cc,a.u32(0x10));if(!s.topMessage)throw Unsupported("LevelUp requires its original message");s.topMessage(0x103);
            wait(0x1100020,6);v.put32(0x6e00,4);v.put32(0x6e08,0);return;
        }
    } else if(phase!=4 && phase!=100 && phase!=101) throw Unsupported("BattleScaduleWin phase "+std::to_string(phase)+" requires original progression ownership");
    if(phase!=101) v.put32(0x6e00,100);
    if(phase==101 || v.i32(0x7e0c)>0) {
        v.put32(0x6e00,101);if(slot<0||slot>=13)throw Unsupported("BattleScaduleWin AP index outside actor ownership");
        const auto a=b.actor(unsigned(slot));
        if(a.u8(0) && !(a.u8(0xb4)&0xc0U)) {
            if(!s.apEligible)throw Unsupported("BattleScaduleWin requires AP eligibility ownership");
            if(s.apEligible(unsigned(slot))) {
                if(!s.addAp)throw Unsupported("BattleScaduleWin requires original AddAp ownership");
                if(s.addAp(a.i32(4),v.i32(0x7e0c))) {
                    if(!s.topMessage)throw Unsupported("AddAp requires its original level-up message");
                    v.put32(0x87cc,a.u32(0x10));s.topMessage(0x105);
                    wait(0x1100020,6);v.put32(0x6e00,102);v.put32(0x6e08,0);return;
                }
            }
        }
    }
    v.put32(0x6e00,5);
}
std::optional<BattleVictoryResult> battleVictoryResult(const BattleState& b,unsigned count,
    const std::function<std::string(int)>& message,const std::function<std::array<std::string,3>(unsigned)>& memberText) {
    const auto v=b.view();const int phase=v.i32(0x6e00);
    if(v.i32(0x6dfc)!=3 || phase<=1 || v.i32(0x6de8)==3 || phase==300)return {};
    if(count>13 || !message || !memberText)throw Unsupported("Victory results require original party/text owners");
    BattleVictoryResult out;out.right=(v.u32(0x7de8)&4U)!=0;
    out.totals={{message(0x74),std::to_string(v.i32(0x7e08))},{message(0x56),std::to_string(v.i32(0x7e04))}};
    if(v.i32(0x7e0c)>0)out.totals.push_back({message(0x67),std::to_string(v.i32(0x7e0c))});
    out.titles={message(0x1e0),message(0x1de),message(0x1df)};
    for(unsigned slot=0;slot<count;++slot) {
        BattleVictoryResult::Row row;
        if(b.actor(slot).u8(0)) {
            const auto values=memberText(slot);const bool own=slot==v.u32(0x6e04);
            row.present=true;row.expUp=phase==4&&own;row.apUp=phase>=102&&phase<=104&&own;
            row.name=values[0];row.exp=row.expUp?message(0x1e1):values[1];row.ap=row.apUp?message(0x1e1):values[2];
        }
        out.rows.push_back(std::move(row));
    }
    return out;
}
std::optional<BattleResultPresentation> battleVictoryPresentation(const BattleState& b,unsigned count,
    const std::function<std::string(int)>& message,const std::function<std::array<std::string,3>(unsigned)>& memberText) {
    const auto result=battleVictoryResult(b,count,message,memberText);
    if(!result)return {};
    const int x=result->right?268:0,y=result->totals.size()>2?56:66;
    BattleResultPresentation out;out.windows={{{x,40,372,72},{x,128,372,132}}};
    const auto add=[&](std::string text,int px,int py,int flags,std::uint32_t color=0xffffffffU){out.text.push_back({std::move(text),px,py,flags,color});};
    for(int i=0;i<int(result->totals.size());++i){add(result->totals[std::size_t(i)][0],x|16,y+20*i,0x11);add(result->totals[std::size_t(i)][1],x+356,y+20*i,0x14);}
    add(result->titles[0],x+148,140,0x14);add(result->titles[1],x+248,140,0x14);add(result->titles[2],x+356,140,0x14);
    for(int slot=0;slot<int(result->rows.size());++slot)if(const auto& row=result->rows[std::size_t(slot)];row.present) {
        const int py=160+slot*20;
        add(row.exp,x+248,py,0x14,row.expUp?0xffff00ffU:0xffffffffU);add(row.ap,x+356,py,0x14,row.apUp?0xffff00ffU:0xffffffffU);
        add(row.name,x|16,py,0x11,(row.expUp||row.apUp)?0xffff00ffU:0xffffffffU);
    }
    return out;
}
}
