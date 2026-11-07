#include "field_collision.h"
#include <fstream>
#include <iostream>
#include <sstream>
using namespace seraph;
namespace {
int checks=0,failures=0;
void check(bool ok,const std::string& name,bool quiet=false) {
    ++checks;if(!ok) ++failures;if(!ok || !quiet) std::cout<<(ok?"PASS ":"FAIL ")<<name<<'\n';
}
template<class F> void rejects(F fn,const char* name) {bool ok=false;try {fn();} catch(const std::exception&) {ok=true;}check(ok,name);}
FieldTileMap map() {
    FieldTileMap m;m.start.width=5;m.start.height=5;m.layers.resize(1);m.layers[0].enabled=true;m.layers[0].tiles.assign(25,0);return m;
}
bool trigger(const std::optional<FieldTrigger>& actual,int type,int parameter) {
    return type==-1 ? !actual : actual && actual->type==type && actual->parameter==parameter;
}
void synthetic() {
    auto m=map();std::array<std::vector<FieldChip>,2> chips;chips[0]={{15,0}};
    std::vector<FieldCollisionActor> actors(2);
    actors[0]={100,0xc40,{0,2,2},FieldCell{0,2,2},0,1,0,0};
    actors[1]={101,0xc40,{0,1,1},FieldCell{0,2,1},1,2,0,6};
    const FieldEventAt empty=[](FieldCell){return std::optional<FieldContactEvent>{};};
    check(fieldMovePass(m,chips,actors,0,0,0,empty)==FieldPass::actor,"moving actor reserves its destination before its current tile arrives");
    check(!fieldActiveHit(m,chips,actors,0,0,empty),"destination reservation alone does not create active-hit interaction");
    actors[1].cell={0,2,1};actors[1].action=3;actors[1].duration=6;
    check(trigger(fieldActiveHit(m,chips,actors,0,0,empty),0x19,101),"stationary actor with unfinished wait emits active_hit for its event ID");
    FieldEvent contact{};contact.header[1]=101;contact.header[8]=2;FieldBanks banks(0);
    const auto hit=fieldActiveHit(m,chips,actors,0,0,empty);
    check(hit && fieldEventStarts({contact},0,banks,{*hit},false) && !fieldEventStarts({contact},0,banks,{*hit},true),
          "recovered active_hit starts original boot2 event only when its root is idle");
    actors[1].elapsed=6;
    check(!fieldActiveHit(m,chips,actors,0,0,empty),"expired wait suppresses active_hit");
    actors[1].flags=0x800;
    check(fieldActorAt(actors,{0,2,1})==std::optional<std::size_t>{1} && fieldMovePass(m,chips,actors,0,0,0,empty)==FieldPass::open,
          "position lookup requires flag0x800 but collision requires all0xc40");
    actors[1].flags=0xc40;actors[1].action=2;actors[1].after.reset();
    rejects([&]{fieldMovePass(m,chips,actors,0,0,0,empty);},"missing reserved destination stops instead of assuming current cell");
    actors[1].after=FieldCell{0,2,1};
    rejects([&]{fieldMovePass(m,chips,actors,0,0,0,{});},"unknown event appearance cannot silently become empty");
    actors[0].flags=0xc00;actors[0].cell={0,0,0};
    check(fieldMovePass(m,chips,actors,0,0,0,{})==FieldPass::open,"original actor-flag bypass precedes map bounds and event lookup");
    actors[0].flags=0xc40;actors[0].cell={0,2,2};
    chips[0][0].b=2;
    check(fieldMovePass(m,chips,actors,0,0,0,{})==FieldPass::actor,"force-pass terrain still collides with another actor");
    chips[0][0].b=514;actors[1].flags=0;
    check(fieldMovePass(m,chips,actors,0,0,0,{})==FieldPass::open && fieldMovePass(m,chips,actors,0,1,0,{})==FieldPass::terrain,
          "NPC restriction512 applies even with force-pass and exempts controlled player");
    chips[0][0].b=0;
    FieldEvent a{};a.header[1]=7;a.header[7]=1;a.header[2]=2;a.header[3]=1;a.header[4]=a.header[5]=1;
    auto b=a;b.header[1]=8;
    int evaluations=0;
    auto result=fieldAppearingEventAt({a,b},actors,{0,2,1},[&](const FieldEvent& e){++evaluations;return e.id()==8;});
    check(result && result->id==8 && evaluations==2,"first appearing event wins in original order");
    evaluations=0;fieldAppearingEventAt({a,b},actors,{0,4,4},[&](const FieldEvent&){++evaluations;return true;});
    check(evaluations==0,"off-position events do not evaluate appearance conditions");
    a.header[7]=0;a.header[1]=101;actors[1].cell={0,1,1};actors[1].after=FieldCell{0,2,1};
    result=fieldAppearingEventAt({a},actors,{0,2,1},[](const FieldEvent&){return true;});
    check(result && result->id==101,"character-event lookup uses destination rather than header rectangle/current cell");
    a.header[1]=99;
    rejects([&]{fieldAppearingEventAt({a},actors,{0,2,1},[](const FieldEvent&){return false;});},"missing event actor stops before appearance evaluation, matching lookup order");
    actors.resize(64);actors[63]={163,0xc40,{0,2,1},FieldCell{0,2,1},0,3,0,6};actors[1].flags=0;
    check(fieldActorAt(actors,{0,2,1})==std::optional<std::size_t>{63} && fieldMovePass(m,chips,actors,0,0,0,empty)==FieldPass::actor,
          "original final actor slot63 participates in collision and lookup");
    actors.resize(65);rejects([&]{fieldActorAt(actors,{0,2,1});},"actor inventories cannot exceed original64 slots");
}
void retail(const std::filesystem::path& root) {
    const auto entries=mapPackIndex(Bytes::load(root/"mpkh0.dat"));const MapPackEntry* entry=nullptr;
    for(const auto& e:entries) if(e.mapId==501) {entry=&e;break;}
    if(!entry) throw std::runtime_error("Missing room501");
    const auto chunk=mapPackChunk(Bytes::load(root/("mpk0_"+std::to_string(entry->pack)+".dat")),*entry);
    const auto m=fieldTileMap(chunk);const auto events=fieldEvents(chunk);std::array<std::vector<FieldChip>,2> chips;
    const auto cap=Bytes::load(root/"capk.dat");for(unsigned i=0;i<2;++i) chips[i]=fieldChipAttributes(cap,unsigned(m.images.ids[i]));
    const FieldEvent *npc=nullptr,*decoration=nullptr;
    for(const auto& e:events) {if(e.id()==2) npc=&e;if(e.id()==1) decoration=&e;}
    if(!npc || !decoration) throw std::runtime_error("Room actor records missing");
    check(npc->header[7]==0 && npc->header[43]==0 && npc->header[44]==19 && npc->header[40]==1 &&
          npc->header[2]+npc->header[57]==4 && npc->header[3]+npc->header[58]==6,
          "retail room501 event2 retains image19/animation1 and original spawn4,6");
    FieldBanks banks(0);
    check(fieldEventAppears(*decoration,banks) && !fieldEventAppears(*npc,banks),
          "explicit zero-flag fixture includes event1 appearance but excludes conditional event2");
    banks.setFlag(1,50,true);
    check(fieldEventAppears(*npc,banks),"retail event2 appears with flag1/50 set and flag1/61 clear");
    std::vector<FieldCollisionActor> actors{{255,0xc43,{0,4,7},FieldCell{0,4,7},0,1,0,0},
        {1,0x4c42,{0,3,3},FieldCell{0,3,3},0,3,0,0},
        {2,0x4c42,{0,4,6},FieldCell{0,4,6},0,3,0,45}};
    // Explicit appeared, waiting snapshots for service integration; no NPC lifecycle is inferred.
    const FieldEventAt lookup=[&](FieldCell p){return fieldAppearingEventAt(events,actors,p,[&](const FieldEvent& e){return fieldEventAppears(e,banks);});};
    constexpr int dx[]{0,0,-1,1},dy[]{-1,1,0,0};bool found=false;
    for(unsigned d=0;d<4;++d) {
        int x=4-dx[d],y=6-dy[d];if(!fieldMapPass(m,chips,0,x,y,d)) continue;
        actors[0].cell={0,x,y};actors[0].after=actors[0].cell;actors[0].facing=d;found=true;break;
    }
    check(found && fieldMovePass(m,chips,actors,0,0,actors[0].facing,lookup)==FieldPass::actor &&
          fieldSelectedEvent(m,chips,actors,0,actors[0].facing,lookup) && trigger(fieldActiveHit(m,chips,actors,0,0,lookup),0x19,2),
          "retail room collision/selection/active-hit agree with an explicit appeared NPC snapshot");
    check(!fieldEventStarts(events,2,banks,{{0x19,2}},false),"retail NPC boot1 talk event is not incorrectly started by bump trigger0x19");
    banks.setFlag(1,61,true);actors[2].flags&=~0x4c00U;
    check(!fieldEventAppears(*npc,banks) && !lookup({0,4,6}) &&
          fieldMovePass(m,chips,actors,0,0,actors[0].facing,lookup)==FieldPass::open,
          "hidden NPC snapshot and actual appearance flags remove occupancy and event selection");
}
void vectors(const char* path,bool wrapped=false) {
    std::ifstream file(path);std::string line;
    const auto header=wrapped?"SERAPH_COLLISION_WRAP_ARM_V1":"SERAPH_COLLISION_ARM_V1";
    if(!std::getline(file,line) || line!=header) throw std::runtime_error("Missing/invalid collision fixture");
    int count=0;
    while(std::getline(file,line)) {
        if(line.empty()) continue;
        std::istringstream in(line);char kind=0;in>>kind;if(kind!='V') throw std::runtime_error("Invalid collision row");
        auto m=map();unsigned d=0,player=0,sourceEffect=0,destinationEffect=0,n=0;
        FieldChip source,destination;
        in>>m.start.width>>m.start.height>>d>>player>>source.a>>source.b>>destination.a>>destination.b>>sourceEffect>>destinationEffect>>n;
        if(n==0 || n>64) throw std::runtime_error("Invalid fixture actor count");
        std::vector<FieldCollisionActor> actors(n);
        for(auto& a:actors) {
            FieldCell end;in>>a.eventId>>a.flags>>a.cell.layer>>a.cell.x>>a.cell.y>>end.layer>>end.x>>end.y>>a.facing>>a.action>>a.elapsed>>a.duration;a.after=end;
            a.lookDirection=a.facing;a.previousLookDirection=a.facing^1;
        }
        unsigned eventCount=0;in>>eventCount;if(eventCount>255) throw std::runtime_error("Invalid fixture event count");
        std::vector<FieldEvent> events(eventCount);std::vector<bool> appears(eventCount);
        for(unsigned i=0;i<eventCount;++i) {
            int id=0,type=0,flags=0,layer=0,x=0,y=0,w=0,h=0,appear=0;in>>id>>type>>flags>>layer>>x>>y>>w>>h>>appear;
            auto& e=events[i];e.sourceOffset=i;e.header.fill(0);e.header[0]=std::uint8_t(id>>8);e.header[1]=std::uint8_t(id);
            e.header[2]=std::uint8_t(x);e.header[3]=std::uint8_t(y);e.header[4]=std::uint8_t(w);e.header[5]=std::uint8_t(h);
            e.header[6]=std::uint8_t(flags);e.header[7]=std::uint8_t(type);e.header[46]=std::uint8_t(layer);appears[i]=appear!=0;
        }
        int pass=0,at=0,eventId=0,selected=0,activeType=0,activeId=0,passiveType=0,passiveId=0;
        in>>pass>>at>>eventId>>selected>>activeType>>activeId>>passiveType>>passiveId;
        int talkType=0,talkId=0,lookActor=0,lookDir=0,lookPrevious=0;in>>talkType>>talkId>>lookActor>>lookDir>>lookPrevious;
        if(!in) throw std::runtime_error("Truncated collision row");std::string suffix;if(in>>suffix) throw std::runtime_error("Collision row suffix");
        if(d>=4 || m.start.width!=5 || m.start.height!=5) throw std::runtime_error("Unexpected fixture geometry");
        constexpr int dx[]{0,0,-1,1},dy[]{-1,1,0,0};
        const auto p=actors[0].cell;const FieldCell target{p.layer,p.x+dx[d],p.y+dy[d]};
        const int tx=wrapped?(target.x+5)%5:target.x,ty=wrapped?(target.y+5)%5:target.y;
        m.layers[0].wrapX=wrapped && d>=2;
        m.layers[0].wrapY=wrapped && d<2;
        m.layers[0].effects.assign(25,0);auto& tiles=m.layers[0].tiles;auto& effects=m.layers[0].effects;
        tiles.at(p.y*5+p.x)=1;effects.at(p.y*5+p.x)=std::uint8_t(sourceEffect);
        if(tx>=0 && ty>=0 && tx<5 && ty<5) {
            tiles.at(ty*5+tx)=2;effects.at(ty*5+tx)=std::uint8_t(destinationEffect);
        }
        std::array<std::vector<FieldChip>,2> chips;chips[0]={{15,0},source,destination};
        const FieldEventAt lookup=[&](FieldCell q){return fieldAppearingEventAt(events,actors,q,[&](const FieldEvent& e){return appears.at(e.sourceOffset);});};
        auto actualAt=fieldActorAt(actors,target);auto actualEvent=lookup(target);
        const auto talk=fieldSelectEvent(m,chips,actors,0,d,lookup);
        bool ok=int(fieldMovePass(m,chips,actors,0,player,d,lookup))==pass && (actualAt ? int(*actualAt) : -1)==at &&
            (actualEvent ? actualEvent->id : -1)==eventId && fieldSelectedEvent(m,chips,actors,0,d,lookup)==(selected!=0) &&
            trigger(fieldActiveHit(m,chips,actors,0,player,lookup),activeType,activeId) &&
            trigger(fieldPassiveHit(m,chips,actors,0,player,d,lookup),passiveType,passiveId) && trigger(talk.trigger,talkType,talkId) &&
            (lookActor==-1 ? !talk.look : talk.look && int(talk.look->actor)==lookActor && int(talk.look->direction)==lookDir && int(talk.look->previous)==lookPrevious);
        check(ok,"original ARM collision/interaction vector "+std::to_string(++count),true);
    }
    check(count==(wrapped?128:768),"complete original collision/interaction fixture replayed natively");
}
}
int main(int argc,char** argv) {
    try {
        if(argc==3 && std::string(argv[1])=="--wrap") vectors(argv[2],true);
        else {synthetic();if(argc<2 || argc>3) throw std::runtime_error("Expected collision fixture path and optional assets");vectors(argv[1]);if(argc==3) retail(argv[2]);}
    }
    catch(const std::exception& e) {std::cerr<<e.what()<<'\n';return 1;}
    std::cout<<checks<<" collision checks, "<<failures<<" failures\n";return failures?1:0;
}
