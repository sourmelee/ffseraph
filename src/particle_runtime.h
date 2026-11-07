#pragma once
#include "battle_state.h"
namespace seraph {
using ParticleImage=BattleImage<0x1d0>;
float particleReal(ConstBattleImageView,unsigned);
void particleReal(BattleImageView,unsigned,float);
void initializeParticle(ParticleImage&); // Original Initialize/Finalize; header/padding survive.
void execParticle(ParticleImage&); // Original finite ParticelValue movement and delay/life clocks.
struct BattleParticle {ParticleImage image;bool disappearance=false,bossFragment=false;};
}
