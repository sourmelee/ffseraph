#include "field_actor_commands.h"
#include <fstream>
#include <iostream>
#include <sstream>
using namespace seraph;
namespace {
using A=FieldActor;
void require(bool ok,const char* why) {if(!ok) throw std::runtime_error(why);}
FieldEvent event(std::vector<std::uint8_t> packet) {
    FieldEvent e{};e.header[1]=10;e.header[7]=1;e.commands={{0,std::move(packet)},{40,{0xff}}};return e;
}
struct World {
    FieldResources resources{[](const auto&,int,int)->FieldImage {throw std::runtime_error("unexpected image work");}};
    FieldActors actors;
    FieldTileMap map;
    std::array<std::vector<FieldChip>,2> chips;
    std::array<FieldActorAnimationState,64> clocks;
    FieldActorCommands commands;
    World(const Bytes& c,const Bytes& types):actors(c,resources,{}),commands{actors,c,types,map,chips,
        [this](std::size_t i)->FieldActorAnimationState&{return clocks.at(i);},
        [](FieldCell)->std::optional<FieldContactEvent>{return {};},[](int){return 0;}} {
        map.start.width=map.start.height=8;map.layers.resize(1);map.layers[0].enabled=true;
        map.layers[0].tiles.assign(64,0);chips[0]={{15,0}};
    }
};
void replay(const std::string& line,const Bytes& c,const Bytes& types) {
    std::istringstream row(line);int frequency,flags,operand,count;row>>frequency>>flags>>operand>>count;
    std::vector<std::uint8_t> packet{0x68,std::uint8_t(operand),std::uint8_t(frequency),std::uint8_t(flags),std::uint8_t(count)};
    for(int i=0,v;i<count;++i) {row>>v;packet.push_back(std::uint8_t(v));}
    int ticks;row>>ticks;
    A a,expected;for(auto& v:a.words) row>>v;for(auto& v:expected.words) row>>v;
    std::array<std::int32_t,32> queue;for(auto& v:queue) row>>v;
    int seq;float phase,rate;row>>seq>>phase>>rate;require(bool(row),"truncated command fixture");std::string extra;require(!(row>>extra),"extra command fixture fields");
    World w(c,types);const auto slot=std::size_t(a[A::slot]);w.actors.at(slot)=a;
    for(unsigned i=0;i<32;++i) w.actors.commands(slot)[i]=100+int(i);
    w.clocks[slot]={2,7.25f,1.5f,true};const auto other=w.actors.slots();
    FieldBanks banks(0);banks.setVariable(2,operand,8);FieldMachine vm({event(packet)},10);
    require(vm.step(banks)==FieldOutcome::service,"missing command service");
    bool refused=false;try {vm.completeService();} catch(const Unsupported&) {refused=true;}
    require(refused && vm.location().block==0,"generic acknowledgement bypassed ownership");
    vm.applyActorCommandsService(w.commands);
    for(int i=0;i<ticks;++i) w.commands.tick(slot);
    if(w.actors.at(slot).words!=expected.words) {
        for(unsigned i=0;i<50;++i) if(w.actors.at(slot).words[i]!=expected.words[i]) std::cout<<" word"<<i<<" got="<<w.actors.at(slot).words[i]<<" expected="<<expected.words[i]<<'\n';
        throw std::runtime_error("actor words differ from ARM");
    }
    require(w.actors.commands(slot)==queue && w.clocks[slot].sequence==seq && w.clocks[slot].phase==phase && w.clocks[slot].rate==rate,"queue/controller differs from ARM");
    require(vm.location().block==1 && !vm.waiting(),"0x68 did not complete immediately");
    for(unsigned i=0;i<64;++i) if(i!=slot) require(w.actors.at(i).words==other[i].words,"unrelated actor changed");
}
void explicitLongWait(const Bytes& constants,const Bytes& types) {
    auto c=constants;c.data.at(0x44)=45;c.data.at(0x46)=0;
    for(bool legacy:{false,true}) {
        World w(c,types);auto& a=w.actors.at(7);
        a[A::id]=8;a[A::image]=3;a[A::state]=2;a[A::action]=3;a[A::flags]=0x4c02;
        a[A::x]=a[A::y]=4;a[A::pixelX]=a[A::pixelY]=144;
        a[A::facing]=a[A::look]=1;a[A::idleAnime]=1;a[A::baseFrequency]=2;
        w.commands.retainLegacyLongWaits=legacy;
        require(w.commands.start(8,3,4,0,std::vector<std::int32_t>(8,0x45)),"Long-pause actor owner");
        require(a[A::frequency]==(legacy?2:4)&&a[A::duration]==(legacy?45:0)&&a[A::anime]==10,
            "Long pause uses the original current frequency and stationary sequence");
        require(w.commands.legacyLongWaitsEncountered==legacy,"Long-pause replay compatibility accounted for");
        if(legacy)continue;
        for(int i=2;i<=8;++i) {
            const auto trigger=w.commands.tick(7);
            require(a[A::commandIndex]==i&&a[A::duration]==0&&a[A::anime]==10&&a[A::pixelX]==144&&a[A::pixelY]==144,
                "Eight original long-pause commands advance without moving or resetting frequency");
            require(bool(trigger)==(i==8),"Long-pause completion trigger follows the last command");
        }
    }
}
void boundaries(const Bytes& c,const Bytes& types) {
    World w(c,types);auto& a=w.actors.at(7);a=initialFieldActor(c,7);a[A::id]=8;a[A::flags]=0x4c00;
    a[A::x]=a[A::y]=4;a[A::pixelX]=a[A::pixelY]=144;a[A::state]=2;a[A::animeType]=0;
    a[A::speed]=a[A::baseSpeed]=a[A::normalSpeed]=2;a[A::baseFrequency]=2;
    const auto before=a.words;const auto queue=w.actors.commands(7);
    require(!w.commands.start(200,10,4,0,{0}) && a.words==before,"missing target changed state");
    for(const auto& values:std::vector<std::vector<std::int32_t>>{std::vector<std::int32_t>(33,0),{0x2e}}) {
        bool refused=false;try {w.commands.start(8,10,4,0,values);} catch(const Unsupported&) {refused=true;}
        require(refused && a.words==before && w.actors.commands(7)==queue,"unsupported queue mutated actor/storage");
    }
    require(w.commands.start(8,10,4,0,{0,0}) && a[A::commandIndex]==1 && a[A::elapsed]==0 && a[A::action]==2,"first command must start inside packet");
    require(fieldActorActionActive(w.actors,10) && !fieldActorActionActive(w.actors,8),"wait must test event owner, not target ID");
    w.actors.resetForLoadMap(c);require(w.actors.commands(7)==std::array<std::int32_t,32>{},"InitChara must clear queue");
}
void malformed(const Bytes& c) {
    const std::vector<std::uint8_t> packet{0x68,8,4,0,2,0,0};
    for(std::size_t n=1;n<packet.size();++n) {
        FieldMachine vm({event({packet.begin(),packet.begin()+n})},10);FieldBanks banks(0);bool refused=false;
        try {vm.step(banks);} catch(const std::exception&) {refused=true;}
        require(refused && vm.location().block==0 && !vm.service(),"truncated command packet advanced");
    }
    FieldSceneServices scene(c);auto e=event(packet);e.header[8]=4;FieldEventLoop loop({e});FieldBanks banks(0);
    const auto r=loop.tick(banks,{},scene);require(r.service && r.service->opcode==0x68 && r.service->location.block==0,"missing queue owner was acknowledged");
}
void passiveContact(const Bytes& c,const Bytes& types) {
    for(const bool start:{false,true})for(const bool legacy:{false,true}) {
        World w(c,types);
        auto& mover=w.actors.at(7);mover=initialFieldActor(c,7);mover[A::id]=8;
        mover[A::flags]=0x4c40;mover[A::x]=mover[A::y]=4;
        mover[A::pixelX]=mover[A::pixelY]=144;mover[A::state]=start?2:4;
        mover[A::speed]=mover[A::baseSpeed]=mover[A::normalSpeed]=2;
        mover[A::animeType]=0;mover[A::baseFrequency]=2;
        mover[A::commandCount]=1;mover[A::commandIndex]=0;
        mover[A::elapsed]=mover[A::duration]=0;
        w.actors.commands(7)[0]=0;
        auto& player=w.actors.at(0);player=initialFieldActor(c,0);player[A::id]=125;
        player[A::flags]=0xc40;player[A::layer]=0;player[A::x]=4;player[A::y]=3;player[A::action]=1;
        player[A::pixelX]=144;player[A::pixelY]=112;
        mover[A::layer]=0;
        std::vector<FieldTrigger> triggers;
        w.commands.passiveContacts=&triggers;w.commands.retainLegacyPassiveHitBoundary=legacy;
        const auto before=mover.words,control=player.words;
        bool stopped=false;
        try {
            if(start)require(w.commands.start(8,10,4,0,{0}),"passive-contact actor must exist");
            else w.commands.tick(7);
        }catch(const Unsupported& e){
            require(fieldPassiveHitLegacyBoundary(e.what()),"unexpected passive-contact boundary");
            stopped=true;
        }
        require(stopped==legacy&&player.words==control,"passive hit changed player or legacy behavior");
        if(legacy)require(triggers.empty()&&mover.words==before,"archived failure committed a contact");
        else require(triggers.size()==1&&triggers[0].type==0x1a&&triggers[0].parameter==8&&mover[A::y]==4,
            "a blocked cardinal move must publish the scripted actor ID and stay in its tile");
    }
}
int relativeReplay(const std::string& line,const Bytes& c,const Bytes& types) {
    std::istringstream row(line);
    int px,py,frequency,ticks,command;
    row>>px>>py>>frequency>>ticks>>command;
    A actor,expected;
    for(auto& value:actor.words)row>>value;
    for(auto& value:expected.words)row>>value;
    int seq;
    float phase,rate;
    row>>seq>>phase>>rate;
    require(bool(row),"truncated relative command fixture");
    World w(c,types);
    const auto slot=std::size_t(actor[A::slot]);
    auto& player=w.actors.at(0);
    player.words.fill(0);
    player[A::id]=125;
    player[A::x]=px;player[A::y]=py;
    player[A::pixelX]=px*32+16;player[A::pixelY]=py*32+16;
    player[A::flags]=0xc40;
    const auto playerBefore=player.words;
    w.actors.at(slot)=actor;
    w.clocks[slot]={2,7.25f,1.5f,true};
    const std::vector<std::uint8_t> packet{0x68,8,std::uint8_t(frequency),0,6,std::uint8_t(command),0x25,0,0x29,0,0};
    FieldBanks banks(0);
    FieldMachine vm({event(packet)},10);
    require(vm.step(banks)==FieldOutcome::service,"relative command must enter through opcode 0x68");
    vm.applyActorCommandsService(w.commands);
    for(int i=0;i<ticks;++i)require(!w.commands.tick(slot),"relative specimen finished its queue unexpectedly");
    const auto& actual=w.actors.at(slot);
    if(actual.words!=expected.words){
        std::cerr<<"Command "<<command<<", control "<<px<<','<<py<<", flags "<<actor[A::flags]<<", ticks "<<ticks<<':';
        for(unsigned i=0;i<50;++i)if(actual.words[i]!=expected.words[i])
            std::cerr<<" word "<<i<<" expected "<<expected.words[i]<<" got "<<actual.words[i];
        std::cerr<<'\n';
        return 1;
    }
    require(w.clocks[slot].sequence==seq&&w.clocks[slot].phase==phase&&w.clocks[slot].rate==rate,"relative animation controller");
    require(player.words==playerBefore,"relative action mutated the control actor");
    if(command==8&&px==4&&py==4&&actor[A::flags]==0x4d02&&ticks==1){
        World old(c,types);
        old.actors.at(0)=player;
        old.actors.at(slot)=actor;
        old.commands.retainLegacyRelativeWaits=true;
        require(old.commands.start(8,10,frequency,0,{8,0x25,0,0x29,0,0}),"legacy relative queue start");
        const auto& waiting=old.actors.at(slot);
        require(old.commands.legacyRelativeWaitsEncountered&&waiting[A::commandIndex]==0&&
            waiting[A::frequency]==3&&waiting[A::duration]==12,"old journals retain the pre-dispatch wait");
    }
    return 0;
}
int relative(const char* path) {
    std::ifstream in(path);
    std::string line;
    std::getline(in,line);
    require(line=="SERAPH_RELATIVE_ACTOR_ARM_V1","relative fixture version");
    const auto readBytes=[&]{
        std::getline(in,line);
        std::istringstream row(line);
        Bytes b;
        for(int n;row>>n;)b.data.push_back(std::uint8_t(n));
        return b;
    };
    const auto c=readBytes(),types=readBytes();
    int cases=0,failures=0;
    while(std::getline(in,line)){failures+=relativeReplay(line,c,types);++cases;}
    require(cases==400,"relative ARM fixture inventory");
    if(failures){std::cerr<<failures<<" relative command differences\n";return 1;}
    std::cout<<cases<<" original relative actor queue cases passed\n";
    return 0;
}
int diagonalWalks(const char* path) {
    std::ifstream in(path);std::string line;
    std::getline(in,line);
    require(line=="SERAPH_DIAGONAL_ACTOR_WALK_ARM_V1","diagonal fixture version");
    const auto readBytes=[&] {
        std::getline(in,line);std::istringstream row(line);Bytes bytes;
        for(int n;row>>n;)bytes.data.push_back(std::uint8_t(n));
        return bytes;
    };
    const auto constants=readBytes(),types=readBytes();
    int cases=0;
    while(std::getline(in,line)) {
        std::istringstream row(line);int cmd,profile,ticks,entry,sequence,count,type,param;
        float phase,rate;
        A actor,player,expected;
        row>>cmd>>profile>>ticks>>entry;
        for(auto* a:{&actor,&player,&expected})for(auto& word:a->words)row>>word;
        row>>sequence>>phase>>rate>>count>>type>>param;
        require(bool(row),"truncated diagonal actor fixture");
        World w(constants,types);
        w.actors.at(0)=player;w.actors.at(7)=actor;
        w.clocks[7]={4,7.25f,1.5f,true};
        if(profile==5)w.map.layers[0].wrapX=w.map.layers[0].wrapY=true;
        if(profile==6) {
            w.chips[0].push_back({std::uint32_t(entry),0});
            const auto dest=fieldAdjacentCell(w.map,{0,actor[A::x],actor[A::y]},unsigned(cmd));
            w.map.layers[0].tiles.at(std::size_t(dest.y*8+dest.x))=1;
        }
        std::vector<std::uint8_t> packet{0x68,8,4,0,1,std::uint8_t(cmd)};
        if(profile==7) {packet[4]=2;packet.push_back(0x40);}
        std::vector<FieldTrigger> triggers;
        w.commands.passiveContacts=&triggers;
        FieldBanks banks(0);FieldMachine vm({event(packet)},10);
        require(vm.step(banks)==FieldOutcome::service,"diagonal command must start through opcode 0x68");
        vm.applyActorCommandsService(w.commands);
        for(int i=0;i<ticks;++i)if(auto trigger=w.commands.tick(7))triggers.push_back(*trigger);
        const auto& actual=w.actors.at(7);
        if(actual.words!=expected.words) {
            std::cerr<<"Diagonal command "<<cmd<<", profile "<<profile<<':';
            for(unsigned i=0;i<50;++i)if(actual.words[i]!=expected.words[i])
                std::cerr<<" word "<<i<<" expected "<<expected.words[i]<<" got "<<actual.words[i];
            std::cerr<<'\n';return 1;
        }
        const auto& clock=w.clocks[7];
        require(clock.sequence==sequence&&clock.phase==phase&&clock.rate==rate,"diagonal controller differs from ARM");
        if(int(triggers.size())!=count||(count&&(triggers.front().type!=type||triggers.front().parameter!=param))) {
            std::cerr<<"Diagonal command "<<cmd<<", profile "<<profile<<": expected "<<count
                <<" triggers, got "<<triggers.size()<<'\n';
            return 1;
        }
        require(w.actors.at(0).words==player.words,"diagonal queue changed the control actor");
        ++cases;
    }
    require(cases==36,"diagonal ARM fixture inventory");
    std::cout<<cases<<" original diagonal actor queue cases passed\n";
    return 0;
}
int jumpCollision(const char* path) {
    std::ifstream in(path);std::string line;std::getline(in,line);
    require(line=="SERAPH_FIELD_JUMP_COLLISION_ARM_V1","field jump collision fixture version");
    const auto readBytes=[&]{
        std::getline(in,line);std::istringstream row(line);Bytes bytes;
        for(int n;row>>n;)bytes.data.push_back(std::uint8_t(n));
        return bytes;
    };
    const auto constants=readBytes(),types=readBytes();
    int count=0;std::array<int,3> outcomes{};
    while(std::getline(in,line)) {
        std::istringstream row(line);int directions,effects,contact,player,cmd,ticks,pass,x,y,moves,seq;
        float phase,rate;A actor,occupant,expected;
        row>>directions>>effects>>contact>>player>>cmd>>ticks>>pass>>x>>y>>moves;
        require(bool(row)&&moves>=0&&moves<=29,"field jump fixture queue length");
        std::vector<std::int32_t> queue{cmd};
        for(int i=0,move;i<moves;++i){row>>move;queue.push_back(move);}
        queue.push_back(0x31);queue.push_back(0x40);
        for(auto* a:{&actor,&occupant,&expected})for(auto& word:a->words)row>>word;
        row>>seq>>phase>>rate;require(bool(row),"truncated field jump fixture");
        World w(constants,types);w.chips[0][0]={std::uint32_t(directions),std::uint32_t(effects)};
        w.actors.at(0)=occupant;w.actors.at(7)=actor;w.commands.controlSlot=player;
        w.clocks[7]={2,7.25f,1.5f,true};
        w.commands.eventAt=[contact,x,y](FieldCell cell)->std::optional<FieldContactEvent>{
            if(contact&&cell.layer==0&&cell.x==x&&cell.y==y)return FieldContactEvent{contact==2?8:9,1,1};
            return {};
        };
        const auto actual=fieldDestinationMovePass(w.map,w.chips,w.actors.collision(w.map,w.chips),7,player,{0,x,y},w.commands.eventAt);
        require(int(actual)==pass,"jump landing tile or occupancy result differs from ARM");++outcomes.at(pass);
        require(w.commands.start(8,10,4,0,queue),"field jump queue owner missing");
        for(int i=0;i<ticks;++i)require(!w.commands.tick(7),"field jump produced an early contact");
        if(w.actors.at(7).words!=expected.words){
            std::cerr<<"Field jump row "<<count<<':';
            for(unsigned i=0;i<50;++i)if(w.actors.at(7).words[i]!=expected.words[i])
                std::cerr<<" word "<<i<<" expected "<<expected.words[i]<<" got "<<w.actors.at(7).words[i];
            std::cerr<<'\n';return 1;
        }
        if(w.actors.at(7)[A::action]==4){
            const auto reserved=fieldActorDestination(w.actors.at(7),w.map,w.chips);
            require(reserved.layer==0&&reserved.x==x&&reserved.y==y,"field jump must reserve its landing tile");
        }
        require(w.actors.at(0).words==occupant.words,"jump collision mutated the other actor");
        const auto& clock=w.clocks[7];
        require(clock.sequence==seq&&clock.phase==phase&&clock.rate==rate,"field jump controller differs from ARM");
        ++count;
    }
    require(count==624&&outcomes==std::array<int,3>{264,248,112},"field jump ARM fixture inventory");
    std::cout<<count<<" original field jump and collision cases passed\n";
    return 0;
}
}
int main(int argc,char** argv) {
    int pass=0,fail=0;
    try {
        if(argc==3 && std::string(argv[1])=="--relative")return relative(argv[2]);
        if(argc==3 && std::string(argv[1])=="--diagonal")return diagonalWalks(argv[2]);
        if(argc==3 && std::string(argv[1])=="--jump-collision")return jumpCollision(argv[2]);
        require(argc==2,"Expected actor command fixture");std::ifstream in(argv[1]);std::string line;
        std::getline(in,line);require(line=="SERAPH_ACTOR_COMMANDS_ARM_V1","command fixture version");
        const auto bytes=[&] {std::getline(in,line);std::istringstream row(line);Bytes b;int n;while(row>>n) b.data.push_back(std::uint8_t(n));return b;};
        const auto c=bytes(),types=bytes();int rows=0;
        while(std::getline(in,line)) if(!line.empty()) {try {replay(line,c,types);++pass;} catch(const std::exception& e) {++fail;std::cout<<"FAIL ARM "<<rows<<": "<<e.what()<<'\n';}++rows;}
        require(rows==128,"command fixture inventory");boundaries(c,types);++pass;passiveContact(c,types);++pass;malformed(c);++pass;explicitLongWait(c,types);++pass;
    } catch(const std::exception& e) {++fail;std::cout<<"FAIL "<<e.what()<<'\n';}
    std::cout<<pass<<" actor-command cases, "<<fail<<" failures\n";return fail?1:0;
}
