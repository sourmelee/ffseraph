#include "native_save.h"
#include "file_replace.h"
#include "story_save.h"
#include "field_actors.h"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstring>
#include <fstream>
#include <set>

namespace seraph {
// The only code outside the runtime that reads or replaces its private
// persistent owners. Everything else in a save is reached through public state.
struct NativeSaveAccess {
    static void applyFieldResume(FieldStoryRuntime&,const NativeFieldResume&);
    static void captureBanks(const FieldBanks& b,NativeSaveState& s) {
        s.basePage=b.basePage_;s.page=b.page_;s.flags1=b.flags1_;s.flags2=b.flags2_;s.flags3=b.flags3_;s.flags4=b.flags4_;s.flags5=b.flags5_;
        for(unsigned p=0;p<6;++p)std::copy_n(b.workAndPages_.begin()+32+80*p,80,s.vars1[p].begin());
        s.vars3=b.vars3_;s.vars4=b.vars4_;
    }
    static void applyBanks(FieldBanks& b,const NativeSaveState& s) {
        if(s.basePage!=b.basePage_)throw std::runtime_error("This save belongs to a different scenario page layout.");
        b.page_=s.page;b.flags1_=s.flags1;b.flags2_=s.flags2;b.flags3_=s.flags3;b.flags4_=s.flags4;b.flags5_=s.flags5;
        for(unsigned p=0;p<6;++p)std::copy(s.vars1[p].begin(),s.vars1[p].end(),b.workAndPages_.begin()+32+80*p);
        b.vars3_=s.vars3;b.vars4_=s.vars4;
    }
    static const InitialParty& party(const FieldStoryRuntime& r){return r.party_;}
    static InitialParty& party(FieldStoryRuntime& r){return r.party_;}
    static const PortableMt19937& random(const FieldStoryRuntime& r){return r.random_;}
    static PortableMt19937& random(FieldStoryRuntime& r){return r.random_;}
    static void battleRandomUsed(BattleRandom& r,std::uint64_t used){r.used_=std::size_t(used);}
    static void captureMapEntry(const FieldStoryRuntime& r,NativeMapEntry& entry) {
        entry.request=*r.scene.mapChange->load;entry.generation=r.mapGeneration;
        entry.flags0=r.banks.flags0_;entry.vars0=r.banks.vars0_;
        entry.appearanceObservers=r.appearanceObservers;
        entry.battleResultFlags=r.battle.at(0x7dec)&0x600U; // GetReference(0x10, 3).
        entry.musicBank=r.musicClock.bank;entry.musicId=r.musicClock.id;
        entry.musicStarted=r.musicClock.started;entry.musicStoppedAt=r.musicClock.stoppedAt;
    }
    static void applyMapEntry(FieldStoryRuntime& r,const NativeMapEntry& entry) {
        r.banks.flags0_=entry.flags0;r.banks.vars0_=entry.vars0;
        r.mapGeneration=entry.generation;
        r.appearanceObservers=entry.appearanceObservers;
        r.battle.at(0x7dec)=entry.battleResultFlags;
        r.musicClock.bank=entry.musicBank;r.musicClock.id=entry.musicId;
        r.musicClock.started=entry.musicStarted;r.musicClock.stoppedAt=entry.musicStoppedAt;
        if(r.musicClock.playing(r.assetsRoot(),r.frame))r.scene.soundReservation=FieldSoundReservation{entry.musicId,entry.musicBank};
        *r.scene.eventMode={0x20000,0x10000};r.scene.mapChange->load=entry.request;
    }
    static bool mapExists(const FieldStoryRuntime& r,int id) {
        return id>=r.constants_.sbe16(0x89)&&id<=r.constants_.sbe16(0x8b)&&
            std::any_of(r.index_.begin(),r.index_.end(),[&](const MapPackEntry& e){return e.mapId==id;});
    }
    // Whether the party can stand on a cell, as far as the map itself says.
    static bool standable(const FieldStoryRuntime& r,int id,int layer,int x,int y) {
        const auto map=fieldTileMap(r.readMap(id));
        if(layer<0||std::size_t(layer)>=map.layers.size()||x<0||y<0||x>=map.start.width||y>=map.start.height)return false;
        std::array<std::vector<FieldChip>,2> chips;
        const auto attributes=Bytes::shared(r.root_/"capk.dat");
        for(unsigned i=0;i<2;++i)if(map.images.ids[i]>=0)chips[i]=fieldChipAttributes(*attributes,unsigned(map.images.ids[i]));
        return (fieldCellCollision(map,chips,unsigned(layer),x,y).effects&3)!=1;
    }
    static void initFieldScene(FieldStoryRuntime& r) {
        // GameClass enters the field scene from the title with FieldSceneInit,
        // as the battle return does. Field UI owners are never saved.
        if(r.fieldScene.initialized)return;
        if(!r.fieldStringWidth)throw std::runtime_error("Loading a save requires the field text layout.");
        FieldSceneInitServices init;
        if(!r.banks.language)throw std::runtime_error("Loading a save requires the language selector.");
        init.systemMessage=[&r](int id){return r.battleSystemMessage(id);};
        init.stringWidth=r.fieldStringWidth;
        initFieldSceneOwnership(r.fieldScene,r.battleAllocationTags,init);
        for(const auto& phase:r.fieldScene.phases)r.record(("FieldSceneInit."+phase).c_str());
        r.record("FieldSceneInit.complete");
    }
    static void selectStory(FieldStoryRuntime& r,const NativeSaveState& s) {
        r.banks.language=s.language;
        r.loadStoryData(s.story,s.map);
        r.loadCommonEvents();
    }
};
namespace {
using A=FieldActor;
constexpr std::size_t headerSize=32,maxFile=nativeSaveMaxBytes;
constexpr std::uint32_t requiredChunk=1;
constexpr std::array<const char*,11> chunkOrder{"META","BANK","BAGS","GILS","PRTY","MEMB","NAME","PERS","WRLD","RAND","PROF"};
constexpr char thirdBagChunk[]="BAG3";
constexpr char mapNameChunk[]="MPNM";
constexpr char mapEntryChunk[]="MOVE";
constexpr char suspendChunk[]="SUSP";
constexpr char entryChunk[]="ENTR"; // Required when present: op 0x14 entry bits, GameClass+0x2172c.
constexpr char fieldResumeChunk[]="ACTR"; // Required when present: idle field actor resume.
constexpr char gameDataChunk[]="GDID"; // Optional: content identity version 2 (GameDataIdentity).
constexpr char gameChunk[]="GAME"; // Required when present: version 1, the custom game of the save.
constexpr char assistChunk[]="ASST"; // Required when present: version 1, encounters, text.
void require(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
struct Fnv {
    std::uint64_t value=14695981039346656037ULL;
    void bytes(const std::uint8_t* p,std::size_t n){for(std::size_t i=0;i<n;++i)value=(value^p[i])*1099511628211ULL;}
};
struct Out {
    std::vector<std::uint8_t> b;
    void u8(unsigned v){b.push_back(std::uint8_t(v));}
    void u16(unsigned v){u8(v&255U);u8((v>>8)&255U);}
    void u32(std::uint32_t v){for(unsigned i=0;i<4;++i)u8((v>>(8*i))&255U);}
    void i32(std::int32_t v){u32(std::uint32_t(v));}
    void real(float v){std::uint32_t bits;std::memcpy(&bits,&v,sizeof(bits));u32(bits);}
    void u64(std::uint64_t v){for(unsigned i=0;i<8;++i)u8(unsigned((v>>(8*i))&255U));}
    void text(const std::string& s){require(s.size()<=0xffff,"Save text is too long");u16(unsigned(s.size()));b.insert(b.end(),s.begin(),s.end());}
    template<class T>void words(const T& a){for(auto v:a)u32(std::uint32_t(v));}
    template<class T>void raw(const T& a){for(auto v:a)u8(v);}
};
struct In {
    const std::uint8_t* p;std::size_t n,at=0;
    In(const std::uint8_t* data,std::size_t size):p(data),n(size){}
    void need(std::size_t c){require(c<=n-at,"Save chunk is truncated");}
    unsigned u8(){need(1);return p[at++];}
    unsigned u16(){unsigned v=u8();return v|(u8()<<8);}
    std::uint32_t u32(){need(4);std::uint32_t v=0;for(unsigned i=0;i<4;++i)v|=std::uint32_t(p[at++])<<(8*i);return v;}
    std::int32_t i32(){const auto v=u32();return v<=0x7fffffffU?std::int32_t(v):std::int32_t(std::int64_t(v)-0x100000000LL);}
    float real(){const auto bits=u32();float v;std::memcpy(&v,&bits,sizeof(v));return v;}
    std::uint64_t u64(){std::uint64_t lo=u32();return lo|(std::uint64_t(u32())<<32);}
    std::string text(std::size_t limit){const auto size=u16();require(size<=limit,"Save text is too long");need(size);std::string s(reinterpret_cast<const char*>(p+at),size);at+=size;return s;}
    template<class T>void words(T& a){for(auto& v:a){const auto w=u32();std::memcpy(&v,&w,sizeof(w));}}
    template<class T>void raw(T& a){for(auto& v:a)v=std::uint8_t(u8());}
    void end(){require(at==n,"Save chunk has unexpected data");}
};
bool flagValue(unsigned v){return v<=1;}
bool needsThirdBag(const NativeSaveState& s) {
    const auto nonzero=[](const auto& bank){return std::any_of(bank.begin(),bank.end(),[](auto n){return n!=0;});};
    return s.walletSide==2||s.bagSide==2||s.wallets[2]!=0||nonzero(s.sharedAbilities[2])||nonzero(s.sharedMagic[2]);
}
void chunk(Out& file,const char* id,const Out& data,std::uint32_t flags=requiredChunk) {
    for(unsigned i=0;i<4;++i)file.u8(std::uint8_t(id[i]));
    file.u32(flags);file.u32(std::uint32_t(data.b.size()));file.b.insert(file.b.end(),data.b.begin(),data.b.end());
}
Out encodeChunk(const NativeSaveState& s,const std::string& id) {
    Out o;
    if(id=="META") {
        o.u8(unsigned(s.kind));o.u8(0);o.u16(0);o.text(s.engine);o.u64(s.gameData);o.u64(s.artwork);o.u64(s.savedAt);o.u32(s.frames);
        for(auto v:{s.map,s.layer,s.x,s.y,s.direction,s.facing})o.i32(v);o.u32(s.debugProfile);o.text(s.leader);
    } else if(id=="BANK") {
        for(auto v:{s.basePage,s.page,s.story,s.language,s.messageBank})o.i32(v);
        for(const auto& p:s.flags1)o.words(p);o.words(s.flags2);for(const auto& p:s.flags3)o.words(p);o.words(s.flags4);o.u32(s.flags5);
        for(const auto& p:s.vars1)o.words(p);o.words(s.vars3);for(const auto& p:s.vars4)o.words(p);
    } else if(id=="BAGS") {o.u32(s.activeBag);for(const auto& b:s.counts)o.words(b);for(const auto& b:s.slots)o.words(b);}
    else if(id=="GILS") {o.u32(s.walletSide);o.i32(s.wallets[0]);o.i32(s.wallets[1]);}
    else if(id=="PRTY") {o.u32(s.activeParty);for(const auto& g:s.groups)o.words(g);}
    else if(id=="MEMB") {o.u32(std::uint32_t(s.members.size()));for(const auto& m:s.members){o.i32(m.id);o.u32(MemberStatusImage::size);o.words(m.image.words);}}
    else if(id=="NAME") {o.u32(std::uint32_t(s.names.size()));for(const auto& n:s.names)o.text(n);}
    else if(id=="PERS") {
        o.u32(s.learnedJobs);o.words(s.config);
        for(unsigned b=0;b<2;++b)o.raw(s.sharedAbilities[b]);
        for(unsigned b=0;b<2;++b)o.raw(s.sharedMagic[b]);
        o.u32(s.bagSide);o.words(s.recollect);o.words(s.rates);
    } else if(id==thirdBagChunk) {o.i32(s.wallets[2]);o.raw(s.sharedAbilities[2]);o.raw(s.sharedMagic[2]);}
    else if(id=="WRLD") {o.u8(s.dungeon?1:0);o.words(s.dungeon.value_or(std::array<std::int32_t,4>{}));o.words(s.miniMapOptions);}
    else if(id=="RAND") {o.u32(s.randomIndex);o.words(s.random);o.u32(s.randomDraws);o.u64(s.battleRandomUsed);}
    else if(id=="PROF") {o.u8(s.legacyFrequencyWaits);o.u8(s.legacyRelativeWaits);o.u8(s.legacyTeleport);o.u8(0);}
    else throw std::logic_error("Unknown native save chunk");
    return o;
}
void decodeChunk(NativeSaveState& s,const std::string& id,In in) {
    if(id=="META") {
        const auto kind=in.u8();require(kind<=1,"Save type is unknown");s.kind=NativeSaveKind(kind);in.u8();in.u16();
        s.engine=in.text(64);require(std::all_of(s.engine.begin(),s.engine.end(),[](unsigned char c){return c>=32&&c<127;}),"Save engine version is invalid");
        s.gameData=in.u64();s.artwork=in.u64();s.savedAt=in.u64();s.frames=in.u32();
        for(auto* v:{&s.map,&s.layer,&s.x,&s.y,&s.direction,&s.facing})*v=in.i32();
        require(s.map>=0&&s.map<=9999,"Save map id is invalid");
        require(s.layer>=0&&s.layer<16&&s.x>=0&&s.x<1024&&s.y>=0&&s.y<1024&&s.direction>=0&&s.direction<8&&s.facing>=0&&s.facing<8,"Save position is invalid");
        s.debugProfile=in.u32();require(s.debugProfile<=16,"Save debug profile is invalid");s.leader=in.text(47);
    } else if(id=="BANK") {
        for(auto* v:{&s.basePage,&s.page,&s.story,&s.language,&s.messageBank})*v=in.i32();
        require(s.basePage>=0&&s.basePage<6&&s.page>=0&&s.page<6,"Save event page is invalid");
        require(s.story>=0&&s.story<64&&s.language>=0&&s.language<16&&s.messageBank>=0&&s.messageBank<64,"Save story registers are invalid");
        for(auto& p:s.flags1)in.words(p);in.words(s.flags2);for(auto& p:s.flags3)in.words(p);in.words(s.flags4);s.flags5=in.u32();
        for(auto& p:s.vars1)in.words(p);in.words(s.vars3);for(auto& p:s.vars4)in.words(p);
    } else if(id=="BAGS") {
        s.activeBag=in.u32();require(s.activeBag<3,"Save item bag is invalid");
        for(auto& b:s.counts)in.words(b);for(auto& b:s.slots)in.words(b);
        for(const auto& b:s.counts)require(std::all_of(b.begin(),b.end(),[](std::int32_t n){return n>=0&&n<=99;}),"Save item quantity is impossible");
        for(const auto& b:s.slots)require(std::all_of(b.begin(),b.end(),[](std::int32_t n){return n>=-1&&n<640;}),"Save bag slot is invalid");
    } else if(id=="GILS") {
        s.walletSide=in.u32();require(s.walletSide<s.wallets.size(),"Save wallet side is invalid");
        for(unsigned b=0;b<2;++b){s.wallets[b]=in.i32();require(s.wallets[b]>=0&&s.wallets[b]<=99999999,"Save gil is impossible");}
    } else if(id=="PRTY") {
        s.activeParty=in.u32();require(s.activeParty<3,"Save party side is invalid");
        for(auto& g:s.groups){in.words(g);std::set<int> seen;for(int m:g){require(m>=-1&&m<24,"Save party member is invalid");if(m>=0)require(seen.insert(m).second,"Save party repeats a member");}}
    } else if(id=="MEMB") {
        const auto count=in.u32();require(count<=24,"Save has too many member records");std::set<int> seen;
        for(unsigned i=0;i<count;++i){NativeSaveMember m;m.id=in.i32();require(m.id>=0&&m.id<24&&seen.insert(m.id).second,"Save member id is invalid");
            require(in.u32()==MemberStatusImage::size,"Save member record size is unsupported");in.words(m.image.words);s.members.push_back(m);}
    } else if(id=="NAME") {
        const auto count=in.u32();require(count<=64,"Save has too many names");
        for(unsigned i=0;i<count;++i){auto n=in.text(47);require(n.find('\0')==std::string::npos,"Save name is invalid");s.names.push_back(std::move(n));}
    } else if(id=="PERS") {
        s.learnedJobs=in.u32();in.words(s.config);
        for(unsigned b=0;b<2;++b)in.raw(s.sharedAbilities[b]);
        for(unsigned b=0;b<2;++b)in.raw(s.sharedMagic[b]);
        s.bagSide=in.u32();require(s.bagSide<s.sharedAbilities.size(),"Save ability bag is invalid");in.words(s.recollect);in.words(s.rates);
        for(auto r:s.rates)require(r>=0&&r<=100000,"Save reward rate is invalid");
    } else if(id==thirdBagChunk) {
        s.wallets[2]=in.i32();require(s.wallets[2]>=0&&s.wallets[2]<=99999999,"Save gil is impossible");
        in.raw(s.sharedAbilities[2]);in.raw(s.sharedMagic[2]);
    } else if(id=="WRLD") {
        const auto has=in.u8();require(flagValue(has),"Save dungeon marker is invalid");std::array<std::int32_t,4> d{};in.words(d);if(has)s.dungeon=d;in.words(s.miniMapOptions);
    } else if(id=="RAND") {
        s.randomIndex=in.u32();require(s.randomIndex<=PortableMt19937::stateSize,"Save random state is invalid");in.words(s.random);s.randomDraws=in.u32();s.battleRandomUsed=in.u64();
    } else if(id==assistChunk) {
        const auto version=in.u32();
        require(version==1||version==2,"This save needs a newer FFSeraph (assist settings)");
        const auto encounters=in.u8(),text=in.u8();const auto flags=in.u16();
        if(version==2) {
            require((flags&~StoryBoosts::knownFlags)==0,"This save needs a newer FFSeraph (boosts)");
            s.boosts.setFlags(flags);
            for(int id=StoryBoosts::experience;id<=StoryBoosts::gil;++id) {
                const int rate=in.i32();require(StoryBoosts::valid(id,rate),"Save boost rates are invalid");
                s.boosts.values[std::size_t(id)]=rate;
            }
        }
        require(encounters<=2&&text<=2,"Save assist settings are invalid");
        s.assists=std::array<std::int32_t,2>{std::int32_t(encounters),std::int32_t(text)};
    } else if(id==gameDataChunk) {
        // Optional: an identity version this build does not know is ignored.
        if(in.u32()==2)s.gameDataContent=in.u64();
        else in.at=in.n;
    } else if(id==gameChunk) {
        require(in.u32()==1,"This save needs a newer FFSeraph (custom game)");
        auto& game=s.game.emplace();
        game.id=in.text(64);game.saves=in.u32();game.ruleset=in.text(NativeSaveGame::textLimit);
        game.title=in.text(NativeSaveGame::textLimit);game.version=in.text(NativeSaveGame::textLimit);
        require(!game.id.empty()&&game.saves>0,"Save game card is invalid");
    } else if(id==mapNameChunk) {
        const auto name=in.i32();require(name>=-32768&&name<=32767,"Save map name id is invalid");s.mapNameId=name;
    } else if(id==mapEntryChunk) {
        auto& entry=s.mapEntry.emplace();
        in.words(entry.request);entry.generation=in.u32();in.words(entry.flags0);in.words(entry.vars0);
        entry.appearanceObservers=in.u32();entry.battleResultFlags=in.u32();
        entry.musicBank=in.i32();entry.musicId=in.i32();entry.musicStarted=in.u32();
        const auto hasStop=in.u8();const auto stop=in.u32();if(hasStop)entry.musicStoppedAt=stop;
        const auto& a=entry.request;
        require(a[0]>=0&&a[0]<=9999&&a[1]>=-1&&a[1]<16&&a[2]>=0&&a[2]<1024&&
            a[3]>=0&&a[3]<1024&&a[4]>=0&&a[4]<8&&a[5]==0&&entry.generation>0&&entry.generation<=s.frames+std::uint64_t(1),
            "Recovery map entry is invalid");
        require(!(entry.battleResultFlags&~0x600U)&&hasStop<=1&&entry.musicBank>=0&&entry.musicBank<=1&&entry.musicId>=0&&entry.musicId<=32767&&
            entry.musicStarted<=s.frames,"Recovery music clock is invalid");
    } else if(id==fieldResumeChunk) {
        auto& resume=s.fieldResume.emplace();
        resume.lookActorSlot=in.i32();resume.controlMember=in.i32();
        const auto count=in.u32();require(count>0&&count<=64,"Invalid field resume actor count");
        std::set<int> slots;
        for(unsigned i=0;i<count;++i) {
            NativeFieldActorResume entry;
            in.words(entry.actor.words);in.words(entry.commands);
            entry.image=in.i32();entry.palette=in.i32();
            entry.clock.sequence=in.i32();entry.clock.phase=in.real();entry.clock.rate=in.real();
            const auto enabled=in.u8();entry.clock.enabled=enabled!=0;
            const auto& a=entry.actor;
            require(a[A::slot]>=0&&a[A::slot]<64&&slots.insert(a[A::slot]).second&&a[A::id]>=0&&a[A::id]<=65535&&a[A::image]==-1,
                "Invalid field resume actor identity");
            require(a[A::layer]>=0&&a[A::layer]<16&&a[A::x]>=0&&a[A::x]<256&&a[A::y]>=0&&a[A::y]<256&&
                a[A::moveDirection]>=0&&a[A::moveDirection]<8&&a[A::facing]>=0&&a[A::facing]<4,
                "Invalid field resume actor location");
            require(a[A::action]>=0&&a[A::action]<=9&&a[A::elapsed]>=0&&a[A::duration]>=0&&
                a[A::commandIndex]>=0&&a[A::commandIndex]<=a[A::commandCount]&&a[A::commandCount]<=32,
                "Invalid field resume action");
            require(entry.image>=-1&&entry.image<=32767&&entry.palette>=0&&entry.palette<=255&&a[A::header40]>=0&&
                a[A::animationSpeed]>=0&&a[A::animationSpeed]<=255&&a[A::drawBias]>=0&&a[A::drawBias]<=255&&
                entry.clock.sequence>=0&&std::isfinite(entry.clock.phase)&&entry.clock.phase>=0&&double(entry.clock.phase)<=INT32_MAX&&
                std::isfinite(entry.clock.rate)&&entry.clock.rate>=0&&entry.clock.rate<=16&&flagValue(enabled),
                "Invalid field resume appearance");
            resume.actors.push_back(entry);
        }
        require(slots.count(0)&&slots.count(resume.lookActorSlot)&&resume.controlMember>=-1&&resume.controlMember<24,
            "Invalid field resume control actors");
    } else if(id==entryChunk) {
        s.entryMembers=in.u32();require(s.entryMembers!=0&&s.entryMembers<(1U<<24),"Save party entry list is invalid");
    } else if(id==suspendChunk) {
        require(in.n>0,"Session continuation is empty");
        s.suspend=std::string(reinterpret_cast<const char*>(in.p),in.n);in.at=in.n;
    } else if(id=="PROF") {
        const auto a=in.u8(),b=in.u8(),c=in.u8();in.u8();require(flagValue(a)&&flagValue(b)&&flagValue(c),"Save profile is invalid");
        s.legacyFrequencyWaits=a;s.legacyRelativeWaits=b;s.legacyTeleport=c;
    }
    in.end();
}
struct Parsed {std::vector<std::pair<std::string,In>> known;std::vector<NativeSaveChunk> unknown;std::optional<In> thirdBag;};
Parsed parse(const std::vector<std::uint8_t>& file) {
    require(file.size()>=headerSize&&file.size()<=maxFile,"Save file has an invalid size");
    require(std::memcmp(file.data(),"FFSV",4)==0,"This is not an FFSeraph save");
    In h(file.data(),headerSize);h.u32();const auto version=h.u16(),size=h.u16();h.u32();const auto count=h.u32();const auto length=h.u64(),checksum=h.u64();
    require(size==headerSize,"Save header is unsupported");
    require(version>=1,"Save format is invalid");
    require(version<=nativeSaveFormat,"This save needs a newer FFSeraph");
    require(length==file.size()-headerSize,"Save file is truncated or has trailing data");
    Fnv f;f.bytes(file.data(),24);f.bytes(file.data()+headerSize,file.size()-headerSize);require(f.value==checksum,"Save file is damaged");
    require(count>=1&&count<=64,"Save chunk count is invalid");
    Parsed out;In body(file.data()+headerSize,file.size()-headerSize);std::set<std::string> seen;
    for(unsigned i=0;i<count;++i) {
        body.need(12);std::array<char,4> raw{};for(auto& c:raw)c=char(body.u8());const auto flags=body.u32(),bytes=body.u32();
        body.need(bytes);const std::string id(raw.begin(),raw.end());require(seen.insert(id).second,"Save repeats a chunk");
        In data(body.p+body.at,bytes);
        if(id==thirdBagChunk){
            require(flags==requiredChunk,"Third bag must be required data");
            out.thirdBag=data;
        }else if(std::find(chunkOrder.begin(),chunkOrder.end(),id)!=chunkOrder.end()||id==mapNameChunk||id==mapEntryChunk||id==suspendChunk||id==entryChunk||id==fieldResumeChunk||id==gameDataChunk||id==assistChunk||id==gameChunk){
            if(id==gameChunk)require(flags==requiredChunk,"The game of a save must be required data");
            if(id==assistChunk)require(flags==requiredChunk,"Assist settings must be required data");
            if(id==suspendChunk)require(flags==requiredChunk,"Session continuation must be required data");
            if(id==entryChunk)require(flags==requiredChunk,"Party entry list must be required data");
            if(id==fieldResumeChunk)require(flags==requiredChunk,"Field resume must be required data");
            out.known.emplace_back(id,data);
        }
        else {
            require(!(flags&requiredChunk),"This save needs a newer FFSeraph (unknown required data)");
            out.unknown.push_back({raw,flags,{body.p+body.at,body.p+body.at+bytes}});
        }
        body.at+=bytes;
    }
    body.end();
    for(const char* id:chunkOrder)require(seen.count(id)!=0,"Save is missing required data");
    return out;
}
std::vector<std::uint8_t> readFile(const std::filesystem::path& path) {
    std::error_code error;const auto size=std::filesystem::file_size(path,error);
    require(!error,"Save could not be read");require(size<=maxFile,"Save file is too large");
    std::ifstream in(path,std::ios::binary);std::vector<std::uint8_t> bytes(static_cast<std::size_t>(size));
    if(size)in.read(reinterpret_cast<char*>(bytes.data()),std::streamsize(size));require(bool(in),"Save could not be read");return bytes;
}
// Unchecked capture: the persistent owners as they are. captureNativeSave adds the safe-point gate.
NativeSaveState capture(const FieldStoryRuntime& r) {
    NativeSaveState s;
    if(r.assists.used){s.assists=std::array<std::int32_t,2>{r.assists.encounters,r.assists.text};s.boosts=r.battlePersistent.boosts;}
    s.frames=r.frame;s.map=r.mapId;s.debugProfile=r.debugProfile;
    const auto& player=r.actors->at(0);
    s.layer=player[A::layer];s.x=player[A::x];s.y=player[A::y];s.direction=player[A::moveDirection];s.facing=player[A::facing];
    NativeSaveAccess::captureBanks(r.banks,s);
    if(!r.banks.story||!r.banks.language||!r.banks.messageBank)throw std::runtime_error("The story registers are not initialized.");
    s.story=*r.banks.story;s.language=*r.banks.language;s.messageBank=*r.banks.messageBank;
    const auto& bag=*r.banks.inventory;s.activeBag=bag.activeBag;s.counts=bag.counts;s.slots=bag.slots;
    s.walletSide=r.scene.money->side;s.wallets=r.scene.money->wallets;
    const auto& party=NativeSaveAccess::party(r);s.activeParty=party.active;s.groups=party.groups;
    for(const auto& [id,m]:r.battlePersistent.members)s.members.push_back({id,m});
    s.names=r.names.members;
    const auto& g=r.battlePersistent;s.learnedJobs=g.learnedJobs;
    s.config={g.configActive,g.configBattleSpeed,g.configMessageSpeed,g.configCommandMemory,g.configBgmVolume,g.configSeVolume,g.configMovement,g.configCursor,g.configFixScreen,g.configSoundtrack};
    s.sharedAbilities=g.sharedAbilities;s.sharedMagic=g.sharedMagic;s.bagSide=g.bagSide;
    std::copy(g.recollect.begin(),g.recollect.end(),s.recollect.begin());s.rates={g.experienceRate,g.gilRate,g.apRate};
    s.entryMembers=g.entryMembers;
    s.dungeon=r.scene.dungeon;std::copy_n(r.work.miniMap.begin()+2,3,s.miniMapOptions.begin());
    const auto& random=NativeSaveAccess::random(r);s.random=random.state();s.randomIndex=random.index();s.randomDraws=r.randomDraws;s.battleRandomUsed=g.random.used();
    s.legacyFrequencyWaits=r.legacyActorFrequencyWaits();s.legacyRelativeWaits=r.legacyActorRelativeWaits();s.legacyTeleport=r.legacyFieldTeleport();
    const auto& active=party.groups.at(party.active);
    const auto lead=std::find_if(active.begin(),active.end(),[](int id){return id!=-1;});
    if(lead!=active.end()&&std::size_t(*lead)<s.names.size())s.leader=s.names[std::size_t(*lead)].substr(0,47);
    return s;
}
bool fieldIdle(const FieldStoryRuntime& r) {
    const auto& player=r.actors->at(0);
    const bool moving=player[A::action]>=0&&player[A::action]<9&&((1U<<player[A::action])&0x196)!=0;
    return player[A::state]!=4&&(!moving||player[A::elapsed]>=player[A::duration])&&!r.loop->synchronousActive()&&
        !r.scene.message.active()&&!r.scene.nameInput.active&&!r.scene.helpInput.active&&!r.scene.fade.state&&r.banks.system5.value_or(0)<=0;
}
bool epilogueCompletionSave(const FieldStoryRuntime& r) {
    // Map 1401 event 1 sets the completion flag and writes GameClass's
    // story register (bank 5 variable 0) before opening the numbered list.
    // The epilogue's FieldClass scenario remains 14 until it returns to title.
    const auto& mode=*r.scene.eventMode;
    return mode.current==0x30005&&mode.next==0x31000&&r.mapId==1401&&
        r.banks.story==14&&r.banks.messageBank==12&&r.banks.flag(5,12);
}
}
std::string nativeSaveBlocker(const FieldStoryRuntime& r) {
    if(r.retainedBoundary)return "Saving is unavailable at an unfinished story step.";
    if(r.pendingService)return "Saving is unavailable while a story request is pending.";
    if(r.battleGame.current!=3||r.battleGame.requestFlag)return "Saving is unavailable during battle.";
    if(!r.actors||!r.loop||!r.scene.eventMode||!r.scene.mapChange||!r.banks.inventory||!r.scene.money||r.mapId<0)return "The field is not ready to be saved.";
    if(r.fieldShop)return "Saving is unavailable in a shop.";
    if(r.worldMap)return "Saving is unavailable on the world map.";
    if(r.banks.story!=r.loadedStoryBank())return "Saving is unavailable during a story-bank transition.";
    if(r.chapterGateSaving())return {};
    // Op 0x55's clear save: MovePlayer already set the next location (FC+0xdc10 and the player).
    if(r.clearSaveSaving()||r.clearSaveAwaitingResult())return {};
    // The host acknowledges StartSaveScene before displaying its save page.
    // Only chapter transitions with a verified init_load continuation are safe.
    if(r.scene.eventMode->current==0x30005&&r.scene.eventMode->next==0x31000) {
        if(epilogueCompletionSave(r))return {};
        if(r.mapId==1401&&r.banks.story==3)return {};
        // The seven chapter-end events (event 0 on these maps) set flag 2:1 before
        // StartSaveScene; on init_load their first branch sees it and jumps past the prompt.
        // Retail also opens the save scene from 2760/11 and 9999/12 (triggered events with the
        // same flag skip) and 1490/14 (no skip); those stay refused until replayed.
        const bool resumedByFlag=(r.mapId==1201&&r.banks.story==2)||(r.mapId==1201&&r.banks.story==4)||(r.mapId==1301&&r.banks.story==6)||
            (r.mapId==805&&r.banks.story==7)||(r.mapId==1501&&r.banks.story==8)||(r.mapId==1050&&r.banks.story==10);
        if(resumedByFlag&&r.banks.flag(2,1))return {};
        return "Saving in this scripted scene is not yet verified.";
    }
    if(r.canOpenFieldMenu())return {};
    // The party menu's Save command: the original eligibility common already
    // enabled it and the menu now waits for the host save scene (state 10).
    const auto& mode=*r.scene.eventMode;
    if(r.fieldMenu.active()&&r.fieldMenu.systemEnabled&&r.fieldMenu.saveAllowed&&r.fieldMenu.state.view().i32(0x10)==10&&
        r.menuHostAction!=FieldMenuHostAction::quickSave&&(mode.current>>16)==3&&fieldIdle(r))return {};
    return "Saving is available when the party is standing still on the field.";
}
NativeSaveState captureNativeSave(const FieldStoryRuntime& r,NativeSaveKind kind,const GameDataIdentity& gameData,std::uint64_t artwork,std::uint64_t savedAt) {
    const auto why=nativeSaveBlocker(r);if(!why.empty())throw std::runtime_error(why);
    auto s=capture(r);s.kind=kind;s.engine=checkpointRuntime;s.gameData=gameData.replayFingerprint();s.gameDataContent=gameData.content;s.game=gameData.game;s.artwork=artwork;s.savedAt=savedAt;
    if(epilogueCompletionSave(r))s.story=*r.banks.messageBank; // Original SetGameData byte 0x13.
    s.mapNameId=r.work.mapNameId;
    return s;
}
NativeSaveState captureNativeFieldResume(const FieldStoryRuntime& r,NativeSaveKind kind,const GameDataIdentity& gameData,std::uint64_t artwork,std::uint64_t savedAt) {
    auto saved=captureNativeSave(r,kind,gameData,artwork,savedAt);
    require(fieldIdle(r),"Field resume requires an idle player and completed field event.");
    auto& resume=saved.fieldResume.emplace();
    resume.lookActorSlot=r.lookActorSlot;resume.controlMember=r.controlMember;
    for(const auto& a:r.actors->slots()) {
        if(a[A::id]<0)continue;
        const auto slot=std::size_t(a[A::slot]);
        NativeFieldActorResume entry;
        entry.actor=a;entry.actor[A::image]=-1;
        entry.commands=r.actors->commands(slot);entry.clock=r.characterAnimations.at(slot).clock;
        if(a[A::image]>=0) {
            const auto& image=r.resources.characters().at(a[A::image]);
            entry.image=image.image;entry.palette=image.palette;
        }
        resume.actors.push_back(entry);
    }
    return saved;
}
bool nativeMapEntryReady(const FieldStoryRuntime& r) {
    if(r.retainedBoundary||r.pendingService||!r.scene.eventMode||!r.scene.mapChange||!r.scene.mapChange->load||
        r.battleGame.current!=3||r.battleGame.requestFlag||r.fieldSceneReleased||r.fieldMenu.active()||r.fieldShop||
        r.menuHostAction!=FieldMenuHostAction::none||r.mapId<0||r.banks.story!=r.loadedStoryBank())return false;
    const auto& mode=*r.scene.eventMode;
    return (mode.current>>16)==2&&mode.next==0x10000&&r.scene.mapChange->load->at(5)==0;
}
NativeSaveState captureNativeMapEntry(const FieldStoryRuntime& r,std::uint64_t savedAt) {
    require(nativeMapEntryReady(r),"Recovery requires a completed field tick with a pending fresh map entry.");
    auto s=capture(r);s.engine=checkpointRuntime;s.savedAt=savedAt;
    s.mapNameId=r.work.mapNameId;
    NativeSaveAccess::captureMapEntry(r,s.mapEntry.emplace());
    return s;
}
std::vector<std::uint8_t> encodeNativeSave(const NativeSaveState& s) {
    Out body;unsigned count=0;
    for(const char* id:chunkOrder){chunk(body,id,encodeChunk(s,id));++count;}
    if(needsThirdBag(s)){chunk(body,thirdBagChunk,encodeChunk(s,thirdBagChunk));++count;}
    if(s.entryMembers){Out entry;entry.u32(s.entryMembers);chunk(body,entryChunk,entry);++count;}
    if(s.mapNameId){Out name;name.i32(*s.mapNameId);chunk(body,mapNameChunk,name,0);++count;}
    if(s.gameDataContent){Out identity;identity.u32(2);identity.u64(*s.gameDataContent);chunk(body,gameDataChunk,identity,0);++count;}
    if(s.game){
        const auto& g=*s.game;require(!g.id.empty()&&g.id.size()<=64&&g.saves>0,"Save game card is invalid");
        Out game;game.u32(1);game.text(g.id);game.u32(g.saves);game.text(g.ruleset);game.text(g.title);game.text(g.version);
        chunk(body,gameChunk,game);++count;
    }
    if(s.assists){require((*s.assists)[0]>=0&&(*s.assists)[0]<=2&&(*s.assists)[1]>=0&&(*s.assists)[1]<=2,"Assist settings are invalid");
        const bool boosted=!s.boosts.original(); // Version 1 without boosts, so older builds still open it.
        Out a;a.u32(boosted?2:1);a.u8(unsigned((*s.assists)[0]));a.u8(unsigned((*s.assists)[1]));a.u16(boosted?s.boosts.flags():0);
        if(boosted)for(int id=StoryBoosts::experience;id<=StoryBoosts::gil;++id)a.i32(s.boosts.rate(StoryBoosts::Id(id)));
        chunk(body,assistChunk,a);++count;}
    if(s.mapEntry){
        const auto& entry=*s.mapEntry;Out move;
        move.words(entry.request);move.u32(entry.generation);move.words(entry.flags0);move.words(entry.vars0);
        move.u32(entry.appearanceObservers);move.u32(entry.battleResultFlags);
        move.i32(entry.musicBank);move.i32(entry.musicId);move.u32(entry.musicStarted);
        move.u8(entry.musicStoppedAt.has_value());move.u32(entry.musicStoppedAt.value_or(0));
        chunk(body,mapEntryChunk,move);++count;
    }
    if(s.fieldResume) {
        require(!s.mapEntry,"Field resume cannot also request a map entry");
        Out resume;resume.i32(s.fieldResume->lookActorSlot);resume.i32(s.fieldResume->controlMember);
        resume.u32(std::uint32_t(s.fieldResume->actors.size()));
        for(const auto& entry:s.fieldResume->actors) {
            resume.words(entry.actor.words);resume.words(entry.commands);resume.i32(entry.image);resume.i32(entry.palette);
            resume.i32(entry.clock.sequence);resume.real(entry.clock.phase);resume.real(entry.clock.rate);resume.u8(entry.clock.enabled);
        }
        chunk(body,fieldResumeChunk,resume);++count;
    }
    if(s.suspend){
        require(!s.suspend->empty(),"Session continuation is empty");
        Out session;session.b.assign(s.suspend->begin(),s.suspend->end());chunk(body,suspendChunk,session);++count;
    }
    for(const auto& e:s.extensions) {
        const std::string id(e.id.begin(),e.id.end());
        require(std::find(chunkOrder.begin(),chunkOrder.end(),id)==chunkOrder.end()&&id!=thirdBagChunk&&id!=mapNameChunk&&id!=mapEntryChunk&&id!=suspendChunk&&id!=entryChunk&&id!=fieldResumeChunk&&id!=gameDataChunk&&id!=assistChunk&&id!=gameChunk,"Extension repeats a known chunk");
        require(!(e.flags&requiredChunk),"Unknown required chunks cannot be written");
        for(char c:e.id)body.u8(std::uint8_t(c));body.u32(e.flags);body.u32(std::uint32_t(e.data.size()));body.b.insert(body.b.end(),e.data.begin(),e.data.end());++count;
    }
    Out file;for(char c:{'F','F','S','V'})file.u8(std::uint8_t(c));
    file.u16(nativeSaveFormat);file.u16(unsigned(headerSize));file.u32(0);file.u32(count);file.u64(body.b.size());
    Fnv f;f.bytes(file.b.data(),24);f.bytes(body.b.data(),body.b.size());file.u64(f.value);
    file.b.insert(file.b.end(),body.b.begin(),body.b.end());
    require(file.b.size()<=maxFile,"Save is too large");return file.b;
}
NativeSaveState decodeNativeSave(const std::vector<std::uint8_t>& file) {
    auto parsed=parse(file);NativeSaveState s;
    for(auto& [id,in]:parsed.known)decodeChunk(s,id,in);
    if(parsed.thirdBag)decodeChunk(s,thirdBagChunk,*parsed.thirdBag);
    else require(s.walletSide!=2&&s.bagSide!=2,"Save is missing third-bag data");
    s.extensions=std::move(parsed.unknown);
    require(s.names.size()>=s.members.size(),"Save names do not cover its members");
    require(!s.fieldResume||!s.mapEntry,"Field resume cannot also request a map entry");
    return s;
}
NativeSaveSummary decodeNativeSaveSummary(const std::vector<std::uint8_t>& file) {
    auto parsed=parse(file);NativeSaveState s;
    for(auto& [id,in]:parsed.known)if(id=="META"||id==mapNameChunk||id==gameDataChunk||id==gameChunk||id==assistChunk||id=="BANK"||id=="PRTY"||id=="MEMB"||id=="GILS")decodeChunk(s,id,in);
    if(parsed.thirdBag)decodeChunk(s,thirdBagChunk,*parsed.thirdBag);
    else require(s.walletSide!=2,"Save is missing third-bag data");
    NativeSaveSummary out;out.suspended=std::any_of(parsed.known.begin(),parsed.known.end(),[](const auto& c){return c.first==suspendChunk;});
    out.kind=s.kind;out.engine=s.engine;out.leader=s.leader;out.gameData=s.gameData;out.gameDataContent=s.gameDataContent;out.game=s.game;out.savedAt=s.savedAt;
    out.frames=s.frames;out.debugProfile=s.debugProfile;out.map=s.map;out.mapNameId=s.mapNameId;out.assisted=s.assists.has_value();
    out.gil=s.wallets.at(s.walletSide);out.story=s.story;
    const auto& group=s.groups.at(s.activeParty);
    for(unsigned i=0;i<out.party.size();++i){
        if(group[i]<0)continue;
        const auto member=std::find_if(s.members.begin(),s.members.end(),[&](const auto& m){return m.id==group[i];});
        if(member!=s.members.end())out.party[i]=*member;
    }
    return out;
}
namespace {
// Header, length and checksum only: an intact file may still be from a newer
// FFSeraph or for other game data, and must then be reported, not replaced.
bool intactSaveFile(const std::vector<std::uint8_t>& file) {
    if(file.size()<headerSize||file.size()>maxFile||std::memcmp(file.data(),"FFSV",4)!=0)return false;
    In h(file.data(),headerSize);h.u32();h.u16();h.u16();h.u32();h.u32();const auto length=h.u64(),checksum=h.u64();
    if(length!=file.size()-headerSize)return false;
    Fnv f;f.bytes(file.data(),24);f.bytes(file.data()+headerSize,file.size()-headerSize);return f.value==checksum;
}
// The newest intact copy: the file itself, else the backup kept by its last
// replacement (interrupted write, torn file or storage error).
std::vector<std::uint8_t> readSaveBytes(const std::filesystem::path& path,bool* recovered=nullptr) {
    std::error_code error;
    const bool missing=!std::filesystem::exists(path,error);
    const bool restored=restoreInterruptedReplace(path);
    if(recovered)*recovered=missing&&restored;
    std::vector<std::uint8_t> bytes;bool readable=true;
    try{bytes=readFile(path);}catch(const std::exception&){readable=false;}
    if(readable&&intactSaveFile(bytes))return bytes;
    const auto backup=replaceBackupPath(path);
    if(std::filesystem::is_regular_file(backup,error)) {
        try{
            auto older=readFile(backup);
            if(intactSaveFile(older)){
                if(recovered)*recovered=true;
                return older;
            }
        }catch(const std::exception&){}
    }
    return readable?bytes:readFile(path); // Report the original problem.
}
}
NativeSaveState readNativeSave(const std::filesystem::path& path,bool* recovered){return decodeNativeSave(readSaveBytes(path,recovered));}
NativeSaveSummary readNativeSaveSummary(const std::filesystem::path& path){return decodeNativeSaveSummary(readSaveBytes(path));}
NativeSaveState decodeNativeSaveTransfer(const std::vector<std::uint8_t>& bytes) {
    auto save=decodeNativeSave(bytes);
    require(!save.suspend&&!save.debugProfile,"Transfer accepts ordinary saves and Quick Save only.");
    return save;
}
std::vector<std::uint8_t> readNativeSaveTransfer(const std::filesystem::path& path) {
    auto bytes=readFile(path);
    decodeNativeSaveTransfer(bytes);
    return bytes;
}
bool nativeSaveExists(const std::filesystem::path& path){return restoreInterruptedReplace(path);}
std::optional<std::filesystem::path> newestResumableNativeSave(
    const std::vector<std::filesystem::path>& candidates,const GameDataIdentity& selected) {
    std::optional<std::filesystem::path> newest;std::uint64_t newestAt=0;
    for(const auto& path:candidates) {
        try {
            if(!nativeSaveExists(path))continue;
            const auto summary=readNativeSaveSummary(path);
            if(summary.debugProfile||!nativeSaveGameDataCompatible(summary,selected))continue;
            if(!newest||summary.savedAt>newestAt){newest=path;newestAt=summary.savedAt;}
        }catch(const std::exception&){}
    }
    return newest;
}
void writeNativeSave(const std::filesystem::path& path,const NativeSaveState& s) {
    const auto bytes=encodeNativeSave(s);decodeNativeSave(bytes); // Never write what this build cannot read back.
    // A previous read may have recovered from .bak without repairing a torn
    // primary. Never rotate that damaged primary over the last good copy.
    const bool rotate=restoreInterruptedReplace(path)&&intactSaveFile(readFile(path));
    replaceFileContents(path,bytes,ReplaceOptions{rotate},"Save");
}
std::uint64_t nativePersistentFingerprint(const NativeSaveState& s) {
    Fnv f;
    for(const char* id:chunkOrder) {
        if(std::string(id)=="META") {
            Out o;for(auto v:{s.map,s.layer,s.x,s.y,s.direction,s.facing})o.i32(v);o.u32(s.frames);o.u32(s.debugProfile);
            f.bytes(o.b.data(),o.b.size());continue;
        }
        const auto o=encodeChunk(s,id);f.bytes(reinterpret_cast<const std::uint8_t*>(id),4);f.bytes(o.b.data(),o.b.size());
    }
    if(needsThirdBag(s)){
        const auto o=encodeChunk(s,thirdBagChunk);
        f.bytes(reinterpret_cast<const std::uint8_t*>(thirdBagChunk),4);f.bytes(o.b.data(),o.b.size());
    }
    if(s.entryMembers){
        Out o;o.u32(s.entryMembers);
        f.bytes(reinterpret_cast<const std::uint8_t*>(entryChunk),4);f.bytes(o.b.data(),o.b.size());
    }
    if(s.assists){ // Absent in original play, so original fingerprints are unchanged.
        Out o;o.i32((*s.assists)[0]);o.i32((*s.assists)[1]);
        if(!s.boosts.original())for(const int value:s.boosts.values)o.i32(value);
        f.bytes(reinterpret_cast<const std::uint8_t*>(assistChunk),4);f.bytes(o.b.data(),o.b.size());
    }
    return f.value;
}
std::uint64_t nativeRuntimeFingerprint(const FieldStoryRuntime& r){return nativePersistentFingerprint(capture(r));}
void NativeSaveAccess::applyFieldResume(FieldStoryRuntime& r,const NativeFieldResume& resume) {
    const auto& slots=r.actors->slots();
    const auto occupied=std::count_if(slots.begin(),slots.end(),[](const auto& a){return a[A::id]>=0;});
    require(std::size_t(occupied)==resume.actors.size(),"Field resume actor count does not match the map");
    for(const auto& entry:resume.actors) {
        const auto slot=unsigned(entry.actor[A::slot]);
        require(std::size_t(entry.actor[A::layer])<r.map.layers.size(),"Field resume actor layer does not match the map");
        r.actors->restoreResumeActor(entry.actor,entry.commands,entry.image,entry.palette);
        r.bindCharacter(slot);
        // A retained animation ID outside the parent table is drawable as
        // nothing, just like SetAnimeID before a later scripted pose change.
        r.characterAnimations[slot].clock=entry.clock;
    }
    require(slots.at(resume.lookActorSlot)[A::id]>=0,"Field resume camera actor is absent");
    require(resume.controlMember==-1||r.battlePersistent.members.count(resume.controlMember),
        "Field resume control member is absent");
    r.lookActorSlot=resume.lookActorSlot;r.controlMember=resume.controlMember;
    const auto& player=slots[0];
    r.banks.controlMotion=FieldControlMotion{player[A::id],player[A::elapsed],player[A::duration],false};
    r.scene.controlVisible=(player[A::flags]&0x400)!=0;
    r.initScroll();
}
NativeSaveState inspectNativeRuntime(const FieldStoryRuntime& r,std::uint64_t gameData){
    if(!r.actors||!r.banks.inventory||!r.scene.money)throw std::runtime_error("Checkpoint has incomplete persistent state.");
    auto s=capture(r);s.gameData=gameData;s.mapNameId=r.work.mapNameId;return s;
}
bool nativeSaveGameDataCompatible(std::uint64_t saved,std::uint64_t selected) {
    // Audited Android extracts share the same persistent tables and scripts.
    // Keep exact identities on disk. See reports/android-save-compatibility-285.md.
    constexpr std::uint64_t android119=0x6dc8a8b544445e17ULL,android120=0x14c8a8c6dd5661dfULL;
    return saved==selected||(saved==android119&&selected==android120)||(saved==android120&&selected==android119);
}
namespace {
bool compatibleIdentity(std::uint64_t replay,const std::optional<std::uint64_t>& content,const GameDataIdentity& selected) {
    if(content&&selected.content&&*content==*selected.content)return true;
    return nativeSaveGameDataCompatible(replay,selected.replayFingerprint());
}
}
namespace {
template<class Saved> std::string gameDataProblem(const Saved& saved,bool session,const GameDataIdentity& selected) {
    const auto name=[](const std::optional<NativeSaveGame>& g){return !g?std::string("Final Fantasy Dimensions"):g->title.empty()?std::string("another game"):g->title;};
    if(saved.game.has_value()!=selected.game.has_value()||(saved.game&&saved.game->id!=selected.game->id))
        return "This save belongs to "+name(saved.game)+".";
    if(saved.game&&(saved.game->saves!=selected.game->saves||saved.game->ruleset!=selected.game->ruleset))
        return "This save is from version "+(saved.game->version.empty()?std::string("before"):saved.game->version)+
            " of the game. This version cannot continue it.";
    if(saved.game&&!session)return {};
    if(compatibleIdentity(saved.gameData,saved.gameDataContent,selected))return {};
    return saved.game?"This session was made with another version of the game.":"This save needs different game data.";
}
}
std::string nativeSaveGameDataProblem(const NativeSaveState& saved,const GameDataIdentity& selected) {
    return gameDataProblem(saved,saved.suspend.has_value(),selected);
}
std::string nativeSaveGameDataProblem(const NativeSaveSummary& saved,const GameDataIdentity& selected) {
    return gameDataProblem(saved,saved.suspended,selected);
}
bool nativeSaveGameDataCompatible(const NativeSaveState& saved,const GameDataIdentity& selected) {
    return nativeSaveGameDataProblem(saved,selected).empty();
}
bool nativeSaveGameDataCompatible(const NativeSaveSummary& saved,const GameDataIdentity& selected) {
    return nativeSaveGameDataProblem(saved,selected).empty();
}
bool nativeSaveSameGameData(const NativeSaveState& saved,const GameDataIdentity& selected) {
    return compatibleIdentity(saved.gameData,saved.gameDataContent,selected);
}
void adoptNativeSaveGameData(NativeSaveState& saved,const FieldStoryRuntime& loaded,const GameDataIdentity& selected) {
    if(!saved.game||nativeSaveSameGameData(saved,selected))return;
    const auto& at=loaded.actors->at(0);
    if(saved.mapEntry)saved.mapEntry->request={loaded.mapId,at[A::layer],at[A::x],at[A::y],at[A::moveDirection],0};
    else {saved.layer=at[A::layer];saved.x=at[A::x];saved.y=at[A::y];saved.direction=at[A::moveDirection];saved.facing=at[A::facing];}
    saved.fieldResume.reset();
    saved.gameData=selected.replayFingerprint();saved.gameDataContent=selected.content;saved.game=selected.game;
}
std::unique_ptr<FieldStoryRuntime> loadNativeSave(const NativeSaveState& given,const std::filesystem::path& root,
    const std::function<void(FieldStoryRuntime&)>& configure,const GameDataIdentity& gameData) {
    require(!given.suspend,"This file is a suspended session; restore its verified continuation instead of loading only its anchor.");
    if(const auto why=nativeSaveGameDataProblem(given,gameData);!why.empty())throw std::runtime_error(why);
    auto s=given;
    // The maker changed the game since: figures on the map start where the map
    // puts them, and the party moves if its place is no longer there.
    const bool changed=s.game&&!nativeSaveSameGameData(s,gameData);
    if(changed)s.fieldResume.reset();
    auto r=std::make_unique<FieldStoryRuntime>(root);
    if(configure)configure(*r);
    NativeSaveAccess::selectStory(*r,s);
    // Semantic validation against the retail data this candidate was built from.
    require(NativeSaveAccess::mapExists(*r,s.map),"This save names a map that is not in the game data.");
    std::set<int> live,saved;for(const auto& [id,m]:r->battlePersistent.members)live.insert(id);
    for(const auto& m:s.members)saved.insert(m.id);
    require(live==saved,"This save's member records do not match the game data.");
    require(s.names.size()==r->names.members.size(),"This save's names do not match the game data.");
    for(const auto& b:s.slots)for(int item:b)require(item<int(r->banks.inventory->catalog.size()),"This save holds an item that is not in the game data.");
    // Persistent owners. Immutable retail tables, caches and resource owners stay as constructed.
    NativeSaveAccess::applyBanks(r->banks,s);
    r->banks.story=s.story;r->banks.language=s.language;r->banks.messageBank=s.messageBank;
    auto& bag=*r->banks.inventory;bag.activeBag=s.activeBag;bag.counts=s.counts;bag.slots=s.slots;
    r->scene.money->side=s.walletSide;r->scene.money->wallets=s.wallets;
    auto& party=NativeSaveAccess::party(*r);party.active=s.activeParty;party.groups=s.groups;
    for(const auto& m:s.members)r->battlePersistent.members.at(m.id)=m.image;
    r->names.members=s.names;
    auto& g=r->battlePersistent;g.learnedJobs=s.learnedJobs;
    std::int32_t* config[]{&g.configActive,&g.configBattleSpeed,&g.configMessageSpeed,&g.configCommandMemory,&g.configBgmVolume,&g.configSeVolume,&g.configMovement,&g.configCursor,&g.configFixScreen,&g.configSoundtrack};
    for(unsigned i=0;i<10;++i)*config[i]=s.config[i];
    g.sharedAbilities=s.sharedAbilities;g.sharedMagic=s.sharedMagic;g.bagSide=s.bagSide;g.entryMembers=s.entryMembers;
    std::copy(s.recollect.begin(),s.recollect.end(),g.recollect.begin());
    g.experienceRate=s.rates[0];g.gilRate=s.rates[1];g.apRate=s.rates[2];
    r->scene.dungeon=s.dungeon;std::copy(s.miniMapOptions.begin(),s.miniMapOptions.end(),r->work.miniMap.begin()+2);
    r->useLegacyActorFrequencyWaits(s.legacyFrequencyWaits);r->useLegacyActorRelativeWaits(s.legacyRelativeWaits);r->useLegacyFieldTeleport(s.legacyTeleport);
    r->debugProfile=s.debugProfile;r->frame=s.frames;
    if(s.assists){r->assists.encounters=(*s.assists)[0];r->assists.text=(*s.assists)[1];r->assists.used=true;g.boosts=s.boosts;}
    NativeSaveAccess::random(*r).restore(s.random,s.randomIndex);r->randomDraws=s.randomDraws;
    NativeSaveAccess::battleRandomUsed(g.random,s.battleRandomUsed);
    // Everything applied must read back identically before the map is entered.
    require(nativePersistentFingerprint(capture(*r))==nativePersistentFingerprint([&]{auto c=s;
        const auto& p=r->actors->at(0);c.layer=p[A::layer];c.x=p[A::x];c.y=p[A::y];c.direction=p[A::moveDirection];c.facing=p[A::facing];c.map=r->mapId;return c;}()),
        "Save could not be applied consistently.");
    NativeSaveAccess::initFieldScene(*r);
    if(s.mapEntry) {
        auto& entry=*s.mapEntry;
        require(NativeSaveAccess::mapExists(*r,entry.request[0]),"Recovery destination is not in the game data.");
        if(changed&&entry.request[1]!=-1&&!NativeSaveAccess::standable(*r,entry.request[0],entry.request[1],entry.request[2],entry.request[3]))
            entry.request[1]=-1; // The map's own starting place.
        NativeSaveAccess::applyMapEntry(*r,entry);
        require(r->tick().outcome==FieldOutcome::transition&&r->mapId==entry.request[0]&&
            r->mapGeneration==entry.generation+1,"Recovery failed to complete its map transition.");
        return r;
    }
    const bool moved=changed&&!NativeSaveAccess::standable(*r,s.map,s.layer,s.x,s.y);
    r->enterLoadedGame({s.map,moved?-1:s.layer,s.x,s.y,s.direction,0},s.fieldResume.has_value());
    if(moved){const auto& at=r->actors->at(0);s.layer=at[A::layer];s.x=at[A::x];s.y=at[A::y];s.direction=at[A::moveDirection];s.facing=at[A::facing];}
    if(s.fieldResume)NativeSaveAccess::applyFieldResume(*r,*s.fieldResume);
    // init_load: the saved map at the saved spot, with every persistent owner intact.
    const auto& player=r->actors->at(0);
    require(r->mapId==s.map&&player[A::layer]==s.layer&&player[A::x]==s.x&&player[A::y]==s.y&&player[A::facing]==s.facing,"Save could not restore its location.");
    auto after=capture(*r);after.random=s.random;after.randomIndex=s.randomIndex;after.randomDraws=s.randomDraws;after.battleRandomUsed=s.battleRandomUsed;
    require(nativePersistentFingerprint(after)==nativePersistentFingerprint(s),"Save did not survive entering its map.");
    return r;
}
}
