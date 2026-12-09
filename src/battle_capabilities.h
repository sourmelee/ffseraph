#pragma once
#include <string>
#include <string_view>
#include <vector>

namespace seraph {
// Battle-script interpreter coverage, probed from ScriptMachine::step itself: every opcode byte
// steps once as a one-instruction script with zeroed operands and every live-owner hook bound to
// a trap. Only the interpreter's default "has not been reconstructed" counts as missing; a
// trapped hook or an operand / state refusal means the opcode has a case. A case can still stop
// later at a gated owner: per-script verdicts need tools/battle_capability_census.py.
struct BattleOpcodeCapability { unsigned opcode=0; bool interpreted=false; std::string note; };
std::vector<BattleOpcodeCapability> battleScriptOpcodeCapabilities();
// Consumers: --battle-capabilities, FFArchitect. Schema ffseraph.battle-capabilities/1.
std::string battleCapabilitiesJson(std::string_view version);
}
