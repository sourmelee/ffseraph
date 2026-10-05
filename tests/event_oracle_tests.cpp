#include "oracle_data.h"
#include "field_message_replay.h"
#include "field_screen_replay.h"
#include "field_modes_replay.h"
#include <iostream>
using oracle::Node;
namespace {
void little(std::vector<std::uint8_t>& out,std::uint64_t n,unsigned count) {for(unsigned i=0;i<count;++i) out.push_back(std::uint8_t(n>>(8*i)));}
void encode(std::vector<std::uint8_t>& out,const Node& n) {
    out.push_back(std::uint8_t(n.type));
    switch(n.type) {
    case 'n':case 'f':case 't':return;
    case 'i':little(out,std::uint64_t(n.integer),8);return;
    case 'd':{std::uint64_t bits;std::memcpy(&bits,&n.real,8);little(out,bits,8);return;}
    case 's':little(out,n.text.size(),4);out.insert(out.end(),n.text.begin(),n.text.end());return;
    case 'a':little(out,n.array.size(),4);for(const auto& v:n.array) encode(out,v);return;
    case 'o':little(out,n.object.size(),4);for(const auto& [k,v]:n.object) {Node key;key.type='s';key.text=k;encode(out,key);encode(out,v);}return;
    default:throw std::runtime_error("Unknown event transport type");
    }
}
}
int main(int argc,char** argv) {
    try {
        if(argc!=2) throw std::runtime_error("Expected event fixture directory");
        const std::filesystem::path dir=argv[1];unsigned pending=0,passed=0;
        const std::pair<const char*,unsigned> families[]{{"sched",217},{"frame",231},{"calls",237},{"evref",300},{"reload",140},{"mapinfo",200},{"select",300},{"scene",200},{"screen",300},{"hits",300},{"vmop",200},{"op",200},{"flow",250},{"dialog",250},{"message",300},{"subref",200}};
        for(const auto& [family,count]:families) {
            const auto name=std::string("field_")+family+"_vectors";
            const auto bytes=seraph::Bytes::load(dir/(name+".fov"));const auto package=oracle::Reader(bytes).read();
            std::vector<std::uint8_t> roundtrip{'F','O','V','1'};encode(roundtrip,package);
            if(roundtrip!=bytes.data) throw std::runtime_error("Event fixture transport changed a field: "+name);
            const auto& doc=package.at("document");const auto& vectors=doc.at("vectors").array;
            const auto f=std::string(family);const auto schema=(f=="vmop" || f=="op" || f=="flow" || f=="dialog" || f=="subref")?"fforacle.field.vm/1":"fforacle.field.sched/1";
            if(doc.at("schema").string()!=schema || vectors.size()!=count || package.at("source").string()!=name+".json") throw std::runtime_error("Event fixture inventory changed: "+name);
            for(const auto& v:vectors) {
                if(v.at("family").string()!=family || v.at("state").type!='o' || v.at("expect").type!='o') throw std::runtime_error("Invalid field vector");
                if(f!="message" && f!="screen" && f!="scene") ++pending;
            }
            if(f=="message") passed+=message_test::replay(doc);
            if(f=="screen") passed+=screen_test::replay(doc);
            if(f=="scene") passed+=modes_test::replay(doc);
            std::cout<<"SOURCE "<<name<<".json sha256="<<package.at("sha256").string()<<" records="<<count<<(f=="message"?" passed native MoveMessage":f=="screen"?" passed native screen replay":f=="scene"?" passed native pause modes":" pending")<<'\n';
        }
        std::cout<<"FFOracle event inventory: "<<passed<<" passed, 0 failed, "<<pending<<" pending; 16 lossless transports verified\n";
        return passed==800 && pending==3025?0:1;
    } catch(const std::exception& e) {std::cerr<<e.what()<<'\n';return 1;}
}
