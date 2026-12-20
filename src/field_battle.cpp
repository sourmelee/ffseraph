#include "field_battle.h"
#include "field_runtime.h"
#include <algorithm>
namespace seraph {
namespace {int word(std::uint32_t n) {return n<=INT32_MAX?int(n):int(std::int64_t(n)-0x100000000LL);}}
std::int32_t fieldBattleReference(const FieldBanks& b,const Bytes& c,const BattleEncounter& battle,int type,int index,unsigned* diagnostics) {
    const auto v=[&](unsigned at){const auto i=c.u8(at);return std::uint32_t(b.variable(i<128?0:2,i<128?int(i):int(i)-128));}; // Byte indices can alias the contiguous work bank.
    switch(type) {
    case 0:if(index>=0 && index<3) return word(v(0x2e -unsigned(index)));break;
    case 1:
        if(index==0) return word(v(0x29)|(v(0x2a)<<8)|(v(0x2b)<<20));
        if(index>=1 && index<=3) return word(v(0x28+unsigned(index)));break;
    case 2:return word(v(0x2c));
    case 3:return (battle.at(0x7dec)&0x400)?2:int((~(battle.at(0x7dec)>>9))&1);
    }
    if(diagnostics) ++*diagnostics;return 0;
}
void fieldScriptEncounter(BattleEncounter& battle,const std::array<std::int32_t,7>& p,
    const FieldBanks& b,const Bytes& c,int bank,int partyCount,const FormationSource& source,std::array<std::int32_t,10>& work) {
    if(!source.load || !source.get || !source.release) throw Unsupported("Battle formation requires native BufferControl ownership");
    if(bank<0 || p[0]<0 || partyCount<0) throw Unsupported("Formation bank/id/party count outside safe source range");
    source.load();Formation f;
    try {f=formation(source.get(),unsigned(bank),unsigned(p[0]));} catch(...) {source.release();throw;}
    source.release();
    BattleEncounter next=battle;
    // Native validation precedes ownership mutation for unsafe original pointers.
    if(f.found && !f.partyEntries.empty()) {
        std::vector<BattleEncounter::PartyRow> rows(std::size_t(partyCount),BattleEncounter::PartyRow{});
        for(unsigned i=0;i<rows.size();++i) if(source.partyParameter) rows[i].parameter=source.partyParameter(i);
        for(const auto& row:f.partyEntries) {
            if(row[0]>=partyCount) throw Unsupported("Original LoadFormation wild party pointer: slot outside member count");
            rows.at(std::size_t(row[0]))={row[1],row[2]};
        }
        next.party=std::move(rows);
    }
    for(unsigned off=0x7e04;off<0x7e10;off+=4) next.at(off)=0;
    for(unsigned off=0x7e2c;off<0x7e80;off+=4) next.at(off)=0;
    next.at(0x7dd4)=next.at(0x7de8)=0;
    next.at(0x7dc4)=std::uint32_t(p[0]);next.at(0x7dc8)=std::uint32_t(p[1]);next.at(0x7dcc)=std::uint32_t(p[2]);next.at(0x7dd0)=std::uint32_t(p[4]);
    if(!(p[6]&1)) next.at(0x7de8)|=0x10;
    if(p[6]&2) next.at(0x7dd4)|=2;
    if(p[4]==p[5]) next.at(0x7dd4)|=4;
    if(fieldBattleReference(b,c,battle,0,2)==1) {next.at(0x7de8)|=8;next.at(0x7dd4)|=8;}
    next.at(0x7dd8)=next.at(0x7ddc)=0;
    if(std::uint32_t(p[3])-1U<3) next.at(0x7de8)|=1U<<unsigned(p[3]-1);
    next.at(0x6cec)=std::uint32_t(f.enemyIds.size());
    for(unsigned off=0x6cf0;off<0x6d70;off+=4) next.at(off)=UINT32_MAX;
    next.at(0x8bc4)=std::uint32_t(p[0]);
    for(unsigned i=0;i<f.enemyIds.size();++i) {
        next.at(0x6cf0+i*16)=std::uint32_t(f.enemyIds[i]);next.at(0x6cf4+i*16)=std::uint32_t(f.enemyPositions[i][0]);
        next.at(0x6cf8+i*16)=std::uint32_t(f.enemyPositions[i][1]);next.at(0x6cfc+i*16)=f.enemyFlags[i];
    }
    if(f.found) {if(f.autoOff) next.setAutoOn(0);next.at(0x8bc0)=std::uint32_t(f.script);}
    battle=std::move(next);
    work={};std::copy(p.begin(),p.end(),work.begin());
}
void fieldBattlePause(FieldEventMode& m,FieldEncounterEffect& e,FieldBattleGame& g,int map,
    bool& owned,FieldMapChange& change,std::vector<FieldTrigger>& triggers,const FieldBattlePauseServices& s) {
    const auto next=[&](int mode){m.next=mode;m.nextParameter=0;};
    switch(m.current) {
    case 0x40000:
        e.elapsed=0;next(0x40001);g.encounterBusy=1;
        if(e.elapsed<e.duration && (e.kind==2 || e.kind==3)) {
            if(!s.play) throw Unsupported("Battle encounter effect requires EffectPlay owner");
            if(const auto duration=s.play(6,e.kind==3?45:44)) {owned=true;e.duration=*duration;}
        }break;
    case 0x40001:
        if(e.elapsed<e.duration) {if(!s.sound) throw Unsupported("Battle pause requires ReserveSE2");s.sound(8);next(0x40002);}
        else next(0x40004);break;
    case 0x40002:
        if(!s.initializeEvents) throw Unsupported("Battle pause requires effect event owner");s.initializeEvents();
        e.elapsed=fieldCalculate(e.elapsed,1,1);
        if(owned) {if(!s.execute) throw Unsupported("Battle pause requires MtxEfcCtrl owner");s.execute();}
        if(e.elapsed>=e.duration) next(0x40004);break;
    case 0x40004:
        if(owned) {if(!s.release) throw Unsupported("Battle pause requires effect manager release");s.release();owned=false;}
        g.requested=4;g.requestFlag=1;g.returnMode=3;g.returnMap=map;next(0x40100);break;
    case 0x40100:if(g.current!=4) next(0x41000);break;
    case 0x41000:
        change.load=std::array<std::int32_t,6>{g.returnMap,-1,0,0,0,1};
        if(g.current!=3) {if(!s.modeChange) throw Unsupported("Battle return requires game ModeChange");s.modeChange(3);}
        next(0x10003);if(triggers.size()<32) triggers.push_back({8,0});break;
    }
}
}
