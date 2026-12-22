#include "field_walk.h"
#include "field_collision.h"
#include "field_motor.h"
#include <algorithm>
#include <limits>

namespace seraph {
namespace {
// Original s_MoveDirToMoves (ELF0x318900): Up, Down, Left, Right.
constexpr int dx[]{0,0,-1,1},dy[]{-1,1,0,0};
constexpr std::uint32_t effectFlags[]{0,1,2,8,4,64,128,16,32,1280,256,512,0,0,1024,0,2048,4096,8192};
void directionCheck(unsigned d) {if(d>=4) throw Unsupported("Walking preview supports cardinal directions only");}
const FieldChip& chip(const std::array<std::vector<FieldChip>,2>& chips,unsigned tile) {
    const auto slot=tile>>8,id=tile&255;
    if(slot>=chips.size() || id>=chips[slot].size()) throw Unsupported("Map chip has no decoded attributes");
    return chips[slot][id];
}
std::uint32_t effects(const FieldTileLayer& layer,const FieldChip& tile,std::size_t at) {
    auto flags=tile.b&0x7fffff;
    if(!layer.effects.empty()) {
        auto id=layer.effects.at(at);
        if(id>=std::size(effectFlags)) throw Unsupported("Unknown map effect index");
        if(effectFlags[id]) flags=effectFlags[id];
    }
    return flags;
}
void blit(ImagePixels& out,const ImagePixels& src,int sx,int sy,int w,int h,int x,int y,int flip=0) {
    if(sx<0 || sy<0 || w<=0 || h<=0 || sx>src.width-w || sy>src.height-h)
        throw Unsupported("Field sprite/tile rectangle exceeds original image");
    for(int j=std::max(0,-y);j<std::min(h,out.height-y);++j)
        for(int i=std::max(0,-x);i<std::min(w,out.width-x);++i) {
            auto s=(std::size_t(sy+((flip&2)?h-1-j:j))*src.width+sx+((flip&1)?w-1-i:i))*4;
            auto d=(std::size_t(y+j)*out.width+x+i)*4;
            const unsigned a=src.rgba.at(s+3);
            for(int c=0;c<3;++c) out.rgba[d+c]=std::uint8_t((src.rgba[s+c]*a+out.rgba[d+c]*(255-a)+127)/255);
        }
}
}
FieldTileMap fieldTileMap(const Bytes& b) {
    FieldTileMap out;out.start=fieldMapStart(b);out.images=fieldMapImages(b);out.color=b.be32(14);
    const auto end=std::size_t(b.be32(0))+4,tail=out.start.afterSpawn;
    if(tail>end || end-tail<18) throw std::runtime_error("Missing map overhead/camera fields");
    out.overhead=b.u8(tail+14);
    out.optionDc30=b.u8(tail+15)!=0;out.optionDc31=b.u8(tail+16)!=0;
    out.outsideTile=b.sbe16(12);out.clampCamera=b.u8(tail+17)!=0;
    if(out.outsideTile<0) throw Unsupported("Negative outside-map chip ID");
    const auto cells=std::size_t(out.start.width)*out.start.height;
    std::size_t at=26+7*std::size_t(b.u8(25));
    for(unsigned i=0;i<b.u8(25);++i) {
        auto p=26+7*std::size_t(i);
        FieldTileLayer layer;layer.enabled=b.u8(p)!=0;
        layer.scrollX=b.u8(p+3);layer.scrollY=b.u8(p+4);
        // Serialized header bytes5/6 become runtime layer bytes3/4.
        layer.wrapX=b.u8(p+5)!=0;layer.wrapY=b.u8(p+6)!=0;
        if(layer.enabled) {
            layer.tiles.reserve(cells);
            for(std::size_t c=0;c<cells;++c,at+=2) layer.tiles.push_back(std::uint16_t(b.u8(at)|(unsigned(b.u8(at+1))<<8)));
            for(auto pair:{std::make_pair(b.u8(p+2),&layer.attributes),std::make_pair(b.u8(p+1),&layer.effects)})
                if(pair.first) {b.require(at,cells);pair.second->assign(b.data.begin()+at,b.data.begin()+at+cells);at+=cells;}
        }
        out.layers.push_back(std::move(layer));
    }
    return out;
}
void fieldFillMapRect(FieldTileMap& map,unsigned width,unsigned height,int selector,int x,int y,int value) {
    if(!width || !height || selector<0) return;
    const auto index=std::size_t(selector%3);
    if(index>=map.layers.size()) return;
    auto& layer=map.layers[index];

    const auto fill=[&](auto& cells,auto cell) {
        const auto stride=map.start.width;
        // The original addresses each row by y*stride+x, without clipping or wrapping.
        const auto first=std::int64_t(y)*stride+x;
        const auto last=first+std::int64_t(height-1)*stride+width-1;
        if(stride<=0 || first<0 || last>=std::int64_t(cells.size()))
            throw Unsupported("FillMapRect exceeds live map plane");
        for(unsigned row=0;row<height;++row) {
            auto begin=cells.begin()+std::ptrdiff_t(first+std::int64_t(row)*stride);
            for(auto i=begin;i!=begin+width;++i) {
                if(*i!=cell) map.scriptRectChanged=true;
                *i=cell;
            }
        }
    };
    if(selector<3) {
        if(layer.enabled) fill(layer.tiles,std::uint16_t(value));
    } else if(!layer.effects.empty()) {
        fill(layer.effects,std::uint8_t(value));
    }
}
std::vector<FieldChip> fieldChipAttributes(const Bytes& b,unsigned image) {
    const auto count=b.le32(0);
    if(image>=count) throw Unsupported("Chip attribute image outside archive");
    b.require(4,(std::size_t(count)+1)*4);
    const auto begin=b.le32(4+4*std::size_t(image)),end=b.le32(8+4*std::size_t(image));
    if(begin<4+(std::size_t(count)+1)*4 || end<begin || end>b.data.size() || end-begin<4)
        throw std::runtime_error("Invalid chip attribute section");
    const auto n=b.be16(begin);
    if(n>256 || std::size_t(n)*7>end-begin-4) throw std::runtime_error("Invalid chip attribute count");
    std::vector<FieldChip> out;
    for(unsigned i=0;i<n;++i) {
        const auto p=begin+2+std::size_t(i)*7;
        out.push_back({b.be32(p),(std::uint32_t(b.u8(p+4))<<16)|(unsigned(b.u8(p+5))<<8)|b.u8(p+6)});
    }
    return out;
}
int fieldChipFrame(const FieldChip& c,int tile,int tick,const Bytes& constants) {
    if(tick<0) throw Unsupported("Negative field animation time");
    if(!(c.a&256)) return tile;
    const int frames=(c.a>>11)&15,type=(c.a>>9)&3,speed=(c.a>>15)&7;
    const auto duration=constants.u8(0x91+speed);
    const int phase=duration ? tick/duration : 0;
    int offset=0;
    if(type==0) {if(frames<=0) throw Unsupported("Empty chip animation");offset=phase%frames;}
    else if(type==1) {if(frames<2) throw Unsupported("Degenerate ping-pong chip animation");offset=frames-1-std::abs(phase%(2*(frames-1))-(frames-1));}
    return tile+offset; // Original types2/3 keep offset zero.
}
std::int32_t fieldMapPositionReference(const FieldTileMap& map,const std::array<std::vector<FieldChip>,2>& chips,int type,std::uint32_t packed) {
    if(unsigned(type)>=7)return 0;
    if(type==1)throw Unsupported("Map-position event reference requires the live appearing-event owner");
    const unsigned layer=(packed>>20)&15,x=packed&255,y=(packed>>8)&255;
    const bool inside=layer<map.layers.size() && x<unsigned(map.start.width) && y<unsigned(map.start.height);
    const auto at=std::size_t(y)*map.start.width+x;
    const auto tile=inside && map.layers[layer].enabled?map.layers[layer].tiles.at(at):0;
    if(type==0)return tile;
    const auto& c=chip(chips,unsigned(tile));
    if(type==2)return int(c.a&255);
    if(type==3)return inside?int(effects(map.layers[layer],c,at)):1;
    if(type==4)return int((c.a>>18)&63);
    if(type==5)return int((c.a>>24)&15);
    return int(c.a>>28);
}
FieldCellCollision fieldCellCollision(const FieldTileMap& map,const std::array<std::vector<FieldChip>,2>& chips,
                                      unsigned index,int x,int y) {
    if(index>=map.layers.size()) throw Unsupported("Walking layer outside map");
    const auto& layer=map.layers[index];
    if((map.retainLegacyWrapBoundary&&(layer.wrapX || layer.wrapY)) || !layer.attributes.empty())
        throw Unsupported("Walking requires a flat nonwrapping layer");
    if(x<0 || y<0 || x>=map.start.width || y>=map.start.height) return {};
    const auto at=std::size_t(y)*map.start.width+x;
    // GetChipIDOfPosition/GetLayerOfPosition use chip 0 when the tile plane
    // is disabled. A separate effect plane can still override its effects.
    const auto& c=chip(chips,layer.enabled?layer.tiles.at(at):0);
    return {c.a,effects(layer,c,at)};
}
bool fieldMapPass(const FieldTileMap& map,const std::array<std::vector<FieldChip>,2>& chips,
                  unsigned index,int x,int y,unsigned direction) {
    directionCheck(direction);
    if(x<0 || y<0 || x>=map.start.width || y>=map.start.height) throw Unsupported("Walking origin outside map");
    const auto a=fieldCellCollision(map,chips,index,x,y);
    const FieldCell origin{int(index),x,y};
    const auto target=fieldAdjacentCell(map,origin,direction);
    if(target.x<0 || target.y<0 || target.x>=map.start.width || target.y>=map.start.height) return false;
    const auto b=fieldCellCollision(map,chips,index,target.x,target.y);
    if(target.x==x && target.y==y)return (b.effects&3)!=1;
    // CheckMovePass derives the pass bits from the wrapped endpoint delta.
    return fieldDirectionalPass(a,b,fieldDirectionToward(origin,target));
}
bool fieldDirectionalPass(FieldCellCollision a,FieldCellCollision b,unsigned direction) {
    directionCheck(direction);
    // Counter32 and NPC restriction512 do not change the map-only directional test.
    // CheckMovePass tests only force-pass/blocked here; terrain metadata in
    // the remaining bits belongs to other services (or the motor layer check).
    if(b.effects&2) return true;
    if(b.effects&1) return false;
    const auto pass=(a.effects&2)?15U:a.directions;
    return ((pass>>direction)&1) && ((b.directions>>(direction^1))&1);
}
std::array<int,2> fieldWalkPosition(int x,int y,unsigned direction,int elapsed,int duration) {
    directionCheck(direction);
    if(x<0 || y<0 || x>32767 || y>32767 || duration<=0 || elapsed<0 || elapsed>duration)
        throw Unsupported("Invalid isolated walking interval");
    // MoveCharaActionOfWalk telescopes the differences of truncating divisions.
    return {x*32+16+int(std::int64_t(elapsed)*dx[direction]*32/duration),
            y*32+16+int(std::int64_t(elapsed)*dy[direction]*32/duration)};
}
struct FieldWalkPreview::NpcState {
    Bytes types;
    FieldResources resources;
    FieldBanks banks{0};
    std::array<FieldActorAnimationState,64> clocks;
    std::unique_ptr<FieldActors> actors;
    FieldEvent event;
    BattleAnimation animation;
    int talk=-1;
    explicit NpcState(const std::filesystem::path& root):resources([root](const std::string& p,int i,int v){return loadFieldImage(root,p,i,v);}) {}
};
FieldWalkPreview::~FieldWalkPreview()=default;
FieldWalkPreview::FieldWalkPreview(const std::filesystem::path& root,bool npcFixture,const FieldWalkLocation& location) {
    if(npcFixture && (location.pack || location.group!=0 || location.map!=501 || location.spawn || location.explore))
        throw Unsupported("The NPC fixture requires the default map 501 and spawn");
    if(location.tilesetOverlay && !std::filesystem::is_directory(*location.tilesetOverlay))
        throw std::runtime_error("Tileset overlay directory does not exist");
    const auto group=std::to_string(location.group);
    const auto entries=mapPackIndex(Bytes::load(root/("mpkh"+group+".dat")));
    const auto found=std::find_if(entries.begin(),entries.end(),[&](const MapPackEntry& entry){
        return entry.mapId==location.map && (!location.pack || entry.pack==*location.pack);
    });
    if(found==entries.end()) throw std::runtime_error("Walking preview map missing from the selected index and pack");
    const auto mapData=mapPackChunk(Bytes::load(root/("mpk"+group+"_"+std::to_string(found->pack)+".dat")),*found);
    map_=fieldTileMap(mapData);
    if(location.spawn) {
        map_.start.x=(*location.spawn)[0];
        map_.start.y=(*location.spawn)[1];
    }
    explore_=location.explore;
    if(!explore_ && (map_.images.farEnabled || map_.images.backgroundAnimationEnabled || map_.start.layer>=map_.layers.size()))
        throw Unsupported("Walking fixture requires a flat map without far/background effects");
    for(const auto& layer:map_.layers) if(!explore_ && layer.enabled && (layer.wrapX || layer.wrapY ||
        !layer.attributes.empty()))
        throw Unsupported("Walking fixture does not support wrap/attribute planes");
    constants_=Bytes::load(root/"field_constant.dat");
    const auto capk=Bytes::load(root/"capk.dat");
    for(unsigned i=0;i<2;++i) if(map_.images.ids[i]>=0) {
        attributes_[i]=fieldChipAttributes(capk,unsigned(map_.images.ids[i]));
        if(location.tilesetOverlay) {
            const auto stem="mc"+std::to_string(map_.images.ids[i])+"_"+std::to_string(map_.images.palettes[i]);
            for(const auto* ext:{".dat",".png"}) {
                const auto path=*location.tilesetOverlay/(stem+ext);
                if(!std::filesystem::is_regular_file(path)) continue;
                chips_[i]=decodeFieldImage(Bytes::load(path)).pixels;
                break;
            }
        }
        if(chips_[i].rgba.empty())
            chips_[i]=loadFieldImage(root,"mc",map_.images.ids[i],map_.images.palettes[i],explore_).pixels;
    }
    if(explore_) {
        if(!location.spawn && (map_.start.x<0 || map_.start.y<0 || map_.start.x>=map_.start.width || map_.start.y>=map_.start.height)) {
            map_.start.x=map_.start.width/2;
            map_.start.y=map_.start.height/2;
        }
        duration_=4;
        reset();
        return;
    }
    // Explicit Sol appearance fixture from starting member0, not a constructed live party.
    const auto appearance=startingData(Bytes::load(root/"chara_set.dat")).characters.at(0).rawAppearance;
    actor_=loadFieldImage(root,"fldchr",appearance[0],appearance[1]).pixels;
    const auto anm=Bytes::load(root/"field_anm.dat");
    animation_=fieldAnimation(anm,appearance[2]<anm.le32(0) ? appearance[2] : 1);
    const auto bootData=Bytes::shared(root/"boot_data.dat");const auto& boot=*bootData;
    const auto begin=boot.le32(0x38),end=boot.le32(0x3c);
    // InitChara clears animation type to0. The type row has5 bases and4 facings.
    if(begin>end || end>boot.data.size() || end-begin<11 || boot.be16(begin)<1)
        throw std::runtime_error("Missing field animation type0");
    for(unsigned d=0;d<4;++d) {idle_[d]=1+boot.u8(begin+7+d);walk_[d]=boot.u8(begin+4)+boot.u8(begin+7+d);}
    animationRate16_=constants_.u8(0x4a+constants_.u8(0x49));
    duration_=fieldWalkDuration(constants_,constants_.u8(0x36));
    if(animation_.imageSlots!=std::vector<unsigned>{0}) throw Unsupported("Field fixture requires one externally bound character image");
    for(auto sequences:{idle_,walk_}) for(auto s:sequences) {
        if(s>=animation_.sequences.size()) throw Unsupported("Missing field facing animation");
        for(const auto& key:animation_.sequences[s].keys) for(const auto& p:key.parts) {
            if(p.sprite<0) continue;
            if(std::size_t(p.sprite)>=animation_.frames.size() || p.rotation || p.color!=0xffffffffU || p.flip<0 || p.flip>3)
                throw Unsupported("Unsupported field animation part");
            const auto& f=animation_.frames[p.sprite];
            if(f.texture || !f.width || !f.height || std::uint64_t(f.x)+f.width>unsigned(actor_.width) || std::uint64_t(f.y)+f.height>unsigned(actor_.height))
                throw Unsupported("Field animation rectangle outside bound sheet");
        }
    }
    if(npcFixture) {
        npc_=std::make_unique<NpcState>(root);npc_->types={{boot.data.begin()+begin,boot.data.begin()+end}};
        const auto events=fieldEvents(mapData);
        const auto e=std::find_if(events.begin(),events.end(),[](const FieldEvent& v){return v.id()==2;});
        if(e==events.end() || e->header[7]!=0 || e->header[53]>1) throw Unsupported("NPC fixture requires stationary room501 event2");
        npc_->event=*e;
        const auto entry=e->header[40];npc_->animation=fieldAnimation(anm,entry<anm.le32(0)?entry:1);
    }
    reset();
}
void FieldWalkPreview::select(bool walk) {
    auto s=(walk?walk_:idle_)[controlActor_.facing];
    if(s!=sequence_) {sequence_=s;animationTime16_=0;}
}
void FieldWalkPreview::reset() {
    if(map_.start.x<0 || map_.start.y<0 || map_.start.x>=map_.start.width || map_.start.y>=map_.start.height)
        throw Unsupported("Preview spawn outside map");
    px_=map_.start.x*32+16;py_=map_.start.y*32+16;
    if(explore_) {tick_=0;return;}
    directionCheck(map_.start.direction);
    controlActor_={};controlActor_.facing=map_.start.direction;
    controlActor_.speed=constants_.u8(0x36);controlActor_.normalSpeed=controlActor_.speed;
    controlState_={};selectionDraws_=0;interactionChecks_=0;
    blocked_=false;tick_=0;steps_=0;sequence_=idle_[controlActor_.facing];animationTime16_=0;
    if(npc_) {
        using A=FieldActor;auto& n=*npc_;
        for(int i=0;i<64;++i) n.resources.releaseCharacterImage(i);
        n.clocks={};n.banks=FieldBanks(0);n.banks.setFlag(1,50,true);n.banks.setFlag(1,61,false);n.talk=-1;
        FieldActorServices services;
        services.command=[this](A& a,int command) {
            fieldAppearanceCommand(a,command,constants_,npc_->types,[this](unsigned slot,int seq,unsigned rate,bool preserve){npc_->clocks.at(slot).select(seq,rate,preserve);});
        };
        // Inspection fixture phase, explicitly prescribed; no live RNG stream.
        services.random=[](int){return 0;};
        n.actors=std::make_unique<FieldActors>(constants_,n.resources,services);
        auto& player=n.actors->at(0);player[A::id]=constants_.u8(11);player[A::flags]=0xc43;player[A::state]=3;
        player[A::layer]=int(map_.start.layer);player[A::x]=x();player[A::y]=y();player[A::pixelX]=px_;player[A::pixelY]=py_;
        player[A::look]=player[A::previousLook]=int(controlActor_.facing);player[A::speed]=player[A::normalSpeed]=controlActor_.speed;
        fieldActorKeyboardCommand(player,n.clocks[0],0x90,constants_,n.types);
        n.actors->initialize(n.event,0);n.actors->update({n.event},n.banks);
    }
}
bool FieldWalkPreview::npcVisible() const {return npc_ && (npc_->actors->at(1)[FieldActor::flags]&0xc00)==0xc00;}
int FieldWalkPreview::talkEvent() const {return npc_?npc_->talk:-1;}
void FieldWalkPreview::toggleNpc() {
    if(!npc_) return;
    npc_->banks.setFlag(1,61,!npc_->banks.flag(1,61));npc_->actors->update({npc_->event},npc_->banks);npc_->talk=-1;
}
void FieldWalkPreview::interact() {
    if(!npc_ || walking()) return;
    const auto actors=npc_->actors->collision(map_,attributes_);
    const auto lookup=[&](FieldCell cell){return fieldAppearingEventAt({npc_->event},actors,cell,[&](const FieldEvent& e){return fieldEventAppears(e,npc_->banks);});};
    const auto selected=fieldSelectEvent(map_,attributes_,actors,0,controlActor_.facing,lookup);
    npc_->talk=selected.trigger?selected.trigger->parameter:-1;
    if(selected.look) {
        auto& a=npc_->actors->at(selected.look->actor);a[FieldActor::look]=int(selected.look->direction);a[FieldActor::previousLook]=int(selected.look->previous);
    }
}
void FieldWalkPreview::tick(std::optional<unsigned> direction) {
    if(direction) directionCheck(*direction);
    constexpr std::uint32_t keys[]{0x20000,0x80000,0x10000,0x40000};
    tickKeys(direction ? keys[*direction] : 0);
}
void FieldWalkPreview::tickKeys(std::uint32_t originalKeys) {
    if(explore_) {
        constexpr std::uint32_t keys[]{0x20000,0x80000,0x10000,0x40000};
        for(unsigned d=0;d<4;++d) if(originalKeys&keys[d]) {
            px_=std::clamp(px_+8*dx[d],16,map_.start.width*32-16);
            py_=std::clamp(py_+8*dy[d],16,map_.start.height*32-16);
            break;
        }
        if(tick_<std::numeric_limits<int>::max()) ++tick_;
        return;
    }
    if(tick_==std::numeric_limits<int>::max() || animationTime16_>std::numeric_limits<int>::max()-animationRate16_)
        throw Unsupported("Walking preview clock exhausted; reset the preview");
    if(!walking()) blocked_=false;
    controlState_.moveEnded=false;
    FieldControlContext context;context.keys=originalKeys; // Explicit ready, event-free inspection scene.
    const auto collisionActors=[&] {
        if(npc_) return npc_->actors->collision(map_,attributes_);
        const FieldCell cell{int(map_.start.layer),x(),y()};auto end=cell;
        if(controlActor_.action==2) {
            const auto p=fieldWalkPosition(fromX_,fromY_,controlActor_.facing,controlActor_.duration,controlActor_.duration);
            end.x=p[0]/32;end.y=p[1]/32;
        }
        // InitChara's0x443 plus InitPlayer's0xc00, with the original player ID.
        return std::vector<FieldCollisionActor>{{constants_.u8(11),0xc43,cell,end,controlActor_.facing,
            controlActor_.action,controlActor_.elapsed,controlActor_.duration}};
    };
    const FieldEventAt noEvents=[&](FieldCell cell)->std::optional<FieldContactEvent> {
        if(!npc_) return {};
        return fieldAppearingEventAt({npc_->event},collisionActors(),cell,[&](const FieldEvent& e){return fieldEventAppears(e,npc_->banks);});
    };
    FieldControlServices services;
    services.passFlags=[&](unsigned flags) {
        unsigned d=0;while(d<4 && flags!=(1U<<d)) ++d;directionCheck(d);
        blocked_=fieldMovePass(map_,attributes_,collisionActors(),0,0,d,noEvents)!=FieldPass::open;
        return fieldControlPassFlags(flags|(blocked_ ? flags<<4 : 0),15);
    };
    services.random=[&](unsigned count) {
        if(count!=1) throw Unsupported("Walking fixture has no multi-candidate RNG state");
        ++selectionDraws_;return 0; // Rand(1) always returns zero; retain draw count for later live RNG integration.
    };
    services.command=[&](int command) {
        const auto next=fieldKeyboardAction(controlActor_,command,constants_);
        if(next.action==2) {fromX_=x();fromY_=y();}
        controlActor_=next;select(next.action==2);
        if(npc_) {
            auto& a=npc_->actors->at(0);a[FieldActor::speed]=next.speed;a[FieldActor::normalSpeed]=next.normalSpeed;
            fieldActorKeyboardCommand(a,npc_->clocks[0],command,constants_,npc_->types);
        }
    };
    services.activeHit=[&] {
        ++interactionChecks_;
        if(fieldActiveHit(map_,attributes_,collisionActors(),0,0,noEvents) && !npc_)
            throw Unsupported("Single-actor inspection scene unexpectedly produced an NPC hit");
    };
    services.moveAction=[&] {
        if(npc_) {
            auto& a=npc_->actors->at(0);fieldActorMotor(a,npc_->clocks[0],map_,attributes_,npc_->types);
            controlActor_.elapsed=a[FieldActor::elapsed];px_=a[FieldActor::pixelX];py_=a[FieldActor::pixelY];return;
        }
        auto& a=controlActor_;++a.elapsed;
        if(a.action==2) {
            const auto pos=fieldWalkPosition(fromX_,fromY_,a.facing,std::min(a.elapsed,a.duration),a.duration);
            px_=pos[0];py_=pos[1];
        }
    };
    services.moveEnd=[&] {++steps_;}; // Original trigger0x13, captured here without advancing story state.
    fieldKeyboardStep(controlActor_,controlState_,context,services);
    if(npc_) {
        auto& a=npc_->actors->at(1);
        if(a[FieldActor::flags]&0x800) {
            if(a[FieldActor::state]==2 && a[FieldActor::elapsed]>=a[FieldActor::duration])
                fieldAppearanceCommand(a,a[FieldActor::pattern]==1?0x45:0xb,constants_,npc_->types,[&](unsigned slot,int seq,unsigned rate,bool preserve){npc_->clocks[slot].select(seq,rate,preserve);});
            fieldActorMotor(a,npc_->clocks[1],map_,attributes_,npc_->types);
        }
    }
    animationTime16_+=animationRate16_;++tick_;
}
std::array<int,2> FieldWalkPreview::camera(unsigned layer,int width,int height) const {
    if(explore_) return {px_-width/2,py_-height/2};
    const auto& l=map_.layers.at(layer);
    return {fieldCameraPosition(map_.start.width,width,px_,0,l.scrollX,map_.clampCamera,false),
            fieldCameraPosition(map_.start.height,height,py_,0,l.scrollY,map_.clampCamera,false)};
}
ImagePixels FieldWalkPreview::render(int width,int height) const {
    if(width<=0 || height<=0 || width>2048 || height>2048) throw Unsupported("Invalid field preview viewport");
    ImagePixels out{width,height,std::vector<std::uint8_t>(std::size_t(width)*height*4)};
    const auto actorCamera=camera(map_.start.layer,width,height);
    for(std::size_t i=0;i<out.rgba.size();i+=4) {out.rgba[i]=std::uint8_t(map_.color>>16);out.rgba[i+1]=std::uint8_t(map_.color>>8);out.rgba[i+2]=std::uint8_t(map_.color);out.rgba[i+3]=255;}
    const auto drawNpc=[&] {
        if(!npcVisible()) return;
        const auto& a=npc_->actors->at(1);const auto& clock=npc_->clocks[1];
        const auto& seq=npc_->animation.sequences.at(std::size_t(clock.sequence));
        const auto& key=seq.keys.at(animationKeyAt(seq,clock.tick()));
        const auto& image=*npc_->resources.characters().at(std::size_t(a[FieldActor::image])).asset;
        const auto scroll=camera(unsigned(a[FieldActor::layer]),width,height);
        for(const auto& p:key.parts) if(p.sprite>=0) {
            if(p.rotation || p.color!=0xffffffffU || p.flip<0 || p.flip>3) throw Unsupported("NPC fixture animation transform unsupported");
            const auto& f=npc_->animation.frames.at(std::size_t(p.sprite));
            if(f.texture) throw Unsupported("NPC fixture requires one image");
            blit(out,image.pixels,int(f.x),int(f.y),int(f.width),int(f.height),a[FieldActor::pixelX]+p.x-scroll[0],a[FieldActor::pixelY]+16+p.y-scroll[1],p.flip);
        }
    };
    auto actor=[&] {
        const auto depth=[&](const FieldActor& a) {
            const unsigned bias=constants_.u8(0x52+std::size_t(a.words[10]));
            return a[FieldActor::pixelY]+16+(bias<128?int(bias):int(bias)-256);
        };
        // Flat same-layer SortIndexOfChara; IndexSort swaps equal keys, so
        // slot1 precedes slot0 when their depths tie.
        const bool npcFirst=npc_ && depth(npc_->actors->at(1))<=depth(npc_->actors->at(0));
        if(npcFirst) drawNpc();
        const auto& seq=animation_.sequences.at(sequence_);
        const auto& key=seq.keys.at(animationKeyAt(seq,npc_?npc_->clocks[0].tick():animationTime16_/16));
        for(const auto& p:key.parts) if(p.sprite>=0) {
            const auto& f=animation_.frames.at(std::size_t(p.sprite));
            // DrawChara anchor = centerX, centerY+16; MtxAnm supplies part offsets.
            blit(out,actor_,int(f.x),int(f.y),int(f.width),int(f.height),px_+p.x-actorCamera[0],py_+16+p.y-actorCamera[1],p.flip);
        }
        if(!npcFirst) drawNpc();
    };
    const auto wrap=[](int value,int size){return (value%size+size)%size;};
    for(unsigned l=0;l<map_.layers.size();++l) {
        const auto& layer=map_.layers[l];
        const auto scroll=camera(l,width,height);const int cx=scroll[0],cy=scroll[1];
        const auto floorTile=[](int n) {return n>=0 ? n/32 : -int((-std::int64_t(n)+31)/32);};
        // DrawMapChips/GetUpdateChipIDOfPosition fill outside layer0 with dc20;
        // upper layers leave it transparent. Negative scroll must include edge tiles.
        if(layer.enabled) for(int y=floorTile(cy);y<=floorTile(cy+height-1);++y)
            for(int x=floorTile(cx);x<=floorTile(cx+width-1);++x) {
                const int mx=explore_ && layer.wrapX ? wrap(x,map_.start.width) : x;
                const int my=explore_ && layer.wrapY ? wrap(y,map_.start.height) : y;
                const bool inside=mx>=0 && my>=0 && mx<map_.start.width && my<map_.start.height;
                const unsigned tile=inside ? layer.tiles.at(std::size_t(my)*map_.start.width+mx) : l==0 ? unsigned(map_.outsideTile) : 0U;
                if(!tile) continue;
                const auto slot=tile>>8;
                if(explore_ && (slot>=chips_.size() || (tile&255)>=attributes_[slot].size() ||
                    chips_[slot].rgba.empty())) {
                    static const ImagePixels gap{32,32,[]{std::vector<std::uint8_t> p(32*32*4,255);
                        for(std::size_t i=0;i<p.size();i+=4) p[i+1]=0;
                        return p;}()};
                    blit(out,gap,0,0,32,32,x*32-cx,y*32-cy);
                    continue;
                }
                const auto& c=chip(attributes_,tile);
                if(!explore_ && (c.b&0x800000)) throw Unsupported("Animated chip palettes are not in the walking fixture");
                const auto frame=fieldChipFrame(c,int(tile),tick_,constants_);
                if(frame<0 || unsigned(frame)>>8!=tile>>8) throw Unsupported("Animated chip crossed its sheet");
                blit(out,chips_.at(unsigned(frame)>>8),(frame&15)*32,((frame&255)>>4)*32,32,32,x*32-cx,y*32-cy);
            }
        if(!explore_ && l==map_.overhead) actor();
    }
    if(!explore_ && map_.overhead>=map_.layers.size()) throw Unsupported("Overhead threshold outside preview layers");
    return out;
}
}
