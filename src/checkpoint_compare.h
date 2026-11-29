#pragma once
#include "native_save.h"

namespace seraph {
struct CheckpointBattleMember {int id,hp,maxHp,mp,maxMp;std::uint32_t status;};
struct CheckpointComparisonState {
    NativeSaveState persistent;
    std::optional<int> formation;
    std::vector<CheckpointBattleMember> battleParty;
};
CheckpointComparisonState inspectCheckpointEndpoint(const FieldStoryRuntime&,std::uint64_t gameData);
struct CheckpointNames {
    std::function<std::string(int)> item,job;
    std::function<std::string(const NativeSaveState&)> location;
};
struct CheckpointChange {std::string group,label,before,after;};
std::vector<CheckpointChange> compareCheckpoints(const CheckpointComparisonState&,const CheckpointComparisonState&,const CheckpointNames& names={});
}
