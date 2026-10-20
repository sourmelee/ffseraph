#include "battle_state.h"
#include <algorithm>

namespace seraph {
void ConstBattleImageView::require(std::size_t off,std::size_t count) const {
    if(off>size_ || count>size_-off) throw std::out_of_range("Battle image access outside owner");
}
std::uint8_t ConstBattleImageView::u8(std::size_t off) const {
    require(off,1);const auto n=begin_+off;
    return std::uint8_t(words_[n/4]>>((n%4)*8));
}
std::uint16_t ConstBattleImageView::u16(std::size_t off) const {
    require(off,2);return std::uint16_t(u8(off)|(unsigned(u8(off+1))<<8));
}
std::uint32_t ConstBattleImageView::u32(std::size_t off) const {
    require(off,4);std::uint32_t n=0;
    for(unsigned k=0;k<4;++k) n|=std::uint32_t(u8(off+k))<<(k*8);
    return n;
}
std::uint64_t ConstBattleImageView::u64(std::size_t off) const {
    require(off,8);return u32(off)|(std::uint64_t(u32(off+4))<<32);
}
std::int8_t ConstBattleImageView::i8(std::size_t off) const {
    const auto n=u8(off);return std::int8_t(n<=INT8_MAX?int(n):int(n)-0x100);
}
std::int16_t ConstBattleImageView::i16(std::size_t off) const {
    const auto n=u16(off);return std::int16_t(n<=INT16_MAX?int(n):int(n)-0x10000);
}
std::int32_t ConstBattleImageView::i32(std::size_t off) const {
    const auto n=u32(off);return std::int32_t(n<=INT32_MAX?std::int64_t(n):std::int64_t(n)-0x100000000LL);
}
Bytes ConstBattleImageView::bytes() const {
    Bytes out;out.data.resize(size_);for(std::size_t i=0;i<size_;++i) out.data[i]=u8(i);return out;
}
void BattleImageView::put8(std::size_t off,std::uint64_t value) {
    require(off,1);const auto n=begin_+off;const auto shift=unsigned(n%4)*8;
    writable_[n/4]=(writable_[n/4]&~(0xffU<<shift))|(std::uint32_t(value&0xff)<<shift);
}
void BattleImageView::put16(std::size_t off,std::uint64_t value) {
    require(off,2);for(unsigned k=0;k<2;++k) put8(off+k,value>>(k*8));
}
void BattleImageView::put32(std::size_t off,std::uint64_t value) {
    require(off,4);for(unsigned k=0;k<4;++k) put8(off+k,value>>(k*8));
}
void BattleImageView::put64(std::size_t off,std::uint64_t value) {
    require(off,8);for(unsigned k=0;k<8;++k) put8(off+k,value>>(k*8));
}
void BattleImageView::copy(std::size_t off,const Bytes& bytes) {
    require(off,bytes.data.size());for(std::size_t i=0;i<bytes.data.size();++i) put8(off+i,bytes.data[i]);
}
void BattleRandom::source(std::function<std::uint32_t()> source) {
    source_=std::move(source);injected_.clear();used_=0;fixture_=false;
}
void BattleRandom::inject(std::vector<std::uint32_t> values) {
    source_={};injected_=std::move(values);used_=0;fixture_=true;
}
std::uint32_t BattleRandom::word() {
    if(!fixture_ && !source_) throw Unsupported("Battle Rand requires shared GetRand ownership");
    const auto raw=fixture_?(used_<injected_.size()?injected_[used_]:0):source_();
    ++used_;return raw;
}
std::int32_t BattleRandom::rand(std::int32_t n) {
    if(!n) return 0;
    const auto raw=word();
    const auto divisor=n<0?std::uint32_t(-std::int64_t(n)):std::uint32_t(n);
    return std::int32_t((raw&0x7fffffffU)%divisor);
}
std::uint64_t battleActorHandle(std::optional<int> slot) {
    if(!slot) return 0;
    if(*slot<-6 || *slot>12) throw std::out_of_range("Battle actor slot outside portable handle range");
    return std::uint64_t(std::int64_t(*slot)+1);
}
std::optional<int> battleActorSlot(std::uint64_t h) {
    if(!h) return {};
    if(h<=13) return int(h-1);
    if(h>=std::uint64_t(-5LL)) return int(std::int64_t(h-std::uint64_t(-5LL))-6);
    throw std::out_of_range("Battle actor handle is not a normalized slot");
}
BattleImageView BattleState::actor(unsigned slot) {
    if(slot>=actorCount) throw std::out_of_range("Battle actor outside thirteen slots");
    return {words.data(),actorBase+slot*actorSize,actorSize};
}
ConstBattleImageView BattleState::actor(unsigned slot) const {
    if(slot>=actorCount) throw std::out_of_range("Battle actor outside thirteen slots");
    return {words.data(),actorBase+slot*actorSize,actorSize};
}
}
