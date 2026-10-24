#include "field_event_reference.h"
#include <fstream>
#include <iostream>
using namespace seraph;
namespace {
using A=FieldActor;
void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
template<class F>void rejects(F f){bool stop=false;try{f();}catch(const Unsupported&){stop=true;}check(stop,"Unowned query must retain a boundary");}
Bytes constants(){Bytes c{std::vector<std::uint8_t>(256)};c.data[11]=125;return c;}
FieldEvent event(int id,int type=1,int boot=0,std::vector<FieldCommand> commands={}){FieldEvent e{};e.header[0]=std::uint8_t(unsigned(id)>>8);e.header[1]=std::uint8_t(id);e.header[7]=std::uint8_t(type);e.header[8]=std::uint8_t(boot);e.commands=std::move(commands);return e;}
void arm(const std::filesystem::path& file){
    std::ifstream in(file);std::string header;std::getline(in,header);check(header=="SERAPH_FIELD_QUERIES_ARM_V1","Native query fixture header");int id;unsigned cases=0;
    while(in>>id){
        int type,index,eventType,physical,x,y,layer,direction,flags,anime,base,image,imageId,palette,w,h;std::array<int,4> wrap;
        in>>type>>index>>eventType>>physical>>x>>y>>layer>>direction>>flags>>anime>>base>>image>>imageId>>palette>>w>>h;for(auto& v:wrap)in>>v;
        std::array<int,64> bytes;for(auto& v:bytes)in>>v;std::array<std::size_t,3> depths;for(auto& v:depths)in>>v;int executing,running;in>>executing>>running;
        std::array<std::array<std::array<std::size_t,2>,16>,3> records;for(auto& rr:records)for(auto& r:rr)in>>r[0]>>r[1];std::uint32_t expected;unsigned prints;in>>expected>>prints;check(bool(in),"Truncated native query fixture");
        FieldBanks banks(0);FieldResources resources{[](const auto&,int,int){throw std::runtime_error("Query tried to load an image");return FieldImage{};}};FieldActors actors(constants(),resources,{});
        auto& a=actors.at(physical);a[A::id]=id;a[A::x]=x;a[A::y]=y;a[A::layer]=layer;a[A::look]=direction;a[A::flags]=flags;a[A::anime]=anime;a[A::header40]=base;a[A::image]=image;
        // Synthetic native registry bytes, never a live game/asset mutation.
        auto& info=const_cast<FieldCharacterImage&>(resources.characters()[image]);info.image=imageId;info.palette=palette;
        FieldTileMap map;map.start.width=w;map.start.height=h;map.layers.resize(2);for(unsigned i=0;i<2;i++){map.layers[i].wrapX=wrap[2*i]!=0;map.layers[i].wrapY=wrap[2*i+1]!=0;}
        std::vector<FieldEvent> events{event(id==-1?-1:8),event(9),event(256)};for(auto& e:events){const int target=e.id();for(unsigned j=0;j<64;j++)e.header[j]=std::uint8_t(bytes[j]);e.header[0]=std::uint8_t(unsigned(target)>>8);e.header[1]=std::uint8_t(target);}
        auto record=[&](std::size_t target,int query){return fieldEventRecordReference(events,target,query,executing<0?std::nullopt:std::optional<std::size_t>(executing),executing<0?std::nullopt:std::optional<std::size_t>(running),[&](std::size_t root){return depths.at(root);},[&](std::size_t root,std::size_t slot){return records.at(root).at(slot);});};
        unsigned diagnostics=0;
        banks.eventReference=[&](const FieldBanks& read,int target,int t,int i){return fieldEventReference(read,target,t,i,125,events,&actors,&map,&resources,record,&diagnostics);};
        const auto before=actors.slots();const auto actual=fieldReference(banks,6,id,type,index);
        if(std::uint32_t(actual)!=expected){std::cerr<<"case="<<cases<<" id="<<id<<" type="<<type<<" index="<<index<<" expected="<<expected<<" actual="<<std::uint32_t(actual)<<'\n';throw std::runtime_error("Original query differs");}
        check(diagnostics==prints,"Native query diagnostic count differs");
        for(unsigned i=0;i<64;i++)check(before[i].words==actors.at(i).words,"Query mutated an actor");++cases;
    }
    check(in.eof()&&cases==1200,"All1200 native query cases must execute");std::cout<<cases<<" original header, coordinate, image and deep-stack query executions match\n";
}
FieldCommand query(int target,int index,int cell){return {0,{3,6,0,0,2,0,std::uint8_t(cell),0,0,std::uint8_t(unsigned(target)>>8),std::uint8_t(target),0,0,0,0,0,std::uint8_t(index)}};}
void scheduler(){
    FieldBanks banks(0);FieldSceneServices scene(constants());scene.eventMode=FieldEventMode{0x20000,0x20000};
    auto root=event(5,1,5,{query(5,3,10),{17,{0x66,0,0,1,1,0,0}},query(257,3,19),{25,{0x57}}});
    auto callee=event(257,1,0,{query(257,3,11),query(257,5,12),query(257,6,13),query(257,7,14),query(257,8,15),query(5,3,16),{0,{0x32,0,2}},{20,{0x57}}});
    auto dormant=event(9);FieldEventLoop loop({root,callee,dormant});banks.eventReference=[&](const FieldBanks& read,int id,int t,int i){return loop.eventReference(read,id,t,i,125,nullptr);};
    check(fieldReference(banks,6,9,0,5)==5&&fieldReference(banks,6,9,0,3)==0,"Dormant native slot0 must retain its zero event index/line");
    loop.tick(banks,{},scene);
    check(banks.variable(2,10)==0&&banks.variable(2,11)==0,"Current line uses the already-popped running record");
    check(banks.variable(2,12)==5&&banks.variable(2,13)==2&&banks.variable(2,14)==5&&banks.variable(2,15)==2,"Caller/root IDs and advanced caller line must use the owning stack");
    check(banks.variable(2,16)==2,"Querying caller ID while a different event executes must use count-1");
    check(fieldReference(banks,6,5,0,3)==7,"Suspended current line must refer to the callee's next line");
    loop.tick(banks,{},scene);loop.tick(banks,{},scene);
    check(banks.variable(2,19)==0,"A common called on another root must not overwrite its own dormant slot");
    check(fieldReference(banks,6,5,0,3)==4&&fieldReference(banks,6,5,0,5)==5,"Completed root retains its final slot0 including explicit return line");
    loop.release();rejects([&]{fieldReference(banks,6,5,0,3);});
    std::cout<<"Actual scheduler running/caller/suspended/dormant/completed root and common aliases pass\n";
}
void boundaries(){
    FieldBanks banks(0);FieldResources resources{[](const auto&,int,int){return FieldImage{};}};FieldActors actors(constants(),resources,{});FieldTileMap map;std::vector<FieldEvent> events{event(8,0)};
    auto& a=actors.at(7);a[A::id]=8;a[A::y]=37;a[A::look]=3;a[A::facing]=0;
    auto read=[&](int id,int t,int i){return fieldEventReference(banks,id,t,i,125,events,&actors,&map,&resources,{});};
    check(read(8,1,2)==37&&read(8,1,4)==3,"Coordinate query must read current Y and look word, not physical facing");
    a[A::id]=-1;check(read(8,3,1)==0,"Missing image actor returns native diagnostic zero");rejects([&]{read(8,1,-1);});rejects([&]{read(999,2,0);});rejects([&]{read(8,0,3);});
    a[A::id]=8;rejects([&]{read(8,4,0);});rejects([&]{read(8,3,1);});
    check(read(8,8,0)==0&&read(125,0,1)==0&&read(125,0,11)==1,"Original invalid/player parameter returns");
    banks.eventReference=[&](const FieldBanks& transaction,int,int,int){return transaction.flag(0,0)?7:3;};auto copy=banks;copy.resetForMapSelect();copy.resetForReload();copy.setFlag(0,0,true);
    check(fieldReference(copy,6,8,1,2)==7&&fieldReference(banks,6,8,1,2)==3,"Copied/reset banks must forward their own transaction to the owner");
    rejects([&]{fieldReference(FieldBanks(0),6,8,1,2);});
}
}
int main(int argc,char** argv){try{check(argc==2,"Expected native query fixture");arm(argv[1]);scheduler();boundaries();return 0;}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
