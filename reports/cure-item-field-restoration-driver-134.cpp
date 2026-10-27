#include "battle_cure_item_live_helpers.h"
int main(int argc,char** argv){try{
    check(argc==4,"Expected assets/handoff/output");const std::filesystem::path root=argv[1],input=argv[2],out=argv[3];std::filesystem::create_directories(out);
    const auto source=readStoryCheckpoint(input);Session session(source,root,out);auto& s=*session.s;
    check(s.frame==11470&&s.mapId==1&&s.mapGeneration==14&&s.battleGame.current==3&&s.fieldSceneReleased&&s.battleEnd.completed,"Exact cure route battle-to-field handoff");
    const auto state=storyStateFingerprint(s);const unsigned handoff=s.frame;unsigned neutral=0;
    while(s.fieldSceneReleased||!s.canOpenFieldMenu()){
        check(neutral<120,"Field restoration timed out");session.tick();++neutral;
    }
    check(s.battleGame.current==3&&s.mapId==1&&s.mapGeneration==15&&!s.fieldSceneReleased,"Existing field scene fully reloads after the handoff");
    session.save("cure-item-field-ready-134");const auto ready=session.checkpoint();session.verify();
    std::ofstream report(out/"cure-item-field-restoration-134.json");report<<"{\"runtime\":\""<<checkpointRuntime<<"\",\"scope\":\"Supplementary real-input continuation from the exact cure route handoff; no injected state or real player-slot writes.\",\"handoff_frame\":"<<handoff<<",\"handoff_state\":"<<state<<",\"neutral_inputs\":"<<neutral<<",\"ready_frame\":"<<s.frame<<",\"ready_state\":"<<ready.state<<",\"map\":"<<s.mapId<<",\"generation\":"<<s.mapGeneration<<",\"field_scene_restored\":true,\"can_open_field_menu\":true,\"full_checkpoint_replays\":"<<session.saved.size()<<"}\n";
    std::cout<<"FIELD handoff="<<handoff<<" ready="<<s.frame<<" neutral="<<neutral<<" generation="<<s.mapGeneration<<" full_replays="<<session.saved.size()<<'\n';return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
