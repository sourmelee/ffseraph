#pragma once
#include "battle_render.h"
#include "presentation.h"
#include <limits>

namespace seraph {
inline constexpr PixelRect classicCommandPanel{168,275,140,109};
inline constexpr int classicCommandTop=299,classicCommandRowHeight=20,classicCommandRows=4;
inline int firstClassicCommand(const BattleMenuRows& rows,int shown=classicCommandRows){
    return std::clamp(rows.cursor-shown+1,0,std::max(0,int(rows.values.size())-shown));
}
inline std::vector<std::pair<unsigned,SceneBox>> visibleBattleActorParts(const BattleRenderImage& render){
    std::vector<std::pair<unsigned,SceneBox>> boxes;
    for(const auto& part:render.commands){
        if(part.actor<0||std::find(render.actors.begin(),render.actors.end(),unsigned(part.actor))==render.actors.end())continue;
        const auto [x,y,w,h]=part.destination;
        if(w<=0||h<=0)continue;
        SceneBox box{x,y,x+w,y+h};
        if(part.transform){
            const auto& m=*part.transform;
            const auto infinity=std::numeric_limits<float>::infinity();
            box={infinity,infinity,-infinity,-infinity};
            for(float px:{x,x+w})for(float py:{y,y+h}){
                const float tx=m[0]*px+m[1]*py+m[4],ty=m[2]*px+m[3]*py+m[5];
                box.left=std::min(box.left,tx);box.right=std::max(box.right,tx);
                box.top=std::min(box.top,ty);box.bottom=std::max(box.bottom,ty);
            }
        }
        box.left=std::max(0.f,box.left);box.top=std::max(0.f,box.top);
        box.right=std::min(640.f,box.right);box.bottom=std::min(384.f,box.bottom);
        if(box.right>box.left&&box.bottom>box.top)boxes.emplace_back(unsigned(part.actor),box);
    }
    return boxes;
}
inline std::vector<SceneBox> visibleBattleCombatants(const BattleRenderImage& render){
    std::vector<SceneBox> result;
    for(const auto& [slot,box]:visibleBattleActorParts(render))result.push_back(box);
    return result;
}
}
