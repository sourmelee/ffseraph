#include "battle_script_runtime.h"
#include "battle_message.h"
#include "battle_spells.h"
#include "battle_render.h"
#include "story_save.h"
#include <algorithm>
#include <iostream>
#include <vector>

// 0.1.207 / 0.1.208 contracts: BSC opcode 0x50 MOVE, the audited shared action script list, the widened
// ATK_CAST payload guard and the predicates that keep archived stops replayable.
using namespace seraph;
namespace {
void check(bool ok,const std::string& why){if(!ok)throw std::runtime_error(why);}
template<class F> std::string stopped(F f){try{f();}catch(const Unsupported& e){return e.what();}return {};}

void verifyTempleGuard(const std::filesystem::path& assets,const std::filesystem::path& checkpoint){
    const auto configure=[](FieldStoryRuntime& r){r.setFieldTextLayout([](const auto& text){return int(text.size())*10;});};
    StorySuspendReplay replay(storySuspendFromNativeSave(readNativeSave(checkpoint)),assets,configure,storyReplayDataFingerprint(assets),10);
    while(!replay.step()){}
    const auto r=replay.take();
    check(r->frame==911484&&r->mapId==1004&&storyStateFingerprint(*r)==5630011332369963949ULL,
        "The captured native prefix must restore at the original Temptation stop");
    const auto& script=r->battleScene.script.bytes;
    const auto bank=script.le32(8),first=bank+script.be32(bank+437*4)+8,last=bank+script.be32(bank+438*4);
    const int mp=r->battle.actor(5).i32(0x38);
    std::array<unsigned,256> count{};
    unsigned queued=0,confused=0;
    bool rendered=false;
    std::size_t cursor=r->battleScriptRuntime.trace.size();
    for(unsigned n=0;n<3000;++n) {
        StoryInput input;input.confirm=n%30==29;input.keys=input.confirm?0x100000U:0;
        check(!applyStoryInput(*r,input).service,"Temple guard reached an unowned service");
        const auto& trace=r->battleScriptRuntime.trace;
        if(trace.size()<cursor)cursor=0;
        const bool alreadyEnded=count[0xff]!=0;
        for(;cursor<trace.size();++cursor) {
            const auto& instruction=trace[cursor];
            if(instruction.completed&&instruction.pc>=first&&instruction.pc<last)++count[instruction.opcode];
        }
        if(count[0x18]&&!alreadyEnded) for(unsigned k=0;k<5;++k) {
            const auto actor=r->battle.actor(k);
            if(actor.u32(0xe0)&0x400U)queued|=1U<<k;
            if(actor.u32(0xb4)&0x400U)confused|=1U<<k;
            check(!actor.i32(0xc8),"Temptation must never queue HP damage");
        }
        if(count[0x1b]&&!rendered) {
            const auto state=storyStateFingerprint(*r);
            const auto image=renderBattleStory(*r,prepareBattleRenderAssets(*r),BattleRenderMode::setupInspection);
            check(!image.pixels.rgba.empty()&&storyStateFingerprint(*r)==state,"Render the retail status action without changing battle state");
            rendered=true;
        }
        if(count[0xff]&&!alreadyEnded) {
            check(r->frame==911592&&r->randomDraws==210060&&r->battle.actor(5).i32(0x38)==mp,
                "The complete cast preserves MP and consumes six RNG values");
            check(count[0x6e]==1&&count[0x1b]==4&&count[0x1a]==2&&count[0xf5]==1&&count[0xf6]==1&&
                queued==2&&confused==2&&rendered,"Four targets receive effects, one receives Confuse, and apply and fade waits finish");
        }
        if(r->battleGame.current==3&&r->canOpenFieldMenu()) {
            check(count[0xff]==1&&r->battle.view().i32(0x7dc4)==147&&(r->battle.view().u32(0x7dec)&0x100U)&&
                r->frame==912508&&storyStateFingerprint(*r)==10551736845270139485ULL,
                "The second Temple guard ends in a victory and restores control on Map 1004");
            return;
        }
    }
    throw std::runtime_error("Temple guard did not finish in the recorded window");
}
void verifyCurseBreath(const std::filesystem::path& assets,const std::filesystem::path& checkpoint){
    const auto configure=[](FieldStoryRuntime& r){r.setFieldTextLayout([](const auto& text){return int(text.size())*10;});};
    StorySuspendReplay replay(storySuspendFromNativeSave(readNativeSave(checkpoint)),assets,configure,storyReplayDataFingerprint(assets),10);
    while(!replay.step()){}
    const auto r=replay.take();
    check(r->frame==991609&&r->mapId==403&&storyStateFingerprint(*r)==8491896722830097973ULL,
        "Curse Breath must start at the preserved retail stop");
    auto cursor=r->battleScriptRuntime.trace.size();
    unsigned casts=0;
    bool rendered=false;
    for(unsigned n=0;n<120;++n){
        check(!applyStoryInput(*r,{}).service,"Curse Breath returned an unowned service");
        const auto& trace=r->battleScriptRuntime.trace;
        if(trace.size()<cursor)cursor=0;
        for(;cursor<trace.size();++cursor){
            const auto& step=trace[cursor];
            if(!step.completed||step.pc<134463||step.pc>134687)continue;
            if(step.opcode==0x6e)++casts;
            if(step.opcode==0x1b&&!rendered){
                const auto state=storyStateFingerprint(*r);
                const auto image=renderBattleStory(*r,prepareBattleRenderAssets(*r),BattleRenderMode::setupInspection);
                check(!image.pixels.rgba.empty()&&storyStateFingerprint(*r)==state,"Curse Breath effect must render without touching the battle");
                rendered=true;
            }
            if(step.opcode==0xff){
                check(casts==3&&rendered&&r->frame==991708&&r->randomDraws==230226&&
                    r->battle.actor(5).i32(0x38)==750&&storyStateFingerprint(*r)==18117075549673662734ULL,
                    "Curse Breath must finish both payloads, damage application and fade");
                const std::array<int,4> hp{303,1991,487,2010};
                for(unsigned slot=0;slot<hp.size();++slot){
                    const auto a=r->battle.actor(slot);
                    check(a.i32(0x30)==hp[slot]&&bool(a.u32(0xb4)&0x4000U)==(slot==1||slot==3),
                        "Curse Breath damage or Curse recipients differ");
                }
                return;
            }
        }
    }
    throw std::runtime_error("Curse Breath did not finish in the recorded window");
}
void verifyFireSlash(const std::filesystem::path& assets,const std::filesystem::path& checkpoint){
    StorySuspendReplay replay(storySuspendFromNativeSave(readNativeSave(checkpoint)),assets,
        configureStoryFixedWidth10,storyReplayDataFingerprint(assets),storyFixedWidth10Layout);
    while(!replay.step()){}
    const auto runtime=replay.take();auto& r=*runtime;
    check(r.frame==1114446&&r.mapId==813&&r.randomDraws==257517&&
        storyStateFingerprint(r)==14370067208832140882ULL,"Restore the original Fire Slash stop prefix");
    const auto mp=r.battle.actor(5).i32(0x38);
    const auto hp=r.battle.actor(0).i32(0x30);
    auto cursor=r.battleScriptRuntime.trace.size();
    unsigned casts=0;bool rendered=false;
    for(unsigned tick=0;tick<110;++tick){
        check(!applyStoryInput(r,{}).service,"Fire Slash returned an unowned field service");
        const auto& trace=r.battleScriptRuntime.trace;
        for(;cursor<trace.size();++cursor){
            const auto& ins=trace[cursor];
            if(!ins.completed||ins.pc<134696||ins.pc>134839)continue;
            if(ins.opcode==0x6e)++casts;
            if(ins.opcode==0x1b&&!rendered){
                const auto before=storyStateFingerprint(r);
                const auto image=renderBattleStory(r,prepareBattleRenderAssets(r),BattleRenderMode::setupInspection);
                check(!image.pixels.rgba.empty()&&storyStateFingerprint(r)==before,"Fire Slash must render without mutating the battle");
                rendered=true;
            }
            if(ins.opcode==0xff){
                check(casts==2&&rendered&&r.frame==1114535&&r.randomDraws==257521&&
                    r.battle.actor(5).i32(0x38)==mp&&hp==4454&&r.battle.actor(0).i32(0x30)==3877&&
                    storyStateFingerprint(r)==6752095208436407119ULL,"Fire Slash completes physical damage and its Fire payload in order");
                return;
            }
        }
    }
    throw std::runtime_error("Fire Slash did not finish in the recorded window");
}
}
int main(int argc,char** argv){try{
    if(argc==3){verifyTempleGuard(argv[1],argv[2]);std::cout<<"Temptation completed with its original status and guard victory\n";return 0;}
    if(argc==4&&std::string(argv[3])=="--curse-breath"){
        verifyCurseBreath(argv[1],argv[2]);std::cout<<"Curse Breath completed with its original damage and status\n";return 0;
    }
    if(argc==4&&std::string(argv[3])=="--fire-slash"){
        verifyFireSlash(argv[1],argv[2]);std::cout<<"Fire Slash completed both attacks, paid no MP and rendered\n";return 0;
    }
    check(argc==1,"Expected no arguments, or assets and a preserved battle checkpoint");
    // Retail bytes of the enemy script that stopped at pc 6022 (formation 152, Map 1009).
    const Bytes retail{{0x50,0,0,3,0,0,2,0xff}};
    {
        State s;s.selectedSlot=5;std::vector<int> got;
        s.scriptMove=[&](int k,unsigned mode,int x,int y,unsigned frames){got={k,int(mode),x,y,int(frames)};};
        ScriptMachine vm(retail,0,0,retail.data.size());const auto step=vm.step(s);
        check(step.next==7&&step.opcode==0x50,"MOVE is seven bytes");
        check(got==std::vector<int>{5,0,3,0,2},"MOVE passes mode, signed x/y and frames for the selected actor");
    }
    {
        const Bytes negative{{0x50,3,0xff,0xfe,0x80,0x00,9,0xff}};State s;s.selectedSlot=0;std::vector<int> got;
        s.scriptMove=[&](int k,unsigned mode,int x,int y,unsigned frames){got={k,int(mode),x,y,int(frames)};};
        ScriptMachine vm(negative,0,0,negative.data.size());vm.step(s);
        check(got==std::vector<int>{0,3,-2,-32768,9},"MOVE coordinates are big-endian s16");
    }
    for(const auto& [slot,mode]:{std::pair<int,int>{13,1},{-1,1},{2,4}}){
        const Bytes ignored{{0x50,std::uint8_t(mode),0,1,0,1,1,0xff}};State s;s.selectedSlot=slot;bool called=false;
        s.scriptMove=[&](int,unsigned,int,int,unsigned){called=true;};
        ScriptMachine vm(ignored,0,0,ignored.data.size());
        check(vm.step(s).next==7&&!called,"MOVE ignores an invalid selection or mode but still advances");
    }
    {
        State s;s.selectedSlot=5;ScriptMachine vm(retail,0,0,retail.data.size());
        check(stopped([&]{vm.step(s);})=="Opcode 80 has not been reconstructed","MOVE keeps its archived stop without a service");
    }

    {
        const Bytes script{{0x0f,0xff,0x9c,0x11,0x10,0xff}};
        State s;BattleState b;std::vector<std::string> lines;
        s.bottomMessage=[&](int id){
            check(id==-100,"Bottom message decodes a signed big-endian ID");
            startBattleBottomMessage(b,lines,"one\ntwo\nthree\nfour\nfive");
        };
        s.closeBottomMessage=[&]{endBattleBottomMessage(b,lines);};s.bottomMessageWait=true;
        ScriptMachine vm(script,0,0,script.data.size());
        check(vm.step(s).next==3&&b.view().u8(0x7d78)&&lines.size()==5,"Bottom message opens with five owned lines");
        check(vm.step(s).outcome==Outcome::yielded&&s.pending==0x200U,"Dialogue yields until acknowledged");
        for(int i=0;i<9;++i)execBattleBottomMessage(b,true);
        check(b.view().i32(0x7d8c)==0&&!battleBottomMessageArrow(b),"Input waits for the original ten-frame delay");
        execBattleBottomMessage(b,true);
        check(b.view().i32(0x7d8c)==4&&!b.view().u8(0x7d79)&&battleBottomMessageArrow(b).has_value(),"Next page shows the fifth line");
        execBattleBottomMessage(b,true);
        check(b.view().u8(0x7d79)&&!battleBottomMessageArrow(b),"Final page releases the script wait");
        s.pending=0;
        check(vm.step(s).next==5&&lines.empty()&&b.view().u16(0x7d78)==0x100&&!b.view().u64(0x7d80),"Close releases line ownership");
    }
    {   // Opcode 0x11 BOTTOM_MSG_WAIT (the Watchbeast script, pc 6076): one byte, wait bit 0x200, yield.
        const Bytes wait{{0x11,0xff}};State s;s.bottomMessageWait=true;ScriptMachine vm(wait,0,0,wait.data.size());const auto step=vm.step(s);
        check(step.next==1&&step.outcome==Outcome::yielded&&s.pending==0x200U,"BOTTOM_MSG_WAIT sets wait bit 0x200 and yields");
        State archived;ScriptMachine vm2(wait,0,0,wait.data.size());
        check(stopped([&]{vm2.step(archived);})=="Opcode 17 has not been reconstructed","BOTTOM_MSG_WAIT keeps its archived stop without its owner");
        const std::string stop="BattleScene retained Native BattleScriptExec retained pc=6076 opcode=17 owner=5 selected=5: Opcode 17 has not been reconstructed: formation 152 from Map 1009";
        check(battleScriptBottomWaitLegacyBoundary(stop)&&!battleScriptMoveLegacyBoundary(stop),"Archived BOTTOM_MSG_WAIT stop");
    }
    {   // Opcode 0x37 STATUS_BITS (BattleScriptExec c:74964): field, big-endian mask, mode; seven bytes, no yield.
        const Bytes code{{0x37,7,0,0,0,1,1, 0x37,0,0,0,0x20,0,0, 0x37,3,0,0,0,8,2, 0x37,12,0xff,0xff,0xff,0xff,0, 0xff}};
        State s;s.statusBits=true;s.rosterKnown=true;s.selectedSlot=5;Actor a{};a.slot=5;a.scriptStatus=std::array<std::uint32_t,10>{};
        a.scriptStatus->at(7)=0x3;a.scriptStatus->at(0)=0x80;a.scriptStatus->at(3)=0x10;s.actors.push_back(a);
        ScriptMachine vm(code,0,0,code.data.size());
        auto step=vm.step(s);check(step.next==7&&step.outcome==Outcome::running&&s.actors[0].scriptStatus->at(7)==0x2,"Mode 1 clears the mask in hits taken (+0x1a4)");
        step=vm.step(s);check(step.next==14&&s.actors[0].scriptStatus->at(0)==0x2080U,"Mode 0 sets a big-endian mask in the status word (+0xb4)");
        step=vm.step(s);check(step.next==21&&s.actors[0].scriptStatus->at(3)==0x10,"Another mode writes the word back unchanged");
        step=vm.step(s);check(step.next==28,"A field above 9 writes nothing");
        State none;none.statusBits=true;none.selectedSlot=13;ScriptMachine vm2(code,0,0,code.data.size());
        check(vm2.step(none).next==7,"No selected actor: nothing written, no stop");
        State archived;ScriptMachine vm3(code,0,0,code.data.size());
        check(stopped([&]{vm3.step(archived);})=="Opcode 55 has not been reconstructed","STATUS_BITS keeps its archived stop without its owner");
        const std::string stop="BattleScene retained Native BattleScriptExec retained pc=3203 opcode=55 owner=5 selected=5: Opcode 55 has not been reconstructed: formation 7 from Map 1";
        check(battleScriptStatusBitsLegacyBoundary(stop)&&!battleScriptBottomWaitLegacyBoundary(stop),"Archived STATUS_BITS stop");
    }
    {   // BSC write of actor parameter 50, the row (BSC_SetParamValue case 0x32, c:102938).
        BattleState b;auto a=b.actor(2);a.put32(4,2);a.put32(0x14,0);a.put32(0x63c,7);
        setBattleScriptActorParameter(b,2,50,1);check(a.u32(0xa0)==1&&a.u32(0x63c)==412+24,"Row write: back row and its base x");
        setBattleScriptActorParameter(b,2,50,2);check(a.u32(0xa0)==0&&a.u32(0x63c)==400+24,"Row write keeps bit 0 only");
        setBattleScriptActorParameter(b,2,50,1);setBattleScriptActorParameter(b,2,50,-1);check(a.u32(0xa0)==0,"A negative row is 0");
        auto e=b.actor(6);e.put32(0x14,1);e.put32(0x63c,123);setBattleScriptActorParameter(b,6,50,1);
        check(e.u32(0xa0)==1&&e.u32(0x63c)==123,"An enemy row write leaves its base x");
        check(stopped([&]{setBattleScriptActorParameter(b,2,50,1,false);})=="Native BSC actor parameter write 50 requires its original handler","Row write keeps its archived stop");
        check(battleScriptScalarLegacyBoundary("BattleScene retained Native BattleScriptExec retained pc=1 opcode=8 owner=1 selected=1: Native BSC actor parameter write 50 requires its original handler: formation 3 from Map 1"),"Archived row write stop");
    }
    check(std::is_sorted(sharedBattleActionScripts.begin(),sharedBattleActionScripts.end())&&
        std::adjacent_find(sharedBattleActionScripts.begin(),sharedBattleActionScripts.end())==sharedBattleActionScripts.end(),
        "Shared action scripts are listed once, in order");
    const auto admitted=[](unsigned id){return std::binary_search(sharedBattleActionScripts.begin(),sharedBattleActionScripts.end(),id);};
    for(unsigned id:{48U,92U,95U,111U,145U})check(admitted(id),"0.1.204 shared scripts stay admitted");
    // Audited out: a follow-up owner is still missing on a reachable path (instant-death
    // action, a row change, an animation asset or a walk home that takes far too long;
    // reports/player-abilities-milestone-209.md).
    // Moogle Dance (186) runs with the destination anchors, the default since 0.1.220 (BattleSpellServices::destinationAnchors).
    check(admitted(186),"Moogle Dance stays listed for 0.1.217 journals");
    check(admitted(169)&&admitted(176),"Battle Orders (169) and Misty Charge (176) are admitted once the row write is owned");
    check(admitted(62),"Argy (62) is admitted once empty and loop-less animation records read as the original does");
    check(admitted(185),"Iai is admitted once EneActionZanntetuDead (action 27) is owned");
    // 0.1.214: STATUS_BITS and the bank-5 back-attack bit are owned.
    check(admitted(100)&&admitted(196),"Final Thrust (100) and Midareyuki (196) are admitted");
    check(admitted(57),"Unicorn (57) is admitted once its status-removal payload matches the original");
    // 0.1.209: PlayStanEfc is owned, so Aim: Legs (script 147, payload 390) is admitted.
    check(admitted(147),"Aim: Legs is admitted once the stun word effect is owned");
    check(admitted(323),"Bomb's Self-Destruct runs its retail action script");
    // 0.1.315: enemy spells whose effect is their own action script (record +0x36 == id), admitted
    // after the enemy-spell lab completed each cast (CTest enemy_spell_lab; reports/enemy-spell-admission-315.md).
    for(unsigned id:{280U,281U,284U,285U,286U,287U,289U,290U,292U,293U,294U,295U,397U,411U,447U,450U,451U,453U,454U,455U,457U,458U,461U,462U,463U,
        464U,466U,471U,472U,475U,476U,479U,480U,488U,491U,495U,497U,500U,501U,504U,505U,506U,507U,509U,510U})
        check(admitted(id),"0.1.315 enemy action script "+std::to_string(id)+" is admitted");
    // Kept out: each reaches a further missing owner (payload, opcode 104, actor parameter 5, backdrop fade).
    for(unsigned id:{328U,445U,489U,502U,503U})check(!admitted(id),"Enemy action script "+std::to_string(id)+" stays gated");
    check(admitted(437),"The Underwater Temple guard's Temptation runs through the shared action runner");
    check(admitted(438),"Hecatoncheir's Curse Breath runs through the shared action runner");

    const std::string where=": formation 3 from Map 1";
    const std::string script="BattleScene retained Native BattleScriptExec retained pc=6022 opcode=";
    check(battleScriptMoveLegacyBoundary(script+"80 owner=5 selected=5: Opcode 80 has not been reconstructed"+where),"Archived MOVE stop");
    check(battleScriptMoveLegacyBoundary(script+"230 owner=0 selected=0: Opcode 230 has not been reconstructed"+where),"Archived ACTOR_ORDER stop");
    check(!battleScriptMoveLegacyBoundary(script+"250 owner=0 selected=0: Opcode 250 has not been reconstructed"+where),"EVENT_START is not part of the move boundary");
    check(battleScriptCastLegacyBoundary(script+"110 owner=0 selected=0: Script ATTACK magic requires its native damage payload owner"+where),"Archived ATK_CAST payload stop");
    check(!battleScriptCastLegacyBoundary(script+"110 owner=0 selected=0: Battle script ATTACK sub-operation requires its native owner"+where),"Other ATTACK stops keep their own boundary");

    {
        // A payload outside every family and outside the plain payload shape (here: a drain) stops
        // before anything is resolved, in both modes.
        BattleState b;BattlePersistentState game;auto record=game.magic[300].view();record.put16(0x22,1);record.put16(0x24,1);record.put16(0x42,2);auto a=b.actor(0);a.put32(0x46c,7);
        const auto before=b.view().bytes().data;
        const std::string reason="Script ATTACK magic requires its native damage payload owner";
        check(stopped([&]{applyBattleScriptMagicAttack(b,game,0,300,100);})==reason,"Archived payload guard");
        check(stopped([&]{applyBattleScriptMagicAttack(b,game,0,300,100,true);})==reason,"Unowned payload stays guarded");
        check(b.view().bytes().data==before,"A guarded payload leaves the battle image untouched");
    }
    std::cout<<"shared action admission, MOVE and ATK_CAST guard contracts matched\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
