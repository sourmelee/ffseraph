#include "battle_capabilities.h"
#include <iostream>
#include <set>
#include <stdexcept>

using namespace seraph;
namespace {
void check(bool condition,const char* reason) {if(!condition) throw std::runtime_error(reason);}
}

int main() {
    try {
        const auto capabilities=battleScriptOpcodeCapabilities();
        check(capabilities.size()==256,"one entry per opcode byte");
        std::set<unsigned> interpreted;
        for(const auto& c:capabilities) if(c.interpreted) interpreted.insert(c.opcode);
        // Every opcode a retail battle script uses (FFOracle census) has an interpreter case,
        // including Chaos Elgo's LOAD_BG / BG_EFFECT since 0.1.310.
        for(unsigned op:{0x00U,0x01U,0x02U,0x07U,0x08U,0x09U,0x0aU,0x0cU,0x1bU,0x34U,0x36U,0x37U,0x47U,0x48U,0x64U,0x65U,0x66U,0x67U,0x6eU,0xe6U,0xf0U,0xf5U,0xf6U,0xfeU,0xffU})
            check(interpreted.count(op)==1,"retail battle-script opcode not interpreted");
        // AUTO_OFF (one debug script) is interpreted since 0.2.2 for the retail battle Auto
        // button; it drives the host's Auto disable service.
        check(interpreted.count(0xf3U)==1,"AUTO_OFF not interpreted");
        // Without a retail use: WAIT_EFFECT, PLAY_ACTION_1D, SCENE_4, RESERVE_DAMAGE, OPEN_MENU.
        for(unsigned op:{0x1dU,0x3cU,0xf1U,0xf7U,0xfdU}) check(interpreted.count(op)==0,"unused opcode unexpectedly interpreted");
        const auto json=battleCapabilitiesJson("test");
        check(json.rfind("{\"schema\":\"ffseraph.battle-capabilities/1\"",0)==0,"manifest schema");
        check(json.find("\"0x34\"")!=std::string::npos&&json.find("\"bank1_admitted\":{\"shared\":[47,")!=std::string::npos,"manifest lists opcodes and admissions");
        std::cout<<interpreted.size()<<" of 256 battle-script opcode bytes interpreted by ScriptMachine::step\n";
        return 0;
    } catch(const std::exception& error) {
        std::cerr<<error.what()<<"\n";return 1;
    }
}
