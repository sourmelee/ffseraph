#pragma once
#include "seraph.h"
namespace seraph {
class FieldActors;
struct FieldTrigger;
// The original per-frame screen controller; presentation tables and the shared
// game random stream are explicit providers, never substitute live answers.
struct FieldShakeHelpers {
    std::function<int(int)> random,sine;
    std::function<int(int,int,int)> parabola;
};
inline constexpr const char* fieldRandomShakeLegacyBoundary="Live random shake requires the shared game RNG provider";
void fieldSetShake(std::array<int,16>&,const std::vector<std::int32_t>&,const FieldActors*);
void fieldMoveShake(std::array<int,16>&,std::vector<FieldTrigger>&,
    const FieldShakeHelpers& = {},unsigned* overflowDiagnostics=nullptr);
// FC+fa14..fa24, within the existing f9d0-based selection owner.
void fieldSetMapZoom(std::array<std::uint32_t,22>&,int target,int frames,const Bytes&);
// SetOblique / IsObliqueActive / MoveOblique: FC+0xfa00..+0xfa10 are words 12..16, the same linear
// tween as the map zoom; its last step queues `oblique` (0x18).
void fieldSetOblique(std::array<std::uint32_t,22>&,int target,int frames,const Bytes&);
bool fieldObliqueActive(const std::array<std::uint32_t,22>&);
void fieldMoveOblique(std::array<std::uint32_t,22>&,std::vector<FieldTrigger>&,unsigned* overflowDiagnostics=nullptr);
bool fieldMapZoomActive(const std::array<std::uint32_t,22>&);
void fieldMoveMapZoom(std::array<std::uint32_t,22>&,std::vector<FieldTrigger>&,unsigned* overflowDiagnostics=nullptr);
}
