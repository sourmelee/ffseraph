#pragma once
// Experience and levels of Final Fantasy Dimensions as plain functions, equal
// to the original's AddExp and LevelUp (FFOracle docs/formats/
// job_progression.md, 8.3; its vectors are the program's own answers).
// `totals`: a level's row says the experience it begins with.
#include <algorithm>
#include <cstdint>
#include <vector>

namespace seraph::neutral::ffd {
// The rows are passed one after the other up to the first that asks for more; 0 is the first level.
inline int levelOf(const std::vector<std::int32_t>& totals,std::int32_t experience){
    std::size_t level=0;
    while(level+1<totals.size()&&experience>=totals[level+1])++level;
    return int(level);
}
// What is gained is added as the machine adds, then kept between nothing and the last row's.
inline std::int32_t gained(const std::vector<std::int32_t>& totals,std::int32_t experience,std::int32_t more){
    const auto sum=std::int32_t(std::uint32_t(experience)+std::uint32_t(more));
    return std::min(std::max(0,sum),totals.back());
}
}
