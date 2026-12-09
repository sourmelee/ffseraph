// Frozen ARM replays (FFOracle 0.13.0 fixtures, original MoveScript under Unicorn) for
// the ops owned since 0.1.308: prog 0x0d (LearnForgetAbility), pdata 0x6f
// (MargePartyData), vmop 0x40 (RandomJump) and dialog 0x16 / 0xaa / 0x54 (menu
// pauses, field end). GameClass images are sparse runs over a zero image
// (tools/field_oracle.py _apply_runs); expected runs are the bytes after the op.
#include "field_runtime.h"
#include "field_items.h"
#include "oracle_data.h"
#include <algorithm>
#include <cstdio>
#include <functional>
#include <iostream>
#include <map>
#include <set>

using namespace seraph;
namespace {
void require(bool ok,const std::string& why){if(!ok)throw std::runtime_error(why);}
int word(std::int64_t n){const auto u=std::uint32_t(n);return u<=0x7fffffffU?int(u):int(std::int64_t(u)-0x100000000LL);}
std::vector<std::uint8_t> hexBytes(const std::string& text) {
    std::vector<std::uint8_t> out;for(std::size_t i=0;i+1<text.size();i+=2)out.push_back(std::uint8_t(std::stoul(text.substr(i,2),nullptr,16)));return out;
}
struct Image {
    std::map<std::size_t,std::uint8_t> bytes;
    void apply(const oracle::Node& runs){for(const auto& run:runs.array){const auto at=std::size_t(run.at(0).number());const auto b=hexBytes(run.at(1).string());for(std::size_t i=0;i<b.size();++i)bytes[at+i]=b[i];}}
    std::uint8_t u8(std::size_t at) const {const auto i=bytes.find(at);return i==bytes.end()?0:i->second;}
    std::int32_t i32(std::size_t at) const {std::uint32_t v=0;for(unsigned i=0;i<4;++i)v|=std::uint32_t(u8(at+i))<<(8*i);return std::int32_t(v);}
};
// Every byte an expected run touches must lie in a region this replay compares or names.
void covered(const oracle::Node& runs,const std::function<bool(std::size_t)>& inside,const char* what) {
    for(const auto& run:runs.array){const auto at=std::size_t(run.at(0).number());const auto n=hexBytes(run.at(1).string()).size();
        for(std::size_t i=0;i<n;++i)require(inside(at+i),std::string(what)+": original write outside the compared regions at "+std::to_string(at+i));}
}
std::vector<std::uint8_t> packetOf(const oracle::Node& state){return hexBytes(state.at("op").string());}
FieldEvent event(const std::vector<std::uint8_t>& packet,std::size_t tail=1) {
    FieldEvent e{};e.header[1]=10;e.header[7]=1;e.header[8]=4;e.commands={{100,packet}};
    for(std::size_t i=0;i<tail;++i)e.commands.push_back({100+packet.size()+i,{0x57}});return e;
}
constexpr std::size_t memberBase=0x1a180,memberSize=0x4c4,memberCount=0x1a17c,bagNo=0x21730;
constexpr std::size_t magicTable=0x21494,abilityTable=0x214f4,gil=0x21488,sortMode=0x21420;
constexpr std::size_t quantities=0x21734,lists=0x23534,bagStride=0xa00,items=0x25380,itemSize=0x60;

// prog 0x0d: member +0x9c / shared tables, InitMemberAbilitySlot + SetJobStatus hooks.
std::array<unsigned,2> replayAbility(const oracle::Node& document) {
    unsigned exact=0,boundary=0,index=0;
    for(const auto& record:document.at("vectors").array) {
        ++index;const auto& state=record.at("state");const auto packet=packetOf(state);if(packet.at(0)!=0x0d)continue;
        try {
            const auto& expect=record.at("expect");
            require(expect.at("prints").number()==0&&expect.at("null").number()==0,"Unexpected prints");
            Image gc;gc.apply(state.at("gc"));Image want=gc;want.apply(expect.at("gc"));
            const int member=packet.at(1),ability=packet.at(2),flags=packet.at(3);
            const bool global=(flags&2)!=0;const int count=gc.i32(memberCount);const int bag=gc.i32(bagNo);
            require(count>=0&&count<=24,"Synthetic member count outside the native table");
            BattlePersistentState game;game.bagSide=unsigned(bag);
            const int records=global?count:24;
            for(int id=0;id<records;++id){MemberStatusImage m;auto v=m.view();for(std::size_t k=0;k<16;++k)v.put8(0x9c+k,gc.u8(memberBase+memberSize*std::size_t(id)+0x9c+k));game.members[id]=m;}
            for(unsigned b=0;b<3;++b)for(std::size_t k=0;k<16;++k)game.sharedAbilities[b][k]=gc.u8(abilityTable+16*b+k);
            Bytes constants{std::vector<std::uint8_t>(512)};FieldSceneServices services(constants);services.progression=&game;
            std::vector<std::vector<std::int64_t>> hooks;
            services.refreshLearnedAbility=[&](MemberStatusImage& m,bool slots){
                int id=-1;for(auto& [k,v]:game.members)if(&v==&m)id=k;
                if(slots)hooks.push_back({1,id});hooks.push_back({0,id});
            };
            FieldBanks banks(0);FieldMachine vm({event(packet)},10);
            require(vm.step(banks)==FieldOutcome::service&&vm.service()->opcode==0x0d,"LearnAbility request");
            const bool outside=ability<128&&((global&&(bag<0||bag>2))||(!global&&member>=24));
            if(outside) {
                // The original writes past the owned tables (member >= 24 or bag >= 3); FFSeraph refuses.
                bool refused=false;try{services.apply(*vm.service());}catch(const Unsupported&){refused=true;}
                require(refused,"Write outside the owned tables was accepted");++boundary;continue;
            }
            require(services.apply(*vm.service()),"LearnAbility owner refused");vm.completeService();
            std::vector<std::vector<std::int64_t>> wanted;
            for(const auto& h:expect.at("hooks").array){
                const auto& name=h.at(0).string();require(h.at(2).number()==0,"Hook flag");
                wanted.push_back({name=="GameClass::InitMemberAbilitySlot"?1:(name=="GameClass::SetJobStatus"?0:-1),h.at(1).number()});
            }
            require(hooks==wanted,"Hook order differs from ARM");
            // Compared regions: the members' ability bits and the three shared tables.
            const auto compared=[&](std::size_t at){
                if(at>=abilityTable&&at<abilityTable+48)return true;
                if(at<memberBase||at>=memberBase+memberSize*24)return false;
                const auto k=(at-memberBase)%memberSize;return k>=0x9c&&k<0xac;
            };
            covered(expect.at("gc"),compared,"LearnAbility");
            for(unsigned b=0;b<3;++b)for(std::size_t k=0;k<16;++k)require(game.sharedAbilities[b][k]==want.u8(abilityTable+16*b+k),"Shared ability table differs");
            for(auto& [id,m]:game.members)for(std::size_t k=0;k<16;++k)require(m.view().u8(0x9c+k)==want.u8(memberBase+memberSize*std::size_t(id)+0x9c+k),"Member ability bits differ");
            require(!vm.waiting()&&vm.location().block==1,"LearnAbility did not continue");++exact;
        } catch(const std::exception& e){throw std::runtime_error("field_prog record "+std::to_string(index)+": "+e.what());}
    }
    return {exact,boundary};
}

// pdata 0x6f: wallets, bags (quantities and sorted lists), shared tables and the bag in use.
// Not modelled: SortItem's key scratch (GameClass+0x185c0) and the bag pointers (+0x25338/+0x25340).
unsigned replayMerge(const oracle::Node& document) {
    unsigned exact=0,index=0;
    for(const auto& record:document.at("vectors").array) {
        ++index;const auto& state=record.at("state");const auto packet=packetOf(state);if(packet.at(0)!=0x6f)continue;
        try {
            const auto& expect=record.at("expect");
            require(expect.at("prints").number()==0&&expect.at("null").number()==0&&expect.at("hooks").array.empty(),"Unexpected hooks");
            Image gc;gc.apply(state.at("gc"));Image want=gc;want.apply(expect.at("gc"));
            std::array<int,18> order{};require(state.at("order").array.size()==18,"Order table shape");
            for(unsigned i=0;i<18;++i)order[i]=word(state.at("order").at(i).number());
            FieldItemInventory bag;FieldMoney money;BattlePersistentState game;
            const auto side=gc.i32(bagNo);require(side>=0&&side<3,"Synthetic bag outside the native tables");
            bag.activeBag=money.side=game.bagSide=unsigned(side);bag.sortMode=gc.i32(sortMode);
            for(unsigned b=0;b<3;++b){
                money.wallets[b]=gc.i32(gil+4*b);
                for(std::size_t k=0;k<32;++k)game.sharedMagic[b][k]=gc.u8(magicTable+32*b+k);
                for(std::size_t k=0;k<16;++k)game.sharedAbilities[b][k]=gc.u8(abilityTable+16*b+k);
                for(std::size_t i=0;i<640;++i){bag.counts[b][i]=gc.i32(quantities+bagStride*b+4*i);bag.slots[b][i]=gc.i32(lists+bagStride*b+4*i);}
            }
            for(int id=0;id<640;++id) {
                bool stocked=false;for(unsigned b=0;b<3;++b)stocked=stocked||bag.counts[b][std::size_t(id)]>0;
                if(!stocked)continue;
                BattleItemImage r;auto v=r.view();for(std::size_t k=0;k<itemSize;++k)v.put8(k,gc.u8(items+itemSize*std::size_t(id)+k));game.items[id]=r;
            }
            Bytes constants{std::vector<std::uint8_t>(512)};FieldSceneServices services(constants);
            services.mergePartyData=[&]{fieldMargePartyData(bag,money,game,order);};
            FieldBanks banks(0);FieldEventLoop loop({event(packet)});
            const auto result=loop.tick(banks,{},services);require(!result.service&&loop.rootCount()==0,"MargePartyData dispatch");
            const auto compared=[&](std::size_t at){
                return (at>=gil&&at<gil+12)||(at>=magicTable&&at<abilityTable+48)||(at>=bagNo&&at<bagNo+4)||
                    (at>=quantities&&at<quantities+3*bagStride)||(at>=lists&&at<lists+3*bagStride);
            };
            const auto named=[&](std::size_t at){return compared(at)||(at>=0x185c0&&at<0x185c0+8*640)||(at>=0x25338&&at<0x25348);};
            covered(expect.at("gc"),named,"MargePartyData");
            require(std::int32_t(bag.activeBag)==want.i32(bagNo)&&std::int32_t(money.side)==want.i32(bagNo)&&std::int32_t(game.bagSide)==want.i32(bagNo),"Bag in use differs");
            for(unsigned b=0;b<3;++b){
                require(money.wallets[b]==want.i32(gil+4*b),"Wallet differs from ARM");
                for(std::size_t k=0;k<32;++k)require(game.sharedMagic[b][k]==want.u8(magicTable+32*b+k),"Shared magic differs");
                for(std::size_t k=0;k<16;++k)require(game.sharedAbilities[b][k]==want.u8(abilityTable+16*b+k),"Shared abilities differ");
                for(std::size_t i=0;i<640;++i){
                    require(bag.counts[b][i]==want.i32(quantities+bagStride*b+4*i),"Quantity differs from ARM (bag "+std::to_string(b)+" item "+std::to_string(i)+")");
                    require(bag.slots[b][i]==want.i32(lists+bagStride*b+4*i),"Sorted list differs from ARM (bag "+std::to_string(b)+" slot "+std::to_string(i)+")");
                }
            }
            ++exact;
        } catch(const std::exception& e){throw std::runtime_error("field_pdata record "+std::to_string(index)+": "+e.what());}
    }
    return exact;
}

// vmop 0x40: registry (1, target, 0) and GetRand use; Rand(n) = (GetRand() & 0x7fffffff) % n, Rand(0) = 0.
unsigned replayRandomJump(const oracle::Node& document) {
    unsigned exact=0,index=0;
    for(const auto& record:document.at("vectors").array) {
        ++index;const auto& state=record.at("state");const auto packet=packetOf(state);if(packet.at(0)!=0x40)continue;
        try {
            const auto& expect=record.at("expect");const auto& frame=expect.at("ret").at("frame");
            require(frame.at(4).number()==1&&frame.at(6).number()==0,"Registry shape");
            const int target=word(frame.at(5).number());
            std::vector<std::uint32_t> words;for(const auto& w:state.at("rand").array)words.push_back(std::uint32_t(w.number()));
            std::size_t used=0;FieldBanks banks(0);
            banks.randomReference=[&](std::int32_t n)->std::int32_t{if(!n)return 0;return std::int32_t((words.at(used++)&0x7fffffffU)%std::uint32_t(n));};
            FieldMachine vm({event(packet,std::size_t(std::max(1,target)))},10);
            require(vm.step(banks)==FieldOutcome::running,"RandomJump must continue");
            require(int(vm.location().block)==target,"RandomJump target differs from ARM");
            require(used==std::size_t(expect.at("rand_used").number())&&expect.at("hooks").array.empty()&&expect.at("prints").number()==0,"RandomJump RNG use differs");
            ++exact;
        } catch(const std::exception& e){throw std::runtime_error("field_vmop record "+std::to_string(index)+": "+e.what());}
    }
    return exact;
}

// vmop 0x06: the script timer (FieldClass bytes 0..11: flags, ticks, sub) and the work area.
unsigned replayTimer(const oracle::Node& document) {
    unsigned exact=0,index=0;
    for(const auto& record:document.at("vectors").array) {
        ++index;const auto& state=record.at("state");const auto packet=packetOf(state);if(packet.at(0)!=0x06)continue;
        try {
            const auto& expect=record.at("expect");
            const auto before=hexBytes(state.at("fc0").string()),after=hexBytes(expect.at("ret").at("fc0").string());
            require(before.size()==12&&after.size()==12,"Timer image shape");
            const auto le=[](const std::vector<std::uint8_t>& b,std::size_t at){return std::int32_t(std::uint32_t(b[at])|std::uint32_t(b[at+1])<<8|std::uint32_t(b[at+2])<<16|std::uint32_t(b[at+3])<<24);};
            FieldBanks banks(0);
            for(int k=0;k<32;++k){const auto key=[&]{char s[16];std::snprintf(s,sizeof s,"0x%x",0xe9ac+4*k);return std::string(s);}();
                const auto& fc=state.at("fc").object;const auto it=fc.find(key);if(it!=fc.end())banks.setVariable(2,k,word(it->second.number()));}
            banks.timer={before[0],le(before,4),le(before,8)};
            FieldMachine vm({event(packet)},10);
            require(vm.step(banks)==FieldOutcome::running,"Script timer must not request a service");
            require(banks.timer.flags==after[0]&&banks.timer.ticks==le(after,4)&&banks.timer.sub==le(after,8),"Script timer differs from ARM");
            for(const auto& [key,value]:expect.at("fc").object){
                const auto at=std::stoul(key,nullptr,16);
                if(at>=0xf46c&&at<0xf494)require(vm.scriptWork()[(at-0xf46c)/4]==word(value.number()),"Timer work area differs");
            }
            require(expect.at("hooks").array.empty()&&expect.at("prints").number()==0,"Timer hooks");++exact;
        } catch(const std::exception& e){throw std::runtime_error("field_vmop record "+std::to_string(index)+": "+e.what());}
    }
    return exact;
}

// pdata 0xab: member +0x58 = the s16 value, sign-extended; member through bank 2 with mask bit 0.
unsigned replayMemberField(const oracle::Node& document) {
    unsigned exact=0,index=0;
    for(const auto& record:document.at("vectors").array) {
        ++index;const auto& state=record.at("state");const auto packet=packetOf(state);if(packet.at(0)!=0xab)continue;
        try {
            const auto& expect=record.at("expect");
            Image gc;gc.apply(state.at("gc"));Image want=gc;want.apply(expect.at("gc"));
            BattlePersistentState game;
            for(int id=0;id<24;++id){MemberStatusImage m;m.view().put32(0x58,std::uint32_t(gc.i32(memberBase+memberSize*std::size_t(id)+0x58)));game.members[id]=m;}
            FieldBanks banks(0);for(unsigned k=0;k<state.at("bank2").array.size();++k)banks.setVariable(2,int(k),word(state.at("bank2").at(k).number()));
            FieldMachine vm({event(packet)},10);
            require(vm.step(banks)==FieldOutcome::service&&vm.service()->opcode==0xab,"Member field request");
            for(unsigned k=0;k<10;++k)require(vm.scriptWork()[k]==word(expect.at("work").at(k).number()),"Member field work area differs");
            Bytes constants{std::vector<std::uint8_t>(512)};FieldSceneServices services(constants);services.progression=&game;
            require(services.apply(*vm.service()),"Member field owner refused");vm.completeService();
            const auto compared=[&](std::size_t at){return at>=memberBase&&at<memberBase+memberSize*24&&(at-memberBase)%memberSize>=0x58&&(at-memberBase)%memberSize<0x5c;};
            covered(expect.at("gc"),compared,"Member field");
            for(auto& [id,m]:game.members)require(m.view().i32(0x58)==want.i32(memberBase+memberSize*std::size_t(id)+0x58),"Member +0x58 differs from ARM");
            ++exact;
        } catch(const std::exception& e){throw std::runtime_error("field_pdata record "+std::to_string(index)+": "+e.what());}
    }
    return exact;
}

// dialog 0x16 / 0xaa: wait kind 0x14 + mode 0x30001 / 0x30007 + extra; 0x54: mode 0x100000 + extra, no wait.
unsigned replayMenus(const oracle::Node& document) {
    unsigned exact=0,index=0;constexpr std::int64_t scratch=0x5a5a5a5a;
    for(const auto& record:document.at("vectors").array) {
        ++index;const auto& state=record.at("state");const auto packet=packetOf(state);
        if(packet.at(0)!=0x16&&packet.at(0)!=0xaa&&packet.at(0)!=0x54)continue;
        try {
            const auto& expect=record.at("expect");const auto& frame=expect.at("frame");
            require(expect.at("hooks").array.empty()&&expect.at("prints").number()==0,"Menu op hooks");
            for(const auto& w:expect.at("work").array)require(w.number()==scratch,"Menu op touched the work area");
            FieldBanks banks(0);FieldMachine vm({event(packet)},10);
            require(vm.step(banks)==FieldOutcome::service,"Menu op request");
            FieldEventMode mode{0x20000,0x20000};
            if(packet[0]==0x54)vm.applyFieldEndService(mode);else vm.applyMenuService(mode);
            const bool waits=frame.at(11).number()==1;
            require(waits==vm.waiting(),"Wait request differs from ARM");
            if(waits)require(frame.at(12).number()==0x14&&frame.at(13).number()==0,"Wait kind differs");
            else require(frame.at(11).number()==scratch,"Field end wrote a wait");
            require(frame.at(14).number()==1&&frame.at(16).number()==1&&mode.next==frame.at(15).number()&&mode.nextParameter==0,"Mode request differs from ARM");
            require(vm.location().block==1,"Menu op did not advance");++exact;
        } catch(const std::exception& e){throw std::runtime_error("field_dialog record "+std::to_string(index)+": "+e.what());}
    }
    return exact;
}
}

int main(int argc,char** argv) {
    try {
        require(argc==5,"Usage: prog.fov pdata.fov vmop.fov dialog.fov");
        const auto prog=oracle::load(argv[1]),pdata=oracle::load(argv[2]),vmop=oracle::load(argv[3]),dialog=oracle::load(argv[4]);
        const auto ability=replayAbility(prog.at("document"));
        const auto merge=replayMerge(pdata.at("document"));
        const auto jump=replayRandomJump(vmop.at("document"));
        const auto menus=replayMenus(dialog.at("document"));
        const auto timer=replayTimer(vmop.at("document"));
        const auto field58=replayMemberField(pdata.at("document"));
        require(ability[0]+ability[1]==25&&merge==55&&jump==26&&menus==42&&timer==14&&field58==14,"Frozen record inventory changed");
        std::cout<<ability[0]<<" exact + "<<ability[1]<<" refused-boundary 0x0d, "<<merge<<" 0x6f, "<<jump<<" 0x40, "
            <<menus<<" 0x16/0xaa/0x54, "<<timer<<" 0x06, "<<field58<<" 0xab frozen ARM records, 0 failures\n";
        return 0;
    } catch(const std::exception& e){std::cerr<<e.what()<<"\n";return 1;}
}
