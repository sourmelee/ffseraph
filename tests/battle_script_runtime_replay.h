#pragma once
#include "battle_state_replay.h"
#include "battle_script_runtime.h"

namespace script_runtime_test {
using namespace seraph;
using battle_test::require;
using oracle::Node;

inline bool supports(const std::string& kind) { return kind=="startscript"; }

inline void little32(Bytes& bytes,unsigned at,std::uint32_t value) {
    require(at+4<=bytes.data.size(),"Synthetic BSC LE header outside image");
    for(unsigned i=0;i<4;++i) bytes.data[at+i]=std::uint8_t(value>>(8*i));
}
inline void big(Bytes& bytes,unsigned at,std::uint32_t value,unsigned width) {
    require(at+width<=bytes.data.size(),"Synthetic BSC BE record outside image");
    for(unsigned i=0;i<width;++i) bytes.data[at+i]=std::uint8_t(value>>(8*(width-1-i)));
}
inline BattleScriptBuffer syntheticBuffer(const battle_test::RoutineState& s) {
    // Exact frozen battle_oracle.py::install_extra layout: section16, a BE
    // table of top*4 bytes, top contiguous eight-byte hook records, padding16.
    // The original ignores count/end; native bounds use a valid two-bank/end
    // header while every exercised bank0 record/entry offset remains identical.
    require(!s.bscHooks.empty(),"Start-script fixture lacks its original synthetic hooks");
    const unsigned top=unsigned(s.bscHooks.rbegin()->first+1),section=16;
    require(top<1025,"Synthetic BSC table exceeds retail record partition");
    BattleScriptBuffer out;out.references=1;
    out.bytes.data.resize(section+12*top+16,0);
    little32(out.bytes,0,2);little32(out.bytes,4,section);
    little32(out.bytes,8,unsigned(out.bytes.data.size()));
    little32(out.bytes,12,unsigned(out.bytes.data.size()));
    for(unsigned id=0;id<top;++id) {
        const unsigned relative=4*top+8*id,record=section+relative;
        const auto offset=s.bscOffsets.find(int(id));
        require(offset!=s.bscOffsets.end() && offset->second==int(record),
            "Frozen synthetic BSC offsets disagree with ARM adapter layout");
        big(out.bytes,section+4*id,relative,4);
        const auto found=s.bscHooks.find(int(id));
        for(unsigned i=0;i<4;++i) {
            const int hook=found==s.bscHooks.end()?-1:found->second[i];
            require(hook>=INT16_MIN && hook<=INT16_MAX,"Synthetic BSC hook outside signed16");
            big(out.bytes,record+2*i,std::uint16_t(hook),2);
        }
    }
    return out;
}

inline void replay(const Node& c) {
    require(supports(c.at("case").string()),"Unsupported BSC-runtime fixture kind");
    const auto& shape=c.at("state");
    auto s=battle_test::decode(shape),expected=battle_test::decode(shape);
    const auto& e=c.at("expect");const auto& args=c.at("args");
    require(args.at("native").array.empty(),"Unexpected StartBattleScript callee intake");
    const unsigned actor=unsigned(args.at("t").number());
    const int mode=int(args.at("mode").number()),id=int(args.at("sid").number());
    const int oldTop=s.battle.view().i32(0x81c0);
    const auto owner=s.battle.actor(actor).u32(4);
    auto buffer=syntheticBuffer(s);const auto originalBuffer=buffer.bytes.data;
    std::vector<std::string> hooks;
    const bool started=startNativeBattleScript(s.battle,buffer,0,actor,mode,id,
        [&](const char* callee) {hooks.emplace_back(callee);});
    const int ret=started?s.battle.view().i32(0x81e0+0x2c*unsigned(oldTop+1)):-1;
    // vectors.py::_startscript returns the physical entry PC, not native bool1.
    require(ret==e.at("ret").number(),"ARM StartBattleScript PC return differs");
    require(s.game.random.used()==std::size_t(e.at("rand_used").number()),"ARM start-script RNG use differs");
    require(hooks.size()==e.at("hooks").array.size(),"ARM start-script hook count differs");
    for(unsigned i=0;i<hooks.size();++i)
        require(hooks[i]==e.at("hooks").at(i).string(),"ARM start-script hook order differs");
    if(e.object.count("hook_args"))
        require(e.at("hook_args").array.empty(),"Unexpected ARM start-script hook operands");
    require(buffer.references==1 && buffer.bytes.data==originalBuffer,"Start-script changed shared buffer ownership/data");

    for(const auto& [slot,changes]:e.at("actors").object) {
        battle_test::unruns(expected.battle.actor(unsigned(std::stoul(slot))),changes.at("b"));
        require(changes.at("member").type=='n' || changes.at("member").array.empty(),"Unexpected start-script member delta");
    }
    for(const auto& [key,value]:e.at("bcx").object)
        expected.setScalar(key,std::uint32_t(value.number()));
    if(e.object.count("bcw")) for(const auto& [key,value]:e.at("bcw").object)
        expected.battle.view().put32(std::stoul(key,nullptr,16),std::uint32_t(value.number()));
    for(const auto& [key,value]:e.at("extra").object) {
        require(key=="frame_seq","Unexpected ARM start-script external projection");
        battle_test::words(expected.battle.view(),0x81d4,value,0x2c);
    }

    // ARM's portable exporter omits the cached pointer and all packed-frame
    // words except sequence. Assert those source-derived stores explicitly,
    // then normalize only that omitted projection for a complete image check.
    BattleState projected=s.battle;
    if(oldTop<31) {
        require(s.battle.view().u64(0x81b8)==nativeBattleScriptBufferHandle,
            "Source-derived Get did not cache the real shared script owner");
        projected.view().put64(0x81b8,expected.battle.view().u64(0x81b8));
    }
    if(started) {
        const unsigned at=0x81cc+0x2c*unsigned(oldTop+1);
        const std::array<std::uint32_t,11> frame={0,std::uint32_t(mode),
            expected.battle.view().u32(at+8),owner,owner,std::uint32_t(ret),255,
            owner,owner,UINT32_MAX,UINT32_MAX};
        for(unsigned i=0;i<frame.size();++i) {
            require(s.battle.view().u32(at+4*i)==frame[i],"Source-derived packed frame field differs");
            if(i!=2) projected.view().put32(at+4*i,expected.battle.view().u32(at+4*i));
        }
    }
    require(projected.words==expected.battle.words,"Complete ARM-projected start-script BattleClass/actor image differs");
    require(e.at("bc").at(0).number()==s.battle.view().u32(0x7df0) &&
        e.at("bc").at(1).number()==s.battle.view().i32(0x7db8) &&
        e.at("bc").at(2).number()==s.battle.view().i32(0x6ce8),"ARM start-script BC output differs");
    require(s.actorMembers.size()==expected.actorMembers.size(),"Start-script changed member ownership");
    for(const auto& [slot,member]:s.actorMembers)
        require(member.words==expected.actorMembers.at(slot).words,"Start-script mutated persistent member");
    require(battle_test::same(battle_test::encode(s,shape),battle_test::encode(expected,shape)),
        "Start-script mutated unrelated routine ownership");
    require(e.at("queues").type=='n',"Unexpected ARM start-script queue delta");
    require(battle_test::same(e.at("targets"),battle_test::pointerList(s,0x7f10,s.battle.view().u32(0x7f08))) &&
        battle_test::same(e.at("cur_targets"),battle_test::pointerList(s,0x7ea0,s.battle.view().u32(0x7e9c))),
        "ARM start-script target ownership differs");
    for(const auto& [slot,who]:e.at("hit_by").object)
        require(battle_test::same(who,battle_test::slotNode(battleActorSlot(s.battle.actor(unsigned(std::stoul(slot))).u64(0x4f0)))),
            "ARM start-script last-attacker ownership differs");
    // Frozen vectors.py:260 uses stolen pools; reward totals remain checked by
    // the complete image above and are not reinterpreted as this projection.
    require(e.at("loot").at(0).number()==s.battle.view().i32(0x7e10) &&
        e.at("loot").at(1).number()==s.battle.view().i32(0x7e14),"Start-script changed stolen loot");
}
}
