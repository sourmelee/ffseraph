#include "battle_menu.h"
#include "battle_command_commit.h"
#include "battle_controls.h"
#include "battle_state_replay.h"
#include <iostream>

using namespace seraph;
using battle_test::require;

int main(int argc,char** argv) {
    try {
        require(argc==2,"Expected frozen battle vectors");
        const auto file=oracle::load(argv[1]);
        unsigned checked=0;
        for(const auto& c:file.at("document").at("cases").array){
            if(c.at("routine").string()!="BattleClass::SetAutoModeCommand")continue;
            const auto& source=c.at("state");
            const auto& args=c.at("args");
            const unsigned slot=unsigned(args.at("t").number());
            const auto key=std::to_string(slot);
            auto s=battle_test::decode(source);
            auto a=s.battle.actor(slot);
            s.game.members.emplace(int(slot),s.actorMembers.at(int(slot)));
            a.put64(8,slot+1);
            std::array<BattlePlayerModel,13> models;
            for(const auto& [key,size]:s.objectSize)models.at(key).box={float(size[0]),float(size[1])};
            for(const auto& [key,visible]:s.objectVisible)if(visible){
                const auto i=unsigned(key);s.battle.actor(i).put64(0x648,i+1);
            }
            const auto& bag=args.at("bag").object;
            BattleMenuServices services;
            services.itemCount=[&](int id){const auto i=bag.find(std::to_string(id));return i==bag.end()?0:int(i->second.number());};
            services.autoTargets=[&](int mode,unsigned flags){return battleTargetIDs(s.battle,unsigned(s.partyCount),mode,flags,models);};
            BattleCommandCommitServices commit;
            commit.waitAnimation=[](unsigned){};commit.clearWaitEffect=[](unsigned){};
            services.commitAutoCommand=[&](unsigned actor,int id){setBattleCommand(s.battle,s.game,actor,id,commit);};
            BattleImage<0x840> want;battle_test::unruns(want.view(),source.at("actors").at(key).at("b"));
            const auto& expected=c.at("expect").at("actors").at(key);
            battle_test::unruns(want.view(),expected.at("b"));
            setBattleAutoModeCommand(s.battle,s.game,slot,services);
            for(unsigned off:{0x474U,0x478U,0x47cU,0x480U,0x484U,0x488U,0x48cU,0x490U,0x494U,0x498U,0x49cU,
                0x4c0U,0x4c4U,0x4c8U,0x4ccU,0x4d0U,0x414U}){
                if(a.u32(off)!=want.view().u32(off))
                    throw std::runtime_error("Auto mode ARM vector "+std::to_string(checked)+" actor offset "+std::to_string(off));
            }
            require(s.game.random.used()==std::size_t(c.at("expect").at("rand_used").number()),"Auto choice used unexpected RNG");
            ++checked;
        }
        require(checked==16,"Frozen Auto mode vectors missing");
        std::cout<<checked<<" ARM Auto mode selection and command scalar comparisons passed\n";
        return 0;
    }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}
