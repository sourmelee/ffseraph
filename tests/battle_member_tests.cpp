#include "battle_member_replay.h"
#include "battle_tables.h"
#include "field_story.h"
#include <iostream>
using namespace seraph;
using member_test::check;
namespace {
void initialization() {
    MemberStatusImage m;m.words.fill(0xa5a5a5a5);initMemberStatus(m);const auto v=m.view();
    check(v.u32(0x30)==0xa5a5a5a5 && v.u32(0x38)==0xa5a5a5a5 && v.u16(0xb6)==0xa5a5 && v.u32(0xbc)==0xa5a5a5a5,"Member Init destroyed identity/start/appearance words");
    check(v.u8(0x114)==0 && v.u32(0xc0)==0 && v.u32(0x118)==0 && v.u32(0x1b4)==0 && v.u32(0x1d4)==0,"Member Init failed to reset owned fields");
    check(v.u16(0x494)==0xffff && v.u16(0x496)==0xa5a5 && v.u32(0x49c)==0xffffffff && v.u32(0x4ac)==0,"Member Init last-command aliases differ");
    check(v.u32(0x224)==0xa5a5a5a5 && v.u32(0x310)==0xa5a5a5a5 && v.u32(0x4c0)==0xa5a5a5a5,"Member Init cleared unrelated fields");
    setBattleMemberName(m,"Sol");check(v.u8(0)==83 && v.u8(3)==0 && v.u8(4)==0xa5,"Member strcpy changed bytes after terminator");
    const auto before=m.words;bool bad=false;try {setBattleMemberName(m,std::string(48,'x'));} catch(const Unsupported&) {bad=true;}check(bad && m.words==before,"Member name bounds fail before mutation");
}
void retail(const std::filesystem::path& root) {
    const auto boot=Bytes::load(root/"boot_data.dat"),raw=Bytes::load(root/"chara_set.dat");const auto start=startingData(raw);const auto scenario=scenarioStarts(boot).at(0);
    FieldStoryRuntime s(root);check(s.battlePersistent.members.size()==21 && start.characters.size()==21,"Actual New Game member count");const auto learned=startingKnowledge(start);
    for(unsigned id=0;id<21;++id) {
        const auto v=s.battlePersistent.members.at(int(id)).view();const auto& c=start.characters[id];check(v.u8(0x30)==id && v.u8(0x34)==c.job && v.u8(0x32)==c.rawIdentity[1],"Original member identity/job/side association");
        for(unsigned j=0;j<20;++j) check(v.u8(0xd8+j)==3 && v.u8(0xc4+j)==0 && v.u16(0xec+2*j)==0,"Original New Game caps/levels/AP");
        for(unsigned j=0;j<5;++j) check(v.u16(0x4e +2*j)==c.equipment[j],"Original equipped item provenance");
        for(unsigned j=0;j<16;++j) check(v.u8(0x9c+j)==learned[id].abilityBits[j],"Original learned ability provenance");for(unsigned j=0;j<32;++j) check(v.u8(0x5c+j)==learned[id].magicBits[j],"Original learned magic provenance");
        check(v.i32(0x118)==v.i32(0x1f0) && v.i32(0x11c)==v.i32(0x1f4) && v.i32(0x120)==0 && v.u32(0xac)==0,"Original current vitals/status/command enable");
        check(v.u32(0x49c)==0xffffffff && v.u16(0x4a8)==0x0101 && v.u32(0x4aa)==0xffff0101 && v.u32(0x4c0)==0xffffffff,"InitGameData last-command sentinels");
        check(v.u32(0xbc)==(id<8?1U:2U),"Heroes/guest job-system ownership");
    }
    const auto sol=s.battlePersistent.members.at(0).view();check(sol.u8(0x34)==1 && sol.u8(0x114)==2 && sol.u16(0x302)==4 && sol.u16(0x304)==5 && sol.u16(0x412)==4,"Sol Jobless/Counter/command ownership");
    check(sol.i32(0x118)==71 && sol.i32(0x11c)==21 && sol.i32(0x20c)==12 && sol.i32(0x210)==100,"Actual Sol level3 original derived vitals/weapon");
    std::cout<<"MEMBERS actual21 caps3; Sol job="<<unsigned(sol.u8(0x34))<<" level="<<unsigned(sol.u8(0x114))+1<<" HP="<<sol.i32(0x118)<<" MP="<<sol.i32(0x11c)<<" ATK="<<sol.i32(0x20c)<<" hit="<<sol.i32(0x210)<<" equipment="<<sol.u16(0x4e)<<','<<sol.u16(0x50)<<','<<sol.u16(0x52)<<','<<sol.u16(0x54)<<','<<sol.u16(0x56)<<'\n';
    check(s.battlePersistent.learnedJobs==2 && s.battlePersistent.experienceRate==100 && s.battlePersistent.gilRate==100 && s.battlePersistent.apRate==100,"Original Jobless mask/reward defaults");
    const auto old=s.battlePersistent.members.at(0).words;auto invalid=start;invalid.characters[0].equipment[0]=65535;bool bad=false;
    try {initializeNewGameMembers(s.battlePersistent,s.memberTables,invalid,scenario,s.names.defaults);} catch(const std::exception&) {bad=true;}
    check(bad && s.battlePersistent.members.at(0).words==old && s.battlePersistent.members.size()==21,"Failed new roster replaced persistent members");
    // Real name-menu owner must update the same persistent member, not a probe.
    auto& menu=s.scene.nameInput;menu.set(0,1,0,0,s.names,[](int id,const FieldNames&){return id?std::string("Sol"):std::string("name");});menu.open();for(unsigned i=0;i<6;++i) menu.tick(FieldNameAction::none,s.names,[](int){});menu.edit("Jack");menu.tick(FieldNameAction::accept,s.names,[](int){});
    const auto named=s.battlePersistent.members.at(0).view();check(s.names.members[0]=="Jack" && named.u8(0)=='J' && named.u8(4)==0 && named.u8(0x30)==0,"Accepted field name lost persistent combat ownership");
}
}
int main(int argc,char** argv) {
    try {
        if(argc!=3) throw std::runtime_error("Expected imported fixtures and original assets");unsigned jobs=0,equip=0;const auto doc=oracle::load(std::filesystem::path(argv[1])/"job_oracle_vectors.fov").at("document");
        for(const auto& c:doc.at("cases").array) if(member_test::supports(c.at("fn").string())) {member_test::replayJob(c);++jobs;}
        const auto b=oracle::load(std::filesystem::path(argv[1])/"battle_oracle_vectors.fov").at("document");for(const auto& c:b.at("equip").array) {member_test::replayEquip(c);++equip;}
        initialization();retail(argv[2]);std::cout<<jobs<<" original ARM job/innate/passive records; "<<equip<<" complete ARM equipment images; 2 grouped initialization/retail cases, 0 failures\n";return 0;
    } catch(const std::exception& e) {std::cerr<<e.what()<<'\n';return 1;}
}
