// Regression: the world map's Q/E zoom keys stopped the game (Windows stop
// #1519, 0.2.18: "Caster keys require the active Magic command or spell
// list"). The fixture is that stop's native "before" session, open on the
// world map. Needs retail data.
//   seraph_world_map_zoom_tests <game-data> <fixtures>
#include "story_save.h"
#include <iostream>
#include <stdexcept>
#include <string>

using namespace seraph;
namespace {void check(bool condition,const std::string& reason){if(!condition)throw std::runtime_error(reason);}}

int main(int argc,char** argv){
    try{
        if(argc!=3)throw std::runtime_error("Expected game data and fixtures folders");
        const std::filesystem::path root=argv[1],fixtures=argv[2];
        const auto saved=readStorySuspend(fixtures/"pc_stop_world_map_zoom.ffsave");
        StorySuspendReplay replay(saved,root,configureStoryFixedWidth10,storyGameDataIdentity(root),saved.layout);
        while(!replay.step()){}
        auto story=replay.take(false);
        check(storyStateFingerprint(*story)==9633759587041989981ULL&&story->worldMap,"The fixture no longer restores the stopped world map");
        const auto step=[&](std::uint32_t keys){StoryInput input;input.keys=keys;applyStoryInput(*story,input);};
        const float before=story->worldMap->zoom[0];
        for(int i=0;i<8;++i){step(0x8000200U);step(0x8000000U);} // E (zoom in), released; as the frontends send it.
        check(story->worldMap&&story->worldMap->zoom[0]>before,"E did not zoom the world map in");
        const float in=story->worldMap->zoom[0];
        for(int i=0;i<8;++i){step(0x8000080U);step(0x8000000U);} // Q (zoom out).
        check(story->worldMap&&story->worldMap->zoom[0]<in,"Q did not zoom the world map out");
        std::cout<<"world_map_zoom_tests passed\n";
        return 0;
    }catch(const std::exception& error){std::cerr<<"world_map_zoom_tests failed: "<<error.what()<<'\n';return 1;}
}
