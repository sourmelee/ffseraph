#include "battle_shapes.h"
#include "battle_models.h"
#include <cmath>
#include <fstream>
#include <iostream>
#include <sstream>
using namespace seraph;
namespace {
void check(bool ok,const std::string& why){if(!ok)throw std::runtime_error(why);}
std::uint64_t hash(const Bytes& bytes){std::uint64_t n=14695981039346656037ULL;for(auto c:bytes.data)n=(n^c)*1099511628211ULL;return n;}
void put(BattleImageView v,unsigned p,unsigned width,std::int64_t n){if(width==1)v.put8(p,n);else if(width==2)v.put16(p,n);else if(width==4)v.put32(p,n);else if(width==8)v.put64(p,n);else throw std::runtime_error("Fixture width");}
unsigned rgba(const std::array<float,4>& c){unsigned out=0;for(float v:c)out=(out<<8)|unsigned(std::lround(v*255));return out;}
}
int main(int argc,char** argv){try{
    check(argc==2,"Expected original shape-status fixture");std::ifstream in(argv[1]);std::string line;std::getline(in,line);check(line=="SERAPH_SHAPE_STATUS_ARM_V1","Shape fixture format");
    BattleState b;BattleRandom random;char kind=0;unsigned slot=0,cases=0,textures=0;std::array<unsigned,256> counts{};
    while(std::getline(in,line)){std::istringstream row(line);std::string tag;row>>tag;
        if(tag=="C"){row>>kind>>slot;b={};textures=0;++cases;++counts[unsigned(kind)];}
        else if(tag=="B"){unsigned p,width;std::int64_t n;row>>p>>width>>n;put(b.view(),p,width,n);}
        else if(tag=="P"){unsigned p,k;row>>p>>k;b.view().put64(p,battleActorHandle(int(k)));}
        else if(tag=="O")row>>textures;
        else if(tag=="R"){std::vector<std::uint32_t> raw;std::uint32_t n;while(row>>n)raw.push_back(n);random.inject(raw);row.clear();}
        else if(tag=="E"){unsigned expected,n,draws;std::uint64_t image;row>>expected>>draws>>image>>n;std::vector<std::int64_t> calls(n);for(auto& k:calls)row>>k;std::vector<std::int64_t> actual;
            BattleDeathServices services;services.clearWaitEffect=[&](unsigned k){actual.insert(actual.end(),{7,k});};
            services.clearGuard=[&](unsigned k){clearBattleGuard(b,k,services);};
            services.setMagicStatus=[&](unsigned k,unsigned type,int time){actual.insert(actual.end(),{8,k,type,time});};
            int result=0;
            if(kind=='A')result=addBattleShapeStatus(b,slot,services);
            else if(kind=='C')clearBattleShapeStatus(b,slot);
            else if(kind=='T')setBattlePlayerTransform(b,slot,[&](unsigned k){actual.insert(actual.end(),{5,k});},[&](int id){actual.insert(actual.end(),{6,id});});
            else if(kind=='L'){
                PaletteControllers p;BattlePlayerModel model;for(unsigned i=0;i<textures;++i){p.loadImage(14+i,true,3);model.textures.push_back(14+i);}
                setBattleStatusPalette(model,b.actor(slot),p);unsigned current=13;
                for(const auto& name:model.calls){if(name=="Status.ResetPaletteEvent"){++current;actual.insert(actual.end(),{1,current});}
                    else if(name=="Status.SetOriginalPalette")actual.insert(actual.end(),{2,current});
                    else if(name=="Status.SetPaletteColor"){const auto& c=p.texture(current).color;actual.insert(actual.end(),{3,current,0,rgba(c.multiply),255,rgba(c.add),255});check(c.blend==0xbe2&&c.eventBlend&&p.controller(current).statusColor,"Stone palette work and original blend are live");}
                    else if(name=="Status.FlushPalette")actual.push_back(4);else throw std::runtime_error("Unexpected palette owner call");}
            }else throw std::runtime_error("Unknown shape fixture phase");
            if(result!=int(expected)||random.used()!=draws||hash(b.view().bytes())!=image||actual!=calls){std::cerr<<"CASE "<<cases<<" "<<kind<<" result="<<result<<" expected="<<expected<<" hash="<<hash(b.view().bytes())<<" expectedhash="<<image<<" calls=";for(auto c:actual)std::cerr<<c<<',';std::cerr<<" expectedcalls=";for(auto c:calls)std::cerr<<c<<',';std::cerr<<'\n';throw std::runtime_error("Original shape full-image/result/service comparison");}
        }else throw std::runtime_error("Unknown shape fixture row");
        check(bool(row),"Truncated shape fixture row");std::string extra;check(!(row>>extra),"Unexpected shape fixture columns");
    }
    check(counts['A']==512&&counts['C']==512&&counts['T']==128&&counts['L']==128,"Complete original shape-status matrix");
    {BattleState state;auto a=state.actor(0);a.put8(0,1);a.put32(0xbc,0x400);a.put32(0xb4,0x630);a.put32(0xdc,0xffffdf7fU);const auto before=state.words;bool rejected=false;try{clearBattleShapeStatus(state,0);}catch(const Unsupported&){rejected=true;}check(rejected&&state.words==before,"Mixed actual unowned bits reject before any shape clear");check(!shapeStatusLegacyStepOwned(state,true),"Mixed unknown clear cannot migrate");a.put32(0xb4,0x170);check(shapeStatusLegacyStepOwned(state,true),"First owned shape clear may migrate only after old-state verification");a.put32(0xe4,0x100);check(!shapeStatusLegacyStepOwned(state,false),"Gradual-stone addition retains its owner");}
    std::cout<<"1280 original shape/status/model/palette calls matched full images, native priority, command rings and service order\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
