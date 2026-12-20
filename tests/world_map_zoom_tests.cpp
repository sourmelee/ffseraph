// Regression: the world map's Q/E zoom keys stopped the game (Windows stop
// #1519, 0.2.18: "Caster keys require the active Magic command or spell
// list"). The fixture is that stop's native "before" session, open on the
// world map. Needs retail data.
//   seraph_world_map_zoom_tests <game-data> <fixtures>
#include "story_save.h"
#include "field_story_render.h"
#include <algorithm>
#include <cmath>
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
        const auto data=storyGameDataIdentity(root);
        check(saved.layout==storyWindows16Layout,"fixture lost historical layout");
        auto bad=saved;bad.layout=12345;
        bool rejected=false;
        try{StorySuspendReplay invalid(bad,root,data);}catch(const std::exception&){rejected=true;}
        check(rejected,"unknown layout was accepted");
        StorySuspendReplay replay(saved,root,data);
        while(!replay.step()){}
        auto story=replay.take();
        check(story->fieldStringWidth("Wi ...")==30,"legacy glyph metrics not retained");
        auto again=replay.releaseSave();
        check(again.layout==saved.layout,"session lost its layout");
        check(storyStateFingerprint(*story)==9633759587041989981ULL&&story->worldMap,"The fixture no longer restores the stopped world map");
        const auto step=[&](std::uint32_t keys){StoryInput input;input.keys=keys;applyStoryInput(*story,input);};
        const float before=story->worldMap->zoom[0];
        for(int i=0;i<8;++i){step(0x8000200U);step(0x8000000U);} // E (zoom in), released; as the frontends send it.
        check(story->worldMap&&story->worldMap->zoom[0]>before,"E did not zoom the world map in");
        const float in=story->worldMap->zoom[0];
        for(int i=0;i<8;++i){step(0x8000080U);step(0x8000000U);} // Q (zoom out).
        check(story->worldMap&&story->worldMap->zoom[0]<in,"Q did not zoom the world map out");
        const auto constants=Bytes::load(root/"field_constant.dat");
        story->work.miniMapMode=1;
        story->scene.screenFilter.reset();
        for(const int scale:{1,2,3}){
            story->work.selection[17]=4096/scale;
            for(const auto area:{FieldRenderArea{},FieldRenderArea{-43,-17,727,418},
                    FieldRenderArea{120,72,400,240},FieldRenderArea{-80,0,320,240}}){
                const auto unzoomed=renderFieldStoryArea(*story,constants,area);
                auto expected=unzoomed.pixels.rgba;
                for(int y=0;y<area.height;++y)for(int x=0;x<area.width;++x){
                    const int sx=int(std::floor(double(x+area.x-320)/scale))+320-area.x;
                    const int sy=int(std::floor(double(y+area.y-192)/scale))+192-area.y;
                    if(sx<0||sx>=area.width||sy<0||sy>=area.height)continue;
                    std::copy_n(unzoomed.pixels.rgba.data()+(std::size_t(sy)*area.width+sx)*4,4,
                                expected.data()+(std::size_t(y)*area.width+x)*4);
                }
                check(renderFieldView(*story,constants,area).pixels.rgba==expected,"zoom raster changed at scale "+std::to_string(scale));
            }
        }
        std::cout<<"world_map_zoom_tests passed\n";
        return 0;
    }catch(const std::exception& error){std::cerr<<"world_map_zoom_tests failed: "<<error.what()<<'\n';return 1;}
}
