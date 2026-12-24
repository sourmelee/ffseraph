// Player boosts (story_boosts.h): recording and saves, and their effect on a
// live battle, on field rewards, gifts and saving anywhere.
#include "battle_death.h"
#include "battle_spells.h"
#include "field_magic.h"
#include "native_save.h"
#include "story_save.h"
#include <iostream>
using namespace seraph;
void check(bool ok,const std::string& why){if(!ok)throw std::runtime_error(why);}
bool refuses(const std::function<void()>& f){try{f();}catch(const std::exception&){return true;}return false;}
StoryInput boost(int id,int value){StoryInput a;a.kind=StoryInput::Kind::boost;a.amount=StoryBoosts::input(id,value);return a;}
NativeSaveState minimalSave(){
    NativeSaveState s;s.engine="boost";s.gameData=1;s.map=805;s.leader="Sol";
    for(auto& g:s.groups){g.fill(-1);g[0]=0;}
    s.assists=std::array<std::int32_t,2>{0,0};return s;
}
int main(int argc,char** argv){try{
    using B=StoryBoosts;
    // Settings, inputs and saves.
    check(B{}.original()&&B::valid(B::gil,B::maxRate)&&!B::valid(B::gil,B::maxRate+1)&&!B::valid(B::oneHit,2)&&!B::valid(B::settingCount,1)&&B::valid(B::giftGil,1)&&!B::valid(B::giftEnd,1),"Setting ranges");
    {
        StoryJournal journal;journal.append(boost(B::experience,B::maxRate));journal.append(boost(B::giftItems,1));
        check(refuses([&]{journal.append(boost(B::noDamage,2));})&&refuses([&]{journal.append(boost(B::experience,B::maxRate+1));}),"Bad boosts are never recorded");
        StoryCheckpoint c;c.journal=journal;check(refuses([&]{writeStoryCheckpoint(std::filesystem::temp_directory_path()/"ffseraph-boost.ffs",c);}),"Replay States refuse boosts");
        auto plain=minimalSave(),boosted=minimalSave();
        boosted.boosts.values[B::experience]=10000;boosted.boosts.values[B::ability]=50;boosted.boosts.values[B::gil]=0;boosted.boosts.values[B::fullGauge]=1;boosted.boosts.values[B::reserveShare]=1;
        check(decodeNativeSave(encodeNativeSave(boosted)).boosts==boosted.boosts,"Boosts survive a save");
        check(decodeNativeSave(encodeNativeSave(plain)).boosts.original()&&encodeNativeSave(plain).size()+12==encodeNativeSave(boosted).size(),"A save without boosts keeps its old form");
        check(nativePersistentFingerprint(plain)!=nativePersistentFingerprint(boosted),"Boosts are part of the fingerprint");
    }
    if(argc<4){std::cout<<"boost contracts OK\n";return 0;}
    const std::filesystem::path root=argv[1];const auto messages=storyMessages(Bytes::load(root/"msg0.msd"),1);
    struct Result {int exp=0,gil=0,benchExp=0,frames=0,lowest=9999;std::vector<int> hp;std::uint64_t state=0;};
    // Finishes the recorded battle on Auto.
    const auto fight=[&](const std::vector<StoryInput>& boosts,bool bench=false){
        const std::filesystem::path path=argv[2];
    const auto source=readStoryCheckpoint(path);
    auto configure=[&](FieldStoryRuntime& s){const auto width=[](const std::string& t){return int(t.size())*10;};auto* owner=&s;s.fieldStringWidth=width;
        s.scene.sentenceLayout=[owner,&messages,width](int id,int w){return sentenceLines(fieldNameText(messages.records.at(id).text,owner->names),w,width);};
        s.scene.messageLayout=[owner,&messages,width](int bank,int id,int w){const auto& m=messages.records.at(id);return FieldMessageContent{sentenceLines(fieldNameText(m.text,owner->names),w,width),fieldNameText(m.speaker,owner->names)};};};
    StoryJournal replayed;auto resume=[&](const StoryCheckpoint& c){StoryReplay replay(c,c.assets,10,root,configure);while(!replay.step()){}replayed=replay.checkpoint().journal;return replay.take();};
        auto s=resume(source);const int ids[]{s->scene.partyMembers->ids()[0]};
        StoryJournal journal=replayed;const auto apply=[&](const StoryInput& a){journal.append(a);applyStoryInput(*s,a);};
        for(const auto& b:boosts)apply(b);
        // A member who sits the battle out, in the first reserve slot.
        const int reserve=[&]{const auto at=s->scene.partyMembers->ids();for(int id=0;id<10;++id)if(s->battlePersistent.members.count(id)&&std::find(at.begin(),at.end(),id)==at.end())return id;return -1;}();
        if(bench){check(reserve>=0,"Nobody to put in reserve");s->scene.partyTable->slots()[5]=reserve;}
        const auto benched=[&]{return bench?s->battlePersistent.members.at(reserve).view().i32(0x38):0;};const int benchBefore=benched();
        Result r;const auto member=[&]{return s->battlePersistent.members.at(ids[0]).view();};
        const int exp=member().i32(0x38),gil=s->scene.money->wallets.at(s->scene.money->side);
        const auto tick=[&](std::uint32_t keys,bool confirm=false){StoryInput a;a.keys=keys;a.confirm=confirm;apply(a);++r.frames;};
        tick(battleAutoToggleInput);
        while(s->battleGame.current==4||s->battleGame.current==0x40000){
            if(r.frames>9000)throw std::runtime_error("The battle did not end");
            tick(r.frames%12==0?0x100000U:0U,r.frames%12==0);
            for(unsigned k=0;k<5;++k)if(const auto a=s->battle.actor(k);a.u8(0)&&a.i32(0x2c)>0)r.lowest=std::min(r.lowest,a.i32(0x30)*100/a.i32(0x2c));
        }
        r.exp=member().i32(0x38)-exp;r.gil=s->scene.money->wallets.at(s->scene.money->side)-gil;
        for(const int id:s->scene.partyMembers->ids())if(id>=0){const auto m=s->battlePersistent.members.at(id).view();r.hp.push_back(m.i32(0x1f0)-m.i32(0x118));}
        r.benchExp=benched()-benchBefore;
        r.state=storyStateFingerprint(*s);
        if(bench)return r; // the changed party is not part of the recorded journal
        // The same inputs give the same game.
        StoryCheckpoint c;c.assets=source.assets;c.layout=source.layout;c.seed=source.seed;c.frame=s->frame;c.map=s->mapId;c.generation=s->mapGeneration;c.state=r.state;c.journal=journal;
        check(storyStateFingerprint(*resume(c))==r.state,"A boosted battle replays exactly");
        return r;
    };
    const auto plain=fight({});
    std::cout<<"plain exp "<<plain.exp<<" gil "<<plain.gil<<" frames "<<plain.frames<<" lowest "<<plain.lowest<<"%\n";
    check(plain.exp>0&&plain.gil>0&&plain.lowest<100,"The plain battle pays and hurts");
    const auto rich=fight({boost(B::experience,400),boost(B::gil,10000)});
    std::cout<<"4x EXP, 100x gil: exp "<<rich.exp<<" gil "<<rich.gil<<'\n';
    check(rich.gil==plain.gil*100&&rich.exp>=plain.exp*4&&rich.exp<=plain.exp*4+4,"Rates multiply the reward");
    check(rich.frames==plain.frames||rich.exp>plain.exp,"Rates change only the reward");
    const auto poor=fight({boost(B::experience,0),boost(B::gil,0)});
    check(poor.exp==0&&poor.gil==0,"Rate 0 pays nothing and the battle still ends");
    const auto safe=fight({boost(B::noDamage,1)});
    std::cout<<"no damage: lowest "<<safe.lowest<<"%\n";
    check(safe.lowest>=plain.lowest&&safe.lowest>0,"No damage");
    const auto quick=fight({boost(B::oneHit,1),boost(B::fullGauge,1),boost(B::noDamage,1)});
    std::cout<<"one hit, full ATB: frames "<<quick.frames<<" of "<<plain.frames<<'\n';
    check(quick.frames<plain.frames&&quick.exp==plain.exp,"One-hit kills with full gauges end the battle sooner");
    const auto healed=fight({boost(B::healAfter,1)});
    check(std::all_of(healed.hp.begin(),healed.hp.end(),[](int lost){return lost==0;})&&std::any_of(plain.hp.begin(),plain.hp.end(),[](int lost){return lost>0;}),"Healed after the battle");

    const auto left=fight({},true),shared=fight({boost(B::reserveShare,1)},true);
    std::cout<<"reserve exp "<<left.benchExp<<" -> "<<shared.benchExp<<'\n';
    check(left.benchExp==0&&shared.benchExp==shared.exp&&shared.exp==plain.exp,"Reserves gain what a fighter gains, only with the switch");

    // On the field: gifts, free magic and saving.
    const std::filesystem::path path=argv[3];
    const auto source=readStoryCheckpoint(path);
    auto configure=[&](FieldStoryRuntime& s){const auto width=[](const std::string& t){return int(t.size())*10;};auto* owner=&s;s.fieldStringWidth=width;
        s.scene.sentenceLayout=[owner,&messages,width](int id,int w){return sentenceLines(fieldNameText(messages.records.at(id).text,owner->names),w,width);};
        s.scene.messageLayout=[owner,&messages,width](int bank,int id,int w){const auto& m=messages.records.at(id);return FieldMessageContent{sentenceLines(fieldNameText(m.text,owner->names),w,width),fieldNameText(m.speaker,owner->names)};};};
    StoryJournal replayed;auto resume=[&](const StoryCheckpoint& c){StoryReplay replay(c,c.assets,10,root,configure);while(!replay.step()){}replayed=replay.checkpoint().journal;return replay.take();};
    auto s=resume(source);
    for(int i=0;i<40&&!s->canOpenFieldMenu();++i){StoryInput a;applyStoryInput(*s,a);}
    check(s->canGiveBoostGift()&&!s->assists.used,"The field takes gifts and starts unmarked");
    auto& game=s->battlePersistent;auto& bag=*s->banks.inventory;
    applyStoryInput(*s,boost(B::giftItems,1));
    check(bag.counts[bag.activeBag][420]==99&&bag.counts[bag.activeBag][435]==99&&bag.counts[bag.activeBag][212]==99&&bag.counts[bag.activeBag][418]==0&&bag.counts[bag.activeBag][635]==0,"99 of what is used up, no key or debug items");
    check(s->assists.used,"A gift marks the session");
    applyStoryInput(*s,boost(B::giftGil,1));std::cout<<"gil "<<s->scene.money->wallets.at(s->scene.money->side)<<'\n';
    applyStoryInput(*s,boost(B::giftJobs,1));check((game.learnedJobs&0x7fffeU)==0x7fffeU&&!(game.learnedJobs&~0x7ffffU),"Every real job");
    applyStoryInput(*s,boost(B::giftJobPoints,1));applyStoryInput(*s,boost(B::giftRestore,1));
    for(const int id:s->scene.partyMembers->ids())if(id>=0){const auto m=game.members.at(id).view();check(m.i32(0x118)==m.i32(0x1f0)&&m.i32(0x11c)==m.i32(0x1f4)&&!m.u32(0x120),"Restored");if(m.u8(0xbc)&1)check(m.i32(0xc0)>=99,"Job points");}
    const auto cure=std::find_if(game.magic.begin(),game.magic.end(),[](const auto& m){return m.second.view().u8(0x18)==1&&m.second.view().u8(0x19)>0;});
    check(cure!=game.magic.end()&&fieldMagicCost(game,cure->second.view())>0,"Magic costs MP");
    applyStoryInput(*s,boost(B::freeMagic,1));check(fieldMagicCost(game,cure->second.view())==0,"Free magic");
    std::cout<<"boosts OK\n";return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
