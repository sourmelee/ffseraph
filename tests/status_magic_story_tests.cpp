#include "battle_magic_live_helpers.h"
#include "battle_hud.h"
namespace {
struct StatusCast {Cast cast;std::array<int,13> factors{},timers{};unsigned expiredFrame=0;bool hud=false;};
std::pair<unsigned,unsigned> fields(int spell){if(spell==4||spell==18)return {0x138,0x1b4};if(spell==8)return {0x144,0x1bc};return {0x14c,0x1c0};}
bool statusPalette(const Session& session,unsigned slot){for(int texture:session.s->battleModels[slot].textures)if(session.s->resources.palette.controllers.controller(texture).statusRotate)return true;return false;}
bool hasIcon(Session& session,const BattleAnimation& animation,int icon){const auto draws=battlePartyHud(session.s->battle,5,animation,false,[](int){return std::string{};},[](int){return std::string{};},1);
    return std::any_of(draws.begin(),draws.end(),[&](const auto& d){return d.kind==BattleHudKind::icon&&d.value==icon;});}
StatusCast run(Session& session,const BattleAnimation& animation,int spell,int target,const std::string& stem,bool resume=false){
    StatusCast result;result.cast=cast(session,spell,target,stem,resume);const auto [factor,timer]=fields(spell);
    for(unsigned slot=0;slot<13;++slot){result.factors[slot]=session.s->battle.actor(slot).i32(factor);result.timers[slot]=session.s->battle.actor(slot).i32(timer);}
    const auto testTarget=[&](unsigned slot){check(result.factors[slot]==(spell==4?8:24)&&result.timers[slot]>0,"Real target receives native factor and positive duration");check(statusPalette(session,slot),"Native persistent factor color after action return");};
    testTarget(unsigned(target<0?0:target));if(target==-2)testTarget(1);
    result.hud=hasIcon(session,animation,spell==4?0x78:spell==18?0x76:spell==8?0x72:0x74);check(result.hud,"Existing bottom-screen HUD displays real timed-status icon");
    return result;
}
void expire(Session& session,StatusCast& result,const std::string& stem){const auto [factor,timer]=fields(result.cast.spell);auto& s=*session.s;
    bool expired=false;for(unsigned i=0;i<10000;++i){unsigned key=0;if(i%2==0&&menuActor(s))key=commandKey(s,3);session.tick(key);
        expired=true;for(unsigned slot=0;slot<2;++slot)expired&=s.battle.actor(slot).i32(factor)==(factor==0x138?16:32);
        if(expired)break;check(s.battleGame.current==4,"Expiry route remains in the original encounter");}
    check(expired,"Timed factor expires under actual scheduler ticks and UI Defend commands");
    // Expiry during another action refreshes the status palette at its native
    // return. Continue the scheduler until both real idle models are restored.
    for(unsigned i=0;i<2000&&(statusPalette(session,0)||statusPalette(session,1));++i){unsigned key=0;if(i%2==0&&menuActor(s))key=commandKey(s,3);session.tick(key);}
    check(!statusPalette(session,0)&&!statusPalette(session,1),"Expiry restores original party palettes");
    result.expiredFrame=s.frame;session.save(stem+"-expired");
    std::cout<<"EXPIRE "<<result.cast.spell<<" frame="<<s.frame<<" timers="<<s.battle.actor(0).i32(timer)<<','<<s.battle.actor(1).i32(timer)<<'\n';
}
void verify(Session& session,unsigned& count){bool paletteChecked=false;
    for(const auto& name:session.saved){const auto c=readStoryCheckpoint(session.out/(name+".ffs"));StoryReplay replay(c,c.assets,c.layout,session.root,[&](auto& r){configure(r,session.root);});while(!replay.step()){}auto restored=replay.take();
        ++count;check(storyStateFingerprint(*restored)==c.state,"Complete status spell checkpoint replay");
        for(int texture=0;texture<512;++texture)if(restored->resources.palette.controllers.controller(texture).statusRotate){
            const auto old=storyStateFingerprint(*restored);restored->resources.palette.controllers.exec();check(storyStateFingerprint(*restored)!=old,"Active status palette animation enters complete fingerprint");paletteChecked=true;break;}
    }
    check(paletteChecked,"Replayed active status palette fingerprint observed");
}
}
int main(int argc,char** argv){try{
    std::cout<<std::unitbuf;check(argc==4,"Expected retail assets, archived reports and isolated output");const std::filesystem::path root=argv[1],reports=argv[2],out=argv[3];std::filesystem::create_directories(out);
    const auto stopped=readStoryCheckpoint(reports/"status-magic-original-stop-126.ffs"),before=readStoryCheckpoint(reports/"status-magic-original-before-126.ffs");
    check(stopped.runtime=="0.1.125"&&stopped.state==4217844766003886434ULL&&before.state==12668254840299753117ULL,"Independent baseline125 Protect captures");
    Session protect(stopped,root,out);check(protect.source.boundary.empty()&&storyStateFingerprint(*protect.s)==before.state,"Complete old Protect failure verified before exact prefix rebuild");
    auto wrong=stopped;wrong.state^=1;bool rejected=false;try{Session invalid(wrong,root,out);}catch(const std::exception&){rejected=true;}check(rejected,"Altered old partial state rejected");
    const auto hud=prepareBattleHudAssets(root);std::vector<StatusCast> results;unsigned replays=0;
    results.push_back(run(protect,hud.animation,8,0,"status-magic-protect-126",true));expire(protect,results.back(),"status-magic-protect-126");verify(protect,replays);
    const auto prefix=readStoryCheckpoint(reports/"hp-magic-survey-before-actions-124.ffs");
    for(int spell:{15,18,4}){Session single(prefix,root,out);const auto stem="status-magic-spell-"+std::to_string(spell)+"-126";
        results.push_back(run(single,hud.animation,spell,spell==15?-2:0,stem));expire(single,results.back(),stem);verify(single,replays);}
    Session opposing(prefix,root,out);results.push_back(run(opposing,hud.animation,4,0,"status-magic-opposing-slow-126"));
    const int oldTimer=opposing.s->battle.actor(0).i32(0x1b4);results.push_back(run(opposing,hud.animation,18,0,"status-magic-opposing-haste-126"));
    check(opposing.s->battle.actor(0).i32(0x138)==24&&opposing.s->battle.actor(0).i32(0x1b4)>oldTimer,"UI Haste replaces Slow with original fresh duration");
    expire(opposing,results.back(),"status-magic-opposing-haste-126");verify(opposing,replays);
    std::ofstream report(out/"status-magic-live-126.json");check(bool(report),"Live status evidence report");report<<std::boolalpha<<"{\"runtime\":\""<<checkpointRuntime<<"\",\"seed\":"<<prefix.seed<<",\"layout\":"<<prefix.layout<<",\"original_partial_verified\":true,\"tampered_old_state_rejected\":true,\"full_checkpoint_replays\":"<<replays<<",\"casts\":[";
    for(unsigned i=0;i<results.size();++i){if(i)report<<',';const auto& r=results[i];report<<"{\"cast\":";reportCast(report,r.cast);report<<",\"expiry_frame\":"<<r.expiredFrame<<",\"hud_icon\":"<<r.hud<<",\"targets\":[";
        for(unsigned slot=0;slot<13;++slot){if(slot)report<<',';report<<"{\"slot\":"<<slot<<",\"factor_at_return\":"<<r.factors[slot]<<",\"timer_at_return\":"<<r.timers[slot]<<'}';}report<<"]}";}report<<"]}\n";check(bool(report),"Write complete status evidence");return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
