#include "battle_action_request.h"
#include "battle_spells.h"
#include <fstream>
#include <iostream>
#include <sstream>

using namespace seraph;
namespace {
void require(bool ok,const char* why) {if(!ok) throw std::runtime_error(why);}
BattleState decodeImage(const std::string& encoded) {
    BattleState state;std::size_t first=0,index=0;
    while(first<encoded.size()) {
        const auto end=encoded.find(',',first),colon=encoded.find(':',first);
        require(colon!=std::string::npos && (end==std::string::npos || colon<end),"Malformed image run");
        const auto count=std::stoul(encoded.substr(first,colon-first));
        const auto value=std::stoul(encoded.substr(colon+1,end==std::string::npos?end:end-colon-1),nullptr,16);
        require(count>0 && count<=state.words.size()-index,"Image run outside complete battle owner");
        for(std::size_t k=0;k<count;++k) state.words[index++]=std::uint32_t(value);
        if(end==std::string::npos) break;first=end+1;
    }
    require(index==state.words.size(),"Incomplete native battle image");return state;
}
void same(const BattleState& actual,const BattleState& expected,unsigned profile) {
    for(unsigned i=0;i<actual.words.size();++i) if(actual.words[i]!=expected.words[i]) {
        std::ostringstream why;why<<"Request profile "<<profile<<" full image differs at 0x"<<std::hex<<4*i
            <<": expected "<<expected.words[i]<<", actual "<<actual.words[i];
        throw std::runtime_error(why.str());
    }
}
Bytes packet(const std::string& hex) {
    require(hex.size()%2==0,"Malformed opcode packet");Bytes out;out.data.push_back(0);
    for(unsigned i=0;i<hex.size();i+=2) out.data.push_back(std::uint8_t(std::stoul(hex.substr(i,2),nullptr,16)));
    out.data.push_back(255);return out;
}
BattleState explicitRequest() {
    BattleState b;b.view().put32(0x81c0,0);b.view().put32(0x81dc,6);
    b.view().put32(0x81f0,2);b.view().put32(0x81f4,3);
    b.actor(6).put32(4,6);b.actor(6).put32(0x14,1);
    for(unsigned i=0;i<13;++i)b.view().put32(0x8138+4*i,UINT32_MAX);
    return b;
}
void retainedBoundaries() {
    unsigned cases=0;
    for(int type:{0,1,2}) for(unsigned kind=0;kind<6;++kind) {
        auto b=explicitRequest();BattlePersistentState game;game.commands[1]=BattleCommandImage{};
        game.random.inject({0x87654321});unsigned callbacks=0;
        std::function<void()> position=[&]{++callbacks;};
        if(kind==0)b.actor(6).put32(0x14,0); // party SetPlayAction stays separate
        else if(kind==1)b.view().put32(0x81f0,UINT32_MAX); // native default targeting
        else if(kind==2)b.actor(6).put64(0x188,1); // owned effect release
        else if(kind==3)position={};
        else if(kind==4)b.actor(6).put32(0x41c,2);
        else b.view().put32(0x81f4,13);
        const auto before=b;bool stopped=false;
        try {requestBattleScriptEnemyCommand(b,game,type,1,position);}catch(const Unsupported&) {stopped=true;}
        require(stopped,"Unowned request branch lost its boundary");
        same(b,before,1000+cases++);require(!callbacks && !game.random.used(),"Unowned request mutated callback/RNG owners");
    }
    for(int type:{-1,4}) {
        auto b=explicitRequest();BattlePersistentState game;const auto before=b;bool stopped=false;
        try {requestBattleScriptEnemyCommand(b,game,type,1,[]{});}catch(const Unsupported&) {stopped=true;}
        require(stopped,"Unknown request type boundary");same(b,before,1000+cases++);
    }
    // The native early return precedes target, status-effect and callee ownership.
    auto b=explicitRequest();b.actor(6).put32(0xb4,0x80);b.actor(6).put64(0x188,1);
    b.view().put32(0x81f0,UINT32_MAX);const auto before=b;BattlePersistentState game;
    require(!requestBattleScriptEnemyCommand(b,game,1,336,{}),"KO early return ordering");same(b,before,1000+cases++);
    for(int type:{1,2}) {
        auto legacy=explicitRequest();legacy.view().put32(0x81f0,UINT32_MAX);legacy.actor(6).put64(0x188,1);
        const auto legacyBefore=legacy;std::string reason;unsigned calls=0;
        try {requestBattleScriptEnemyCommand(legacy,game,type,336,[&]{++calls;},true);}
        catch(const Unsupported& e) {reason=e.what();}
        require(reason=="Native BSC_SetAction requires an implemented enemy command branch","Legacy checkpoint guard ordering/message");
        same(legacy,legacyBefore,1000+cases++);require(!calls,"Legacy guard called position service");
    }
    std::cout<<cases<<" retained boundary/early-return contracts matched\n";
}
}
int main(int argc,char** argv) {try {
    require(argc==2,"Expected independent enemy request ARM fixture");std::ifstream in(argv[1]);
    require(bool(in),"Cannot open enemy request fixture");std::string line;std::getline(in,line);
    require(line=="SERAPH_ENEMY_MAGIC_REQUEST_ARM_V1","Enemy request fixture version");
    unsigned requests=0,uses=0,weights=0;
    while(std::getline(in,line)) {
        std::istringstream row(line);char tag;row>>tag;
        if(tag=='R') {
            int type,id;unsigned flags,play,expected,positions,draws;std::string before,after;
            require(bool(row>>type>>id>>flags>>play>>expected>>positions>>draws>>before>>after),"Request fixture row");
            auto b=decodeImage(before);const auto want=decodeImage(after);BattlePersistentState game;
            game.random.inject({0x87654321});
            if(type==0) {game.commands[id].view().put16(0x24,flags);game.commands[id].view().put8(0x26,play);}
            const auto commandBefore=type==0?game.commands.at(id).words:BattleCommandImage{}.words;
            unsigned calls=0;const auto actual=requestBattleScriptEnemyCommand(b,game,type,id,[&]{++calls;});
            require(actual==bool(expected),"Native request return");require(calls==positions,"Native CheckEnemyPosition call count");
            require(game.random.used()==draws,"Request introduced an RNG draw");same(b,want,requests);
            require(game.magic.empty() && game.items.empty() && game.members.empty(),"Explicit enemy request introduced table/member dependencies");
            require(type!=0 || game.commands.at(id).words==commandBefore,"Command record mutated");++requests;
        } else if(tag=='U') {
            unsigned category,status,flags,expected,draws;
            require(bool(row>>category>>status>>flags>>expected>>draws),"Magic-use fixture row");
            BattleState b;BattleMagicImage magic;b.actor(6).put32(0xb4,status);
            magic.view().put8(0x10,category);magic.view().put8(0x20,flags);
            const auto before=b;const auto spellBefore=magic.words;
            require(battleMagicSealedOK(b.actor(6),magic.view())==bool(expected),"Native IsMagicUse seal gate");
            require(!draws && b.words==before.words && magic.words==spellBefore,"Pure IsMagicUse changed an owner");++uses;
        } else if(tag=='W') {
            std::string hex;std::uint32_t raw;int type,id;unsigned draws,next;
            require(bool(row>>hex>>raw>>type>>id>>draws>>next),"Weighted selection fixture row");
            auto code=packet(hex);State state;unsigned actualDraws=0,calls=0;int selectedType=-9,selectedId=-9;
            state.randomWord=[&]{++actualDraws;return raw;};
            state.queueAction=[&](int typ,int identity){++calls;selectedType=typ;selectedId=identity;return true;};
            ScriptMachine machine(code,1,0,code.data.size());const auto step=machine.step(state);
            require(step.outcome==Outcome::yielded && state.actionQueued && calls==1,"Native weighted request yield");
            require(selectedType==type && selectedId==id,"Native weighted <= cumulative selection");
            require(actualDraws==draws && machine.pc()==next,"Native weighted RNG count/continuation PC");++weights;
        } else throw std::runtime_error("Unknown enemy request fixture tag");
        std::string trailing;require(!(row>>trailing),"Unexpected fixture columns");
    }
    require(requests==111 && uses==96 && weights==42,"Incomplete independent original ARM matrix");
    retainedBoundaries();
    std::cout<<requests<<" complete original ARM request images, "<<uses<<" IsMagicUse profiles, "<<weights
        <<" weighted opcode profiles matched; zero extra request RNG draws\n";return 0;
} catch(const std::exception& e) {std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
