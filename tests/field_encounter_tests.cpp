#include "field_runtime.h"
#include "field_walk.h"
#include "battle_enemy.h"
#include "oracle_data.h"
#include <fstream>
#include <iostream>
using namespace seraph;
namespace {
void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
template<class F>void rejects(F fn){bool rejected=false;try{fn();}catch(const Unsupported&){rejected=true;}check(rejected,"Missing/wild encounter owner must reject");}
Bytes unhex(const std::string& s){Bytes b;for(unsigned i=0;i<s.size();i+=2)b.data.push_back(std::uint8_t(std::stoul(s.substr(i,2),nullptr,16)));return b;}
}
int main(int argc,char** argv){try{
    BattleRandom raw;raw.inject({0xffffffffU,0x80000000U,0x12345678U});check(raw.word()==0xffffffffU && raw.used()==1,"Raw battle RNG must preserve its high bit");check(!raw.rand(0) && raw.used()==1,"Zero-bound random query consumed a draw");check(!raw.rand(17) && raw.used()==2 && raw.word()==0x12345678U && raw.used()==3,"BSC/Rand must share the same draw owner");
    check(argc>=4,"Expected assets and original ARM fixtures");std::ifstream in(argv[2]);std::string magic;std::getline(in,magic);check(magic=="SERAPH_FIELD_ENCOUNTER_ARM_V1","Encounter fixture header");
    unsigned count,ignored,cases=0;std::int64_t area;int element,expected;
    while(in>>count>>area>>element>>ignored>>expected){
        FieldBanks b(0);b.map.emplace();b.map->areas.resize(count);
        for(auto& row:b.map->areas)for(auto& v:row)check(bool(in>>v),"Truncated encounter words");
        b.encounterReference=[&b](int a,int k){return fieldEncounterReference(*b.map,a,k);};
        const int a=area<=INT32_MAX?int(area):int(area-0x100000000LL);
        check(fieldReference(b,18,a,element,int(ignored))==expected,"Original ARM encounter query differs");
        auto copy=b;copy.resetForMapSelect();check(fieldReference(copy,18,a,element,0)==expected,"Bank reset lost the encounter owner");++cases;
    }
    check(in.eof()&&cases==512,"All512 original encounter queries must replay");
    rejects([]{fieldReference(FieldBanks(0),18,0,0,0);});FieldMapReferences empty;rejects([&]{fieldEncounterReference(empty,0,0);});
    empty.areas.resize(1);rejects([&]{fieldEncounterReference(empty,1,0);});rejects([&]{fieldEncounterReference(empty,0,-1);});
    const std::filesystem::path root=argv[1];const auto index=mapPackIndex(Bytes::load(root/"mpkh0.dat"));unsigned maps=0,areas=0;
    for(const auto& e:index){if(e.mapId>=10000)continue;const auto chunk=mapPackChunk(Bytes::load(root/("mpk0_"+std::to_string(e.pack)+".dat")),e);const auto m=fieldMapReferences(chunk);
        check(m.values[1]==int(m.areas.size()),"Retail encounter count");int weight=0;for(const auto& a:m.areas){weight+=a[1];++areas;}check(weight==m.values[6],"Retail encounter weights");++maps;
    }
    std::ifstream positions(argv[3]);std::getline(positions,magic);check(magic=="SERAPH_FIELD_POSITION_ARM_V1","Position fixture header");
    unsigned a0,b0,a1,b1,enabled,plane,effect,type,packed,p,k,j;int value,packValue;unsigned positionCases=0;
    while(positions>>a0>>b0>>a1>>b1>>enabled>>plane>>effect>>type>>packed>>value>>p>>k>>j>>packValue){
        FieldTileMap map;map.start.width=map.start.height=5;map.layers.resize(1);auto& l=map.layers[0];l.enabled=enabled!=0;l.tiles.assign(25,0);l.tiles[12]=1;if(plane)l.effects.assign(25,std::uint8_t(effect));
        std::array<std::vector<FieldChip>,2> chips;chips[0]={{a0,b0},{a1,b1},{0,0}};
        check(fieldMapPositionReference(map,chips,int(type),packed)==value,"Native chip/floor lookup differs from original ARM");
        FieldBanks banks(0);banks.mapPositionReference=[&](int t,std::uint32_t v){return fieldMapPositionReference(map,chips,t,v);};
        check(fieldReference(banks,14,123,int(type),int(packed))==value,"Map-position reference forwarding differs");
        check(fieldReference(banks,16,int(p),int(k),int(j))==packValue,"Original coordinate packing differs");++positionCases;
    }
    check(positions.eof()&&positionCases==512,"All512 original loaded-chip/position/packing cases");
    unsigned floatCases=0;if(argc>=5){std::ifstream floats(argv[4]);std::getline(floats,magic);check(magic=="SERAPH_BATTLE_FLOAT_ARM_V1","Float fixture header");unsigned immunity,immuneMask,before,after,result;
        while(floats>>immunity>>immuneMask>>before>>after>>result){BattleImage<0x840> image;auto a=image.view();a.put8(0x95,std::uint8_t(immunity));a.put32(0x98,immuneMask);a.put32(0xb4,before);const auto old=image.words;
            check(unsigned(setBattleMagicFloatStatus(a))==result && a.u32(0xb4)==after,"Original Float return/status differs");
            auto unchanged=image;unchanged.view().put32(0xb4,before);check(unchanged.words==old,"Float changed unrelated actor words");++floatCases;
        }check(floats.eof()&&floatCases==512,"All512 original Float applications");}
    unsigned originalImages=0;
    for(const auto& e:std::filesystem::directory_iterator(root.parent_path()/"raw_obb")){const auto name=e.path().stem().string();if(name.rfind("mon",0)!=0 || e.path().extension()!=L".dat")continue;
        const auto b=Bytes::load(e.path());if(b.data.size()<12 || b.u8(0)!='I' || b.u8(1)!='C' || b.u8(2)!='P' || !std::filesystem::is_regular_file(root/(name+".png")))continue;
        const auto split=name.find('_');const auto asset=loadFieldImage(root,"mon",std::stoi(name.substr(3,split-3)),std::stoi(name.substr(split+1)));
        check(asset.logicalSize && (*asset.logicalSize)[0]==int(b.u8(4)|(unsigned(b.u8(5))<<8)) && (*asset.logicalSize)[1]==int(b.u8(6)|(unsigned(b.u8(7))<<8)),"Converted monster lost original logical dimensions");++originalImages;
    }check(originalImages==607,"All607 original monster header dimensions");
    unsigned originals=0;
    if(argc==6){const auto package=oracle::load(argv[5]);
        for(const auto& v:package.at("document").at("vectors").array){const auto raw=unhex(v.at("state").at("buf").string());Bytes chunk;const unsigned end=unsigned(raw.data.size());chunk.data={std::uint8_t(end>>24),std::uint8_t(end>>16),std::uint8_t(end>>8),std::uint8_t(end)};chunk.data.insert(chunk.data.end(),raw.data.begin(),raw.data.end());chunk.data.push_back(0);
            const auto m=fieldMapReferences(chunk);const auto& expectedAreas=v.at("expect").at("areas").array;check(m.areas.size()==expectedAreas.size(),"Original map-info area count");
            for(unsigned a=0;a<m.areas.size();++a)for(unsigned k=0;k<6;++k)check(m.areas[a][k]==expectedAreas[a].at(k).number(),"Original LoadEncountData word differs");++originals;
        }check(originals==200,"All200 unchanged map-info vectors");
    }
    std::cout<<"Encounter queries="<<cases<<" loaded-chip/position/packing="<<positionCases<<" Float="<<floatCases<<" original monster headers="<<originalImages<<" original map-info="<<originals<<" retail maps="<<maps<<" areas="<<areas<<"; unsafe pointers retained\n";return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
