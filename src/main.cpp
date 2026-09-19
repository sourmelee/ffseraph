#include "seraph.h"
#include <iostream>
#include <iomanip>
#include <limits>

int main(int argc, char** argv) {
    using namespace seraph;
    if (argc<3) {
        std::cout << "FFSeraph 0.1.1 - native reconstruction research harness\n"
            "Usage: ffseraph <asset-directory> <formation-id> [--enemy-only-fixture] [--enemy-hp N]\n"
            "Reads bank 0 form.bin and its bsc.dat mode-100 main entry.\n"
            "The optional fixture loads enemy life stats from boot_data.dat, with no player party.\n"
            "--enemy-hp is an explicit damaged-state test override (single enemy only).\n"
            "Exit: 0 frame complete, 2 unsupported boundary, 3 wait, 4 phase transition, 1 invalid input.\n";
        return argc==1 ? 0 : 1;
    }
    try {
        std::string input=argv[2]; std::size_t parsed=0; auto id=std::stoul(input,&parsed);
        if (input.empty() || input[0]=='-' || parsed!=input.size() || id>65535)
            throw std::runtime_error("Invalid formation id");
        bool fixture=false; std::optional<int> hpOverride;
        for(int i=3;i<argc;++i) {
            auto arg=std::string(argv[i]);
            if(arg=="--enemy-only-fixture") fixture=true;
            else if(arg=="--enemy-hp" && i+1<argc) {
                auto text=std::string(argv[++i]); std::size_t used=0;
                auto hp=std::stol(text,&used);
                if(used!=text.size() || hp<0 || hp>std::numeric_limits<int>::max()) throw std::runtime_error("Invalid HP override");
                hpOverride=int(hp);
            } else throw std::runtime_error("Unknown or incomplete option: " + arg);
        }
        if(hpOverride && !fixture) throw std::runtime_error("--enemy-hp requires --enemy-only-fixture");
        auto root=std::filesystem::path(argv[1]);
        auto f=formation(Bytes::load(root/"form.bin"),0,std::uint32_t(id));
        if (f.script<0) throw std::runtime_error("Formation has no battle script");
        auto bytes=Bytes::load(root/"bsc.dat"); auto entry=mainEntry(bytes,0,std::uint32_t(f.script));
        std::cout << "formation=" << id << " script=" << f.script << " no_escape=" << f.noEscape
                  << " record=" << entry.record << " mode100_pc=" << entry.pc << " enemies=";
        State state; state.rosterKnown=fixture;
        if(fixture) state.controlFlags=0; // InitBtl c:62810 clears +0x7dec
        std::vector<std::optional<Monster>> monsterTable;
        if(fixture) monsterTable=monsters(Bytes::load(root/"boot_data.dat"));
        for (std::size_t i=0;i<f.enemyIds.size();++i) {
            std::cout << f.enemyIds[i] << ' ';
            if (fixture) {
                auto enemy=f.enemyIds[i];
                if(enemy<0 || std::size_t(enemy)>=monsterTable.size() || !monsterTable[enemy])
                    throw std::runtime_error("Formation references missing monster");
                state.actors.push_back(enemyVitals(int(i)+5,enemy,*monsterTable[enemy],f.enemyFlags[i]));
            }
        }
        if(hpOverride) {
            if(state.actors.size()!=1 || *hpOverride>state.actors[0].vitals->maxHp)
                throw std::runtime_error("HP override needs one enemy and cannot exceed its maximum");
            state.actors[0].vitals->hp=*hpOverride;
            std::cout << "\nEXPLICIT DAMAGED-STATE FIXTURE hp=" << *hpOverride;
        }
        std::cout << "\nroster=" << (fixture ? "EXPLICIT ENEMY-ONLY TEST FIXTURE" : "unknown; actor-dependent execution will stop") << '\n';
        for(const auto& actor:state.actors) {
            const auto& v=*actor.vitals;
            std::cout << "enemy=" << actor.contentId << " level=" << v.level << " hp=" << v.hp << '/' << v.maxHp
                      << " mp=" << v.mp << '/' << v.maxMp << " hp_percent=" << actorParameter(actor,9) << '\n';
        }
        ScriptMachine vm(bytes,entry.pc,entry.section,entry.sectionEnd);
        for(unsigned budget=0;budget<1000;++budget) {
            try {
                auto step=vm.step(state);
                std::cout << "pc=" << step.pc << " op=0x" << std::hex << std::setw(2) << std::setfill('0')
                    << step.opcode << std::dec << " next=" << step.next << " " << step.detail << '\n';
                if (step.outcome==Outcome::finished) return 0;
                if (step.outcome==Outcome::yielded) return 3;
                if (step.outcome==Outcome::transition) {
                    std::cout << "scheduler words=";
                    for(auto word:*state.schedulerTransition) std::cout << word << ' ';
                    std::cout << " control_flags=" << (state.controlFlags ? std::to_string(*state.controlFlags) : "unknown") << '\n';
                    return 4;
                }
            } catch (const Unsupported& e) {
                std::cout << "BLOCKED pc=" << vm.pc() << " op=0x" << std::hex << unsigned(bytes.u8(vm.pc()))
                    << std::dec << ": " << e.what() << '\n'; return 2;
            }
        }
        std::cout << "BLOCKED: instruction budget exhausted\n"; return 2;
    } catch(const std::exception& e) { std::cerr << "ERROR: " << e.what() << '\n'; return 1; }
}
