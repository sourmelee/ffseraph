#pragma once
#include <array>
#include <cstdint>
#include <stdexcept>

namespace seraph {
// MT19937 with explicit, portable state. The algorithm and its seeding are
// fully specified by the C++ standard, so this produces exactly the sequence
// of std::mt19937 (tests/native_save_tests.cpp compares them). Unlike the
// library engine, its state can be persisted without depending on a
// library-specific stream format (libstdc++ appends its position word; MSVC
// writes the rotated words without it).
class PortableMt19937 {
public:
    static constexpr unsigned stateSize=624;
    using result_type=std::uint32_t;
    explicit PortableMt19937(std::uint32_t value=5489U) {seed(value);}
    void seed(std::uint32_t value) {
        state_[0]=value;
        for(unsigned i=1;i<stateSize;++i)state_[i]=std::uint32_t(1812433253U*(state_[i-1]^(state_[i-1]>>30))+i);
        index_=stateSize;
    }
    std::uint32_t operator()() {
        if(index_>=stateSize)twist();
        std::uint32_t y=state_[index_++];
        y^=y>>11;y^=(y<<7)&0x9d2c5680U;y^=(y<<15)&0xefc60000U;y^=y>>18;
        return y;
    }
    static constexpr std::uint32_t min() {return 0;}
    static constexpr std::uint32_t max() {return 0xffffffffU;}
    const std::array<std::uint32_t,stateSize>& state() const {return state_;}
    unsigned index() const {return index_;}
    void restore(const std::array<std::uint32_t,stateSize>& words,unsigned index) {
        if(index>stateSize)throw std::invalid_argument("MT19937 position is outside its state");
        state_=words;index_=index;
    }
    bool operator==(const PortableMt19937& other) const {return index_==other.index_&&state_==other.state_;}
private:
    void twist() {
        for(unsigned i=0;i<stateSize;++i) {
            const std::uint32_t y=(state_[i]&0x80000000U)|(state_[(i+1)%stateSize]&0x7fffffffU);
            std::uint32_t next=state_[(i+397)%stateSize]^(y>>1);
            if(y&1U)next^=0x9908b0dfU;
            state_[i]=next;
        }
        index_=0;
    }
    std::array<std::uint32_t,stateSize> state_{};
    unsigned index_=stateSize;
};
}
