#include "battle_members.h"
#include <algorithm>

namespace seraph {
namespace {
std::int32_t wrap(std::int64_t n) {
    const auto u=std::uint32_t(n);return u<=INT32_MAX?std::int32_t(u):std::int32_t(std::int64_t(u)-0x100000000LL);
}
int sar8(std::int32_t n) {return n>=0?n/256:int((std::int64_t(n)-255)/256);}
void clear(BattleImageView v,unsigned first,unsigned count) {for(unsigned i=0;i<count;++i) v.put8(first+i,0);}
std::array<std::uint8_t,16> abilities(ConstBattleImageView v) {
    std::array<std::uint8_t,16> out{};for(unsigned i=0;i<out.size();++i) out[i]=v.u8(0x9c+i);return out;
}
std::vector<bool> knowledge(ConstBattleImageView v,const BattleMemberTables& tables,const std::array<std::uint8_t,32>& shared={}) {
    std::array<std::uint8_t,32> bits{};for(unsigned i=0;i<bits.size();++i) bits[i]=v.u8(0x5c+i);
    return resolvedMagicKnowledge(tables.initial.categories,tables.initial.links,shared,bits);
}
void commands(MemberStatusImage& m,const std::vector<PassiveRecord>& defs) {
    auto v=m.view();clear(v,0x412,0x82);unsigned count=0;
    const auto n=v.i16(0x310);if(n<0 || n>128) throw Unsupported("Member selected ability count outside original list");
    auto append=[&](int id){if(count>=64) throw Unsupported("Member command list exceeds original owner");v.put16(0x414+2*count++,id);v.put16(0x412,count);};
    for(int i=0;i<n;++i) {const auto id=v.i16(0x312+2*i);const auto cmd=defs.at(std::size_t(id)).body[6];if(cmd) append(cmd);}
    for(int id:{2,3,4}) append(id);
}
}
BattleMemberTables battleMemberTables(const Bytes& boot) {
    BattleMemberTables out;out.initial=initialTables(boot);
    const std::size_t end=boot.le32(0x1c);std::size_t p=boot.le32(0x18)+2;
    auto require=[&](std::size_t at,std::size_t n){if(at>end || n>end-at) throw std::runtime_error("Truncated full job record");boot.require(at,n);};
    for(const auto& base:out.initial.jobs) {
        for(unsigned j=0;j<2;++j) {require(p,1);const auto len=boot.u8(p++);require(p,len);p+=len;}
        require(p,126);BattleJobDefinition job;job.base=base;job.flags=boot.u8(p+125);job.sideMask=boot.u8(p);job.equipClass=boot.u8(p+16);job.menuOrder=boot.u8(p+124);
        for(unsigned sex=0;sex<2;++sex) {job.images[sex]=boot.u8(p+1+2*sex);job.animations[sex]=boot.u8(p+2+2*sex);}
        for(unsigned j=0;j<20;++j) job.learn[j]={boot.sbe16(p+24+5*j),boot.u8(p+26+5*j),boot.sbe16(p+27+5*j)};
        out.jobs.push_back(job);p+=126;
    }
    p=boot.le32(8)+2;const std::size_t magicEnd=boot.le32(12);
    for(unsigned i=0;i<out.initial.categories.size();++i) {
        for(unsigned j=0;j<2;++j) {if(p>=magicEnd) throw std::runtime_error("Truncated member magic text");const auto len=boot.u8(p++);if(len>magicEnd-p) throw std::runtime_error("Truncated member magic text");p+=len;}
        if(p>magicEnd || 54>magicEnd-p) throw std::runtime_error("Truncated member magic body");out.magicLevels.push_back(boot.u8(p+1));p+=54;
    }
    return out;
}
void initMemberStatus(MemberStatusImage& m) {
    auto v=m.view(); // MEMBER_STATUS::Init touches these ranges, not the whole image.
    for(auto range:{std::array<unsigned,2>{0x40,0x6c},{0xc0,0x55},{0x118,0xa0},{0x1d4,0x50},{0x4ac,0x10}}) clear(v,range[0],range[1]);
    v.put16(0x494,0xffff);v.put32(0x49c,0xffffffff);
}
bool canBattleMemberReceiveAp(ConstBattleImageView m,const BattleMemberTables& tables) {
    const unsigned id=m.u8(0x34);
    if(id>=tables.jobs.size()) throw Unsupported("IsMemberAddApEnable requires the current job owner");
    const auto& job=tables.jobs[id];if(!(job.flags&1U)) return false;
    const int level=m.i8(0xc4+id),cap=m.i8(0xd8+id);
    if(level>=20 || level>=cap) return false;
    if(level<0) throw Unsupported("IsMemberAddApEnable negative level requires native job-image alias ownership");
    return job.learn[unsigned(level)].threshold>0;
}
namespace {
int progressMember(const InitialParty& party,int slot) {
    const auto linear=std::uint64_t(party.active)*8+unsigned(slot);
    if(linear>=party.groups.size()*8) throw Unsupported("Member progression requires the original party-table alias owner");
    return party.groups[std::size_t(linear/8)][std::size_t(linear%8)];
}
MemberStatusImage& progressRecord(BattlePersistentState& game,int id) {
    const auto it=game.members.find(id);
    if(it==game.members.end()) throw Unsupported("Member progression requires the actual persistent member record");
    return it->second;
}
}
void addBattleMemberExp(BattlePersistentState& game,const InitialParty& party,const BattleMemberTables& tables,int slot,int amount) {
    if(std::uint32_t(slot)>=9) return;
    const int id=progressMember(party,slot);if(id==-1) return;
    if(tables.initial.levels.size()!=99) throw Unsupported("AddExp requires the original99-row level table");
    auto m=progressRecord(game,id).view();
    m.put32(0x38,std::min(std::max(0,wrap(std::int64_t(m.i32(0x38))+amount)),tables.initial.levels[98].experience));
}
bool levelUpBattleMember(BattlePersistentState& game,const InitialParty& party,const BattleMemberTables& tables,int slot,
    const std::function<void(MemberStatusImage&)>& refresh) {
    game.learnedEntryCount=0;game.learnedEntries.clear();if(std::uint32_t(slot)>=8) return false;
    const int id=progressMember(party,slot);if(id==-1) return false;
    auto& m=progressRecord(game,id);const auto v=m.view();int level=0;
    if(std::uint32_t(id)<24) {
        if(tables.initial.levels.size()!=99) throw Unsupported("LevelUp requires the original99-row level table");
        while(level<98 && v.i32(0x38)>=tables.initial.levels[unsigned(level+1)].experience) ++level;
    }
    if(v.i8(0x114)>=level) return false;
    if(!refresh) throw Unsupported("LevelUp requires original SetJobStatus ownership");
    refresh(m);return true;
}
void setBattleMemberLevel(MemberStatusImage& member,const std::vector<LevelRow>& levels,int level,bool absolute,
    const std::function<void(MemberStatusImage&)>& refresh) {
    if(!refresh)throw Unsupported("SetLV requires original SetJobStatus ownership");
    auto m=member.view();
    const int current=m.i8(0x114);
    const int requested=wrap(std::int64_t(level)+(absolute?-1:current));
    if(requested!=current) {
        const unsigned index=unsigned(std::max(0,requested));
        if(index>=levels.size()||index>=99)throw Unsupported("SetLV requires a level in the original EXP table");
        m.put8(0x114,index);
        m.put32(0x38,levels[index].experience);
    }
    refresh(member);
    m.put32(0x118,std::min(m.i32(0x118),m.i32(0x1f0)));
    m.put32(0x11c,std::min(m.i32(0x11c),m.i32(0x1f4)));
}
bool addBattleMemberAp(BattlePersistentState& game,const InitialParty& party,const BattleMemberTables& tables,int slot,int amount) {
    if(std::uint32_t(slot)>=9)return false;
    const int id=progressMember(party,slot);if(id==-1)return false;
    auto& member=progressRecord(game,id);auto m=member.view();
    const unsigned jobId=m.u8(0x34);
    const auto& job=tables.jobs.at(jobId);
    if(!(job.flags&1U))return false;
    const unsigned levelOffset=0xc4+jobId,apOffset=0xec+2*jobId;
    int level=m.i8(levelOffset);
    if(level<0||level>20)throw Unsupported("AddAp job level outside the original learn table");
    const int threshold=level<20?job.learn[level].threshold:job.learn[0].kind|(job.learn[1].kind<<8);
    if(threshold<=0)return false;
    game.learnedEntryCount=0;game.learnedEntries.clear();
    m.put16(apOffset,std::uint16_t(std::int64_t(m.i16(apOffset))+amount));
    const int cap=std::min(20,int(m.i8(0xd8+jobId)));
    const int originalLevel=level;
    const auto& sharedAbilities=game.sharedAbilities.at(game.bagSide);
    const auto& sharedMagic=game.sharedMagic.at(game.bagSide);
    while(level<cap) {
        const auto& entry=job.learn[level];
        if(m.i16(apOffset)<entry.threshold)return level!=originalLevel;
        const auto [cost,kind,learnedId]=entry;
        if(kind==1) {
            if(learnedId<0)throw Unsupported("AddAp negative ability ID");
            if(learnedId>=128)game.learnedEntries.emplace_back(kind,learnedId);
            else {
                const unsigned index=unsigned(learnedId)/8,bit=1U<<(learnedId&7);
                auto& recipient=progressRecord(game,m.i8(0x30));
                auto target=recipient.view();
                if(!((target.u8(0x9c+index)|sharedAbilities[index])&bit)){
                    game.learnedEntries.emplace_back(kind,learnedId);
                    target.put8(0x9c+index,target.u8(0x9c+index)|bit);
                    initMemberAbilitySlots(recipient,tables,sharedAbilities,false);
                    refreshBattleMember(game,recipient,tables);
                }
            }
        }else if(kind==2){
            if(learnedId<0)throw Unsupported("AddAp negative magic ID");
            auto target=progressRecord(game,m.i8(0x30)).view();
            const auto known=knowledge(target,tables,sharedMagic);
            if(std::size_t(learnedId)>=known.size()||!known[learnedId]){
                game.learnedEntries.emplace_back(kind,learnedId);
                if(learnedId<256){
                    const unsigned offset=0x5c+unsigned(learnedId)/8;
                    target.put8(offset,target.u8(offset)|(1U<<(learnedId&7)));
                }
            }
        }else if(kind==3)game.learnedEntries.emplace_back(kind,learnedId);
        game.learnedEntryCount=int(game.learnedEntries.size());
        m.put8(levelOffset,++level);
        m.put16(apOffset,std::uint16_t(m.i16(apOffset)-cost));
        refreshBattleMember(game,member,tables);
    }
    m.put16(apOffset,0);return level!=originalLevel;
}
void setBattleMemberName(MemberStatusImage& m,const std::string& name) {
    if(name.size()>=0x30 || name.find('\0')!=std::string::npos) throw Unsupported("Member name outside original buffer");
    auto v=m.view();for(unsigned i=0;i<name.size();++i) v.put8(i,std::uint8_t(name[i]));v.put8(name.size(),0);
}
void setMemberJobStatus(MemberStatusImage& m,const BattleMemberTables& tables,const std::function<void()>& equipStatus,
    const std::function<void()>& initializeSlots,const std::function<void()>& regrant) {
    if(tables.initial.levels.size()!=99 || !equipStatus) throw Unsupported("SetJobStatus requires level table and equipment owner");
    auto v=m.view();const auto& job=tables.jobs.at(v.u8(0x34));unsigned level=0;
    while(level<98 && v.i32(0x38)>=tables.initial.levels[level+1].experience) ++level;
    const int jl=(job.flags&1)?v.i8(0xc4+v.u8(0x34)):0;
    if(jl>20) throw Unsupported("Job level exceeds original learn table");
    int capacity=job.base.baseSlotCount;if(v.u8(0x34)==1 && v.i8(0xc5)>19) capacity+=2;
    for(int i=0;i<jl;++i) if(job.learn[std::size_t(i)].kind==3 && job.learn[std::size_t(i)].id==1 && capacity<6) ++capacity;
    v.put8(0x114,level);v.put16(0x302,capacity);if(initializeSlots) initializeSlots();const auto& row=tables.initial.levels[level];
    for(unsigned i=0;i<7;++i) {
        const auto source=i==0?row.hp:i==1?row.mp:row.stat;
        const auto base=std::max(1,wrap(std::int64_t(source)*256*job.base.growth[i])/100);
        const auto bonus=i==0?int(v.i16(0x3c))+v.i16(0x40):i==1?int(v.i16(0x3e))+v.i16(0x42):v.i16(0x40+2*i);
        const auto plain=wrap(std::int64_t(bonus)*256+base),final=wrap(std::int64_t(plain)+wrap(std::int64_t(base)*jl)/100);
        const int cap=i==0?9999:i==1?999:255;
        v.put32(0x1b8+4*i,std::clamp(sar8(plain),1,cap));v.put32(0x1d4+4*i,std::clamp(sar8(final),1,cap));
    }
    if(regrant)regrant();
    equipStatus();
}
void initMemberAbilitySlots(MemberStatusImage& m,const BattleMemberTables& tables,const std::array<std::uint8_t,16>& shared,bool reset) {
    auto v=m.view();const auto innate=innateJobAbilities(tables.jobs.at(v.u8(0x34)).base,tables.initial.passives,shared,abilities(v));
    clear(v,0x2f4,14);v.put16(0x2f4,innate.size());for(unsigned i=0;i<innate.size();++i) v.put16(0x2f6+2*i,innate[i]);
    if(reset) clear(v,0x304,12);
}
void initializeBattleMemberJob(BattlePersistentState& game,MemberStatusImage& member,const BattleMemberTables& tables,
    const std::function<void()>& equipStatus) {
    auto m=member.view();
    const auto& sharedAbilities=game.sharedAbilities.at(game.bagSide);
    const auto& sharedMagic=game.sharedMagic.at(game.bagSide);
    const auto equip=[&]{
        if(equipStatus){equipStatus();return;}
        refreshBattleMemberEquipment(game,member,tables);
        setMemberMagicStatus(member,tables,knowledge(m,tables,sharedMagic));
    };
    const auto regrant=[&]{
        const auto count=std::min<std::size_t>(20,tables.jobs.size());
        for(unsigned id=0;id<count;++id){
            const auto& job=tables.jobs[id];
            if(!(game.learnedJobs&(1U<<id)) || !(job.flags&1))continue;
            const int level=m.i8(0xc4+id);
            if(level>20)throw Unsupported("Job level exceeds original learn table");
            for(int i=0;i<level;++i){
                const auto& entry=job.learn[i];
                const int learned=entry.id;
                if(entry.kind==2 && learned>=0 && learned<256){
                    const auto known=knowledge(m,tables,sharedMagic);
                    if(std::size_t(learned)>=known.size())throw Unsupported("Job spell is outside the original magic table");
                    if(!known[learned]){
                        const unsigned off=0x5c+learned/8;
                        m.put8(off,m.u8(off)|(1U<<(learned&7)));
                    }
                }else if(entry.kind==1 && learned>=0 && learned<128){
                    const unsigned index=learned/8,off=0x9c+index,bit=1U<<(learned&7);
                    if((m.u8(off)|sharedAbilities[index])&bit)continue;
                    m.put8(off,m.u8(off)|bit);
                    initMemberAbilitySlots(member,tables,sharedAbilities,false);
                    setMemberJobStatus(member,tables,equip);
                }
            }
        }
    };
    setMemberJobStatus(member,tables,equip,[&]{initMemberAbilitySlots(member,tables,sharedAbilities,true);},regrant);
}
void setMemberPassiveStatus(MemberStatusImage& m,const BattleMemberTables& tables,const std::vector<int>& itemAbilities,
    const std::vector<bool>& known,const std::array<std::uint8_t,16>& shared) {
    auto v=m.view();if(known.size()!=tables.initial.categories.size()) throw Unsupported("Member passive magic knowledge owner mismatch");
    PassiveEffects effects;effects.flags128=tables.jobs.at(v.u8(0x34)).base.flags;
    PassiveContext context{tables.initial.commands,shared,abilities(v)};const auto& defs=tables.initial.passives;
    auto add=[&](int id){addPassive(effects,id,defs,context);};add(1);
    const auto innate=v.i16(0x2f4),capacity=v.i16(0x302);
    if(innate<0 || innate>6 || capacity<0 || capacity>6) throw Unsupported("Member ability lists exceed original cells");
    for(int i=0;i<innate;++i) add(v.i16(0x2f6+2*i));for(int i=0;i<capacity;++i) add(v.i16(0x304+2*i));for(int id:itemAbilities) add(id);
    for(unsigned id=0;id<defs.size();++id) {
        const auto& d=defs[id].body;if(!(d[17]&1) || !d[6]) continue;const auto mask=tables.initial.commands.at(d[6]);
        for(unsigned s=0;s<known.size();++s) if(known[s] && (mask&(1U<<(tables.initial.categories[s]&31)))) {add(int(id));break;}
    }
    v.put32(0x124,effects.flags124);v.put32(0x128,effects.flags128);v.put32(0x12c,effects.flags12c);v.put32(0x130,effects.flags130);
    for(unsigned i=0;i<32;++i) v.put32(0x138+4*i,effects.modifiers[i]);
    clear(v,0x310,0x102);v.put16(0x310,effects.selected.size());for(unsigned i=0;i<effects.selected.size();++i) v.put16(0x312+2*i,effects.selected[i]);
    for(unsigned i=0;i<20;++i) v.put16(0x28c+2*i,effects.commandLevels[i]);commands(m,defs);
}
void setMemberMagicStatus(MemberStatusImage& m,const BattleMemberTables& tables,const std::vector<bool>& known) {
    if(known.size()!=tables.initial.categories.size() || known.size()!=tables.magicLevels.size() || known.size()>512) throw Unsupported("Member castable spell owner mismatch");
    auto v=m.view();clear(v,0x2b4,64);clear(v,0x264,40);
    for(unsigned i=0;i<known.size();++i) if(known[i]) {
        const auto category=tables.initial.categories[i],level=tables.magicLevels[i];if(category>=20) throw Unsupported("Castable category outside original counts");
        if(level && !(std::uint32_t(std::int32_t(v.i16(0x28c+2*category)))&(1U<<((level-1)&31)))) continue;
        v.put8(0x2b4+i/8,v.u8(0x2b4+i/8)|(1U<<(i&7)));v.put16(0x264+2*category,v.u16(0x264+2*category)+1);
    }
}
void refreshBattleMemberEquipment(const BattlePersistentState& game,MemberStatusImage& m,const BattleMemberTables& tables) {
    const auto v=m.view();std::array<std::uint8_t,32> bits{};
    for(unsigned i=0;i<bits.size();++i)bits[i]=v.u8(0x5c+i);
    const auto known=resolvedMagicKnowledge(tables.initial.categories,tables.initial.links,game.sharedMagic.at(game.bagSide),bits);
    std::vector<int> itemAbilities;
    for(unsigned j=0;j<5;++j){const auto item=v.u16(0x4e +2*j);if(item)itemAbilities.push_back(game.items.at(item).view().u8(0x19));}
    setMemberEquipmentStatus(m,game,tables.initial.passives,tables.jobs.at(v.u8(0x34)).base.flags,game.recollect,[&]{
        setMemberPassiveStatus(m,tables,itemAbilities,known,game.sharedAbilities.at(game.bagSide));
    });
}
void refreshBattleMember(BattlePersistentState& game,MemberStatusImage& m,const BattleMemberTables& tables) {
    const auto v=m.view();std::array<std::uint8_t,32> bits{};
    for(unsigned i=0;i<bits.size();++i) bits[i]=v.u8(0x5c+i);
    const auto known=resolvedMagicKnowledge(tables.initial.categories,tables.initial.links,game.sharedMagic.at(game.bagSide),bits);
    std::vector<int> itemAbilities;
    for(unsigned j=0;j<5;++j) {const auto item=v.u16(0x4e +2*j);if(item) itemAbilities.push_back(game.items.at(item).view().u8(0x19));}
    setMemberJobStatus(m,tables,[&]{
        setMemberEquipmentStatus(m,game,tables.initial.passives,tables.jobs.at(v.u8(0x34)).base.flags,game.recollect,[&]{
            setMemberPassiveStatus(m,tables,itemAbilities,known,game.sharedAbilities.at(game.bagSide));
        });
        setMemberMagicStatus(m,tables,known);
    });
}
void initializeNewGameMembers(BattlePersistentState& game,const BattleMemberTables& tables,const StartingData& start,
    const ScenarioStart& scenario,const std::vector<std::string>& names) {
    if(start.characters.size()!=names.size() || start.characters.size()>24) throw Unsupported("New Game member/name owner mismatch");
    const auto learned=startingKnowledge(start);std::map<int,MemberStatusImage> members;
    auto equip=[&](MemberStatusImage& m) {
        auto v=m.view();const auto known=knowledge(v,tables);std::vector<int> itemAbilities;
        for(unsigned j=0;j<5;++j) {const auto item=v.u16(0x4e +2*j);if(item) itemAbilities.push_back(game.items.at(item).view().u8(0x19));}
        setMemberEquipmentStatus(m,game,tables.initial.passives,tables.jobs.at(v.u8(0x34)).base.flags,{10,10,10,10,10},[&]{setMemberPassiveStatus(m,tables,itemAbilities,known,{});});
        setMemberMagicStatus(m,tables,known);
    };
    auto refresh=[&](MemberStatusImage& m){setMemberJobStatus(m,tables,[&]{equip(m);});};
    for(unsigned id=0;id<start.characters.size();++id) {
        auto& m=members[int(id)];auto v=m.view();const auto& c=start.characters[id];initMemberStatus(m);setBattleMemberName(m,names[id]);v.put8(0x30,id);
        for(unsigned j=0;j<20;++j) v.put8(0xd8+j,scenario.tail[15]);
        // InitGameData's last-command records; these sentinel/toggle aliases are
        // preserved by ReadStartData and later observed by Memorandom/Recollect.
        v.put16(0x494,0xffff);v.put64(0x49c,UINT64_MAX);v.put32(0x4a4,0xffffffff);v.put16(0x4a8,0x0101);
        v.put32(0x4aa,0xffff0101);v.put16(0x4ae,0xffff);v.put64(0x4b0,UINT64_MAX);v.put64(0x4b8,UINT64_MAX);v.put32(0x4c0,0xffffffff);
        v.put8(0x31,c.rawIdentity[0]);v.put8(0x32,c.rawIdentity[1]);v.put8(0x34,c.job);
        const auto level=std::min<unsigned>(scenario.tail[9],std::max<unsigned>(1,c.level)-1);if(level>=99) throw Unsupported("New Game level outside original table");
        v.put8(0x114,level);v.put32(0x38,tables.initial.levels.at(level).experience);
        for(unsigned j=0;j<7;++j) v.put16(0x40+2*j,c.attributes[j]);
        // ReadStartData initially calls SetJobStatus(true) before reading any
        // equipment. Job levels are all zero, so no learned-level regrant occurs.
        setMemberJobStatus(m,tables,[&]{equip(m);},[&]{initMemberAbilitySlots(m,tables,{},true);});
        v.put8(0x33,c.rawEquipmentFlag);for(unsigned j=0;j<5;++j) v.put16(0x4e +2*j,c.equipment[j]);v.put32(0x58,c.rawAbilityFlag);
        AbilitySlots slots;slots.capacity=v.u16(0x302);for(int aid:c.abilities) addAbilitySlot(slots,aid,tables.initial.passives);
        for(unsigned j=0;j<6;++j) v.put16(0x304+2*j,slots.cells[j]);
        v.put16(0xb6,c.rawAppearance[0]);for(unsigned j=1;j<5;++j) v.put8(0xb7+j,c.rawAppearance[j]);v.put32(0xbc,c.rawAppearance[5]);v.put32(0xac,0);
    }
    for(unsigned id=0;id<start.characters.size();++id) {
        auto& m=members.at(int(id));auto v=m.view();
        // Extra learned abilities each refresh innate/derived data in source
        // order; learned magic only writes its bit until the final refresh.
        for(int aid:learned[id].abilityIds) if(aid<128) {v.put8(0x9c+unsigned(aid)/8,v.u8(0x9c+unsigned(aid)/8)|(1U<<(aid&7)));initMemberAbilitySlots(m,tables,{},false);refresh(m);}
        for(int spell:learned[id].magicIds) if(spell<256) v.put8(0x5c+unsigned(spell)/8,v.u8(0x5c+unsigned(spell)/8)|(1U<<(spell&7)));
    }
    // ReadStartData marks Jobless learned, then refreshes all records and fills
    // current vitals. The order of these three passes follows the original.
    for(auto& entry:members) {auto& m=entry.second;refresh(m);auto v=m.view();v.put32(0x120,0);v.put64(0x118,v.u64(0x1f0));}
    game.members=std::move(members);game.learnedJobs=2;
}
}
