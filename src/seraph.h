#pragma once
#include <cstdint>
#include <filesystem>
#include <stdexcept>
#include <string>
#include <vector>
#include <array>
#include <optional>

namespace seraph {
struct Unsupported : std::runtime_error { using std::runtime_error::runtime_error; };
struct Bytes {
    std::vector<std::uint8_t> data;
    static Bytes load(const std::filesystem::path& path);
    void require(std::size_t at, std::size_t count) const;
    std::uint8_t u8(std::size_t at) const;
    std::uint16_t be16(std::size_t at) const;
    std::int32_t sbe16(std::size_t at) const;
    std::uint32_t be32(std::size_t at) const;
    std::uint32_t le32(std::size_t at) const;
};
struct ScriptEntry { std::size_t section, record, pc, sectionEnd; };
// StartBattleScript mode 100: bank LE pointer, script BE relative pointer, +8.
ScriptEntry mainEntry(const Bytes&, std::uint32_t bank, std::uint32_t script);
struct Formation { int script; bool noEscape; std::vector<int> enemyIds; std::vector<std::uint8_t> enemyFlags; };
Formation formation(const Bytes&, std::uint32_t bank, std::uint32_t id);
struct Monster { std::uint8_t level; std::int32_t maxHp; std::uint32_t initialStatus; };
std::vector<std::optional<Monster>> monsters(const Bytes& boot);

struct Vitals { std::int32_t level, maxHp, hp, maxMp, mp; };
struct Actor {
    int slot, side, contentId;
    bool active = true;
    std::optional<Vitals> vitals;
};
// Recovered enemy life-stat initialization only; not a complete battle actor.
Actor enemyVitals(int slot, int id, const Monster&, std::uint8_t formationFlags);
std::int32_t actorParameter(const Actor&, std::uint32_t key);
struct State {
    // BSC_Get/SetValue type 3: +0x87cc, within InitBattleScript's 0x280 clear.
    std::array<std::int32_t, 128> variables{};
    std::array<std::uint8_t, 128> flags{}; // type 2: +0x874c to +0x87cb
    std::vector<Actor> actors;
    int ownerSlot = -1, selectedSlot = -1;
    bool rosterKnown = false;
    std::uint32_t pending = 0; // +0x7df4, NOT a frame countdown
    int waitAmount = 0;        // +0x7df8; scheduler not yet recovered
    std::optional<std::uint32_t> controlFlags; // +0x7dec, InitBtl clears this word
    std::optional<std::array<std::int32_t,4>> schedulerTransition; // +0x6dfc..+0x6e08
};
enum class Outcome { running, yielded, finished, transition };
struct Step { std::size_t pc, next; unsigned opcode; Outcome outcome; std::string detail; };
class ScriptMachine {
public:
    ScriptMachine(const Bytes& bytes, std::size_t pc, std::size_t begin, std::size_t end);
    Step step(State& state);
    std::size_t pc() const { return pc_; }
private:
    const Bytes& bytes_;
    std::size_t pc_, begin_, end_;
    bool finished_ = false;
    void require(std::size_t at, std::size_t count) const;
    std::size_t branch(std::size_t operand) const;
    std::int32_t value(State&, unsigned type, std::uint32_t key) const;
    int findActor(const State&, unsigned kind, int id) const;
};
}
