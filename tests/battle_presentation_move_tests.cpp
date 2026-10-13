#include "battle_startup.h"
#include "oracle_data.h"
#include <cstring>
#include <iostream>
#include <map>

using namespace seraph;
namespace {
using Raw=std::vector<std::uint8_t>;
Raw hex(const std::string& s) {
    Raw b;for(std::size_t i=0;i<s.size();i+=2) b.push_back(std::uint8_t(std::stoul(s.substr(i,2),nullptr,16)));
    return b;
}
void patch(Raw& b,const oracle::Node& patches) {
    for(const auto& p:patches.array) {
        const auto offset=std::size_t(p.at(0).number());const auto v=hex(p.at(1).string());
        if(offset+v.size()>b.size()) throw std::runtime_error("Invalid fixture patch");
        std::copy(v.begin(),v.end(),b.begin()+offset);
    }
}
template<class T> T read(const Raw& b,unsigned p) {T v;std::memcpy(&v,b.data()+p,sizeof(v));return v;}
template<class T> void put(Raw& b,unsigned p,T v) {std::memcpy(b.data()+p,&v,sizeof(v));}
BattlePlayerModel decode(const Raw& b) {
    BattlePlayerModel m;auto& p=m.placement;
    for(unsigned i=0;i<3;++i) {
        p.current[i]=read<float>(b,0x28+4*i);p.offset[i]=read<float>(b,0x34+4*i);
        p.from[i]=read<float>(b,0x184+4*i);p.to[i]=read<float>(b,0x190+4*i);
        m.scale[i]=read<float>(b,0x58+4*i);
    }
    p.flip=read<std::uint32_t>(b,0x40);p.moving=b[0x178]!=0;
    p.elapsed=read<int>(b,0x17c);p.duration=read<int>(b,0x180);p.interpolation=read<int>(b,0x19c);
    m.clock.sequence=read<int>(b,0xf4);m.clock.phase=read<float>(b,0xf8);
    m.clock.enabled=b[0x8a]!=0;m.clock.rate=read<float>(b,0x104);
    m.rotation=read<float>(b,0x54);
    // Input projection only: this native owner stores base colour already packed.
    // MovePos/Exec never alter the original four source colour floats.
    m.baseColor=0;
    for(unsigned i=0;i<4;++i) m.baseColor|=std::uint32_t(int(read<float>(b,0x44+4*i)*255.0f))<<(24-8*i);
    return m;
}
Raw encode(const Raw& initial,const BattlePlayerModel& m,std::uint32_t count) {
    auto b=initial;const auto& p=m.placement;
    for(unsigned i=0;i<3;++i) {
        put(b,0x28+4*i,p.current[i]);put(b,0x184+4*i,p.from[i]);put(b,0x190+4*i,p.to[i]);
    }
    put(b,0x40,p.flip);b[0x178]=p.moving;
    put(b,0x17c,p.elapsed);put(b,0x180,p.duration);put(b,0x19c,p.interpolation);
    put(b,0xf4,m.clock.sequence);put(b,0xf8,m.clock.phase);put(b,0x1b0,count);
    if(m.presentation.valid) {
        for(unsigned i=0;i<3;++i) {put(b,0xb8+4*i,m.presentation.position[i]);put(b,0xd8+4*i,m.presentation.scale[i]);}
        put(b,0xd0,m.presentation.flip);put(b,0xd4,m.presentation.color);put(b,0xe4,m.presentation.rotation);
    }
    return b;
}
void equal(const Raw& got,const Raw& want,unsigned frame) {
    if(got==want) return;
    for(std::size_t i=0;i<got.size();++i) if(got[i]!=want[i])
        throw std::runtime_error("frame "+std::to_string(frame)+" object byte "+std::to_string(i)+
            " got "+std::to_string(got[i])+" expected "+std::to_string(want[i]));
}
void replay(const oracle::Node& v) {
    const auto& s=v.at("state");Raw initial(0x1b8),actor(BattleState::actorSize);
    patch(initial,s.at("obj"));patch(actor,s.at("actor"));
    BattleState battle;auto a=battle.actor(0);
    for(unsigned i=0;i<actor.size();++i) a.put8(i,actor[i]);
    auto model=decode(initial);auto count=read<std::uint32_t>(initial,0x1b0);
    const auto& call=s.at("call");
    const bool result=moveBattleActorTo(model,a,int(call.at(0).number()),int(call.at(1).number()),
        int(call.at(2).number()),int(call.at(3).number()));
    const auto& expected=v.at("expect");
    if(result!=bool(expected.at("ret").number())) throw std::runtime_error("MovePos return differs");
    const auto& frames=expected.at("obj").array;Raw want;
    if(frames.size()!=std::size_t(s.at("frames").number()+1)) throw std::runtime_error("Frame inventory differs");
    for(unsigned i=0;i<frames.size();++i) {
        if(i==0) want=hex(frames[i].string());
        else {patch(want,frames[i]);execBattleModel(model,initial[0x1a]!=0,count);}
        equal(encode(initial,model,count),want,i);
    }
}
}
int main(int argc,char** argv) {
    try {
        if(argc!=2) throw std::runtime_error("Expected pinned presentation FOV1");
        const auto package=oracle::load(argv[1]);
        if(package.at("sha256").string()!="91c529ca061f469fa199861b876cc35b68c0962fdebbf80be3c82a780e0b5cf5")
            throw std::runtime_error("Presentation fixture hash differs");
        const auto& doc=package.at("document");
        if(doc.at("schema").string()!="fforacle.battle.presentation/1") throw std::runtime_error("Presentation schema differs");
        unsigned pass=0,fail=0,index=0;std::map<std::string,unsigned> pending;
        for(const auto& v:doc.at("vectors").array) {
            const auto name=v.at("case").string();
            if(name=="presentation_move") {
                try {replay(v);++pass;}
                catch(const std::exception& e) {++fail;std::cerr<<"FAIL movement["<<index<<"] "<<e.what()<<'\n';}
            } else if(name=="presentation_wait" || name=="presentation_objlayer") ++pending[name];
            else throw std::runtime_error("Uninventoried presentation family");
            ++index;
        }
        if(pass+fail!=200 || pending["presentation_wait"]!=200 || pending["presentation_objlayer"]!=200)
            throw std::runtime_error("Frozen presentation inventory differs");
        std::cout<<pass<<" presentation vectors passing, "<<fail<<" failures, 400 pending (wait200/objlayer200); original expectations unchanged\n";
        return fail?1:0;
    } catch(const std::exception& e) {std::cerr<<e.what()<<'\n';return 1;}
}
