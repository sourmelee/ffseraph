#pragma once
#include "field_actors.h"

namespace seraph {
// Native EventInfo queries include zero-initialized and retained dormant slots.
using FieldEventRecordQuery=std::function<std::int32_t(std::size_t,int)>;
std::int32_t fieldEventRecordReference(const std::vector<FieldEvent>&,std::size_t event,int index,
    std::optional<std::size_t> runningRoot,std::optional<std::size_t> runningEvent,
    const std::function<std::size_t(std::size_t)>& depth,
    const std::function<std::array<std::size_t,2>(std::size_t,std::size_t)>& record);
// GetReferenceEvent type 4: the cell GetPassFlags is asked about (layer, x, y) for this index, with
// s_MoveDirToMoves (dx[8], dy[8]); and the value returned from GetPassFlags' raw mask.
// Only the four cardinal entries of each half are read here (indices 0..3 and 8..11).
inline constexpr std::array<int,16> fieldMoveDirToMoves{0,0,-1,1,0,0,0,0, -1,1,0,0,0,0,0,0};
std::array<int,3> fieldPassFlagsQuery(int index,int x,int y,int layer,const std::array<int,16>& dirs=fieldMoveDirToMoves);
std::int32_t fieldPassFlagsValue(std::uint32_t raw);
std::int32_t fieldEventReference(const FieldBanks&,int id,int type,int index,int controlId,
    const std::vector<FieldEvent>&,const FieldActors*,const FieldTileMap*,const FieldResources*,
    const FieldEventRecordQuery&,unsigned* diagnostics=nullptr);
}
