#include "debug_profile.h"
#include <algorithm>
#include <set>

namespace seraph {
namespace {
std::vector<bool> namedRecords(const Bytes& boot,unsigned header){
    const auto begin=boot.le32(header),end=boot.le32(header+4);if(end<begin)throw Unsupported("Debug catalog has an invalid table owner");boot.require(begin,end-begin);
    auto p=std::size_t(begin)+2;std::vector<bool> named(boot.be16(begin));
    for(unsigned id=0;id<named.size();++id){for(int text=0;text<2;++text){boot.require(p,1);const auto n=boot.u8(p++);if(!text)named[id]=n!=0;if(p>end||n>end-p)throw Unsupported("Debug catalog text exceeds its table");p+=n;}if(p>end||54>end-p)throw Unsupported("Debug catalog body exceeds its table");p+=54;}
    return named;
}
}
void labelDebugMenuCatalog(FieldMenu& menu){
    // Retain untranslated, named boot records as identifiable test entries.
    for(unsigned i=1;i<menu.items.size();++i)if(menu.items[i][0].empty())menu.items[i][0]="Item #"+std::to_string(i);
    for(unsigned i=1;i<menu.spells.size();++i)if(menu.spells[i][0].empty())menu.spells[i][0]="Spell #"+std::to_string(i);
}
std::vector<int> debugPlayableJobs(const BattleMemberTables& tables,unsigned side){
    std::vector<int> out;for(unsigned id=1;id<std::min<std::size_t>(20,tables.jobs.size());++id)
        if((tables.jobs[id].flags&2)&&(tables.jobs[id].sideMask&side))out.push_back(int(id));return out;
}
void applyDragoonDebugLoadout(FieldStoryRuntime& s){
    if(s.debugProfile!=solNachtDebugProfile||!s.canOpenFieldMenu())
        throw Unsupported("Dragoon loadout requires the idle Sol/Nacht lab");
    auto member=s.battlePersistent.members.at(0);auto m=member.view();
    const auto& tables=s.memberTables;
    if(tables.jobs.at(9).base.innateAbilities[1]!=62||tables.initial.passives.at(62).body[6]!=22||m.i8(0xc4+9)!=20)
        throw Unsupported("Dragoon loadout requires the original mastered job and Jump ability");
    m.put8(0x34,9);initMemberAbilitySlots(member,tables,s.battlePersistent.sharedAbilities.at(s.battlePersistent.bagSide),true);
    refreshBattleMember(s.battlePersistent,member,tables);
    m.put32(0x118,std::min(m.i32(0x118),m.i32(0x1f0)));m.put32(0x11c,std::min(m.i32(0x11c),m.i32(0x1f4)));
    s.battlePersistent.members.at(0)=member;s.debugProfile=2;
}
void applyMemorandomDebugLoadout(FieldStoryRuntime& s){
    if(s.debugProfile!=solNachtDebugProfile||!s.canOpenFieldMenu())
        throw Unsupported("Memorandom loadout requires the idle Sol/Nacht lab");
    auto member=s.battlePersistent.members.at(0);auto m=member.view();const auto& tables=s.memberTables;
    if(tables.jobs.at(13).base.innateAbilities[0]!=64||tables.initial.passives.at(64).body[6]!=34||m.i8(0xc4+13)!=20||!(tables.jobs.at(13).sideMask&m.u8(0x32)))
        throw Unsupported("Memorandom loadout requires its original mastered Light-side job");
    m.put8(0x34,13);initMemberAbilitySlots(member,tables,s.battlePersistent.sharedAbilities.at(s.battlePersistent.bagSide),true);
    refreshBattleMember(s.battlePersistent,member,tables);
    m.put32(0x118,std::min(m.i32(0x118),m.i32(0x1f0)));m.put32(0x11c,std::min(m.i32(0x11c),m.i32(0x1f4)));
    s.battlePersistent.members.at(0)=member;s.battlePersistent.configCommandMemory=1;s.debugProfile=3;
}
void applySolNachtDebugProfile(FieldStoryRuntime& s){
    if(s.debugProfile||!s.canOpenFieldMenu()||!s.scene.partyTable||!s.banks.inventory)
        throw Unsupported("Debug preparation requires a fresh, idle controllable field");
    const auto boot=Bytes::load(s.assetsRoot()/"boot_data.dat");const auto names=namedRecords(boot,0x14),spells=namedRecords(boot,8);
    auto game=s.battlePersistent;const auto& tables=s.memberTables;auto bag=*s.banks.inventory;
    std::set<int> learnedSpells;for(unsigned id=1;id<std::min(256U,game.magicCount);++id){const auto cat=game.magic.at(int(id)).view().u8(0x10);
        if(cat>=1&&cat<=15&&id<spells.size()&&spells[id])learnedSpells.insert(int(id));}
    for(const auto& recipe:s.battleFusions.recipes)if(recipe.spell>0&&recipe.spell<256)learnedSpells.insert(recipe.spell);
    // Native AddItem rejects type25 keys. Keep their records in the debug
    // catalog rather than triggering unrelated story buttons through bag counts.
    // Ordinary World Map418 also remains catalog-only until AddScriptButton is owned.
    auto& counts=bag.counts.at(bag.activeBag);auto& slots=bag.slots.at(bag.activeBag);counts.fill(0);slots.fill(0);unsigned pos=0;
    for(unsigned id=1;id<game.itemCount;++id){const auto type=game.items.at(int(id)).view().u8(0x10);
        if(type>=25||id==418||id>=names.size()||!names[id])continue;
        if(pos>=slots.size())throw Unsupported("Debug item catalog exceeds native bag capacity");counts.at(id)=type==0?99:90;slots[pos++]=int(id);
    }
    for(int id:{0,4}){auto& member=game.members.at(id);auto m=member.view();const auto jobs=debugPlayableJobs(tables,m.u8(0x32));
        for(unsigned j=0;j<20;++j){const bool enabled=std::find(jobs.begin(),jobs.end(),int(j))!=jobs.end();m.put8(0xc4+j,enabled?20:0);m.put8(0xd8+j,enabled?20:0);if(enabled)game.learnedJobs|=1U<<j;}
        m.put8(0x34,1);m.put32(0xbc,m.u32(0xbc)|1);m.put32(0x38,tables.initial.levels.at(29).experience);m.put32(0x120,0);m.put32(0x134,0);
        for(unsigned i=0;i<32;++i)m.put8(0x5c+i,0);for(unsigned i=0;i<16;++i)m.put8(0x9c+i,0);
        for(unsigned a=1;a<std::min<std::size_t>(128,tables.initial.passives.size());++a)m.put8(0x9c+a/8,m.u8(0x9c+a/8)|(1U<<(a&7)));
        for(int spell:learnedSpells)m.put8(0x5c+spell/8,m.u8(0x5c+spell/8)|(1U<<(spell&7)));
        refreshBattleMember(game,member,tables);initMemberAbilitySlots(member,tables,game.sharedAbilities.at(game.bagSide),true);
        AbilitySlots abilities;abilities.capacity=m.u16(0x302);
        // Highest original White/Black/Summon ranks: normal native costs and
        // continuation cells, rather than forcing all learned abilities active.
        for(int a:{26,36,46})if(!addAbilitySlot(abilities,a,tables.initial.passives))throw Unsupported("Debug magic loadout exceeds native ability cells");
        for(unsigned i=0;i<6;++i)m.put16(0x304+2*i,abilities.cells[i]);refreshBattleMember(game,member,tables);m.put64(0x118,m.u64(0x1f0));
    }
    s.battlePersistent.members.at(0)=game.members.at(0);s.battlePersistent.members.at(4)=game.members.at(4);s.battlePersistent.learnedJobs=game.learnedJobs;
    s.banks.inventory->counts.at(bag.activeBag)=counts;s.banks.inventory->slots.at(bag.activeBag)=slots;
    s.scene.partyTable->slots()={0,4,-1,-1,-1,-1,-1,-1};s.scene.partyTable->setControlMember(0);s.debugProfile=solNachtDebugProfile;
}
}
