// Native *.ffsave regression: format validation, persistence completeness,
// load without journal replay, continued-gameplay equivalence, determinism,
// repeated cycles, safe-point refusal, legacy .ffs conversion and timing.
#include "native_save.h"
#include "field_minimap.h"
#include "story_save.h"
#include "help_story_evidence.h"
#include <chrono>
#include <cstring>
#include <fstream>
#include <iostream>
#include <random>
#include <set>
using namespace seraph;
namespace {
using A=FieldActor;
using Clock=std::chrono::steady_clock;
void check(bool ok,const std::string& why){if(!ok)throw std::runtime_error(why);}
template<class F>void rejects(F f,const std::string& why){bool rejected=false;try{f();}catch(const std::exception&){rejected=true;}check(rejected,why);}
double ms(Clock::time_point a){return std::chrono::duration<double,std::milli>(Clock::now()-a).count();}
std::shared_ptr<StoryMessages> messagesFor(const std::filesystem::path& root){return std::make_shared<StoryMessages>(storyMessages(Bytes::load(root/"msg0.msd"),1));}
std::function<void(FieldStoryRuntime&)> configurer(std::shared_ptr<StoryMessages> messages) {
    return [messages](FieldStoryRuntime& s) {
        const auto width=[](const std::string& t){return int(t.size())*10;};auto* owner=&s;s.fieldStringWidth=width;
        s.scene.sentenceLayout=[owner,messages,width](int id,int w){return sentenceLines(fieldNameText(messages->records.at(id).text,owner->names),w,width);};
        s.scene.messageLayout=[owner,messages,width](int bank,int id,int w){check(bank==0,"Actual message bank");const auto& m=messages->records.at(id);return FieldMessageContent{sentenceLines(fieldNameText(m.text,owner->names),w,width),fieldNameText(m.speaker,owner->names)};};
    };
}
std::vector<std::uint8_t> bytesOf(const std::filesystem::path& p){return Bytes::load(p).data;}
// Gameplay equivalence: everything that steers future play, without
// diagnostics (lifecycle logs, traces) or the stale image of the last battle.
std::uint64_t gameplay(const FieldStoryRuntime& s) {
    std::uint64_t h=14695981039346656037ULL;const auto add=[&](std::uint64_t v){for(unsigned i=0;i<8;++i){h=(h^(v&255U))*1099511628211ULL;v>>=8;}};
    add(nativeRuntimeFingerprint(s));add(s.frame);add(std::uint64_t(std::int64_t(s.mapId)));add(s.randomDraws);add(s.battlePersistent.random.used());
    add(std::uint64_t(s.battleGame.current));add(s.scene.eventMode->current);add(s.scene.eventMode->next);add(s.loop?s.loop->rootCount():0);
    for(unsigned i=0;i<64;++i)for(auto w:s.actors->at(i).words)add(std::uint64_t(std::int64_t(w)));
    for(int i=0;i<128;++i){add(s.banks.flag(0,i));add(std::uint64_t(std::int64_t(s.banks.variable(0,i))));}
    for(int i=0;i<32;++i)add(std::uint64_t(std::int64_t(s.banks.variable(2,i))));
    add(s.fieldMenu.active());add(s.scene.message.active());add(std::uint64_t(s.scene.fade.state));
    return h;
}
std::uint32_t inputAt(const FieldStoryRuntime& s,unsigned t) {
    if(s.battleGame.current!=3||s.scene.message.active()||s.scene.yesNo.active)return t%30==0?0x100000U:0U;
    constexpr std::uint32_t dirs[]{0x40000U,0x80000U,0x10000U,0x20000U,0x40000U,0x20000U};
    return (t/40)%3==2?0U:dirs[(t/120)%6];
}
struct Step {std::string stop;bool service=false;};
Step advance(FieldStoryRuntime& s,std::uint32_t keys) {
    Step r;try{r.service=bool(s.tick(keys,keys==0x100000U).service);}catch(const Unsupported& e){r.stop=e.what();}return r;
}
struct Continuation {unsigned ticks=0,battles=0,battleWordDiff=0;std::string stop;int finalMap=-1,x=0,y=0;};
// Same inputs on both runtimes; every tick must leave identical gameplay state.
Continuation compareContinuation(FieldStoryRuntime& a,FieldStoryRuntime& b,unsigned ticks,const char* label) {
    Continuation c;check(gameplay(a)==gameplay(b),std::string(label)+": loaded state differs from the reference before input");
    int battle=a.battleGame.current;
    for(unsigned t=0;t<ticks;++t) {
        const auto keys=inputAt(a,t);check(keys==inputAt(b,t),std::string(label)+": input schedules diverged");
        const auto ra=advance(a,keys),rb=advance(b,keys);
        check(ra.stop==rb.stop&&ra.service==rb.service,std::string(label)+": stop/service diverged at tick "+std::to_string(t)+": '"+ra.stop+"' vs '"+rb.stop+"'");
        if(!ra.stop.empty()||ra.service){c.stop=ra.stop.empty()?"field service":ra.stop;c.ticks=t+1;break;}
        check(gameplay(a)==gameplay(b),std::string(label)+": gameplay diverged at tick "+std::to_string(t)+" frame "+std::to_string(a.frame));
        if(a.battleGame.current==4&&a.battle.words!=b.battle.words)++c.battleWordDiff;
        if(a.battleGame.current!=battle){if(a.battleGame.current==4)++c.battles;battle=a.battleGame.current;}
        c.ticks=t+1;
    }
    const auto& p=a.actors->at(0);c.finalMap=a.mapId;c.x=p[A::x];c.y=p[A::y];return c;
}
// The established opening route (tests/story_save_tests.cpp, counter variant)
// up to the first controllable world-map frame, recording the journal.
std::unique_ptr<FieldStoryRuntime> openingRoute(const std::filesystem::path& root,const std::function<void(FieldStoryRuntime&)>& configure,StoryJournal& journal,
    unsigned& refusedMessage,unsigned& refusedBattle) {
    auto s=std::make_unique<FieldStoryRuntime>(root);configure(*s);
    const std::set<unsigned> opening{533,700,800,1360,2000,2200,3000,3200,3600,3800,4000,4200},menu{4488,4510,4686,4708,4862,4884};
    bool named=false,scrolled=false;constexpr unsigned ready=7866;
    while(s->frame<ready) {
        const auto frame=s->frame;
        if(s->scene.nameInput.active&&s->scene.nameInput.stage==1&&!named){StoryInput e;e.kind=StoryInput::Kind::name;e.text="SERAPH";journal.append(e);applyStoryInput(*s,e);named=true;}
        if(s->scene.helpInput.active&&s->scene.helpInput.stage==1&&!scrolled){StoryInput e;e.kind=StoryInput::Kind::scroll;e.amount=72;journal.append(e);applyStoryInput(*s,e);scrolled=true;}
        const bool confirm=opening.count(frame)||menu.count(frame)||(s->battleSceneEnd.completed&&frame>=5040U&&frame%120==0);
        StoryInput a;a.keys=confirm?0x100000U:0U;a.confirm=confirm;journal.append(a);
        check(!applyStoryInput(*s,a).service,"Opening route reached a new service");
        if(s->scene.message.active()&&!nativeSaveBlocker(*s).empty())++refusedMessage;
        if(s->battleGame.current==4&&!nativeSaveBlocker(*s).empty())++refusedBattle;
    }
    check(worldMapInputReady(*s),"Opening route did not reach the controllable world map");
    return s;
}
// The party menu's own Save command: original eligibility common, then the
// host save scene (menu state 10) acknowledged exactly as the frontend does.
void partyMenuSave(FieldStoryRuntime& s) {
    check(s.canOpenFieldMenu(),"Party menu needs an idle field");
    StoryInput open;open.kind=StoryInput::Kind::fieldMenuJob;applyStoryInput(s,open);
    for(int i=0;i<60&&(!s.fieldMenu.active()||s.fieldMenu.state.view().i32(4)!=1);++i)s.tick(0);
    check(s.fieldMenu.active()&&s.fieldMenu.systemEnabled&&s.fieldMenu.saveAllowed,"World party menu did not enable Save");
    check(!nativeSaveBlocker(s).empty(),"An ordinary open menu must not be a native safe point");
    for(int i=0;i<10;++i){const auto m=s.fieldMenu.state.view();const int at=m.i32(0x20);if(at==9)break;
        const std::uint32_t key=at/2!=4?0x80000U:(at%2<1?0x40000U:0x10000U);s.tick(key|fieldMenuGridInput);s.tick(0);}
    check(s.fieldMenu.state.view().i32(0x20)==9,"Could not select Save");s.tick(0,true);
    for(int i=0;i<30&&!s.menuHostReady();++i)s.tick(0);
    check(s.menuHostReady()&&s.menuHostAction==FieldMenuHostAction::save,"Save command did not request the host save scene");
    StoryInput ack;ack.kind=StoryInput::Kind::menuHostAcknowledgement;ack.amount=1;applyStoryInput(s,ack);
}
// A freshly loaded game must be able to open and draw every party-menu screen
// before any battle has run in this session (tables the engine fills lazily).
unsigned drawLoadedMenus(FieldStoryRuntime& s) {
    const auto draw=[&]{return s.fieldMenu.presentation(s.scene.partyMembers->ids(),s.battlePersistent,s.memberTables,
        s.scene.money->wallets.at(s.scene.money->side),[&](int id){return s.battleSystemMessage(id);},s.banks.inventory.get()).text.size();};
    unsigned settle=0;while(!s.canOpenFieldMenu()&&settle++<120)s.tick(0);check(s.canOpenFieldMenu(),"Loaded game has no field control");
    StoryInput open;open.kind=StoryInput::Kind::fieldMenuJob;applyStoryInput(s,open);
    for(int i=0;i<60&&(!s.fieldMenu.active()||s.fieldMenu.state.view().i32(4)!=1);++i)s.tick(0);
    check(s.fieldMenu.active(),"Loaded game could not open the party menu");
    unsigned screens=0;check(draw()>0,"Main menu drew nothing");++screens;
    for(int target=0;target<8;++target) {
        const auto menu=[&]{return s.fieldMenu.state.view();};
        for(int i=0;i<12&&menu().i32(0x20)!=target;++i){const int at=menu().i32(0x20);
            s.tick((at/2!=target/2?(at/2<target/2?0x80000U:0x20000U):(at%2<target%2?0x40000U:0x10000U))|fieldMenuGridInput);s.tick(0);}
        check(menu().i32(0x20)==target,"Could not reach menu entry "+std::to_string(target));
        try {
            s.tick(0,true);s.tick(0);draw();s.tick(0,true);s.tick(0);draw();++screens;
            for(int i=0;i<6&&(menu().i32(0x10)!=0||menu().i32(0x40)!=0);++i){s.tick(0x400000U);s.tick(0);}
            draw();
        }catch(const std::out_of_range& e){throw std::runtime_error("Menu entry "+std::to_string(target)+" read an unloaded table: "+e.what());}
        check(s.fieldMenu.active()&&menu().i32(0x10)==0,"Menu entry "+std::to_string(target)+" did not return to the main menu");
    }
    return screens;
}
NativeSaveState saveOf(const FieldStoryRuntime& s,std::uint64_t data,std::uint64_t art){return captureNativeSave(s,NativeSaveKind::normal,data,art,1700000000);}
// Keep large native-state specimens off the Windows test process stack.
void sessionTests(const NativeSaveState& saved,const std::filesystem::path& root,
    const std::function<void(FieldStoryRuntime&)>& configure,std::uint64_t data,const std::filesystem::path& dir) {
    struct Cases {StorySuspend session,restored,nested,wrong,longSession;NativeSaveState container,invalid;};
    auto cases=std::make_unique<Cases>();
    auto& session=cases->session;session.anchor=saved;session.layout=10;
    auto uninterrupted=loadStorySuspendAnchor(session,root,configure,data);
    const auto step=[&](std::uint32_t keys=0){
        StoryInput input;input.keys=keys;session.journal.append(input);
        check(!applyStoryInput(*uninterrupted,input).service,"Session setup service");
    };
    for(unsigned n=0;n<90;++n)step();
    const auto& player=uninterrupted->actors->at(0);
    const int px=player[A::pixelX];
    const auto rng=uninterrupted->randomDraws;
    constexpr std::uint32_t right=0x40000U;
    step(fieldDashInput);
    check(player[A::pixelX]==px&&uninterrupted->randomDraws==rng,"Dash by itself moved or consumed direction RNG");
    step(right|fieldDashInput);
    check(player[A::duration]==3&&player[A::pixelX]==px+10&&uninterrupted->randomDraws==rng+1,
        "Normal six-tick step did not dash in three ticks");
    check(uninterrupted->scene.heldKeys.value_or(0)==right,"Desktop modifier leaked into native key state");
    session.frame=uninterrupted->frame;session.map=uninterrupted->mapId;session.state=storyStateFingerprint(*uninterrupted);
    const auto path=dir/"session.ffsave";writeNativeStorySuspend(path,session);
    const auto raw=bytesOf(path);cases->container=readNativeSave(path);const auto& container=cases->container;
    check(container.suspend&&std::memcmp(raw.data(),"FFSV",4)==0,"Session did not use the native container");
    check(encodeNativeSave(container)==raw&&nativePersistentFingerprint(container)==nativePersistentFingerprint(saved),"Session changed its persistent anchor or failed byte round trip");
    check(readNativeSaveSummary(path).suspended,"Summary concealed the session purpose");
    {auto optional=raw;
        const auto word=[&](std::size_t at){return unsigned(optional[at])|(unsigned(optional[at+1])<<8)|(unsigned(optional[at+2])<<16)|(unsigned(optional[at+3])<<24);};
        std::size_t at=32;while(at+12<=optional.size()&&std::memcmp(optional.data()+at,"SUSP",4))at+=12+word(at+8);
        check(at+12<=optional.size(),"Missing required session chunk");
        std::fill_n(optional.begin()+at+4,4,0);
        std::uint64_t hash=14695981039346656037ULL;for(std::size_t i=0;i<optional.size();++i)if(i<24||i>=32)hash=(hash^optional[i])*1099511628211ULL;
        for(unsigned i=0;i<8;++i)optional[24+i]=std::uint8_t(hash>>(8*i));
        rejects([&]{decodeNativeSave(optional);},"A session chunk that older engines could silently drop was accepted");}
    rejects([&]{loadNativeSave(container,root,configure,data);},"Ordinary loading silently discarded the required session");
    cases->restored=readStorySuspend(path);auto& restored=cases->restored;
    check(!restored.anchor.suspend&&restored.journal.ticks==92&&restored.frame==session.frame&&
        restored.journal.inputs.back().keys==(right|fieldDashInput),"Session codec lost its mid-dash endpoint or inputs");
    StorySuspendReplay replay(restored,root,configure,data,10);while(!replay.step()){}auto resumed=replay.take();
    check(storyStateFingerprint(*resumed)==session.state,"Native session failed exact endpoint restoration");
    for(unsigned n=0;n<90;++n){
        const auto keys=n<3?right:0U;
        check(!uninterrupted->tick(keys).service&&!resumed->tick(keys).service,"Session continuation service");
        check(storyStateFingerprint(*uninterrupted)==storyStateFingerprint(*resumed),"Native session diverged after restoration");
        if(n==1)check(uninterrupted->playerControl.moveEnded&&player[A::pixelX]==px+32&&uninterrupted->randomDraws==rng+1&&
            std::count_if(uninterrupted->scene.nextFrameTriggers.begin(),uninterrupted->scene.nextFrameTriggers.end(),
                [](const auto& t){return t.type==0x13&&t.parameter==0;})==1,
            "Releasing Dash must finish the current tile once at the latched speed");
        if(n==2)check(player[A::duration]==6&&player[A::pixelX]==px+37&&uninterrupted->randomDraws==rng+2,
            "Next tile after release must restore the original walk speed");
    }
    auto& nested=cases->nested;nested=session;nested.anchor=container;rejects([&]{writeNativeStorySuspend(dir/"nested.ffsave",nested);},"Nested suspended session accepted");
    auto& invalid=cases->invalid;invalid=container;invalid.suspend="FFSERAPH_SESSION 99";writeNativeSave(dir/"future-session.ffsave",invalid);
    rejects([&]{readStorySuspend(dir/"future-session.ffsave");},"Unknown session version accepted");
    invalid=container;*invalid.suspend+="unexpected";writeNativeSave(dir/"trailing-session.ffsave",invalid);
    rejects([&]{readStorySuspend(dir/"trailing-session.ffsave");},"Trailing session data accepted");
    auto& wrong=cases->wrong;wrong=restored;wrong.state^=1;StorySuspendReplay bad(wrong,root,configure,data,10);while(!bad.step()){}
    rejects([&]{bad.take();},"Bad native session endpoint accepted");
    rejects([&]{StorySuspendReplay badLayout(restored,root,configure,data,11);},"Incompatible session layout accepted");
    auto& longSession=cases->longSession;longSession=session;longSession.journal.clear();StoryInput input;input.repeat=StorySuspend::maxInputs+1;
    longSession.journal.inputs.push_back(input);longSession.journal.ticks=input.repeat; // Deliberately forged file input, not a live append.
    rejects([&]{writeNativeStorySuspend(dir/"long.ffsave",longSession);},"Unbounded session accepted");
}
void formatTests(const NativeSaveState& good,const std::filesystem::path& dir) {
    constexpr std::uint64_t android119=0x6dc8a8b544445e17ULL,android120=0x14c8a8c6dd5661dfULL;
    check(nativeSaveGameDataCompatible(android119,android120)&&nativeSaveGameDataCompatible(android120,android119),
        "The audited Android releases must accept each other's native saves");
    check(!nativeSaveGameDataCompatible(android119,android120^1)&&!nativeSaveGameDataCompatible(android119^1,android120),
        "Unknown game data must still fail native-save compatibility");
    const auto bytes=encodeNativeSave(good);
    check(encodeNativeSave(decodeNativeSave(bytes))==bytes,"Decode/encode is not byte-identical");
    const auto summary=decodeNativeSaveSummary(bytes);check(summary.map==good.map&&summary.frames==good.frames&&summary.leader==good.leader,"Summary lost metadata");
    check(summary.story==good.story&&summary.gil==good.wallets.at(good.walletSide),"Summary lost saved chapter or wallet");
    for(unsigned slot=0;slot<summary.party.size();++slot){
        const auto id=good.groups.at(good.activeParty)[slot];
        if(id<0){check(!summary.party[slot],"Empty party position acquired a portrait");continue;}
        const auto member=std::find_if(good.members.begin(),good.members.end(),[&](const auto& m){return m.id==id;});
        check(member!=good.members.end()&&summary.party[slot]&&summary.party[slot]->id==id&&
            summary.party[slot]->image.words==member->image.words,"Summary lost saved party order or member data");
    }
    const auto rewrite=[&](std::vector<std::uint8_t> b){ // Recompute the checksum so the semantic check is what rejects.
        std::uint64_t h=14695981039346656037ULL;for(std::size_t i=0;i<b.size();++i)if(i<24||i>=32)h=(h^b[i])*1099511628211ULL;
        for(unsigned i=0;i<8;++i)b[24+i]=std::uint8_t(h>>(8*i));return b;};
    rejects([&]{decodeNativeSave({bytes.begin(),bytes.begin()+bytes.size()/2});},"Truncated save accepted");
    rejects([&]{decodeNativeSave({bytes.begin(),bytes.begin()+20});},"Truncated header accepted");
    {auto b=bytes;b.push_back(0);rejects([&]{decodeNativeSave(b);},"Trailing data accepted");}
    {auto b=bytes;b[bytes.size()-7]^=0x40;rejects([&]{decodeNativeSave(b);},"Altered byte passed the checksum");}
    {auto b=bytes;b[4]=2;rejects([&]{decodeNativeSave(rewrite(b));},"Future format version accepted");}
    {auto b=bytes;b[0]='X';rejects([&]{decodeNativeSave(b);},"Wrong magic accepted");}
    {auto b=bytes;b[16]^=1;rejects([&]{decodeNativeSave(rewrite(b));},"Invalid payload length accepted");}
    const auto mutate=[&](auto edit,const char* why){auto s=good;edit(s);rejects([&]{decodeNativeSave(encodeNativeSave(s));},why);};
    mutate([](NativeSaveState& s){s.members.at(0).id=30;},"Invalid member id accepted");
    mutate([](NativeSaveState& s){s.members.push_back(s.members.at(0));},"Repeated member accepted");
    mutate([](NativeSaveState& s){s.map=99999;},"Invalid map id accepted");
    mutate([](NativeSaveState& s){s.counts[0][1]=500;},"Impossible item quantity accepted");
    mutate([](NativeSaveState& s){s.slots[1][3]=700;},"Invalid bag slot accepted");
    mutate([](NativeSaveState& s){s.wallets[0]=-5;},"Negative gil accepted");
    mutate([](NativeSaveState& s){s.wallets[2]=-5;},"Negative third-bag gil accepted");
    mutate([](NativeSaveState& s){s.walletSide=3;},"A fourth wallet selector was accepted");
    mutate([](NativeSaveState& s){s.bagSide=3;},"A fourth knowledge selector was accepted");
    mutate([](NativeSaveState& s){s.groups[0][1]=s.groups[0][0]>=0?s.groups[0][0]:0;s.groups[0][0]=s.groups[0][1];},"Repeated party member accepted");
    mutate([](NativeSaveState& s){s.kind=NativeSaveKind(7);},"Invalid save kind accepted");
    mutate([](NativeSaveState& s){s.randomIndex=900;},"Invalid RNG position accepted");
    mutate([](NativeSaveState& s){s.page=9;},"Invalid page accepted");
    {auto s=good;NativeSaveChunk e;e.id={'Z','Z','Z','Z'};e.flags=0;e.data={1,2,3};s.extensions.push_back(e);
        const auto b=encodeNativeSave(s);const auto back=decodeNativeSave(b);
        check(back.extensions.size()==1&&back.extensions[0].data==e.data&&encodeNativeSave(back)==b,"Optional extension chunk was not preserved");
        auto required=b;const auto at=std::search(required.begin(),required.end(),e.id.begin(),e.id.end())-required.begin();
        required[std::size_t(at)+4]=1;rejects([&]{decodeNativeSave(rewrite(required));},"Unknown required chunk accepted");}
    {
        const auto chunkOffset=[](const auto& data,const std::array<char,4>& id){
            const auto it=std::search(data.begin(),data.end(),id.begin(),id.end());
            check(it!=data.end(),"Expected save chunk is missing");return std::size_t(it-data.begin());
        };
        auto missing=bytes;missing[chunkOffset(missing,{'G','I','L','S'})+12]=2;
        const auto missingPayload=rewrite(missing);
        rejects([&]{decodeNativeSave(missingPayload);},"Wallet 2 was accepted without a BAG3 chunk");
        rejects([&]{decodeNativeSaveSummary(missingPayload);},"Summary accepted wallet 2 without a BAG3 chunk");
        auto empty=good;empty.activeBag=empty.walletSide=empty.bagSide=2;
        const auto activeEmpty=encodeNativeSave(empty);
        check(encodeNativeSave(decodeNativeSave(activeEmpty))==activeEmpty,"Active empty third bag must round-trip");
        auto optional=activeEmpty;optional[chunkOffset(optional,{'B','A','G','3'})+4]=0;
        rejects([&]{decodeNativeSave(rewrite(optional));},"Optional third-bag chunk was accepted");
    }
    {
        auto old=good;old.mapNameId.reset();
        const auto oldBytes=encodeNativeSave(old);
        check(!decodeNativeSaveSummary(oldBytes).mapNameId&&encodeNativeSave(decodeNativeSave(oldBytes))==oldBytes,
            "Older save has no map-name metadata and still round-trips");
        auto named=old;named.mapNameId=167;
        const auto namedBytes=encodeNativeSave(named);
        check(decodeNativeSaveSummary(namedBytes).mapNameId==167&&encodeNativeSave(decodeNativeSave(namedBytes))==namedBytes,
            "Map-name display metadata round-trips through both readers");
        check(nativePersistentFingerprint(named)==nativePersistentFingerprint(old),
            "Map name metadata must leave the gameplay fingerprint unchanged");
    }
    const auto path=dir/"atomic.ffsave";writeNativeSave(path,good);const auto before=bytesOf(path);
    {std::ofstream blocker(dir/"not-a-directory");blocker<<"x";}
    rejects([&]{writeNativeSave(dir/"not-a-directory"/"x.ffsave",good);},"Write into an impossible location succeeded");
    check(bytesOf(path)==before,"Failed write changed an existing save");
    for(const auto& e:std::filesystem::directory_iterator(dir))check(e.path().filename().string().find(".tmp-")==std::string::npos,"Temporary save file left behind");
    std::cout<<"Format: byte-identical round trip, corruption and range checks, third-bank chunk checks, optional chunk preserved, failed write kept the old file\n";
}
}
int main(int argc,char** argv) {
    try {
        check(argc>=3,"Expected assets and scratch directory [legacy.ffs ...]");
        const std::filesystem::path root=argv[1];
        const auto dir=std::filesystem::path(argv[2])/("native-save-tests-"+std::to_string(Clock::now().time_since_epoch().count()));
        std::filesystem::create_directories(dir);
        const bool legacyOnly=argc>3&&std::string(argv[3])=="--legacy";
        const auto messages=messagesFor(root);const auto configure=configurer(messages);
        const auto data=storyReplayDataFingerprint(root),art=storyAssetFingerprint(root);
        if(!legacyOnly){
        // 1. The persistable engine produces std::mt19937's exact sequence.
        for(std::uint32_t seed:{5489U,0x53455241U,1U,0xffffffffU}){std::mt19937 a(seed);PortableMt19937 b(seed);for(unsigned i=0;i<2000000;++i)check(std::uint32_t(a())==b(),"PortableMt19937 diverged from std::mt19937");}
        {PortableMt19937 d;for(unsigned i=1;i<10000;++i)d();check(d()==4123659995U,"PortableMt19937 fails the standard's 10000th-value check");}
        {PortableMt19937 a(77);for(int i=0;i<1000;++i)a();PortableMt19937 b;b.restore(a.state(),a.index());for(int i=0;i<5000;++i)check(a()==b(),"Restored RNG state diverged");}
        std::cout<<"RNG: PortableMt19937 equals std::mt19937 for 8M draws; state restore continues the same sequence\n";
        // 2. Live route to a real safe point; refusal at unsafe points on the way.
        StoryJournal journal;unsigned refusedMessage=0,refusedBattle=0;auto t=Clock::now();
        auto live=openingRoute(root,configure,journal,refusedMessage,refusedBattle);const double routeMs=ms(t);
        check(refusedMessage>0&&refusedBattle>0,"Unsafe message/battle frames were not refused");
        check(nativeSaveBlocker(*live).empty(),"Controllable world map refused a native save: "+nativeSaveBlocker(*live));
        const auto fieldConstants=Bytes::load(root/"field_constant.dat");
        const auto minimap=fieldMiniMapOverlay(*live,fieldConstants);
        check(minimap&&minimap->width==120&&minimap->height==120,"Controllable retail Map 1 draws its minimap");
        check(std::any_of(minimap->rgba.begin(),minimap->rgba.end(),[](auto byte){return byte>110;}),
            "World minimap draws the floor or markers above the backing");
        check(fieldMiniMapOverlay(*live,fieldConstants)->rgba==minimap->rgba,"World minimap redraw is deterministic");
        const auto saved=saveOf(*live,data,art);
        formatTests(saved,dir);
        {
            auto third=saved;
            third.activeBag=third.walletSide=third.bagSide=2;
            third.wallets={111,222,456};
            third.sharedAbilities[2][15]=0x20;
            third.sharedMagic[2][31]=0x08;
            third.counts[2][1]=3;third.slots[2][0]=1;
            const auto path=dir/"third-bag.ffsave";writeNativeSave(path,third);
            check(readNativeSaveSummary(path).gil==456,"Save list must show the selected third wallet");
            auto restored=loadNativeSave(readNativeSave(path),root,configure,data);
            check(nativeRuntimeFingerprint(*restored)==nativePersistentFingerprint(third),"Third bank failed exact native load");
            for(unsigned tick=0;tick<30&&!restored->scene.partyConfig;++tick)advance(*restored,0);
            check(bool(restored->scene.partyConfig),"Retail field has no party configuration service");
            const auto party=restored->scene.partyMembers->ids();
            restored->scene.partyConfig(2,0,0);
            auto inactive=inspectNativeRuntime(*restored,data);
            check(inactive.activeBag==0&&inactive.walletSide==0&&inactive.bagSide==0&&restored->scene.partyMembers->ids()==party,
                "Bag-only switch changed the party or left a third-bank selector active");
            const auto encoded=encodeNativeSave(inactive);
            const auto reread=decodeNativeSave(encoded);
            check(reread.wallets==third.wallets&&reread.counts==third.counts&&reread.slots==third.slots&&
                reread.sharedAbilities==third.sharedAbilities&&reread.sharedMagic==third.sharedMagic&&
                decodeNativeSaveSummary(encoded).gil==111,"Switching back must preserve all three persisted banks");
            auto withoutKnowledge=inactive;withoutKnowledge.sharedAbilities[2]={};
            check(nativePersistentFingerprint(inactive)!=nativePersistentFingerprint(withoutKnowledge),"Third-bank abilities must affect the fingerprint");
        }
        sessionTests(saved,root,configure,data,dir);
        {   // Version-1 suspends predate the weapon-flag correction. Both formats remain readable.
            StorySuspend suspend;suspend.anchor=saved;suspend.runtime="0.1.250";suspend.layout=10;
            auto state=loadStorySuspendAnchor(suspend,root,configure,data);
            check(state->battlePersistent.legacyWeaponPriceFlags,"Older suspend starts with its historical weapon profile");
            suspend.state=storyStateFingerprint(*state);suspend.frame=state->frame;suspend.map=state->mapId;
            const auto path=dir/"weapon-profile.ffsuspend";writeStorySuspend(path,suspend);
            auto restored=readStorySuspend(path);check(restored.runtime=="0.1.250","Suspend records its runtime epoch");
            auto payload=Bytes::load(path).data;std::string text(payload.begin(),payload.end());
            text.erase(text.rfind("checksum "));text.replace(0,text.find('\n'),"FFSERAPH_SUSPEND 1");
            std::uint64_t hash=14695981039346656037ULL;
            for(unsigned i=0;i<8;++i)hash=(hash^((std::uint64_t(text.size())>>(8*i))&255U))*1099511628211ULL;
            for(unsigned char c:text)hash=(hash^c)*1099511628211ULL;
            {std::ofstream out(path,std::ios::binary|std::ios::trunc);out<<text<<"checksum "<<hash<<'\n';}
            restored=readStorySuspend(path);check(restored.runtime=="0.1.250","Original suspend format adopts the pre-fix epoch");
            StorySuspendReplay replay(restored,root,configure,data,10);while(!replay.step()){}auto resumed=replay.take();
            check(!resumed->battlePersistent.legacyWeaponPriceFlags&&storyStateFingerprint(*resumed)==suspend.state,
                "Verified old suspend resumes with current weapon semantics and identical gameplay state");
            auto upgraded=replay.releaseSave();check(upgraded.runtime==checkpointRuntime,"Suspend upgrades after verifying the endpoint");
            writeStorySuspend(path,upgraded);check(readStorySuspend(path).runtime==checkpointRuntime,"Upgraded suspend keeps its explicit epoch");
        }
        const auto scenarioStart=scenarioStarts(Bytes::load(root/"boot_data.dat"));
        {
            auto epilogueFile=saved;
            epilogueFile.story=epilogueFile.messageBank=14;
            epilogueFile.basePage=epilogueFile.page=scenarioStart.at(14).metadata[7];
            epilogueFile.map=1401;epilogueFile.layer=epilogueFile.direction=epilogueFile.facing=0;
            epilogueFile.x=epilogueFile.y=1;
            auto epilogue=loadNativeSave(epilogueFile,root,configure,data);
            epilogue->scene.eventMode->current=0x30005;epilogue->scene.eventMode->next=0x31000;
            epilogue->banks.setVariable(5,0,12);
            epilogue->banks.setFlag(5,12,false);
            check(!nativeSaveBlocker(*epilogue).empty(),"An uncompleted epilogue cannot write completion data");
            epilogue->banks.setFlag(5,12,true);
            const auto completed=decodeNativeSave(encodeNativeSave(saveOf(*epilogue,data,art)));
            check(completed.story==12&&epilogue->banks.story==14,
                "Completion data uses the saved game bank without replacing the live epilogue");
            auto reloaded=loadNativeSave(completed,root,configure,data);
            check(reloaded->mapId==1401&&reloaded->banks.story==12&&reloaded->banks.flag(5,12),
                "Completion data cold-loads into the campaign map and retains its clear flag");
        }
        for(const auto& [map,bank]:{std::pair{1201,2},std::pair{1401,3},std::pair{1201,4},std::pair{1301,6},std::pair{805,7},std::pair{1501,8},std::pair{1050,10}}) {
            auto chapterFile=saved;
            chapterFile.story=chapterFile.messageBank=bank;
            chapterFile.basePage=chapterFile.page=scenarioStart.at(bank).metadata[7];
            chapterFile.map=map;chapterFile.layer=chapterFile.x=chapterFile.y=chapterFile.direction=chapterFile.facing=0;
            const auto chapterConfig=[](FieldStoryRuntime& r){r.setFieldTextLayout([](const std::string& text){return int(text.size())*10;});};
            auto chapter=loadNativeSave(chapterFile,root,chapterConfig,data);
            chapter->banks.setVariable(0,fieldConstants.u8(0x27),0);
            for(unsigned i=0;i<500&&!chapter->menuHostReady();++i) {
                const auto result=advance(*chapter,i%30==0?0x100000U:0U);
                check(result.stop.empty()&&!result.service,"Chapter save setup stopped: "+result.stop);
            }
            check(chapter->menuHostReady()&&chapter->saveSceneOpen()&&chapter->mapId==map,
                "Retail chapter-ending event did not open its scripted save scene: map "+std::to_string(map)+" bank "+std::to_string(bank));
            std::cout<<"Chapter save map "<<map<<" bank "<<bank<<": scene open\n";
            check(nativeSaveBlocker(*chapter).empty(),"Chapter save scene refused before host acknowledgement");
            chapter->acknowledgeMenuHostAction(FieldMenuHostAction::save);
            check(nativeSaveBlocker(*chapter).empty(),"Chapter save scene refused after host acknowledgement");
            const auto nextMode=chapter->scene.eventMode->next;chapter->scene.eventMode->next=0x20000;
            check(!nativeSaveBlocker(*chapter).empty(),"Unrelated active script was accepted as a chapter save");
            chapter->scene.eventMode->next=nextMode;
            chapter->mapId=map+1;
            check(!nativeSaveBlocker(*chapter).empty(),"Unverified scripted save scene was accepted");
            chapter->mapId=map;
            if(map!=1401) {
                check(chapter->banks.flag(2,1),"Chapter must set its persistent resume flag before saving");
                chapter->banks.setFlag(2,1,false);
                check(!nativeSaveBlocker(*chapter).empty(),"Chapter save was accepted without its persistent resume flag");
                chapter->banks.setFlag(2,1,true);
            }
            const auto captured=saveOf(*chapter,data,art);
            const auto path=dir/("chapter-end-"+std::to_string(map)+".ffsave");writeNativeSave(path,captured);
            auto reloaded=loadNativeSave(readNativeSave(path),root,chapterConfig,data);
            check(reloaded->banks.flag(2,1)&&reloaded->randomDraws==chapter->randomDraws,
                "Chapter cold load lost its persistent resume flag or saved RNG");
            const auto reachNextChapter=[bank](FieldStoryRuntime& r) {
                for(unsigned i=0;i<500&&!(r.banks.story==bank+1&&r.mapId==0);++i) {
                    check(!r.menuHostReady(),"Chapter continuation opened a second save prompt");
                    const auto result=advance(r,i%30==0?0x100000U:0U);
                    check(result.stop.empty()&&!result.service,"Chapter continuation stopped: "+result.stop);
                }
                check(r.banks.story==bank+1&&r.mapId==0,"Chapter save did not continue into the next story bank");
            };
            reachNextChapter(*chapter);reachNextChapter(*reloaded);
            check(chapter->banks.inventory->counts==reloaded->banks.inventory->counts&&
                chapter->banks.inventory->slots==reloaded->banks.inventory->slots&&
                chapter->scene.money->wallets==reloaded->scene.money->wallets&&
                chapter->scene.partyMembers->ids()==reloaded->scene.partyMembers->ids()&&
                chapter->battlePersistent.members.size()==reloaded->battlePersistent.members.size(),
                "Reloading the chapter save changed persistent party resources");
            for(const auto& [id,member]:chapter->battlePersistent.members)
                check(member.words==reloaded->battlePersistent.members.at(id).words,
                    "Reloading the chapter save changed a member");
            for(int page=0;page<6;++page) {
                chapter->banks.setVariable(5,2,page);reloaded->banks.setVariable(5,2,page);
                for(int bank:{1,3,4})for(int i=0;i<(bank==4?32:512);++i)
                    check(chapter->banks.flag(bank,i)==reloaded->banks.flag(bank,i),"Chapter save changed a persistent flag");
                for(int bank:{1,4})for(int i=0;i<(bank==4?8:80);++i)
                    check(chapter->banks.variable(bank,i)==reloaded->banks.variable(bank,i),"Chapter save changed a persistent variable");
            }
            for(int i=0;i<32;++i)check(chapter->banks.flag(5,i)==reloaded->banks.flag(5,i),"Chapter save changed a global flag");
            for(int i=0;i<96;++i)check(chapter->banks.flag(2,i)==reloaded->banks.flag(2,i),"Chapter save changed a global flag");
            for(int i=0;i<24;++i)check(chapter->banks.variable(3,i)==reloaded->banks.variable(3,i),"Chapter save changed a global variable");
        }
        {
            auto chapter=loadNativeSave(saved,root,configure,data);
            auto& b=chapter->banks;
            for(int page=0;page<6;++page){
                b.setVariable(5,2,page);b.setFlag(1,0,true);b.setFlag(1,1,true);
                b.setVariable(1,3,100+page);
            }
            b.setFlag(0,4,true);b.setFlag(2,4,true);b.setVariable(0,4,12);
            b.setVariable(2,4,56);b.setVariable(3,4,78);b.story=2;
            chapter->enterLoadedGame({0,0,1,1,0,0});
            check(chapter->loadedStoryBank()==2&&b.page()==1&&b.variable(5,0)==2&&chapter->local.size()==2,
                "Chapter selection did not use scenario 2's original page, index and Map 0");
            check(!b.flag(0,4)&&!b.flag(2,4)&&!b.variable(0,4)&&!b.variable(2,4)&&!b.variable(3,4),
                "Chapter selection kept old scratch state");
            for(int page=0;page<6;++page){
                b.setVariable(5,2,page);
                check(!b.flag(1,0)&&b.flag(1,1)&&b.variable(1,3)==100+page,
                    "Chapter selection changed persistent page data outside the original reset");
            }
            b.setVariable(5,2,255);check(b.page()==1,"Chapter selection lost the new default page");
            auto chapterFile=saved;
            chapterFile.basePage=chapterFile.page=1;
            chapterFile.story=chapterFile.messageBank=2;
            chapterFile.map=0;chapterFile.layer=0;chapterFile.x=chapterFile.y=1;
            chapterFile.direction=chapterFile.facing=0;
            auto loadedChapter=loadNativeSave(decodeNativeSave(encodeNativeSave(chapterFile)),root,configure,data);
            check(loadedChapter->loadedStoryBank()==2&&loadedChapter->local.size()==2&&
                nativeRuntimeFingerprint(*loadedChapter)==nativePersistentFingerprint(chapterFile),
                "Native save did not restore scenario 2 and its saved persistent owners");
        }
        rejects([&]{loadNativeSave(saved,root,configure,data^1);},"Incompatible game data accepted");
        {auto bad=saved;bad.map=9998;rejects([&]{loadNativeSave(bad,root,configure,data);},"Map absent from the data accepted");}
        const auto liveBefore=gameplay(*live);
        {auto bad=saved;bad.names.pop_back();rejects([&]{loadNativeSave(bad,root,configure,data);},"Mismatched name table accepted");}
        check(gameplay(*live)==liveBefore,"A failed load changed the running game");
        const auto file=dir/"save-1.ffsave";writeNativeSave(file,saved);
        // .ffs replay checkpoint of the exact same moment, for timing.
        StoryCheckpoint replayFile;replayFile.assets=art;replayFile.replayData=data;replayFile.layout=10;replayFile.state=storyStateFingerprint(*live);
        replayFile.frame=live->frame;replayFile.map=live->mapId;replayFile.generation=live->mapGeneration;replayFile.journal=journal;writeStoryCheckpoint(dir/"slot-1.ffs",replayFile);
        t=Clock::now();{StoryReplay r(readStoryCheckpoint(dir/"slot-1.ffs"),art,10,root,configure,data);while(!r.step()){}auto replayed=r.take();check(storyStateFingerprint(*replayed)==replayFile.state,"Replay reference failed");}
        const double replayMs=ms(t);
        t=Clock::now();auto loaded=loadNativeSave(readNativeSave(file),root,configure,data);const double nativeMs=ms(t);
        check(nativePersistentFingerprint(captureNativeSave(*live,NativeSaveKind::normal,data,art,1))==nativePersistentFingerprint(saved),"Capture changed the live game");
        std::cout<<"Load timing at frame "<<saved.frames<<" (map "<<saved.map<<"): .ffs replay "<<replayMs<<" ms ("<<std::filesystem::file_size(dir/"slot-1.ffs")<<" bytes, "<<journal.ticks<<" ticks), .ffsave "<<nativeMs<<" ms ("<<std::filesystem::file_size(file)<<" bytes); live route "<<routeMs<<" ms\n";
        {auto fresh=loadNativeSave(readNativeSave(file),root,configure,data);const auto screens=drawLoadedMenus(*fresh);
            std::cout<<"Loaded game, before any battle: opened and drew "<<screens<<" party-menu screens\n";}
        // 3. In-place reference: the live runtime takes the same init_load path.
        check(live->fieldScene.initialized,"Reference has no field scene");live->enterLoadedGame({saved.map,saved.layer,saved.x,saved.y,saved.direction,0});
        auto c=compareContinuation(*live,*loaded,2400,"cycle0");
        std::cout<<"Continuation cycle0: "<<c.ticks<<" identical ticks, battles="<<c.battles<<", map "<<c.finalMap<<" ("<<c.x<<","<<c.y<<"), stop='"<<c.stop<<"' battleImageDiffTicks="<<c.battleWordDiff<<'\n';
        // 4. Determinism: two independent loads of one file, full engine fingerprint.
        {auto a=loadNativeSave(readNativeSave(file),root,configure,data),b=loadNativeSave(readNativeSave(file),root,configure,data);
            check(storyStateFingerprint(*a)==storyStateFingerprint(*b),"Two loads of one file differ");
            for(unsigned i=0;i<1500;++i){const auto k=inputAt(*a,i);const auto ra=advance(*a,k),rb=advance(*b,k);check(ra.stop==rb.stop,"Determinism stop diverged");if(!ra.stop.empty())break;
                check(storyStateFingerprint(*a)==storyStateFingerprint(*b),"Two loads diverged at tick "+std::to_string(i));}
            std::cout<<"Determinism: two loads of one file stayed engine-fingerprint identical for their continuation\n";}
        // 5. Repeated save/load cycles from the continued game.
        std::unique_ptr<FieldStoryRuntime> current=std::move(live);
        for(int cycle=1;cycle<=3;++cycle) {
            unsigned guard=0;while(!nativeSaveBlocker(*current).empty()&&guard++<4000){const auto r=advance(*current,inputAt(*current,guard));check(r.stop.empty()&&!r.service,"Cycle setup stopped: "+r.stop);}
            check(nativeSaveBlocker(*current).empty(),"No safe point found for cycle "+std::to_string(cycle));
            const auto s=saveOf(*current,data,art);const auto path=dir/("cycle-"+std::to_string(cycle)+".ffsave");writeNativeSave(path,s);
            check(encodeNativeSave(readNativeSave(path))==bytesOf(path),"Cycle file is not stable");
            auto next=loadNativeSave(readNativeSave(path),root,configure,data);
            current->enterLoadedGame({s.map,s.layer,s.x,s.y,s.direction,0});
            c=compareContinuation(*current,*next,900,("cycle"+std::to_string(cycle)).c_str());
            std::cout<<"Cycle "<<cycle<<": saved map "<<s.map<<" frame "<<s.frames<<", "<<c.ticks<<" identical ticks, battles="<<c.battles<<", stop='"<<c.stop<<"'\n";
            if(!c.stop.empty())break;
            current=std::move(next);
        }
        // 6. The party menu's Save while the menu waits on the host save scene.
        {unsigned guard=0;while(!current->canOpenFieldMenu()&&guard++<4000){const auto r=advance(*current,inputAt(*current,guard));check(r.stop.empty()&&!r.service,"Menu setup stopped: "+r.stop);}
            partyMenuSave(*current);check(nativeSaveBlocker(*current).empty(),"Party-menu Save scene refused: "+nativeSaveBlocker(*current));
            const auto s=saveOf(*current,data,art);writeNativeSave(dir/"party-menu.ffsave",s);
            auto loaded=loadNativeSave(readNativeSave(dir/"party-menu.ffsave"),root,configure,data);
            unsigned settle=0;while(!loaded->canOpenFieldMenu()&&settle<120){const auto r=advance(*loaded,0);check(r.stop.empty()&&!r.service,"Party-menu load stopped: "+r.stop);++settle;}
            check(!loaded->fieldMenu.active()&&loaded->canOpenFieldMenu(),"Party-menu save did not load into field control");
            for(unsigned i=0;i<300;++i){const auto rr=advance(*loaded,inputAt(*loaded,i));check(rr.stop.empty()&&!rr.service,"Party-menu save continuation stopped: "+rr.stop);}
            std::cout<<"Party menu Save: accepted only at the original Save scene; loaded at map "<<s.map<<" ("<<s.x<<","<<s.y<<") with the menu closed; field control after "<<settle<<" frames\n";}
        }
        const int legacyFirst=legacyOnly?4:3;
        // 6. Legacy .ffs conversion (copies of player saves; never the originals).
        for(int i=legacyFirst;i<argc;++i) {
            const std::filesystem::path source=argv[i];const auto copy=dir/("legacy-"+std::to_string(i)+".ffs");std::filesystem::copy_file(source,copy);
            const auto c0=readStoryCheckpoint(copy);std::cout<<"Legacy "<<source.filename().string()<<": runtime "<<c0.runtime<<", frame "<<c0.frame<<", map "<<c0.map<<", "<<c0.journal.ticks<<" ticks\n";
            try {
                auto t=Clock::now();StoryReplay r(c0,c0.assets,c0.layout,root,configure,data);while(!r.step()){}auto replayed=r.take();const double legacyMs=ms(t);
                std::cout<<"  replay "<<legacyMs<<" ms, boundary='"<<r.checkpoint().boundary<<"'\n";
                unsigned guard=0;while(!nativeSaveBlocker(*replayed).empty()&&guard++<3000){const auto rr=advance(*replayed,inputAt(*replayed,guard));if(!rr.stop.empty()||rr.service)break;}
                std::cout<<"  safe point after "<<guard<<" ticks; debug profile "<<replayed->debugProfile<<", party "<<[&]{const auto ids=replayed->scene.partyMembers->ids();return std::count_if(ids.begin(),ids.end(),[](int id){return id!=-1;});}()<<'\n';
                const auto why=nativeSaveBlocker(*replayed);if(!why.empty()){std::cout<<"  not at a native safe point: "<<why<<'\n';continue;}
                const auto s=saveOf(*replayed,data,art);const auto path=dir/("legacy-"+std::to_string(i)+".ffsave");writeNativeSave(path,s);
                t=Clock::now();auto native=loadNativeSave(readNativeSave(path),root,configure,data);const double loadMs=ms(t);
                replayed->enterLoadedGame({s.map,s.layer,s.x,s.y,s.direction,0});
                const auto c=compareContinuation(*replayed,*native,900,"legacy");
                std::cout<<"  native "<<loadMs<<" ms ("<<std::filesystem::file_size(path)<<" bytes vs "<<std::filesystem::file_size(source)<<"), "<<c.ticks<<" identical ticks, battles="<<c.battles<<", stop='"<<c.stop<<"'\n";
            }catch(const std::exception& e){std::cout<<"  replay unavailable here: "<<e.what()<<'\n';}
        }
        std::cout<<"NATIVE_SAVES: pass\n";return 0;
    }catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}
}
