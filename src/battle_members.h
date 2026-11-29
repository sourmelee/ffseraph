#pragma once
#include "battle_state.h"

namespace seraph {
struct BattleJobLearn {int threshold=0,kind=0,id=0;};
struct BattleJobDefinition {
    JobDefinition base{}; // Existing growth/innate/equipment-mask loader contract.
    std::array<BattleJobLearn,20> learn{};
    unsigned flags=0; // Job runtime+0x91, distinct from base.flags (equipment mask).
    unsigned sideMask=0; // Boot body0; original Light/Dark job availability.
    unsigned equipClass=0; // Runtime+0x1c, boot body16; job-specific item mask selector.
    unsigned menuOrder=0; // Runtime+0x90, boot body124.
    std::array<std::uint8_t,2> images{},animations{}; // Runtime+11/+12 and+14/+15, boot body1..4.
};
struct BattleMemberTables {
    InitialTables initial;
    std::vector<BattleJobDefinition> jobs;
    std::vector<std::uint8_t> magicLevels;
};
BattleMemberTables battleMemberTables(const Bytes& boot);
// Original IsMemberAddApEnable, using signed level/cap bytes and the loaded job.
bool canBattleMemberReceiveAp(ConstBattleImageView,const BattleMemberTables&);
bool addBattleMemberAp(BattlePersistentState&,const InitialParty&,const BattleMemberTables&,int slot,int amount);
void addBattleMemberExp(BattlePersistentState&,const InitialParty&,const BattleMemberTables&,int slot,int amount);
bool levelUpBattleMember(BattlePersistentState&,const InitialParty&,const BattleMemberTables&,int slot,
    const std::function<void(MemberStatusImage&)>& refresh);
void setBattleMemberLevel(MemberStatusImage&,const std::vector<LevelRow>&,int level,bool absolute,
    const std::function<void(MemberStatusImage&)>& refresh);
void initMemberStatus(MemberStatusImage&);
void setBattleMemberName(MemberStatusImage&,const std::string&);
// Numeric SetJobStatus plus its original downstream call seam. Tests supply the
// same isolated callee as FFOracle; production connects real equipment ownership.
void setMemberJobStatus(MemberStatusImage&,const BattleMemberTables&,
    const std::function<void()>& equipStatus,const std::function<void()>& initializeSlots={},
    const std::function<void()>& regrant={});
void initializeBattleMemberJob(BattlePersistentState&,MemberStatusImage&,const BattleMemberTables&,
    const std::function<void()>& equipStatus={});
void initMemberAbilitySlots(MemberStatusImage&,const BattleMemberTables&,
    const std::array<std::uint8_t,16>& shared,bool clearEquipped);
void setMemberPassiveStatus(MemberStatusImage&,const BattleMemberTables&,
    const std::vector<int>& itemAbilities,const std::vector<bool>& knownMagic,
    const std::array<std::uint8_t,16>& shared);
void setMemberMagicStatus(MemberStatusImage&,const BattleMemberTables&,const std::vector<bool>&);
// SetJobStatus(false)'s real equipment/passive/magic chain, preserving the member owner.
void refreshBattleMember(BattlePersistentState&,MemberStatusImage&,const BattleMemberTables&);
// Menu's SetMemberEquipStatus wrapper; does not run SetJobStatus or SetMagicStatus.
void refreshBattleMemberEquipment(const BattlePersistentState&,MemberStatusImage&,const BattleMemberTables&);
// Numeric equipment/command image, preserving the FFOracle isolated passive seam.
void setMemberEquipmentStatus(MemberStatusImage&,const BattlePersistentState&,
    const std::vector<PassiveRecord>&,std::uint32_t jobMask,
    const std::array<int,5>& recollect,const std::function<void()>& passive);
// InitGameData + ReadStartData's persistent-member slice, using real records.
// This is independent of battle actors and cannot acknowledge InitBtl.
void initializeNewGameMembers(BattlePersistentState&,const BattleMemberTables&,
    const StartingData&,const ScenarioStart&,const std::vector<std::string>& names);
}
