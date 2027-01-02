// Plays the story of a module of Final Fantasy Dimensions in the neutral
// core's field (src/neutral/story_field.*) and in Dimensions' own (src/field_story.*,
// which is sealed), with the same throws and the same keys, and compares
// everything both keep after every step.
//
//   seraph_neutral_story_check GAME_FILES MODULE_FOLDER [--chapter N] [--map N] [--event N]
//       [--steps N] [--seed N] [--pictures] [--quiet]
//
// GAME_FILES are the owner's files of the Android game, MODULE_FOLDER the
// module built from them. On every map each event that anybody or anything
// can begin is begun once. A battle, a menu, a shop and whatever Dimensions'
// own field stops at end that event; both must stop for the same thing.
// Reads, writes nothing.
#include "field_story.h"
#include "battle_physical.h"
#include "field_story_render.h"
#include "neutral/module.h"
#include "neutral/story_field.h"
#include "neutral/battle_screen.h"
#include "neutral/save.h"
#include <chrono>
#include <cstdlib>
#include <iostream>
#include <map>
#include <random>
#include <sstream>

using namespace seraph;
namespace N=seraph::neutral;
namespace {
struct Difference {std::string what;};
long stale=0; // members whose worth Dimensions had not reckoned anew
template<class X,class Y> void same(const X& a,const Y& b,const std::string& what) {
    if(!(a==b)){std::ostringstream s;s<<what<<": Dimensions "<<a<<", module "<<b;throw Difference{s.str()};}
}
void compare(FieldStoryRuntime& a,const N::StoryField& b) {
    same(a.randomDraws,b.randomDraws,"throws");
    same(a.mapId,b.mapId,"map");same(a.mapGeneration,b.mapGeneration,"maps loaded");
    same(a.controlMember,b.controlMember,"who leads");same(a.lookActorSlot,b.lookActorSlot,"who is watched");
    same(a.scene.eventMode->current,b.scene.eventMode->current,"mode");same(a.scene.eventMode->next,b.scene.eventMode->next,"next mode");
    static constexpr int flags[]{128,512,96,512,32,32},variables[]{128,80,32,24,8};
    for(int bank=0;bank<6;++bank)for(int i=0;i<flags[bank];++i)if(a.banks.flag(bank,i)!=b.banks.flag(bank,i))same(a.banks.flag(bank,i),b.banks.flag(bank,i),"mark "+std::to_string(bank)+":"+std::to_string(i));
    for(int bank=0;bank<5;++bank)for(int i=0;i<variables[bank];++i)if(a.banks.variable(bank,i)!=b.banks.variable(bank,i))same(a.banks.variable(bank,i),b.banks.variable(bank,i),"number "+std::to_string(bank)+":"+std::to_string(i));
    same(a.banks.system5.value_or(-9),b.banks.system5.value_or(-9),"system 5");same(a.banks.system6.value_or(-9),b.banks.system6.value_or(-9),"system 6");same(a.banks.system7.value_or(-9),b.banks.system7.value_or(-9),"system 7");
    same(a.banks.timer.ticks,b.banks.timer.ticks,"countdown");
    for(std::size_t slot=0;slot<64;++slot){
        const auto &x=a.actors->at(slot).words,&y=b.actors->at(slot).words;
        if(x!=y)for(std::size_t w=0;w<x.size();++w)same(x[w],y[w],"actor "+std::to_string(slot)+", word "+std::to_string(w));
        const auto &p=a.characterAnimations[slot].clock,&q=b.characterAnimations[slot].clock;
        same(p.sequence,q.sequence,"actor "+std::to_string(slot)+", animation");same(p.tick(),q.tick(),"actor "+std::to_string(slot)+", animation's time");
    }
    same(a.scroll.size(),b.scroll.size(),"layers");
    for(std::size_t i=0;i<a.scroll.size();++i){same(a.scroll[i].presented[0],b.scroll[i].presented[0],"camera x");same(a.scroll[i].presented[1],b.scroll[i].presented[1],"camera y");}
    for(std::size_t i=0;i<a.scene.message.words.size();++i)same(a.scene.message.words[i],b.scene.message.words[i],"message, word "+std::to_string(i));
    same(a.scene.fade.state,b.scene.fade.state,"fade");same(a.scene.fade.progress,b.scene.fade.progress,"fade's time");same(a.scene.fade.flashCount,b.scene.fade.flashCount,"flash");
    for(std::size_t i=0;i<a.work.shake.size();++i)same(a.work.shake[i],b.work.shake[i],"shake");
    for(std::size_t i=0;i<a.work.selection.size();++i)same(a.work.selection[i],b.work.selection[i],"view "+std::to_string(i));
    same(a.work.mapNameEnabled,b.work.mapNameEnabled,"name of the place");same(a.work.mapNameId,b.work.mapNameId,"which name");
    same(a.scene.effects->active.size(),b.scene.effects->active.size(),"effects");
    for(int i=0;i<13;++i)same(a.scene.effects->records[std::size_t(i)].state,b.scene.effects->records[std::size_t(i)].state,"effect's state");
    same(a.scene.nextFrameTriggers.size(),b.scene.nextFrameTriggers.size(),"triggers");
    same(a.musicClock.id,b.songs.clock().id,"song");same(a.musicClock.started,b.songs.clock().started,"when the song began");
    // the party
    const auto& sides=a.partyGroups();
    same(sides.active,b.people.sides.active,"party led");
    for(std::size_t s=0;s<sides.groups.size();++s)for(std::size_t i=0;i<8;++i)same(sides.groups[s][i],b.people.sides.groups[s][i],"party "+std::to_string(s)+", place "+std::to_string(i));
    same(a.battlePersistent.learnedJobs,b.people.records.learnedJobs,"jobs");same(a.battlePersistent.entryMembers,b.people.records.entryMembers,"who is entered");
    same(a.banks.inventory->activeBag,b.people.bags->activeBag,"bag carried");
    for(std::size_t bag=0;bag<3;++bag){
        same(a.scene.money->wallets[bag],b.scene.money->wallets[bag],"gil of bag "+std::to_string(bag));
        for(std::size_t i=0;i<640;++i){ // thing 0 is no thing: Dimensions counts it where a script takes off nothing
            if(i)same(a.banks.inventory->counts[bag][i],b.people.bags->counts[bag][i],"bag "+std::to_string(bag)+", thing "+std::to_string(i));
            same(a.banks.inventory->slots[bag][i],b.people.bags->slots[bag][i],"bag "+std::to_string(bag)+", place "+std::to_string(i));
        }
        for(std::size_t i=0;i<16;++i)same(int(a.battlePersistent.sharedAbilities[bag][i]),int(b.people.records.sharedAbilities[bag][i]),"abilities of all");
        for(std::size_t i=0;i<32;++i)same(int(a.battlePersistent.sharedMagic[bag][i]),int(b.people.records.sharedMagic[bag][i]),"spells of all");
    }
    for(const auto& [who,image]:a.battlePersistent.members){
        const auto x=image.view(),y=b.people.records.members.at(who).view();
        const auto name="character "+std::to_string(who)+", ";
        for(const unsigned at:{0x30U,0x34U,0x114U,0xb8U,0xb9U})same(int(x.u8(at)),int(y.u8(at)),name+"byte "+std::to_string(at));
        for(unsigned at=0x5c;at<0xac;++at)same(int(x.u8(at)),int(y.u8(at)),name+"learned "+std::to_string(at));
        for(unsigned at=0;at<5;++at)same(x.i16(78+2*at),y.i16(78+2*at),name+"wears "+std::to_string(at));
        for(unsigned job=0;job<20;++job){same(int(x.i8(0xc4+job)),int(y.i8(0xc4+job)),name+"job level");same(int(x.i8(0xd8+job)),int(y.i8(0xd8+job)),name+"job's most");same(x.i16(0xec+2*job),y.i16(0xec+2*job),name+"AP");}
        same(x.i16(0xb6),y.i16(0xb6),name+"sheet");
        for(const unsigned at:{0x38U,0x58U,0xc0U,0x118U,0x11cU,0x134U})same(x.i32(at),y.i32(at),name+"word "+std::to_string(at));
        same(x.u32(0x120)&~0x80U,y.u32(0x120)&~0x80U,name+"carries");
        // What somebody is worth Dimensions reckons anew only at some of its commands; the module's rules always do. So it is compared as reckoned anew.
        bool plain=true;
        for(unsigned at=0x1f0;at<0x224;at+=4)plain=plain&&x.i32(at)==y.i32(at);
        if(!plain){
            auto fresh=image;refreshBattleMember(a.battlePersistent,fresh,a.memberTables);
            for(unsigned at=0x1f0;at<0x224;at+=4)same(fresh.view().i32(at),y.i32(at),name+"value "+std::to_string(at));
            ++stale;
        }
    }
}
void pictures(const FieldStoryRuntime& a,const N::StoryField& b,long& many) {
    if(!a.effectPlayer.runtime->active.empty()||a.fieldSceneReleased||a.battleGame.current!=3||a.scroll.size()!=a.map.layers.size())return;
    const auto x=renderFieldView(a,b.constants(),{-64,-48,768,480,false}).pixels,y=b.draw({-64,-48,768,480});
    ++many;
    if(x.width!=y.width||x.height!=y.height)throw Difference{"picture: its size"};
    if(x.rgba!=y.rgba){long wrong=0;for(std::size_t i=0;i<x.rgba.size();i+=4)wrong+=!std::equal(x.rgba.begin()+std::ptrdiff_t(i),x.rgba.begin()+std::ptrdiff_t(i)+4,y.rgba.begin()+std::ptrdiff_t(i));throw Difference{"picture: "+std::to_string(wrong)+" dots differ"};}
}
}
static void fight(const N::Module& module,const N::Rules& rules,N::Game& game,N::StoryField& field,FieldStoryRuntime& original,bool weak,bool strong,bool manual){
    const auto met=field.encounter();
    for(unsigned off:{0x7dc4U,0x7dc8U,0x7dccU,0x7dd0U,0x7dd4U,0x7de8U,0x6cecU,0x8bc0U})
        same(original.battle.at(off),field.battle.at(off),"battle handoff");
    for(unsigned i=0;i<met.enemies.size()*4;++i)
        same(original.battle.at(0x6cf0+4*i),field.battle.at(0x6cf0+4*i),"enemy handoff");
    if(weak)for(int who:game.party)if(who>=0)game.characters[who].hp=1;
    if(strong)for(int who:game.party)if(who>=0){
        auto& c=game.characters[who];
        c.level=60;c.hp=9999;
    }
    const auto before=game;
    std::unique_ptr<N::BattleScreen> fought;
    try{fought=std::make_unique<N::BattleScreen>(rules,game,met,N::BattleScreen::Setting{128,true,true,met.defeatReturns});}
    catch(const std::exception& e){
        // As the player's program does it: the battle counts as won, and the story goes on from there.
        if(!N::sameGame(before,game))throw Difference{"a battle that is refused changed the party"};
        std::cout<<e.what()<<" It counts as won.\n";
        field.finishFight(N::Battle::End::won);
        for(int i=0;i<4;++i)field.tick(0,false);
        same(original.battleGame.returnMap,field.spot().map,"return map");
        same(3,field.game.current,"return to field");
        same(0x100U,field.battle.at(0x7dec),"battle result");
        int on=0;
        for(;on<600&&field.asks()==N::StoryField::Asks::nothing;++on)field.tick(0,on%7==3);
        std::cout<<"The story went on for "<<on<<" steps.\n";
        return;
    }
    auto& screen=*fought;
    screen.setAutoBattle(!manual);
    if(manual){
        for(int i=0;i<32&&!original.battleStartATB.completed;++i)original.tick(0,false);
        same(original.randomDraws,field.randomDraws,"opening RNG count");
        int place=0;
        for(unsigned slot=0;slot<13;++slot){
            const auto actor=original.battle.actor(slot);
            if(!actor.u8(0))continue;
            const auto shown=screen.battle().at(std::size_t(place++));
            same(actor.i32(0x408)*1000/actor.i32(0x40c),shown.gauge,"opening gauge");
            same(actor.i32(0x30),shown.hp,"opening HP");
        }
    }
    int step=0;
    if(manual)std::cout<<"Opening gauges and RNG count match.\n";
    bool first=true;
    for(;step<30000&&screen.open()!=N::BattleScreen::Open::results;++step){
        screen.step(false);
        if(!manual)continue;
        if(screen.open()==N::BattleScreen::Open::commands){
            const auto commands=screen.commands();
            if(commands.at(screen.cursor()).number!=1)throw Difference{"expected Attack at the cursor"};
            screen.press(N::Menu::Key::ok);
        }
        if(screen.open()==N::BattleScreen::Open::targets)screen.press(N::Menu::Key::ok);
        if(screen.show()&&screen.shownFor()==0){
            for(const auto& h:screen.show()->all){
                if(h.kind==N::Happening::Kind::acts)std::cout<<"Turn "<<h.who<<" "<<(h.text.empty()?"Attack":h.text)<<"\n";
                if(first&&h.whom>=0&&h.who>=0&&!screen.battle().at(std::size_t(h.who)).foe){
                    first=false;
                    auto& b=original.battle;
                    auto& g=original.battlePersistent;
                    const unsigned slot=unsigned(std::find(game.party.begin(),game.party.end(),screen.battle().at(std::size_t(h.who)).character)-game.party.begin());
                    auto actor=b.actor(slot);
                    actor.put32(0xc0,actor.u32(0xc0)|0x800U);
                    if(checkBattleCritical(b,g,slot,{[&](unsigned hand,int member){return battleIsBothHand(g,hand,member);}})){
                        actor.put32(0xb8,actor.u32(0xb8)|0x2000U);
                        actor.put32(0xc0,actor.u32(0xc0)|0x400U);
                    }
                    const int damage=battlePhysicalAttackHit(b,g,slot,5)?calcBattlePhysicalAttackDamage(b,g,slot,5):0;
                    std::cout<<"First attack on slot 5 "<<damage<<" reference, "<<h.number<<" neutral\n";
                    const auto worth=rules.worth(game,screen.battle().at(std::size_t(h.who)).character);
                    same(actor.i32(0x4c),worth.weaponAttack,"weapon attack");
                    same(actor.i32(0x3c),worth.values.at(std::size_t(rules.values().need("strength","test"))),"strength");
                }
            }
        }
    }
    if(step==30000)throw Difference{"battle timed out"};
    const auto end=screen.end();
    using End=N::Battle::End;
    const char* result=end==End::won?"won":end==End::lost?"lost":end==End::stopped?"stopped":"escaped";
    std::cout<<"Battle "<<met.battle<<" "<<result<<" after "<<step<<" screen ticks";
    for(int who:game.party)if(who>=0){
        const auto& c=game.characters[who];
        std::cout<<" | "<<who<<" HP "<<before.characters[who].hp<<" -> "<<c.hp<<" MP "<<c.mp<<" EXP "<<c.experience;
    }
    std::cout<<std::endl;
    if(weak&&end!=End::lost)throw Difference{"expected defeat"};
    if(strong&&end!=End::won&&end!=End::stopped)throw Difference{"expected victory or scripted ending"};
    if(end!=End::won)for(int who:game.party)if(who>=0)
        same(before.characters[who].experience,game.characters[who].experience,"experience without victory");
    while(screen.press(N::Menu::Key::ok)){}
    field.finishFight(end);
    const bool gameOver=end==End::lost&&!met.defeatReturns;
    same(gameOver,field.asks()==N::StoryField::Asks::theEnd,"game over");
    if(gameOver)return;
    for(int i=0;i<4;++i)field.tick(0,false);
    same(original.battleGame.returnMap,field.spot().map,"return map");
    same(3,field.game.current,"return to field");
    same(end==End::won?0x100U:end==End::lost?0x200U:end==End::escaped?0x400U:0U,field.battle.at(0x7dec),"battle result");
    game.tale=N::StoryField::bytes(field.saved());
    const auto bytes=N::encodeSave(module,rules,{game,{},0,{}},0);
    auto loaded=N::decodeSave(module,rules,bytes);
    N::StoryField restored(module,rules,loaded.game,1);
    restored.resume(N::StoryField::fromBytes(loaded.game.tale));
    if(!N::sameGame(game,loaded.game))throw Difference{"party changed on save and reload"};
    same(field.spot().map,restored.spot().map,"map after battle");
    std::cout<<"Field return and save round trip passed.\n";
}
int main(int argc,char** argv) try {
    if(argc<3){std::cerr<<"seraph_neutral_story_check GAME_FILES MODULE_FOLDER [--chapter N] [--map N] [--event N] [--steps N] [--seed N] [--pictures] [--quiet] [--fight|--weak|--strong]\n";return 2;}
    int onlyChapter=-1,onlyMap=-1,onlyEvent=-1,steps=400;unsigned seed=20261230;
    bool drawn=false,quiet=false,combat=false,weak=false,strong=false,manual=false;
    for(int i=3;i<argc;++i){
        const std::string a=argv[i];const auto next=[&]{return i+1<argc?std::atoi(argv[++i]):0;};
        if(a=="--chapter")onlyChapter=next();else if(a=="--map")onlyMap=next();else if(a=="--event")onlyEvent=next();else if(a=="--steps")steps=next();
        else if(a=="--seed")seed=unsigned(next());else if(a=="--pictures")drawn=true;else if(a=="--quiet")quiet=true;
        else if(a=="--fight")combat=true;else if(a=="--weak"){combat=true;weak=true;}
        else if(a=="--strong"){combat=true;strong=true;}
        else if(a=="--manual"){combat=true;manual=true;}
    }
    const std::filesystem::path root=argv[1];
    const auto module=N::loadModule(argv[2]);
    const N::Rules rules(module.ruleset,module.tables);
    std::unique_ptr<FieldStoryRuntime> theirs;std::unique_ptr<N::Game> game;std::unique_ptr<N::StoryField> ours;
    const auto measure=[](const std::string& s){return int(s.size())*10;};
    const auto anew=[&]{
        theirs=std::make_unique<FieldStoryRuntime>(root,seed);theirs->setFieldTextLayout(measure);
        game=std::make_unique<N::Game>(rules.newGame());
        ours.reset();ours=std::make_unique<N::StoryField>(module,rules,*game,seed);ours->begin();
    };
    long events=0,ticks=0,wrong=0,pictures_=0,maps=0;std::map<std::string,long> ends,why;std::map<std::string,std::string> where;
    std::mt19937 chance(seed);
    const auto report=[&](const std::string& what,const std::string& place){
        ++wrong;auto key=what.substr(0,what.find(':'));
        if(++why[key]<=3&&!quiet)std::cout<<place<<"  "<<what<<std::endl;
        where.emplace(key,place);
    };
    anew();
    try{compare(*theirs,*ours);}catch(const Difference& d){report(d.what,"the beginning");}
    for(int chapter=0;chapter<16;++chapter){
        if((onlyChapter>=0&&chapter!=onlyChapter)||!std::filesystem::exists(root/("mpkh"+std::to_string(chapter)+".dat")))continue;
        for(const auto& entry:mapPackIndex(Bytes::load(root/("mpkh"+std::to_string(chapter)+".dat")))){
            if((onlyMap>=0&&entry.mapId!=onlyMap)||entry.mapId==theirs->scene.messageConstants->sbe16(0x8d))continue;
            ++maps;
            std::vector<std::pair<int,int>> starts{{0,-1}}; // first the map by itself
            const auto chunk=mapPackChunk(Bytes::load(root/("mpk"+std::to_string(chapter)+"_"+std::to_string(entry.pack)+".dat")),entry);
            try{for(const auto& e:fieldEvents(chunk)){
                static constexpr int types[]{0,0x1e,0x19,0x1a,0,0,0x1b,0x1c,0x1d};
                if(e.header[8]<9&&types[e.header[8]]&&!e.commands.empty())starts.push_back({types[e.header[8]],e.id()});
            }}catch(const std::exception&){}
            for(const auto& [type,id]:starts){
                if(onlyEvent>=0&&id!=onlyEvent)continue;
                const auto place="chapter "+std::to_string(chapter)+", map "+std::to_string(entry.mapId)+", event "+std::to_string(id);
                std::string theirEnd,ourEnd;int step=0;bool broken=false;
                const auto both=[&](const auto& one,const auto& other){
                    theirEnd.clear();ourEnd.clear();
                    try{one();}catch(const std::exception& e){theirEnd=e.what();}
                    try{other();}catch(const std::exception& e){ourEnd=e.what();}
                    return theirEnd.empty()&&ourEnd.empty();
                };
                theirs->banks.story=chapter;ours->banks.story=chapter;
                bool goes=both([&]{theirs->enterLoadedGame({entry.mapId,-1,0,0,0,0});},[&]{ours->enter({entry.mapId,-1,0,0,0});});
                std::uint32_t keys=0;std::string stop;
                try{
                    if(goes){
                        compare(*theirs,*ours);
                        for(step=0;step<(id<0?90:steps)&&goes;++step){
                            if(step==2&&id>=0){theirs->scene.nextFrameTriggers.push_back({type,id});ours->scene.nextFrameTriggers.push_back({type,id});}
                            if(step%8==0){static constexpr std::uint32_t walks[]{0,0,0x10000,0x20000,0x40000,0x80000};keys=id<0||step>60?walks[chance()%6]:0;}
                            const bool confirm=step%7==3&&(id>=0||chance()%4==0);
                            goes=both([&]{theirs->tick(keys,confirm);},[&]{ours->tick(keys,confirm);});
                            ++ticks;
                            if(!goes)break;
                            // what ends an event here
                            using Asks=N::StoryField::Asks;const auto asks=ours->asks();
                            std::string theirStop;
                            if(theirs->battleGame.current==4)theirStop="battle";else if(theirs->battleGame.current==1)theirStop="the end";
                            else if(theirs->fieldShopOpen())theirStop="shop";else if(theirs->clearSave)theirStop="end of a chapter";else if(theirs->menuHostAction!=FieldMenuHostAction::none)theirStop="save";
                            else if(theirs->fieldMenu.active())theirStop="line-up";else if(theirs->worldMap)theirStop="map of the world";else if(theirs->scene.nameInput.active)theirStop="name";else if(theirs->scene.helpInput.active)theirStop="help";
                            const std::string ourStop=asks==Asks::battle?"battle":asks==Asks::nothing?"":asks==Asks::shop?"shop":asks==Asks::save?"save":asks==Asks::chapterEnd?"end of a chapter":
                                asks==Asks::lineUp?"line-up":asks==Asks::worldMap?"map of the world":asks==Asks::name?"name":asks==Asks::help?"help":asks==Asks::theEnd?"the end":"menu";
                            if(theirStop!=ourStop)throw Difference{"stops for another thing: Dimensions \""+theirStop+"\", module \""+ourStop+"\""};
                            if(combat&&theirStop=="name")continue;
                            if(!theirStop.empty()){
                                if(combat&&theirStop=="battle")fight(module,rules,*game,*ours,*theirs,weak,strong,manual);
                                stop=theirStop;break;
                            }
                            compare(*theirs,*ours);
                            if(drawn&&step%16==9)pictures(*theirs,*ours,pictures_);
                            if(step>12&&id>=0&&!theirs->loop->eventActive(id)&&theirs->scene.eventMode->current==0x20000&&step%4==0&&!theirs->loop->synchronousActive()){stop="over";break;}
                        }
                    }
                }catch(const Difference& d){report(d.what,place+", step "+std::to_string(step));broken=true;
 for(int b=0;b<3;++b){std::cerr<<"bag "<<b<<":";for(int i=0;i<8;++i)std::cerr<<" "<<theirs->banks.inventory->slots[b][i]<<"x"<<theirs->banks.inventory->counts[b][theirs->banks.inventory->slots[b][i]]<<"/"<<ours->people.bags->slots[b][i]<<"x"<<ours->people.bags->counts[b][ours->people.bags->slots[b][i]];std::cerr<<"\n";}
 std::cerr<<theirs->scene.money->wallets[0]<<" "<<theirs->banks.inventory->activeBag<<"\n";}
                if(!goes){
                    if(theirEnd.empty())report("only the module stops: "+ourEnd,place+", step "+std::to_string(step));
                    else if(ourEnd.empty())++ends["Dimensions stops, the module goes on"];
                    else ++ends["both stop"];
                    if(!theirEnd.empty()&&!quiet&&ends["stops shown"]++<12)std::cout<<place<<"  Dimensions: "<<theirEnd<<(ourEnd.empty()?"":"  module: "+ourEnd)<<std::endl;
                    broken=true;
                }else ++ends[stop.empty()?"still going":stop];
                ++events;
                if(broken||(!stop.empty()&&stop!="over"))anew();
            }
        }
    }
    std::cout<<maps<<" maps, "<<events<<" events, "<<ticks<<" steps, "<<pictures_<<" pictures; differ: "<<wrong<<"; worth not yet reckoned anew: "<<stale<<'\n';
    for(const auto& [what,n]:ends)std::cout<<"  "<<what<<": "<<n<<'\n';
    for(const auto& [what,n]:why)std::cout<<"  WRONG "<<what<<": "<<n<<" ("<<where[what]<<")\n";
    return wrong?1:0;
}catch(const std::exception& e){
    std::cerr<<e.what()<<'\n';
    return 1;
}
