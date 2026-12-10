#include "battle_action_exec.h"
#include "battle_script_runtime.h"
#include "battle_script_visual.h"
#include "battle_startup.h"
#include "battle_effects.h"
#include <cstring>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
using namespace seraph;
namespace {
void check(bool b,const std::string& why){if(!b)throw std::runtime_error(why);}
std::uint64_t hash(const Bytes& b){std::uint64_t n=14695981039346656037ULL;for(auto v:b.data)n=(n^v)*1099511628211ULL;return n;}
BattleState base(){BattleState b;b.view().put32(0x81c0,0);b.view().put32(0x81dc,3);b.actor(3).put8(0,1);b.actor(3).put32(4,3);return b;}
std::uint32_t bits(float f){std::uint32_t n;std::memcpy(&n,&f,4);return n;}
std::string encode(const PaletteController& c){Bytes b;auto word=[&](std::uint32_t n){for(unsigned j=0;j<4;++j)b.data.push_back(std::uint8_t(n>>(8*j)));};
    for(auto n:{c.flags,std::uint32_t(c.eventMode),std::uint32_t(c.elapsed),std::uint32_t(c.duration),std::uint32_t(c.loops),std::uint32_t(c.reverse),std::uint32_t(c.eventLoops)})word(n);
    for(const auto* p:{&c.target,&c.eventStart,&c.eventEnd}){word(p->blend);for(auto f:p->multiply)word(bits(f));for(auto f:p->add)word(bits(f));}
    std::ostringstream out;for(auto v:b.data)out<<std::hex<<std::setfill('0')<<std::setw(2)<<unsigned(v);return out.str();}
std::string encode(const PaletteColor& c){PaletteController work;work.target=c;return encode(work).substr(56,72);}
void thrownEffect(){
    auto b=base();auto a=b.actor(3);a.put32(0x14,1);a.put32(0x174,UINT32_MAX);
    a.put32(0x470,22);a.put8(0x83c,1);
    BattlePersistentState game;
    auto item=game.items[22].view();item.put16(0x50,3);item.put16(0x52,10);item.put16(0x54,7);
    b.actor(5).put32(0xbc,0x10);
    b.view().put32(0x7e9c,2);b.view().put64(0x7ea0,battleActorHandle(5));b.view().put64(0x7ea8,battleActorHandle(6));
    const std::vector<std::array<int,8>> expected{{1,10,3,5,3,7,22,1},{1,7,3,5,0,7,22,1}};
    for(const bool allocated:{false,true}){
        std::vector<std::array<int,8>> calls;
        dispatchBattleScriptEffect(b,game,3,3,0,false,1,0x1000,0,7,
            [&](unsigned bank,int entry,int base,int target,unsigned variant,unsigned priority,int weapon,bool flip){
                calls.push_back({int(bank),entry,base,target,int(variant),int(priority),weapon,int(flip)});
                return allocated;
            });
        check(a.i32(0x17c)==22&&calls.size()==(allocated?2:1)&&std::equal(calls.begin(),calls.end(),expected.begin()),
            "Throw uses the selected-item flight and impact and stops on allocation failure");
    }
}
}
int main(int argc,char** argv){try{
    check(argc==3,"Expected native command action traces and original script");const auto script=Bytes::load(argv[2]);std::ifstream in(argv[1]);std::string line;std::getline(in,line);check(line=="SERAPH_COMMAND_ACTIONS_ARM_V1","Fixture header");
    std::array<unsigned,256> counts{};PaletteControllers palette;int profile=-1;
    while(std::getline(in,line)){std::istringstream row(line);char tag;row>>tag;++counts[unsigned(tag)];auto b=base();auto a=b.actor(3);std::uint64_t expected;
        if(tag=='C'){int edition,side,mark,result,calls;std::uint32_t status,state,r;row>>edition>>status>>state>>r>>side>>mark>>result>>calls>>expected;
            a.put32(0xa0,r);a.put32(0x14,side);a.put32(0xb4,status);a.put32(0xb8,state);a.put32(0x63c,777);a.put32(0x508,4);a.put32(0x608,0);a.put8(0x504,1);a.put8(0x506,mark);b.view().put32(0x6ce8,mark);b.view().put32(0x8134,1);
            for(unsigned i=0;i<13;++i)b.view().put32(0x8138+4*i,i?UINT32_MAX:3);
            unsigned moved=0;BattleActionServices s;s.changeRow=[&](unsigned slot){check(slot==3,"Change actor identity");setBattlePlayerBasePosition(b.actor(slot),edition);++moved;};BattlePersistentState game;
            check(execBattleCharacterActions(b,game,5,s)==bool(result)&&moved==unsigned(calls)&&hash(b.view().bytes())==expected,"Whole native Change image/call order profile"+std::to_string(counts['C']));
        }else if(tag=='F'){int selected,key,value,before,after;row>>selected>>key;std::uint32_t n;for(unsigned off:{0xb8U,0xbcU,0xc0U,0x62fU,0x630U,0x631U,0x15cU}){row>>n;if(off<0x100)a.put32(off,n);else a.put8(off,n);}row>>value>>before>>after>>expected;
            check(battleScriptActorFlag(b,selected,key)==bool(before),"Native actor flag read");setBattleScriptActorFlag(b,selected,key,value);
            check(battleScriptActorFlag(b,selected,key)==bool(after)&&hash(a.bytes())==expected,"Native actor flag write/read aliases");
        }else if(tag=='P'){int selected;unsigned key;std::uint32_t value,n,before,after;row>>selected>>key>>value;for(unsigned j=0;j<44;++j){row>>n;a.put32(0x1b0+4*j,n);}row>>before>>after>>expected;
            check(std::uint32_t(*battleScriptActorParameter(b,selected,key))==before,"Native raw parameter read");setBattleScriptActorParameter(b,selected,key,std::int32_t(value));
            check(std::uint32_t(*battleScriptActorParameter(b,selected,key))==after&&hash(a.bytes())==expected,"Native raw parameter write must preserve neighbours");
        }else if(tag=='A'){unsigned sequence,reverse,outSequence,phase,flip,wait,next,pending,amount;row>>sequence>>reverse>>outSequence>>phase>>flip>>wait>>next>>pending>>amount;
            FieldEffects effects({},{});effects.objectPool.used={0};a.put64(0x648,1);a.put32(0x638,9);a.put8(0x504,1);BattlePlayerModel m;m.textures={14};m.clock.sequence=55;m.clock.phase=7.5;m.placement.flip=6;
            Bytes bytes;bytes.data={0,0x15,std::uint8_t(sequence),std::uint8_t(reverse),2,1,255};State s;s.selectedSlot=3;
            unsigned waits=0;s.actorAnimation=[&](int slot,unsigned seq,bool rev){if(seq==255)++waits;setBattleScriptAnimation(b,slot,seq,rev,m,effects,palette);};ScriptMachine vm(bytes,1,0,bytes.data.size());vm.step(s);const auto step=vm.step(s);
            check(m.clock.sequence==int(outSequence)&&bits(m.clock.phase)==phase&&m.placement.flip==flip&&waits==wait&&step.next==next&&s.pending==pending&&s.waitAmount==int(amount),"Native script animation/sentinel/facing packet");
        }else if(tag=='E'){unsigned mode,hit,kind,variant,priority,next,pending,flip,count;int entry;row>>mode>>hit>>kind>>entry>>variant>>priority>>next>>pending>>flip>>count;
            a.put32(0x14,1);a.put32(0x174,UINT32_MAX);a.put8(0x83c,kind%2);b.actor(5).put32(0xbc,0x10);b.view().put32(0x7e9c,2);b.view().put64(0x7ea0,battleActorHandle(3));b.view().put64(0x7ea8,battleActorHandle(5));
            std::vector<std::array<std::uint32_t,7>> calls,want(count);for(auto& call:want)for(auto& n:call)row>>n;unsigned effectFlip=0;BattlePersistentState game;
            State s;s.actorEffect=[&](unsigned mode,bool hitOnly,unsigned kind,int id,unsigned variant,unsigned priority){dispatchBattleScriptEffect(b,game,3,5,mode,hitOnly,kind,id,variant,priority,[&](unsigned bank,int id,int base,int target,unsigned variant,unsigned priority,int weapon,bool reverse){calls.push_back({bank,std::uint32_t(id),unsigned(base),unsigned(target),variant,priority,std::uint32_t(weapon)});if(reverse)effectFlip=1;return true;});};
            Bytes bytes;bytes.data={0,0x1b,std::uint8_t(mode),std::uint8_t(hit),std::uint8_t(kind),std::uint8_t(unsigned(entry)>>8),std::uint8_t(entry),std::uint8_t(variant),std::uint8_t(priority),0x1c,255};ScriptMachine vm(bytes,1,0,bytes.data.size());vm.step(s);const auto step=vm.step(s);
            check(calls==want&&effectFlip==flip&&step.next==next&&s.pending==pending,"Native effect packet/dispatch/priority/facing/wait");
        }else if(tag=='N'){unsigned party,mode,next,pending,count;row>>party>>mode>>next>>pending>>count;std::vector<unsigned> want(count);for(auto& slot:want)row>>slot;
            FieldEffects effects({},{});std::array<BattlePlayerModel,13> models;PaletteControllers palettes;
            for(unsigned slot=0;slot<13;++slot){auto actor=b.actor(slot);actor.put8(0,1);actor.put64(0x648,slot+1);actor.put32(0x138,16);for(unsigned off:{0x140U,0x144U,0x14cU})actor.put32(off,32);effects.objectPool.used.push_back(int(slot));models[slot].textures={int(slot)+14};palettes.loadImage(int(slot)+14,true,1);palettes.setEventFade(int(slot)+14,0xff0000ff,128,3,false);}
            b.view().put32(0x7e9c,2);b.view().put64(0x7ea0,battleActorHandle(3));b.view().put64(0x7ea8,battleActorHandle(5));
            State s;s.selectedSlot=3;s.paletteNormal=[&](int selected,unsigned mode){setBattleScriptPaletteNormal(b,selected,mode,party,models,effects,palettes);};Bytes bytes;bytes.data={0,0x17,std::uint8_t(mode),2,1,255};ScriptMachine vm(bytes,1,0,bytes.data.size());vm.step(s);const auto step=vm.step(s);
            for(unsigned slot=0;slot<13;++slot)check((palettes.controller(int(slot)+14).eventMode==0)==(std::find(want.begin(),want.end(),slot)!=want.end()),"Native palette normal group partition");
            check(step.next==next&&s.pending==pending,"Native palette normal packet advancement");
        }else if(tag=='H'){unsigned initial,action,state,variable;row>>initial>>action>>state>>variable;a.put32(0xb8,initial);State s;s.selectedSlot=3;s.rosterKnown=true;Actor actor{3,0,0,true,{},{}};actor.scriptStatus=std::array<std::uint32_t,10>{};actor.scriptStatus->at(1)=initial;s.actors.push_back(actor);
            s.actorFlagRead=[&](int slot,int key){return battleScriptActorFlag(b,slot,key);};s.actorFlagWrite=[&](int slot,int key,bool value){setBattleScriptActorFlag(b,slot,key,value);};
            Bytes bytes;bytes.data={0,7,1,0x10,0x13,std::uint8_t(action),9,2,1,0,8,0,0,1,0,0,15};for(unsigned n:{7U,9U}){const std::uint8_t calc[]{8,3,0,0,0,1,0,0,0,0,0,std::uint8_t(n),0};bytes.data.insert(bytes.data.end(),std::begin(calc),std::end(calc));}
            ScriptMachine vm(bytes,1,0,bytes.data.size());bool done=false;for(unsigned i=0;i<8&&!done;++i)done=vm.step(s).outcome==Outcome::finished;
            check(done&&a.u32(0xb8)==state&&unsigned(s.variables[1])==variable,"Consecutive native flag/IF_STATUS packets must share their actor state");
        }else if(tag=='S'){unsigned flag,count,outCount,power,state,effectCount,passes;row>>flag>>count>>outCount>>power>>state>>effectCount>>passes;
            a.put32(0x1fc,count);a.put32(0x200,999);a.put32(0xb8,flag*0x80000);State s;s.rosterKnown=true;s.selectedSlot=s.ownerSlot=3;s.scriptMode=4;
            s.actorParameterRead=[&](int slot,unsigned key){return battleScriptActorParameter(b,slot,key);};s.actorParameterWrite=[&](int slot,unsigned key,int value){setBattleScriptActorParameter(b,slot,key,value);};
            s.actorFlagRead=[&](int slot,int key){return battleScriptActorFlag(b,slot,key);};s.actorFlagWrite=[&](int slot,int key,bool value){setBattleScriptActorFlag(b,slot,key,value);};
            unsigned effects=0,ends=0,yields=1;s.actorAnimation=[](int,unsigned,bool){};s.paletteFade=[](int,unsigned,unsigned,unsigned,unsigned,bool){};s.paletteNormal=[](int,unsigned){};
            s.actorEffect=[&](unsigned mode,bool hit,unsigned kind,int id,unsigned variant,unsigned priority){check(mode==0&&!hit&&kind==3&&id==82&&variant==0&&priority==7,"Original Focus effect packet");++effects;};s.endAction=[&](unsigned op){check(op==255,"Focus END_ACTION");++ends;};
            ScriptMachine vm(script,144777,0,script.data.size());bool done=false;for(unsigned budget=0;!done&&budget<200;++budget){const auto step=vm.step(s);done=step.outcome==Outcome::finished;if(step.outcome==Outcome::yielded){++yields;s.pending=0;s.waitAmount=0;}}
            check(done&&ends==1&&effects==effectCount&&yields==passes&&a.u32(0x1fc)==outCount&&a.u32(0x200)==power&&a.u32(0xb8)==state,"Complete original Focus program must stack/reset/cap and return");
        }else if(tag=='B'){int mode;unsigned source,destination;row>>mode>>source>>destination;check(battleEffectBlendFactors(mode)==std::array<unsigned,2>{source,destination},"Original normal/additive GL blend factors");
        }else if(tag=='V'){int id,tick,strength,duration,reverse,delay,valid;std::uint32_t rgba;std::string controller,texture;row>>id>>tick>>rgba>>strength>>duration>>reverse>>delay>>valid>>controller>>texture;
            if(profile!=id){profile=id;palette.disposeImage(14);palette.loadImage(14,true,1);palette.setOriginal(14);if(!valid)palette.releaseTexture(14);palette.setEventFade(14,rgba,strength,duration,reverse,delay);}
            check(encode(palette.controller(14))==controller,"Native palette controller frame profile"+std::to_string(id)+" tick"+std::to_string(tick));
            check(encode(palette.texture(14).color)==texture,"Native palette texture frame profile"+std::to_string(id)+" tick"+std::to_string(tick));palette.exec();
        }else throw std::runtime_error("Unknown command profile");
    }
    thrownEffect();
    check(counts['C']==192&&counts['F']==312&&counts['P']==132&&counts['A']==32&&counts['E']==42&&counts['N']==36&&counts['H']==6&&counts['S']==8&&counts['B']==2&&counts['V']==800,"Missing original profiles");
    std::cout<<"192 Change whole images;312 actor flags;132 raw parameters;32 animation packets;42 effect packets;36 palette groups;6 flag/status sequences;8 complete Focus programs;2 GL blends;800 native palette states passed\n";
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
