// 0.1.213 contracts. EneActionZanntetuDead (action 27, libjniproxy.so_new.c:100672) is at the end.
// BSC_SetAction's party branch for magic and items (libjniproxy.so_new.c:101313).
// With an explicit TARGET the actor keeps its pass's target mode / handle, the attack-status bits
// of BC+0x81c8, +0x46c / +0x468 / +0x424 + 4 * pass = id / type / id, then SetPlayAction(actor, 2)
// nests a child record under the actor's pending action.
#include "battle_script_physical.h"
#include "battle_actors.h"
#include "battle_disappearance.h"
#include "particle_runtime.h"
#include <cstring>
#include <iostream>
using namespace seraph;
namespace {
void check(bool ok,const char* why) {if(!ok) throw std::runtime_error(why);}
template<class F> std::string stopped(F&& f) {try{f();}catch(const Unsupported& e){return e.what();}return {};}
struct Fixture {
    BattleState b;BattlePersistentState g;
    Fixture() {
        auto v=b.view();v.put32(0x81c0,0);const unsigned at=0x81cc;v.put32(at+0x10,0);v.put32(at+0x24,1);v.put32(at+0x28,5);
        for(unsigned k=0;k<13;++k)v.put32(0x8138+4*k,0xffffffffU);v.put32(0x8138,0);v.put32(0x8134,1);v.put32(0x8130,7);
        auto a=b.actor(0);a.put8(0,1);a.put32(4,0);a.put32(0x14,0);a.put32(0x41c,1);a.put32(0x608,0);
        a.put32(0xb8,0x0000e000U);a.put32(0xc0,0x000400e0U);v.put32(0x81c8,0x9);
        g.magic[213]={};g.items[3]={};
    }
};
}
int main() {
    try {
        {   Fixture f;unsigned moved=0;
            check(requestBattleScriptPartyUse(f.b,f.g,1,213,[&]{++moved;}),"Party ACTION magic queues");
            const auto a=f.b.actor(0);const auto v=f.b.view();
            check(a.i32(0x46c)==213 && a.i32(0x468)==1 && a.i32(0x428)==213 && a.i32(0x424)==0,"Magic id and type, stored under pass 1");
            check(a.i32(0x438)==1 && a.u64(0x450)==battleActorHandle(5) && a.u64(0x618)==battleActorHandle(5),"Explicit target mode and handle");
            check(a.u32(0xb8)==0x2000U && a.u32(0xc0)==0x20U,"Attack-status bits cleared, then set from BC+0x81c8");
            check(a.i32(0x608)==1 && v.u32(0x8130)==8 && moved==1,"SetPlayAction nests a child record; CheckEnemyPosition runs");
        }
        {   Fixture f;check(requestBattleScriptPartyUse(f.b,f.g,2,3,[]{}),"Party ACTION item queues");
            const auto a=f.b.actor(0);check(a.i32(0x46c)==3 && a.i32(0x468)==2 && a.i32(0x428)==3,"Item id and type");
        }
        {   Fixture f;f.b.view().put32(0x81cc+0x24,0xffffffffU);
            check(stopped([&]{requestBattleScriptPartyUse(f.b,f.g,1,213,[]{});})=="Native BSC_SetAction default target selection is not integrated","Default target selection stays guarded");
            Fixture h;h.b.view().put32(0x8138,0xffffffffU);
            check(stopped([&]{requestBattleScriptPartyUse(h.b,h.g,1,213,[]{});})=="Party BSC action requires its existing parent action","A party ACTION needs its parent action");
            Fixture m;check(stopped([&]{requestBattleScriptPartyUse(m.b,m.g,1,214,[]{});})=="Party BSC action requires its original record","Unknown magic stops");
            Fixture c;check(stopped([&]{requestBattleScriptPartyUse(c.b,c.g,0,1,[]{});})=="Party BSC action type outside magic and item","Commands keep their own path");
            Fixture o;o.b.view().put32(0x81cc+0x10,20);check(!requestBattleScriptPartyUse(o.b,o.g,1,213,[]{}),"No selected actor: nothing queued");
        }
        {   // EneActionZanntetuDead steps 0 and 1.
            for(const bool animated:{false,true}) {
                BattleState b;auto v=b.view();auto a=b.actor(5);a.put8(0,1);a.put32(4,5);a.put32(0x14,1);a.put32(0x608,0);a.put32(0x508,27);a.put32(0x510,0);
                a.put8(0x628,animated);a.put8(0x504,1);for(unsigned k=0;k<13;++k)v.put32(0x8138+4*k,0xffffffffU);v.put32(0x8138,5);v.put32(0x8134,1);v.put32(0x7df8,12);
                BattleActionServices s;unsigned begun=0,hidden=0,animation=0;int sound=-1;
                s.startZantetsukenDisappearance=[&](unsigned k){check(k==5,"Zantetsuken on its own actor");++begun;};
                s.reserveSecondarySE=[&](int id){sound=id;};s.setVisible=[&](unsigned,bool on){if(!on)++hidden;};s.setAnimation=[&](unsigned,int seq){animation=unsigned(seq);};
                execBattleZantetsukenDeathAction(b,5,s);
                check(begun==1 && sound==0x68 && v.i32(0x7df8)==0x3c && (v.u32(0x7df4)&2U) && a.i32(0x510)==1,"Step 0: picture, sound 104, 60-frame wait, step 1");
                execBattleZantetsukenDeathAction(b,5,s);
                check((a.u32(0xb4)&0x80U) && v.i32(0x8134)==0,"Step 1: KO bit and the action ends");
                check(animated?(animation==9&&!hidden):(hidden==1&&!animation),"Step 1: animation 9 or the model is hidden");
            }
        }
        {   // Its picture: palette event on every texture; three strips sliding apart and fading out.
            FieldEffects f({},{});PaletteControllers palettes;BattleDisappearanceSource source;source.textures={21,22};source.width=90;source.height=60;source.home={300,150};
            check(beginBattleZantetsukenDisappearance(f,palettes,source,true) && f.particlePool.used.size()==3,"Three strips for a split model");
            float alpha;const std::uint32_t bits=0xbc888889U;std::memcpy(&alpha,&bits,4);
            for(unsigned row=0;row<3;++row){const auto p=f.particles[f.particlePool.used[row]].image.view();
                check(p.i32(0x20)==60 && p.u64(0x1a8)==22 && particleReal(p,0x1c4)==20 && particleReal(p,0x1bc)==20.f*float(row),"Strip size, texture, UV and lifetime");
                check(particleReal(p,0x3c)==130.f+20.f*float(row) && particleReal(p,0x28)==((row&1)?1.5f:-1.5f) && particleReal(p,0x148)==alpha,"Strip position, alternating velocity and fade");}
            FieldEffects g({},{});check(!beginBattleZantetsukenDisappearance(g,palettes,source,false) && g.particlePool.used.empty(),"An animated model only gets the palette event");
        }
        std::cout<<"party ACTION magic / item and EneActionZanntetuDead matched\n";return 0;
    } catch(const std::exception& e) {std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}
}
