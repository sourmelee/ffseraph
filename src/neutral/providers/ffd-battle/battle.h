#pragma once
#include "../../core/battle.h"
namespace seraph::neutral {
std::unique_ptr<Provider> makeFfdBattle(const Tables&);
}
