#include "story_save.h"
#include "title_menu.h"
#include "help_story_evidence.h"
#include <chrono>
#include <fstream>
#include <iostream>
#include <set>
using namespace seraph;
namespace {
void require(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
template<class F>void rejects(F f,const char* why){bool rejected=false;try{f();}catch(const std::exception&){rejected=true;}require(rejected,why);}
void configure(FieldStoryRuntime& s,const StoryMessages& messages) {
    const auto width=[](const std::string& t){return int(t.size())*10;};auto* owner=&s;s.fieldStringWidth=width;
    s.scene.sentenceLayout=[owner,&messages,width](int id,int w){return sentenceLines(fieldNameText(messages.records.at(id).text,owner->names),w,width);};
    s.scene.messageLayout=[owner,&messages,width](int bank,int id,int w){require(bank==0,"Actual message bank");const auto& m=messages.records.at(id);return FieldMessageContent{sentenceLines(fieldNameText(m.text,owner->names),w,width),fieldNameText(m.speaker,owner->names)};};
}
StoryCheckpoint checkpoint(const FieldStoryRuntime& s,const StoryJournal& j,std::uint64_t assets,const std::string& boundary={}) {
    StoryCheckpoint c;c.assets=assets;c.layout=10;c.state=storyStateFingerprint(s);c.frame=s.frame;c.map=s.mapId;c.generation=s.mapGeneration;c.journal=j;c.boundary=boundary;return c;
}
std::unique_ptr<FieldStoryRuntime> restore(const StoryCheckpoint& c,const std::filesystem::path& root,const StoryMessages& messages) {
    StoryReplay load(c,c.assets,c.layout,root,[&](auto& s){configure(s,messages);});
    while(!load.step()){}return load.take();
}
void route(const std::filesystem::path& root,const std::filesystem::path& dir,std::uint64_t assets,bool counter) {
    const auto messages=storyMessages(Bytes::load(root/"msg0.msd"),1);
    auto s=std::make_unique<FieldStoryRuntime>(root);configure(*s,messages);StoryJournal journal;
    const std::set<unsigned> opening{533,700,800,1360,2000,2200,3000,3200,3600,3800,4000,4200};
    const std::set<unsigned> menu=counter?std::set<unsigned>{4488,4510,4686,4708,4862,4884}:std::set<unsigned>{4500,4504,4508,4512};
    bool named=false,scrolled=false;unsigned saves=0;std::string boundary;
    for(unsigned i=0;i<12000;++i) {
        const auto frame=s->frame;
        if(s->scene.nameInput.active && s->scene.nameInput.stage==1 && !named){
            StoryInput edit;edit.kind=StoryInput::Kind::name;edit.text="SERAPH";journal.append(edit);applyStoryInput(*s,edit);
            if(!counter){StoryInput reset;reset.kind=StoryInput::Kind::restore;journal.append(reset);applyStoryInput(*s,reset);}named=true;
        }
        if(s->scene.helpInput.active && s->scene.helpInput.stage==1 && !scrolled){StoryInput scroll;scroll.kind=StoryInput::Kind::scroll;scroll.amount=72;journal.append(scroll);applyStoryInput(*s,scroll);scrolled=true;}
        const unsigned ready=counter?7866U:8226U;const bool walk=frame>=ready && frame<ready+24,cancel=!counter && frame==4504;
        if(frame==ready)require(worldMapInputReady(*s),"Load changed Map1 player-control handoff");
        const bool confirm=!walk && !cancel && (opening.count(frame) || menu.count(frame) || (s->battleSceneEnd.completed && frame>=(counter?5040U:5306U) && frame%120==0));
        StoryInput a;a.keys=walk?0x40000U:cancel?0x400000U:confirm?0x100000U:0U;a.confirm=confirm;journal.append(a);
        try{require(!applyStoryInput(*s,a).service,"Checkpoint route reached a new service");}catch(const Unsupported& e){boundary=e.what();}
        if(s->frame==534 || s->frame==3900 || s->frame==4700 || s->frame==ready || s->frame==ready+3 || s->frame==ready+26 || !boundary.empty()) {
            const auto path=dir/(counter?"counter.ffs":"established.ffs");const auto c=checkpoint(*s,journal,assets,boundary);
            writeStoryCheckpoint(path,c);const auto read=readStoryCheckpoint(path);auto loaded=restore(read,root,messages);
            require(storyStateFingerprint(*loaded)==storyStateFingerprint(*s),"Disk round trip changed gameplay");
            require(loaded->battle.words==s->battle.words && loaded->randomDraws==s->randomDraws && loaded->battlePersistent.random.used()==s->battlePersistent.random.used(),"Disk round trip changed battle/RNG");
            require(loaded->names.members==s->names.members && loaded->scene.nameInput.text==s->scene.nameInput.text,"Disk round trip lost names");
            s=std::move(loaded);++saves;
            require(boundary.empty(),"Checkpoint route reached an unexpected walking boundary");
            if(s->frame==ready+26){require(s->actors->at(0)[FieldActor::x]==70 && s->actors->at(0)[FieldActor::y]==84,"Loaded mid-step save must complete four real steps");break;}

        }
    }
    require(boundary.empty() && named && scrolled && saves==6,"Both routes must exercise disk/name/Help/battle/world/mid-step checkpoints");
    if(counter)require(s->names.members.at(0)=="SERAPH","Custom character name was not preserved through battle and load");
    std::cout<<(counter?"Counter":"Established")<<" checkpoints="<<saves<<" frame="<<s->frame<<" Map1/generation="<<s->mapGeneration<<" RNG="<<s->battlePersistent.random.used()<<"; mid-step and continued walking restored\n";
}
}
int main(int argc,char** argv) {
    try {
        require(argc==4,"Expected assets, scratch directory and legacy fixtures");const std::filesystem::path root=argv[1];
        // Archived runtimes: 0.1.97..the outgoing version without 0.1.176, plus the current one.
        for(int patch=0;patch<1200;++patch){
            const auto name="0.1."+std::to_string(patch);
            const bool archived=patch>=97&&patch<=checkpointLastArchivedPatch&&patch!=176;
            require(storyCheckpointRuntimeSupported(name)==(archived||name==checkpointRuntime),"Checkpoint runtime range");
        }
        require(storyCheckpointRuntimeSupported("0.1.333"),"The final 0.1.x release remains supported");
        require(storyCheckpointRuntimeSupported("0.2.1")&&storyCheckpointRuntimeSupported("0.2.2")&&storyCheckpointRuntimeSupported("0.2.3"),"Previous console and battle releases remain supported");
        require(storyCheckpointRuntimeSupported("0.2.0"),"Campaign milestone checkpoints remain supported");
        require(storyCheckpointRuntimeSupported("0.3.9"),"The previous release's checkpoints remain supported");
        require(storyCheckpointRuntimeSupported(checkpointRuntime),"The current release remains supported across version branches");
        {   // The profile is explicit journal state and has a boolean payload.
            FieldStoryRuntime state(root);StoryInput profile;profile.kind=StoryInput::Kind::weaponFlagsProfile;
            const auto before=storyStateFingerprint(state);profile.amount=1;applyStoryInput(state,profile);
            require(state.battlePersistent.legacyWeaponPriceFlags&&storyStateFingerprint(state)==before,"Legacy weapon profile preserves existing gameplay bytes");
            profile.amount=0;applyStoryInput(state,profile);require(!state.battlePersistent.legacyWeaponPriceFlags,"Weapon profile adopts the corrected owner");
            profile.amount=2;rejects([&]{StoryJournal journal;journal.append(profile);},"Invalid weapon profile accepted");
        }
        {   // Battle pointers: list*0x10000 + row*2 + pick; only lists 0..8 and rows below 640.
            StoryJournal j;StoryInput p;p.kind=StoryInput::Kind::battlePointer;
            for(int amount:{0,1,8*0x10000+639*2+1})(p.amount=amount,j.append(p));
            for(int amount:{-1,9*0x10000,640*2}){bool rejected=false;p.amount=amount;try{j.append(p);}catch(const std::runtime_error&){rejected=true;}require(rejected,"Invalid battle pointer accepted");}
            p.amount=2;p.text="X";bool rejected=false;try{j.append(p);}catch(const std::runtime_error&){rejected=true;}require(rejected,"Battle pointer carries no text");
            require(j.inputs.size()==3,"Battle pointers are recorded one by one");
        }
        for(const char* bad:{"","0.1.","0.1.097","0.1.99x","0.1.2 45","0.2.200","1.1.200","0.1.-97","0.1.200.1"," 0.1.200","0.1.0245"})
            require(!storyCheckpointRuntimeSupported(bad),"Malformed checkpoint runtime is rejected");
        const auto dir=std::filesystem::path(argv[2])/("checkpoint-tests-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));std::filesystem::create_directories(dir);
        TitleMenu menu;require(menu.page==FrontPage::title && menu.rows()==5,"Default startup must be title");menu.move(-1);require(menu.row==4,"Title navigation wraps");menu.move(1);require(menu.row==0,"Title navigation wraps back");menu.hasGame=true;require(menu.rows()==6,"Current game has Resume");menu.open(FrontPage::pause);require(menu.rows()==6 && !menu.playing(),"Pause holds gameplay");
        for(const auto page:{FrontPage::load,FrontPage::save}){
            menu.open(page);require(menu.rows()==32,"Thirty saves, Debug save and Back");
            menu.move(-1);require(menu.row==totalSaveSlots && menu.firstSaveRow()==30,"Save list Back row navigation");
            menu.move(1);require(menu.row==0,"Save list navigation wraps");
            menu.moveSavePage(-1);require(menu.row==0,"First save page does not wrap");
            for(int i=0;i<5;++i)menu.moveSavePage(1);
            require(menu.row==25,"Paging reaches slots 26 through 30");
            menu.move(4);require(menu.row==29 && menu.firstSaveRow()==25,"Slot 30 remains visible");
            menu.moveSavePage(1);require(menu.row==debugSaveSlot,"Debug save is separate from the numbered pages");
            menu.moveSavePage(1);require(menu.row==debugSaveSlot,"Last save page does not wrap");
        }
        menu.open(FrontPage::options);require(menu.rows()==10,"Options include Window Colors, Gameplay, Graphics, Game data and Back");
        menu.open(FrontPage::display);require(menu.rows()==18,"Display options list Screen fit, Zoom, every presentation setting and Back");
        for(int slot=-1;slot<=totalSaveSlots;++slot){require(saveSlotAcceptsProfile(slot,false)==(slot>=0&&slot<normalSaveSlots),"Normal session must only accept story slots");require(saveSlotAcceptsProfile(slot,true)==(slot==debugSaveSlot),"Debug session must only accept the reserved slot");}
        const auto assets=storyAssetFingerprint(root);route(root,dir,assets,true);route(root,dir,assets,false);
        for(const auto name:{"counter","established"}) {
            const auto legacy=readStoryCheckpoint(std::filesystem::path(argv[3])/(std::string("pc_checkpoint_0_1_97_")+name+".ffs"));
            const auto messages=storyMessages(Bytes::load(root/"msg0.msd"),1);
            StoryReplay upgrade(legacy,assets,10,root,[&](auto& s){configure(s,messages);});while(!upgrade.step()){}
            require(upgrade.checkpoint().runtime==checkpointRuntime && upgrade.checkpoint().boundary.empty() && upgrade.checkpoint().journal.ticks==legacy.frame,"Legacy stopped input must upgrade to the exact verified prefix");
            auto resumed=upgrade.take();require(worldMapInputReady(*resumed) && resumed->frame==legacy.frame && !resumed->retainedBoundary,"Legacy checkpoint lost its real input-ready state");
            for(unsigned i=0;i<8;++i)resumed->tick(0x40000U);
            require(resumed->actors->at(0)[FieldActor::x]==67 && resumed->actors->at(0)[FieldActor::y]==84,"Legacy save must continue with one complete original step");
            std::cout<<"Legacy0.1.97 "<<name<<" exact failed-tick state verified; prefix resumed at"<<legacy.frame<<'\n';
        }
        for(const auto name:{"counter","established"}) {
            const auto old=readStoryCheckpoint(std::filesystem::path(argv[3])/(std::string("pc_checkpoint_0_1_98_")+name+".ffs"));
            const auto messages=storyMessages(Bytes::load(root/"msg0.msd"),1);StoryReplay upgrade(old,assets,10,root,[&](auto& s){configure(s,messages);});while(!upgrade.step()){}
            require(upgrade.checkpoint().runtime==checkpointRuntime,"0.1.98 checkpoint version was not upgraded");auto resumed=upgrade.take();
            require(storyStateFingerprint(*resumed)==old.state && resumed->actors->at(0)[FieldActor::x]==70,"0.1.98 completed walking checkpoint changed");
        }
        const auto file=dir/"counter.ffs";const auto good=readStoryCheckpoint(file);
        {
            auto old=good;old.runtime="0.1.249";
            old.boundary="BattleScene retained Spell 409 execution requires its native family owner: formation 42 from Map 524";
            old.journal.clear();
            std::string reason;
            try{StoryReplay replay(old,assets,10,root,[](auto&){});}catch(const std::exception& e){reason=e.what();}
            require(reason=="Legacy shared spell has no failed tick","Archived Eye Gouge stop must require its failed tick");
        }
        {
            std::vector<std::string> failures;
            for(int id=412;id<=419;++id)
                failures.push_back("BattleScene retained Spell "+std::to_string(id)+" execution requires its native family owner: formation 113 from Map 1327");
            failures.push_back("BattleScene retained Native BattleScriptExec retained pc=17262 opcode=56 : Opcode 56 has not been reconstructed: formation 113 from Map 1327");
            failures.push_back("BattleScene retained Native BattleScriptExec retained: Party BSC attack requires its existing parent action");
            failures.push_back("BattleScene retained Native BattleScriptExec retained: Party BSC action requires its existing parent action");
            failures.push_back("ReleaseEffectWork requires the object animation owner finalizer");
            for(const auto& failure:failures) {
                auto old=good;old.runtime="0.1.248";old.boundary=failure;old.journal.clear();
                std::string reason;
                try{StoryReplay replay(old,assets,10,root,[](auto&){});}catch(const std::exception& e){reason=e.what();}
                require(reason=="Legacy scripted ability has no failed tick"||reason=="Legacy Asmodai boundary has no failed tick",
                    "Archived Asmodai stop must require its failed tick");
            }
        }
        rejects([&]{StoryReplay r(good,assets^1,10,root,[](auto&){});},"Changed assets must reject before runtime construction");
        const auto pack=dir/"replay-data";std::filesystem::create_directory(pack);
        {std::ofstream out(pack/"bsc.dat");out<<"gameplay";}
        const auto gameplay=storyReplayDataFingerprint(pack),full=storyAssetFingerprint(pack);
        auto portable=good;portable.assets=full;portable.replayData=gameplay;
        writeStoryCheckpoint(dir/"portable.ffs",portable);
        portable=readStoryCheckpoint(dir/"portable.ffs");
        require(portable.replayData==gameplay,"Portable checkpoint lost its replay data fingerprint");
        {std::ofstream out(pack/"mon0_0.png");out<<"replacement";}{std::ofstream out(pack/"efcimg0_0_0.dat");out<<"replacement";}
        const auto changedArt=storyAssetFingerprint(pack);
        require(changedArt!=full && storyReplayDataFingerprint(pack)==gameplay &&
            storyReplayAssetsMatch(portable,changedArt,gameplay) && !storyReplayAssetsMatch(portable,changedArt,{}),
            "Artwork should affect full evidence identity while portable saves use the replay data identity");
        {std::ofstream out(pack/"bsc.dat");out<<"different";}
        require(!storyReplayAssetsMatch(portable,storyAssetFingerprint(pack),storyReplayDataFingerprint(pack)),
            "Changed battle script data must reject portable saves");
        rejects([&]{StoryReplay r(good,assets,11,root,[](auto&){});},"Changed text metrics must reject");
        auto wrong=good;wrong.state^=1;const auto messages=storyMessages(Bytes::load(root/"msg0.msd"),1);
        rejects([&]{restore(wrong,root,messages);},"Mismatched final state must reject");
        wrong=good;wrong.runtime="future";writeStoryCheckpoint(dir/"future.ffs",wrong);rejects([&]{readStoryCheckpoint(dir/"future.ffs");},"Future runtime must reject");
        {std::ofstream out(file,std::ios::app);out<<"garbage";}rejects([&]{readStoryCheckpoint(file);},"Corruption must reject");
        {std::ofstream out(file,std::ios::trunc);out<<"FFSERAPH_CHECKPOINT 1";}rejects([&]{readStoryCheckpoint(file);},"Truncation must reject");
        writeStoryCheckpoint(file,good);require(readStoryCheckpoint(file).state==good.state,"Atomic overwrite must replace damaged save");
        StoryReplay cancelled(good,assets,10,root,[&](auto& s){configure(s,messages);});cancelled.step(1);rejects([&]{cancelled.take();},"Partial load cannot publish a candidate");
        std::cout<<"Title navigation, independent slots, atomic overwrite, corruption/version/data/layout/state rejection and cancelled candidate ownership pass\n";return 0;
    }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}
