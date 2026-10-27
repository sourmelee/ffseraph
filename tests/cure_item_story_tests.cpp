#include "battle_cure_item_live_helpers.h"
#include "battle_ailments.h"
namespace {
unsigned victory(Session& session){auto& s=*session.s;bool results=false,nachtAttack=false;session.save("cure-item-victory-before-134");
    for(unsigned i=0;i<4000;++i){unsigned key=0;if(i%2==0){const auto owner=menuActor(s);const auto v=s.battle.view();
        if(v.u8(0x7c4c)&&v.i32(0x7c54)==9){check(bool(owner),"Native self-target owner");key=targetKey(s,int(*owner));}
        else if(v.u8(0x7c4c)){int target=5;while(target<13&&(!s.battle.actor(target).u8(0)||(s.battle.actor(target).u32(0xb4)&0xc0U)))++target;check(target<13,"Actual enemy target");key=targetKey(s,target);}
        else if(owner)key=commandKey(s,*owner==0&&!nachtAttack?3:1);else key=confirm;}
        session.tick(key);const auto n=s.battle.actor(1);for(int d=0;d<=n.i32(0x608);++d)nachtAttack|=n.i32(0x508+32*unsigned(d))==1;
        results|=s.battleGame.current==4&&s.battle.view().u8(0x38);
        if(s.battleGame.current!=4){check(nachtAttack&&results&&s.battleEnd.completed,"Revived Nacht completes actual physical attack, victory/results and field return");session.save("cure-item-field-return-134");return s.frame;}}
    throw std::runtime_error("Revival victory route timed out");
}
void clear(const Session& s,unsigned mask){check(!(s.s->battle.actor(1).u32(0xb4)&mask),"Actual cured status bits");}
std::vector<ItemCast> isolatedAdapters(const StoryCheckpoint& prefix,const std::filesystem::path& root,const std::filesystem::path& out){std::vector<ItemCast> cases;
    for(unsigned kind=0;kind<3;++kind){Session session(prefix,root,out);session.recordSnapshots=false;auto& s=*session.s;auto a=s.battle.actor(1);const unsigned add=kind==0?4:kind==2?0x180f:0;
        if(add){a.put32(0xe4,add);a.put32(0xbc,a.u32(0xbc)|0x400U);s.battle.view().put8(0x7db4,1);session.tick();check(a.u32(0xb4)&(kind==0?4U:0x180eU),"Isolated pending request used actual existing AddStatus/Reflection services");}
        // Explicit isolated Curse precondition. Original AddStatus's Curse
        // branch is an OR; no player-selected Curse/addition ownership claim.
        if(kind)a.put32(0xb4,a.u32(0xb4)|0x4000U);
        const unsigned mask=kind==0?4:kind==1?0x4000:0x580f;const int item=kind==0?431:kind==1?433:434;
        cases.push_back(useItem(session,item,1,"cure-item-isolated-"+std::to_string(kind)+"-134"));clear(session,mask);check((cases.back().removed[1]&mask)!=0,"Actual reflection intersects and removes requested adapter status");
        if(kind==2)check(!a.i32(0x1c4)&&!a.i32(0x22c)&&!a.i32(0x230)&&!a.i32(0x234),"Remedy clears native incapacitation timer work");
        check(session.saved.empty(),"Isolated adapter emits no replayable-looking checkpoints");}
    std::ofstream report(out/"cure-item-isolated-adapters-134.json");report<<"{\"scope\":\"Explicit isolated Blind/Curse/mixed preconditions. Existing Blind/incapacitation/poison additions go through actual pending reflection. Curse bit is deliberately seeded. Actual item UI, consumption, effects and cure services run. No player-selected Curse/Blind infliction or saved-input replay claim.\",\"cases\":[";for(unsigned i=0;i<cases.size();++i){if(i)report<<',';itemReport(report,cases[i]);}report<<"]}\n";return cases;
}
}
int main(int argc,char** argv){try{std::cout<<std::unitbuf;check(argc==4||argc==5,"Expected assets/reports/output and optional --smoke");const bool smoke=argc==5;check(!smoke||std::string(argv[4])=="--smoke","Unknown option");const std::filesystem::path root=argv[1],reports=argv[2],out=argv[3];std::filesystem::create_directories(out);
    const auto stopped=readStoryCheckpoint(reports/"cure-item-original-stop-134.ffs"),before=readStoryCheckpoint(reports/"cure-item-original-before-134.ffs");check(stopped.runtime=="0.1.133"&&stopped.state==12769923082844876065ULL&&before.state==6154120735561392782ULL,"Independent original133 Echo Grass capture");
    Session session(stopped,root,out);check(session.source.boundary.empty()&&storyStateFingerprint(*session.s)==before.state,"Complete old failure verified before original prefix rebuild");auto bad=stopped;bad.state^=1;bool rejected=false;try{Session invalid(bad,root,out);}catch(const std::exception&){rejected=true;}check(rejected,"Altered old cure stop rejects");
    std::vector<ItemCast> items;std::vector<Cast> spells;items.push_back(useItem(session,430,1,"cure-item-echo-134",true));clear(session,8);check(items.back().removed[1]&8U,"Echo Grass actually removes real Silence");
    spells.push_back(cast(session,5,1,"cure-item-remedy-silence-spell-134"));items.push_back(useItem(session,434,1,"cure-item-remedy-silence-134"));clear(session,8);check(items.back().removed[1]&8U,"Remedy actually removes real Silence");
    spells.push_back(cast(session,28,1,"cure-item-poison-spell-134"));items.push_back(useItem(session,432,1,"cure-item-antidote-134"));clear(session,3);check(items.back().removed[1]&3U,"Antidote actually removes real Poison");
    bool sleepCured=false;for(unsigned attempt=0;attempt<4;++attempt){spells.push_back(cast(session,29,1,"cure-item-sleep-spell-"+std::to_string(attempt)+"-134"));items.push_back(useItem(session,434,1,"cure-item-remedy-sleep-"+std::to_string(attempt)+"-134"));clear(session,0x800);if(items.back().removed[1]&0x800U){sleepCured=true;break;}}
    check(sleepCured,"Remedy actually removes real Sleep after retaining any enemy physical wake attempts");
    items.push_back(useItem(session,431,1,"cure-item-eye-drops-empty-134"));items.push_back(useItem(session,433,1,"cure-item-candle-empty-134"));items.push_back(useItem(session,432,1,"cure-item-antidote-empty-134"));check(!items.back().removed[1],"Healthy target cure retains original zero-effect consumption");
    const unsigned field=victory(session);if(!smoke)session.verify();const auto adapters=isolatedAdapters(readStoryCheckpoint(reports/"hp-magic-survey-before-actions-124.ffs"),root,out);
    std::ofstream report(out/(smoke?"cure-item-smoke-134.json":"cure-item-live-134.json"));report<<std::boolalpha<<"{\"runtime\":\""<<checkpointRuntime<<"\",\"smoke_only\":"<<smoke<<",\"original_partial_verified\":true,\"tampered_old_state_rejected\":true,\"full_checkpoint_replays\":"<<(smoke?0:session.saved.size())<<",\"field_return_frame\":"<<field<<",\"isolated_adapter_cases\":"<<adapters.size()<<",\"items\":[";for(unsigned i=0;i<items.size();++i){if(i)report<<',';itemReport(report,items[i]);}report<<"],\"spells\":[";for(unsigned i=0;i<spells.size();++i){if(i)report<<',';reportCast(report,spells[i]);}report<<"]}\n";
    std::cout<<"CURE items="<<items.size()<<" spells="<<spells.size()<<" field="<<field<<" full_replays="<<(smoke?0:session.saved.size())<<" isolated="<<adapters.size()<<'\n';return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
