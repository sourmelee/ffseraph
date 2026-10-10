#include "effect_sine_table.h"
#include "effect_keyframe.h"
#include "oracle_data.h"
#include "field_runtime.h"
#include "field_effect_player.h"
#include <fstream>
#include <iostream>
using namespace seraph;
using oracle::Node;
namespace {
double number(const Node& n) {return n.type=='d' ? n.real : double(n.number());}
Bytes hex(const std::string& s) {Bytes b;for(std::size_t i=0;i<s.size();i+=2) b.data.push_back(std::uint8_t(std::stoul(s.substr(i,2),nullptr,16)));return b;}
EffectData record(const Bytes& b) {
    Bytes archive{{1,0,0,0,8,0,0,0,1,0,0,0,8,0,0,0}};
    archive.data.insert(archive.data.end(),b.data.begin(),b.data.end());return effectData(archive,0,0);
}
std::optional<EffectObjectView> object(const Node& n) {
    if(n.type=='n') return std::nullopt;
    return EffectObjectView{float(number(n.at(0))),float(number(n.at(1))),float(number(n.at(2))),float(number(n.at(3)))};
}
void keyframe(const Node& vector,const std::array<float,721>& sine) {
    const auto& s=vector.at("state");const auto& e=vector.at("expect");auto d=record(hex(s.at("record").string()));
    EffectView v;v.width=int(s.at("view").at(0).number());v.height=int(s.at("view").at(1).number());v.base=object(s.at("base"));v.target=object(s.at("target"));
    for(int j=0;j<2;++j) {v.baseStart[j]=float(number(s.at("caps").at(0).at(j)));v.targetStart[j]=float(number(s.at("caps").at(1).at(j)));}
    v.nested=s.at("nested").number()!=0;v.sine=&sine;
    EffectDrawControl dc;dc.width=v.width;dc.height=v.height;dc.nested=v.nested;dc.bound.resize(d.layers.size());
    const auto& draw=s.at("draw");dc.flip=int(draw.at("flip").number());dc.color=std::uint32_t(draw.at("color").number());dc.matrix=draw.at("matrix").type=='t';
    for(const auto& n:draw.at("bound").array) dc.bound.at(std::size_t(n.number()))=true;
    std::vector<EffectKeyState> states(d.layers.size());std::size_t tick=0;
    for(const auto& f:s.at("frames").array) {
        evaluateEffect(d,states,int(f.number()),v);
        for(std::size_t j=0;j<states.size();++j) {
            const auto expected=hex(e.at("kps").at(tick).at(j).string());
            if(!std::equal(states[j].bytes.begin(),states[j].bytes.end(),expected.data.begin(),expected.data.end())) {
                std::size_t at=0;while(at<180 && states[j].bytes[at]==expected.data[at]) ++at;
                throw std::runtime_error("key bytes tick "+std::to_string(tick)+" layer "+std::to_string(j)+" offset "+std::to_string(at));
            }
        }
        const auto ops=effectDrawOps(d,states,dc);const auto& expected=e.at("ops").at(tick).array;
        if(ops.size()!=expected.size()) throw std::runtime_error("draw operation count");
        for(std::size_t j=0;j<ops.size();++j) {
            const auto& a=expected[j].array;
            if(ops[j].name!=a.at(0).string() || ops[j].args.size()+1!=a.size()) throw std::runtime_error("draw operation signature");
            for(std::size_t k=0;k<ops[j].args.size();++k) if(ops[j].args[k]!=number(a[k+1])) throw std::runtime_error("draw argument tick "+std::to_string(tick)+" op "+std::to_string(j)+" "+ops[j].name+" arg "+std::to_string(k));
        }
        ++tick;
    }
}
Node num(double x) {Node n;n.type='d';n.real=x;return n;}
Node arr() {Node n;n.type='a';return n;}
Node values(std::initializer_list<double> a) {auto n=arr();for(auto x:a) n.array.push_back(num(x));return n;}
Node indices(const std::vector<int>& a) {auto n=arr();for(int x:a) n.array.push_back(num(x));return n;}
Node pointer(int i) {return i<0 ? Node{} : num(i);}
void equal(const Node& a,const Node& b,const std::string& path) {
    if((a.type=='i' || a.type=='d') && (b.type=='i' || b.type=='d')) {if(number(a)==number(b)) return;}
    else if(a.type==b.type) {
        if(a.type=='n' || a.type=='t' || a.type=='f') return;
        if(a.type=='a' && a.array.size()==b.array.size()) {for(std::size_t i=0;i<a.array.size();++i) equal(a.at(i),b.at(i),path+"["+std::to_string(i)+"]");return;}
        if(a.type=='o' && a.object.size()==b.object.size()) {for(const auto& [k,v]:b.object) equal(a.at(k),v,path+"."+k);return;}
    }
    throw std::runtime_error("snapshot mismatch "+path);
}
void lifecycle(const Node& vector) {
    const auto& s=vector.at("state");std::map<std::pair<int,int>,std::shared_ptr<EffectData>> defs;
    for(const auto& [bank,entries]:s.at("effects").object) for(const auto& [entry,d]:entries.object) {
        auto p=std::make_shared<EffectData>();p->duration=int(d.at("duration").number());p->variants.resize(std::size_t(d.at("variants").number()));
        for(const auto& l:d.at("layers").array) {EffectLayer layer;layer.category=int(l.at(0).number());layer.type=int(l.at(1).number());layer.bank=int(l.at(2).number());layer.entry=int(l.at(3).number());p->layers.push_back(layer);}
        defs[{std::stoi(bank),std::stoi(entry)}]=p;
    }
    FieldEffects fx([&](int b,int e)->std::shared_ptr<const EffectData> {auto it=defs.find({b,e});return it==defs.end() ? nullptr : it->second;},
        [&](int b,int e) {std::vector<std::array<int,2>> refs;for(const auto& r:s.at("anime").at(std::to_string(b)).at(std::to_string(e)).array) refs.push_back({int(r.at(0).number()),int(r.at(1).number())});return refs;},
        int(s.at("pools").at(0).number()),int(s.at("pools").at(1).number()),int(s.at("pools").at(2).number()));
    const auto& view=s.at("view");fx.view.layers=int(view.at("layers").number());
    for(int j=0;j<2;++j) {
        fx.view.screen[j]=float(number(s.at("screen").at(j)));fx.view.camera[j]=float(number(view.at("cam").at(j)));fx.view.zoom[j]=float(number(view.at("zoom").at(j)));
        fx.view.origin[j]=int(view.at("origin").at(j).number());fx.view.wrap[j]=int(view.at("wrap").at(j).number());fx.view.map[j]=int(view.at("map").at(j).number());
    }
    for(const auto& i:s.at("busy_actors").array) fx.present.at(std::size_t(i.number()))=1;
    FieldEvent ev{};
    for(const auto& c:s.at("script").array) {FieldCommand cmd{};cmd.bytes=hex(c.string()).data;ev.commands.push_back(cmd);}
    FieldMachine vm({ev},0);FieldBanks banks(0);std::vector<FieldTrigger> triggers;
    for(int frame=0;frame<vector.at("n_frames").number();++frame) {
        if(!vm.finished() && (!vm.waiting() || !vm.tickWait(nullptr,&triggers))) for(unsigned budget=0;budget<1000;++budget) {
            const auto result=vm.step(banks);
            if(result==FieldOutcome::service) vm.applyEffectService(fx);
            if(vm.finished() || vm.waiting()) break;
            if(budget==999) throw std::runtime_error("Effect script exceeded budget");
        }
        triggers.clear();fx.advance([&](int t,int p){if(triggers.size()<32) triggers.push_back({t,p});});
        Node snap;snap.type='o';auto& m=snap.object;
        Node event;event.type='o';Node done;done.type=vm.finished() ? 't' : 'f';event.object["done"]=done;
        event.object["pc"]=vm.finished() ? Node{} : num(double(vm.location().block));const auto wait=vm.effectScriptWait();event.object["wait"]=values({double(wait[0]),double(wait[1])});m["event"]=event;
        for(const auto* key:{"records","ctrls","triggers","actors","textures","obj_pos"}) m[key]=arr();
        for(const auto& r:fx.records) if(r.state) {
            auto row=values({double(r.index),double(r.state),double(r.index),double(r.flags),double(r.sourceCharacter),double(r.targetCharacter),double(r.sourceActor),double(r.targetActor),double(r.observe),double(r.position[0]),double(r.position[1]),double(r.position[2]),double(r.position[3])});row.array.push_back(pointer(r.controller));m["records"].array.push_back(row);
        }
        for(int i:fx.active) {
            const auto& c=fx.controllers[i];auto row=values({double(i),double(c.autoRelease),double(c.active),double(c.playing),c.elapsed,c.speed,double(c.duration),double(c.boundObjects.size())});
            row.array.push_back(pointer(c.base));row.array.push_back(pointer(c.target));row.array.push_back(num(c.variant));row.array.push_back(num(c.drawOrder));m["ctrls"].array.push_back(row);
        }
        for(const auto& t:triggers) m["triggers"].array.push_back(values({double(t.type),double(t.parameter)}));
        for(int i=0;i<13;++i) {
            auto row=values({double(fx.present[i])});row.array.push_back(pointer(fx.actorObject[i]));m["actors"].array.push_back(row);
            if(fx.present[i] && fx.actorObject[i]>=0) {const auto& o=fx.objects[fx.actorObject[i]];m["obj_pos"].array.push_back(values({double(i),o.x,o.y}));}
        }
        for(const auto& t:fx.textureReferences) m["textures"].array.push_back(values({double(t.bank),double(t.entry),double(t.variant)}));
        m["obj_used"]=indices(fx.objectPool.used);m["obj_free"]=indices(fx.objectPool.free);m["efc_free"]=indices(fx.controllerPool.free);m["anm_used"]=indices(fx.animationPool.used);m["anm_free"]=indices(fx.animationPool.free);
        equal(snap,vector.at("expect").at(frame),"frame"+std::to_string(frame));
    }
}
void boundaries(int test) {
    auto definition=std::make_shared<EffectData>();definition->duration=test==3 ? 1 : 2;
    auto make=[&](int objects=32,int effects=256) {return std::make_shared<FieldEffects>([&](int,int){return definition;},[](int,int){return std::vector<std::array<int,2>>{};},objects,effects);};
    const auto command=fieldEffectCommand(hex("2507480103000201400096020000000005"));
    auto fx=make(test==2 ? 1 : 32,test==1 ? 0 : 256);
    if(test==0) {
        fx->present.fill(1);fx->present[5]=0;
        if(fx->start(command) || !fx->objectPool.used.empty() || fx->records[0].state) throw std::runtime_error("actor-pair exhaustion must not allocate or wait");return;
    }
    if(test==1 || test==2) {
        try {fx->start(command);fx->advance([](int,int){});} catch(const Unsupported& e) {
            if(std::string(e.what()).find("Original NULL dereference")!=std::string::npos) return;throw;
        }
        throw std::runtime_error("original NULL-controller failure silently succeeded");
    }
    FieldEvent e{};e.commands={{0,hex("2507480103000201400096020000000005").data},{17,{0x57}}};FieldMachine vm({e},0);FieldBanks banks(0);
    vm.step(banks);vm.applyEffectService(*fx);std::vector<FieldTrigger> triggers;
    if(test==3) {
        for(int i=0;i<5;++i) fx->advance([&](int t,int p){triggers.push_back({t,p});});
        if(!triggers.empty() || fx->records[0].state!=1 || !vm.tickWait(nullptr,&triggers)) throw std::runtime_error("duration1 must stay waiting without scan trigger");
    } else if(test==4) {
        triggers={{16,1},{15,0}};if(!vm.tickWait(nullptr,&triggers)) throw std::runtime_error("effect wait accepted another type/record");
        triggers.push_back({16,0});if(vm.tickWait(nullptr,&triggers) || vm.step(banks)!=FieldOutcome::finished) throw std::runtime_error("matching effect trigger failed to resume script");
    } else if(test==5) {
        Bytes constants;constants.data.resize(12);FieldSceneServices scene(constants);scene.effects=fx;scene.nextFrameTriggers.assign(32,{99,0});scene.finishFrame();
        if(scene.nextFrameTriggers.size()!=32 || fx->records[0].state!=2 || !vm.tickWait(nullptr,&scene.nextFrameTriggers)) throw std::runtime_error("full shared queue must drop scan trigger");
    }
}
}
int main(int argc,char** argv) {
    if(argc!=3 && argc!=5) return 1;
    int passed=0,failed=0;
    try {
        const auto sine=effectSineTable(Bytes::load(argv[2]));
        if(sine!=originalEffectSineTable) throw std::runtime_error("Native sine table differs from original library");
        const auto fixture=oracle::load(std::filesystem::path(argv[1])/"effect_keyframe_vectors.fov");
        if(fixture.at("document").at("vectors").array.size()!=150) throw std::runtime_error("Keyframe fixture inventory changed");
        std::cout<<"SOURCE "<<fixture.at("source").string()<<" sha256="<<fixture.at("sha256").string()<<'\n';
        std::size_t index=0;
        for(const auto& row:fixture.at("document").at("vectors").array) {
            try {keyframe(row,sine);++passed;}catch(const std::exception& e) {++failed;std::cout<<"FAIL keyframe["<<index<<"] "<<e.what()<<'\n';}++index;
        }
        const auto life=oracle::load(std::filesystem::path(argv[1])/"effect_lifecycle_vectors.fov");
        if(life.at("document").at("vectors").array.size()!=200) throw std::runtime_error("Lifecycle fixture inventory changed");
        std::cout<<"SOURCE "<<life.at("source").string()<<" sha256="<<life.at("sha256").string()<<'\n';index=0;
        for(const auto& row:life.at("document").at("vectors").array) {
            try {lifecycle(row);++passed;}catch(const std::exception& e) {++failed;std::cout<<"FAIL lifecycle["<<index<<"] "<<e.what()<<'\n';}++index;
        }
        for(int i=0;i<6;++i) {
            try {boundaries(i);++passed;}catch(const std::exception& e) {++failed;std::cout<<"FAIL boundary["<<i<<"] "<<e.what()<<'\n';}
        }
        if(argc==5) {
            FieldEffectPlayer player(argv[3],1);const auto command=fieldEffectCommand(hex("2507480103000201400096020000000005"));player.runtime->start(command);
            const std::filesystem::path out=argv[4];std::filesystem::create_directories(out);
            for(int tick=0;tick<2;++tick) {
                player.runtime->advance([](int,int){});ImagePixels image{640,384,std::vector<std::uint8_t>(640*384*4,255)};player.draw(image);
                std::ofstream stream(out/("effect-"+std::to_string(tick)+".rgba"),std::ios::binary);stream.write(reinterpret_cast<const char*>(image.rgba.data()),std::streamsize(image.rgba.size()));
                if(!stream) throw std::runtime_error("Cannot save native effect pixels");
            }
            FieldEffectPlayer chapter(argv[3],1);chapter.runtime->start(fieldEffectCommand(hex("25070802010002014000c8020000000005")));
            for(int tick=0;tick<=50;++tick) {
                chapter.runtime->advance([](int,int){});
                ImagePixels image{640,384,std::vector<std::uint8_t>(640*384*4,255)};chapter.draw(image);
                if(tick==0 || tick==16 || tick==20 || tick==30 || tick==39 || tick==50) {
                    std::ofstream stream(out/("chapter-"+std::to_string(tick)+".rgba"),std::ios::binary);
                    stream.write(reinterpret_cast<const char*>(image.rgba.data()),std::streamsize(image.rgba.size()));
                    if(!stream) throw std::runtime_error("Cannot save native chapter pixels");
                }
            }
        }
    }catch(const std::exception& e) {++failed;std::cout<<"ERROR "<<e.what()<<'\n';}
    std::cout<<passed<<" effect checks, "<<failed<<" failures\n";return failed ? 1 : 0;
}
