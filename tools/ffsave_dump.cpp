// Canonical text dump of a native *.ffsave for cross-checking independent
// readers (FFOracle ffd/formats/ffseraph_save.py prints the same lines).
#include "native_save.h"
#include "story_save.h"
#include <iostream>
using namespace seraph;
int main(int argc,char** argv) {
    if(argc!=2){std::cerr<<"ffsave_dump <file.ffsave>\n";return 2;}
    try {
        const auto s=readNativeSave(argv[1]);
        std::cout<<"meta kind="<<int(s.kind)<<" engine="<<s.engine<<" gameData="<<s.gameData<<" artwork="<<s.artwork<<" savedAt="<<s.savedAt
            <<" frames="<<s.frames<<" map="<<s.map<<" layer="<<s.layer<<" x="<<s.x<<" y="<<s.y<<" direction="<<s.direction<<" facing="<<s.facing
            <<" debug="<<s.debugProfile<<" leader="<<s.leader<<'\n';
        std::cout<<"bank base="<<s.basePage<<" page="<<s.page<<" story="<<s.story<<" language="<<s.language<<" message="<<s.messageBank<<" flags5="<<s.flags5<<'\n';
        std::cout<<"gil side="<<s.walletSide<<" wallets="<<s.wallets[0]<<","<<s.wallets[1]<<" bag="<<s.activeBag<<'\n';
        for(unsigned b=0;b<3;++b)for(unsigned i=0;i<640;++i)if(s.counts[b][i]||s.slots[b][i])std::cout<<"item bag="<<b<<" id="<<i<<" count="<<s.counts[b][i]<<" slot="<<s.slots[b][i]<<'\n';
        std::cout<<"party active="<<s.activeParty;for(const auto& g:s.groups)for(int id:g)std::cout<<' '<<id;std::cout<<'\n';
        for(const auto& m:s.members){const auto v=m.image.view();
            std::cout<<"member id="<<m.id<<" name="<<s.names.at(std::size_t(m.id))<<" job="<<int(v.u8(0x34))<<" exp="<<v.i32(0x38)<<" hp="<<v.i32(0x118)<<"/"<<v.i32(0x1f0)
                <<" mp="<<v.i32(0x11c)<<"/"<<v.i32(0x1f4)<<" status="<<v.u32(0x120)<<'\n';}
        std::cout<<"pers jobs="<<s.learnedJobs<<" config=";for(auto c:s.config)std::cout<<c<<',';std::cout<<" bagSide="<<s.bagSide<<" rates="<<s.rates[0]<<','<<s.rates[1]<<','<<s.rates[2]<<'\n';
        std::cout<<"rand index="<<s.randomIndex<<" draws="<<s.randomDraws<<" battle="<<s.battleRandomUsed<<" first="<<s.random[0]<<" last="<<s.random[623]<<'\n';
        std::cout<<"world dungeon="<<(s.dungeon?std::to_string((*s.dungeon)[0]):std::string("none"))<<" profiles="<<s.legacyFrequencyWaits<<s.legacyRelativeWaits<<s.legacyTeleport<<" extensions="<<s.extensions.size()<<'\n';
        if(s.suspend){const auto session=storySuspendFromNativeSave(s);
            std::cout<<"session runtime="<<session.runtime<<" frame="<<session.frame<<" map="<<session.map<<" inputs="<<session.journal.inputs.size()
                <<" ticks="<<session.journal.ticks<<" endpoint="<<session.state<<" layout="<<session.layout<<'\n';}
        std::cout<<"persistent="<<nativePersistentFingerprint(s)<<'\n';
        return 0;
    }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}
