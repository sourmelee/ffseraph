#include "seraph.h"
#include <algorithm>

namespace seraph {
std::vector<ScenarioStart> scenarioStarts(const Bytes& boot) {
    // LoadScenarioData: LE section pointers, signed BE count, four byte-length strings,
    // 18 common bytes and 46 selected-scenario bytes. Other records skip that same tail.
    const std::size_t begin=boot.le32(4),end=boot.le32(8);
    if(begin<12 || end<begin || end>boot.data.size() || end-begin<2)
        throw std::runtime_error("Invalid scenario section bounds");
    const int count=boot.sbe16(begin);
    if(count<0 || std::size_t(count)>(end-begin-2)/68)
        throw std::runtime_error("Scenario count exceeds section");
    auto require=[&](std::size_t at,std::size_t n) {
        if(at>end || n>end-at) throw std::runtime_error("Truncated scenario record");
    };
    std::size_t at=begin+2;
    std::vector<ScenarioStart> result;
    for(int id=0;id<count;++id) {
        ScenarioStart record; record.sourceOffset=at;
        for(auto& title:record.titles) {
            require(at,1); auto length=boot.u8(at++); require(at,length);
            title.assign(boot.data.begin()+at,boot.data.begin()+at+length); at+=length;
        }
        require(at,64);
        std::copy_n(boot.data.begin()+at,18,record.metadata.begin()); at+=18;
        std::copy_n(boot.data.begin()+at,46,record.tail.begin());
        record.beforeStory=boot.u8(at+4);
        record.leaders={boot.u8(at+5),boot.u8(at+6)};
        record.activeParty=boot.u8(at+7);
        record.map=boot.sbe16(at+17);
        record.tileX=boot.u8(at+19); record.tileY=boot.u8(at+20);
        at+=46; result.push_back(std::move(record));
    }
    return result;
}
InitialParty scenarioInitialParty(const ScenarioStart& start,std::size_t characterCount) {
    InitialParty party;
    if(start.activeParty>=party.groups.size()) throw Unsupported("Scenario active party outside three stored groups");
    for(auto id:start.leaders) if(id>=characterCount) throw Unsupported("Scenario leader references missing character");
    party.active=start.activeParty;
    for(auto& group:party.groups) group.fill(-1);
    // InitGameData clears groups, calls FieldClass::SetPartyMember(0, first leader),
    // then directly sets group0 and group1 leaders. The active group1 write is overwritten.
    party.groups[party.active][0]=int(start.leaders[0]);
    party.groups[0][0]=int(start.leaders[0]);
    party.groups[1][0]=int(start.leaders[1]);
    return party;
}
}
