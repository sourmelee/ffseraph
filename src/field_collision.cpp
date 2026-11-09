#include "field_collision.h"
#include <limits>

namespace seraph {
namespace {
bool same(FieldCell a,FieldCell b) {return a.layer==b.layer && a.x==b.x && a.y==b.y;}
bool reserves(int action) {return action>=0 && action<9 && ((1U<<action)&0x196)!=0;}
void inventory(const std::vector<FieldCollisionActor>& actors) {
    if(actors.size()>64) throw Unsupported("Original field actor capacity exceeded");
}
FieldCell after(const FieldCollisionActor& actor) {
    if(!actor.after) throw Unsupported("Field collision requires recovered actor destination");
    auto p=*actor.after;
    if(p.layer<0 || p.layer>15 || p.x<0 || p.x>255 || p.y<0 || p.y>255)
        throw Unsupported("Field destination is outside decoded packed-position range");
    return p;
}
FieldCell adjacent(FieldCell p,unsigned d) {
    const auto step=fieldWalkOffset(d);
    const auto x=std::int64_t(p.x)+step[0],y=std::int64_t(p.y)+step[1];
    if(x<std::numeric_limits<int>::min() || x>std::numeric_limits<int>::max() ||
       y<std::numeric_limits<int>::min() || y>std::numeric_limits<int>::max())
        throw Unsupported("Field interaction position overflow");
    return {p.layer,int(x),int(y)};
}
std::optional<FieldContactEvent> eventAt(const FieldEventAt& service,FieldCell p) {
    if(!service) throw Unsupported("Field collision requires an explicit event-appearance service");
    return service(p);
}
FieldCell selectionCell(const FieldTileMap& map,const std::array<std::vector<FieldChip>,2>& chips,FieldCell from,unsigned direction) {
    auto p=adjacent(from,direction);
    if(p.layer<0) throw Unsupported("Negative interaction layer");
    if(fieldCellCollision(map,chips,unsigned(p.layer),p.x,p.y).effects&32) p=fieldAdjacentCell(map,p,direction);
    return p;
}
}
std::array<int,2> fieldWalkOffset(unsigned direction) {
    constexpr std::array<int,2> steps[]{{0,-1},{0,1},{-1,0},{1,0},{-1,-1},{-1,1},{1,-1},{1,1}};
    if(direction>=8) throw Unsupported("Invalid field walk direction");
    return steps[direction];
}
FieldCell fieldAdjacentCell(const FieldTileMap& map,FieldCell p,unsigned direction) {
    p=adjacent(p,direction);
    if(p.layer<0 || std::size_t(p.layer)>=map.layers.size())return p;
    const auto& layer=map.layers[std::size_t(p.layer)];
    if(layer.wrapX && map.start.width>0)p.x=int((std::int64_t(p.x)+map.start.width)%map.start.width);
    if(layer.wrapY && map.start.height>0)p.y=int((std::int64_t(p.y)+map.start.height)%map.start.height);
    return p;
}
unsigned fieldDirectionToward(FieldCell from,FieldCell target) {
    const auto dx=std::int64_t(target.x)-from.x,dy=std::int64_t(target.y)-from.y;
    const auto absX=dx<0?-dx:dx,absY=dy<0?-dy:dy;
    // Original ties choose vertical, including identical positions -> Down.
    return (dx==0 || (dy!=0 && absX<=absY)) ? (dy<0?0U:1U) : (dx<0?2U:3U);
}
std::optional<std::size_t> fieldActorAt(const std::vector<FieldCollisionActor>& actors,FieldCell cell) {
    inventory(actors);
    for(std::size_t i=0;i<actors.size();++i)
        if((actors[i].flags&0x800) && same(actors[i].cell,cell)) return i;
    return {};
}
namespace {
FieldPass movePass(const FieldTileMap& map,const std::array<std::vector<FieldChip>,2>& chips,
    const std::vector<FieldCollisionActor>& actors,std::size_t mover,std::size_t player,unsigned direction,
    const std::optional<FieldCell>& landing,const FieldEventAt& events,bool allowLayerChange=false) {
    inventory(actors);if(player>=actors.size()) throw Unsupported("Missing controlled field actor");
    const auto& a=actors.at(mover);
    if((a.flags&0xc40)!=0xc40) return FieldPass::open; // Original bypass precedes bounds/map lookup.
    const auto target=landing?*landing:fieldAdjacentCell(map,a.cell,direction);
    if(target.x<0 || target.y<0 || target.x>=map.start.width || target.y>=map.start.height) return FieldPass::terrain;
    if(target.layer<0)throw Unsupported("Negative field collision layer");
    if(!allowLayerChange && target.layer!=a.cell.layer)throw Unsupported("Field collision requires the same owned layer");
    bool blocked=false;
    if(!landing)blocked=!fieldMapPass(map,chips,unsigned(a.cell.layer),a.cell.x,a.cell.y,direction);
    const auto destination=fieldCellCollision(map,chips,unsigned(target.layer),target.x,target.y);
    if(landing) {
        if(a.cell.x==target.x && a.cell.y==target.y)blocked=(destination.effects&3)==1;
        else blocked=!fieldDirectionalPass(fieldCellCollision(map,chips,unsigned(target.layer),a.cell.x,a.cell.y),
            destination,fieldDirectionToward(a.cell,target));
    }
    if(!(destination.effects&3)) {
        const auto event=eventAt(events,target);
        if(event && event->id!=a.eventId && event->type!=0 && (event->flags&1)) blocked=true;
    }
    if(blocked || (mover!=player && (destination.effects&0x200))) return FieldPass::terrain;
    for(std::size_t i=0;i<actors.size();++i) {
        if(i==mover || (actors[i].flags&0xc40)!=0xc40) continue;
        bool hit=same(actors[i].cell,target);
        // The original still evaluates the reservation even if the current cell matches.
        if(reserves(actors[i].action) && same(after(actors[i]),target)) hit=true;
        if(hit) return FieldPass::actor;
    }
    return FieldPass::open;
}
}
FieldPass fieldMovePass(const FieldTileMap& map,const std::array<std::vector<FieldChip>,2>& chips,
    const std::vector<FieldCollisionActor>& actors,std::size_t mover,std::size_t player,unsigned direction,const FieldEventAt& events) {
    return movePass(map,chips,actors,mover,player,direction,std::nullopt,events);
}
FieldPass fieldDestinationMovePass(const FieldTileMap& map,const std::array<std::vector<FieldChip>,2>& chips,
    const std::vector<FieldCollisionActor>& actors,std::size_t mover,std::size_t player,FieldCell destination,const FieldEventAt& events) {
    return movePass(map,chips,actors,mover,player,0,destination,events);
}
FieldPass fieldDiagonalMovePass(const FieldTileMap& map,const std::array<std::vector<FieldChip>,2>& chips,
    const std::vector<FieldCollisionActor>& actors,std::size_t mover,std::size_t player,FieldCell destination,const FieldEventAt& events) {
    return movePass(map,chips,actors,mover,player,0,destination,events,true);
}
std::optional<FieldTrigger> fieldActiveHit(const FieldTileMap& map,const std::array<std::vector<FieldChip>,2>& chips,
    const std::vector<FieldCollisionActor>& actors,std::size_t mover,std::size_t player,const FieldEventAt& events) {
    const auto& a=actors.at(mover);
    if(fieldMovePass(map,chips,actors,mover,player,a.facing,events)!=FieldPass::actor) return {};
    const auto target=fieldActorAt(actors,adjacent(a.cell,a.facing));
    if(!target) return {};
    const auto& b=actors[*target];
    if(reserves(b.action) || b.elapsed>=b.duration) return {};
    return FieldTrigger{0x19,b.eventId};
}
std::optional<FieldTrigger> fieldPassiveHit(const FieldTileMap& map,const std::array<std::vector<FieldChip>,2>& chips,
    const std::vector<FieldCollisionActor>& actors,std::size_t mover,std::size_t player,unsigned direction,const FieldEventAt& events) {
    const auto from=actors.at(mover).cell;
    const bool diagonal=direction>=4;
    const auto pass=diagonal?fieldDiagonalMovePass(map,chips,actors,mover,player,fieldAdjacentCell(map,from,direction),events)
        :fieldMovePass(map,chips,actors,mover,player,direction,events);
    if(pass!=FieldPass::actor) return {};
    const auto target=fieldActorAt(actors,adjacent(from,direction));
    if(target && *target==player && actors[player].action==1)
        return FieldTrigger{0x1a,actors[mover].eventId};
    return {};
}
bool fieldSelectedEvent(const FieldTileMap& map,const std::array<std::vector<FieldChip>,2>& chips,
    const std::vector<FieldCollisionActor>& actors,std::size_t mover,unsigned direction,const FieldEventAt& events) {
    inventory(actors);const auto target=selectionCell(map,chips,actors.at(mover).cell,direction);
    const auto event=eventAt(events,target);
    if(event) for(const auto& actor:actors) if(actor.eventId==event->id) return true;
    return false;
}
FieldEventSelection fieldSelectEvent(const FieldTileMap& map,const std::array<std::vector<FieldChip>,2>& chips,
    const std::vector<FieldCollisionActor>& actors,std::size_t mover,unsigned direction,const FieldEventAt& events) {
    inventory(actors);const auto from=actors.at(mover).cell;
    const auto event=eventAt(events,selectionCell(map,chips,from,direction));
    FieldEventSelection result;if(!event) return result;
    result.trigger=FieldTrigger{0x1e,event->id};
    for(std::size_t i=0;i<actors.size();++i) if(actors[i].eventId==event->id) {
        const auto& a=actors[i];if(!(a.flags&1) || (a.flags&0x100)) return result;
        result.look=FieldLookChange{i,fieldDirectionToward(a.cell,from),a.lookDirection};return result;
    }
    return result;
}
std::optional<FieldContactEvent> fieldAppearingEventAt(const std::vector<FieldEvent>& events,
    const std::vector<FieldCollisionActor>& actors,FieldCell p,const std::function<bool(const FieldEvent&)>& appears) {
    inventory(actors);if(!appears) throw Unsupported("Missing field appearance-condition service");
    for(const auto& event:events) {
        const auto& h=event.header;FieldCell origin{h[46]&15,h[2],h[3]};int w=h[4],height=h[5];
        if(h[7]==0) {
            const FieldCollisionActor* actor=nullptr;
            for(const auto& candidate:actors) if(candidate.eventId==event.id()) {actor=&candidate;break;}
            if(!actor) throw Unsupported("Character event has no initialized actor");
            origin=after(*actor);w=height=1;
        }
        if(origin.layer==p.layer && p.x>=origin.x && p.y>=origin.y &&
           p.x<origin.x+w && p.y<origin.y+height && appears(event))
            return FieldContactEvent{event.id(),h[7],h[6]};
    }
    return {};
}
}
