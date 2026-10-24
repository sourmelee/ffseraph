#pragma once
#include "field_actors.h"

namespace seraph {
// Native EventInfo queries include zero-initialized and retained dormant slots.
using FieldEventRecordQuery=std::function<std::int32_t(std::size_t,int)>;
std::int32_t fieldEventRecordReference(const std::vector<FieldEvent>&,std::size_t event,int index,
    std::optional<std::size_t> runningRoot,std::optional<std::size_t> runningEvent,
    const std::function<std::size_t(std::size_t)>& depth,
    const std::function<std::array<std::size_t,2>(std::size_t,std::size_t)>& record);
std::int32_t fieldEventReference(const FieldBanks&,int id,int type,int index,int controlId,
    const std::vector<FieldEvent>&,const FieldActors*,const FieldTileMap*,const FieldResources*,
    const FieldEventRecordQuery&,unsigned* diagnostics=nullptr);
}
