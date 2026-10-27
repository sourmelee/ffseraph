#include "battle_consumable_magic_live_helpers.h"
namespace {
unsigned victory(Session& session){auto& s=*session.s;bool results=false,nachtAttack=false;session.save("consumable-magic-victory-before-133");
    for(unsigned i=0;i<4000;++i){unsigned key=0;if(i%2==0){const auto owner=menuActor(s);const auto v=s.battle.view();
        if(v.u8(0x7c4c)&&v.i32(0x7c54)==9){check(bool(owner),"Native self-target owner");key=targetKey(s,int(*owner));}
        else if(v.u8(0x7c4c)){int target=5;while(target<13&&(!s.battle.actor(target).u8(0)||(s.battle.actor(target).u32(0xb4)&0xc0U)))++target;check(target<13,"Actual enemy target");key=targetKey(s,target);}
        else if(owner)key=commandKey(s,*owner==0&&!nachtAttack?3:1);else key=confirm;}
        session.tick(key);const auto n=s.battle.actor(1);for(int d=0;d<=n.i32(0x608);++d)nachtAttack|=n.i32(0x508+32*unsigned(d))==1;
        results|=s.battleGame.current==4&&s.battle.view().u8(0x38);
        if(s.battleGame.current!=4){check(nachtAttack&&results&&s.battleEnd.completed,"Revived Nacht completes actual physical attack, victory/results and field return");session.save("consumable-magic-field-return-133");return s.frame;}}
    throw std::runtime_error("Revival victory route timed out");
}
unsigned cancelItem(Session& session,int id){auto& s=*session.s;const int before=stock(session,id),mp=s.battle.actor(0).i32(0x38);bool target=false;
    session.save("consumable-magic-cancel-before-133");for(unsigned i=0;i<2000;++i){unsigned key=0;const auto v=s.battle.view();const auto owner=menuActor(s);if(i%2==0&&v.u8(0x6e0d)&&v.i32(0x6e30)<=0){if(owner==std::optional<unsigned>(0)){if(v.u8(0x7c4c)){target=true;key=0x400000;}else if(target&&v.i32(0x6e18)==3)key=0x400000;else if(target&&v.i32(0x6e18)==1){check(stock(session,id)==before&&s.battle.actor(0).i32(0x38)==mp,"Cancelling target and item list consumes no item or MP");session.save("consumable-magic-cancel-after-133");return s.frame;}else if(v.i32(0x6e18)==1)key=commandKey(s,2);else if(v.i32(0x6e18)==3)key=toward(s.battleControls.rows.at(s.battle.actor(0).i32(0x478)+1),id);}else if(owner)key=commandKey(s,3);}session.tick(key);}throw std::runtime_error("Item cancellation timed out");}
}
int main(int argc,char** argv){try{std::cout<<std::unitbuf;check(argc==4||argc==5,"Expected assets/reports/output and optional --smoke");const bool smoke=argc==5;const bool victoryOnly=argc==5&&std::string(argv[4])=="--victory-only";check(!smoke||std::string(argv[4])=="--smoke"||victoryOnly,"Unknown option");const std::filesystem::path root=argv[1],reports=argv[2],out=argv[3];std::filesystem::create_directories(out);
    if(victoryOnly){Session isolated(readStoryCheckpoint(out/"consumable-magic-victory-before-133.ffs"),root,out);std::cout<<"VICTORY "<<victory(isolated)<<'\n';return 0;}
    const auto stopped=readStoryCheckpoint(reports/"consumable-magic-original-stop-133.ffs"),before=readStoryCheckpoint(reports/"consumable-magic-original-before-133.ffs");check(stopped.runtime=="0.1.132"&&stopped.state==5930738460993599088ULL&&before.state==5645238572335102517ULL,"Independent original132 Phoenix Down capture");
    Session session(stopped,root,out);check(session.source.boundary.empty()&&storyStateFingerprint(*session.s)==before.state,"Complete old failure verifies before rebuilding its original prefix");auto bad=stopped;bad.state^=1;bool rejected=false;try{Session invalid(bad,root,out);}catch(const std::exception&){rejected=true;}check(rejected,"Changed old failure rejects");
    std::vector<int> ids,items;auto& s=*session.s;for(const auto& [id,img]:s.battlePersistent.magic)if(battleConsumableMagicFamily(img.view()))ids.push_back(id);check(ids==std::vector<int>({297,298,299,300,301,302,303,304}),"Exact retail consumable effect family");
    for(const auto& [id,img]:s.battlePersistent.items){const auto item=img.view();if(!item.u8(0x10)&&(item.u16(0x20)&4U)&&s.battlePersistent.magic.count(item.u16(0x1c))&&battleConsumableMagicFamily(s.battlePersistent.magic.at(item.u16(0x1c)).view()))items.push_back(id);}check(items==std::vector<int>({420,421,422,423,424,425,426,441,504}),"Exact retail consumable items");std::vector<ItemCast> casts;
    casts.push_back(useItem(session,426,1,"consumable-magic-phoenix-133",true));check(s.battle.actor(1).i32(0x30)>0&&!(s.battle.actor(1).u32(0xb4)&0x80U),"Phoenix Down revives actual Comet KO");
    casts.push_back(useItem(session,420,1,"consumable-magic-potion-133"));check(casts.back().pendingHP[1]==100,"Original Potion100 HP queue");
    casts.push_back(useItem(session,421,1,"consumable-magic-hi-potion-133"));check(casts.back().pendingHP[1]==500,"Original Hi-Potion500 HP queue");
    casts.push_back(useItem(session,422,1,"consumable-magic-x-potion-133"));check(casts.back().pendingHP[1]==2000&&casts.back().hpAfter[1]==s.battle.actor(1).i32(0x2c),"Original X-Potion2000 queue and maximum cap");
    casts.push_back(useItem(session,423,0,"consumable-magic-ether-133"));check(casts.back().pendingMP[0]==50&&casts.back().mpAfterActor[0]==s.battle.actor(0).i32(0x34),"Original Ether50 MP queue/cap");
    casts.push_back(useItem(session,424,0,"consumable-magic-dry-ether-133"));check(casts.back().pendingMP[0]==150&&casts.back().mpAfterActor[0]==casts.back().mpBeforeActor[0],"Full-MP Dry Ether still consumes exactly once");
    casts.push_back(useItem(session,425,0,"consumable-magic-elixir-133"));check(casts.back().pendingHP[0]==9999&&casts.back().pendingMP[0]==999,"Original Elixir full HP/MP queues");
    casts.push_back(useItem(session,441,0,"consumable-magic-magazine-133"));check(casts.back().pendingMP[0]==10,"Original Dirty Magazine battle-only10 MP queue");
    casts.push_back(useItem(session,504,-2,"consumable-magic-megalixir-133"));check(casts.back().pendingHP[0]==9999&&casts.back().pendingHP[1]==9999&&casts.back().pendingMP[0]==999&&casts.back().pendingMP[1]==999,"Original Megalixir all-party full HP/MP queues");
    const unsigned cancelled=cancelItem(session,420),field=victory(session);if(!smoke)session.verify();
    std::ofstream report(out/(smoke?"consumable-magic-smoke-133.json":"consumable-magic-live-133.json"));report<<std::boolalpha<<"{\"runtime\":\""<<checkpointRuntime<<"\",\"smoke_only\":"<<smoke<<",\"original_partial_verified\":true,\"tampered_old_state_rejected\":true,\"full_checkpoint_replays\":"<<(smoke?0:session.saved.size())<<",\"field_return_frame\":"<<field<<",\"cancel_return_frame\":"<<cancelled<<",\"revived_nacht_attacks\":true,\"casts\":[";for(unsigned i=0;i<casts.size();++i){if(i)report<<',';itemReport(report,casts[i]);}report<<"]}\n";
    std::cout<<"CONSUMABLE casts="<<casts.size()<<" field="<<field<<" full_replays="<<(smoke?0:session.saved.size())<<'\n';return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
