#include "battle_magic_live_helpers.h"
int main(int argc,char** argv){try{
    std::cout<<std::unitbuf;check(argc==4,"Expected retail assets, archived reports and isolated output");const std::filesystem::path root=argv[1],reports=argv[2],out=argv[3];std::filesystem::create_directories(out);
    const auto old=readStoryCheckpoint(reports/"battle-execution-live-spell-25-stop-123.ffs");const auto before=readStoryCheckpoint(reports/"battle-execution-live-spell-25-before-123.ffs");
    check(old.state==17507676108508280030ULL&&before.state==542552795140279719ULL,"Frozen123 Fire captures");Session fire(old,root,out);
    check(fire.source.boundary.empty()&&storyStateFingerprint(*fire.s)==before.state,"Old failed Fire state verified, then exact successful prefix rebuilt");
    auto wrong=old;wrong.state^=1;bool rejected=false;try{Session invalid(wrong,root,out);}catch(const std::exception&){rejected=true;}check(rejected,"Changed old failed state rejected");
    std::vector<Cast> results;results.push_back(cast(fire,25,5,"hp-magic-fire-124",true));check(results.back().hpAfter[5]<results.back().hpBefore[5],"Resumed Fire damages its real selected enemy");fire.verify();
    const auto prefix=readStoryCheckpoint(reports/"battle-execution-before-actions-123.ffs");Session ice(prefix,root,out);results.push_back(cast(ice,26,-4,"hp-magic-blizzard-all-124"));
    check(results.back().paletted.count(5)&&results.back().paletted.count(6)&&results.back().hpAfter[5]<results.back().hpBefore[5]&&results.back().hpAfter[6]<results.back().hpBefore[6],"Blizzard all damages both actual Goblins");ice.verify();
    Session healing(prefix,root,out);results.push_back(cast(healing,25,-2,"hp-magic-party-fire-124"));const auto injury=results.back();
    check(injury.hpAfter[0]>0&&injury.hpAfter[1]>0&&injury.hpAfter[0]<injury.hpBefore[0]&&injury.hpAfter[1]<injury.hpBefore[1],"UI-selected party Fire creates two real surviving injuries");
    results.push_back(cast(healing,7,-2,"hp-magic-cura-all-124"));const auto& cure=results.back();
    check(cure.hpAfter[0]>cure.hpBefore[0]&&cure.hpAfter[1]>cure.hpBefore[1]&&cure.pending[0]>0&&cure.pending[1]>0,"Cura all restores both actually injured party members");healing.verify();
    unsigned extraReplays=0;for(int spell:{13,19,27,31,32,33,46}){Session extra(prefix,root,out);const auto stem="hp-magic-spell-"+std::to_string(spell)+"-124";
        results.push_back(cast(extra,spell,spell<25?0:5,stem,false,false));extra.verify();extraReplays+=unsigned(extra.saved.size());}
    std::ofstream output(out/"hp-magic-live-124.json");check(bool(output),"Live evidence report");output<<std::boolalpha<<"{\"runtime\":\""<<checkpointRuntime<<"\",\"seed\":"<<prefix.seed<<",\"layout\":"<<prefix.layout<<",\"old_partial_verified\":true,\"tampered_old_state_rejected\":true,\"full_checkpoint_replays\":"<<fire.saved.size()+ice.saved.size()+healing.saved.size()+extraReplays<<",\"casts\":[";
    for(unsigned i=0;i<results.size();++i){if(i)output<<',';reportCast(output,results[i]);}output<<"]}\n";check(bool(output),"Write live evidence");return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
