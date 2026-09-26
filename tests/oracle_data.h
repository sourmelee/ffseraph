#pragma once
// Test-only transport; not linked into seraph_core or either game executable.
#include "seraph.h"
#include <map>
#include <cstring>
#include <limits>

namespace oracle {
struct Node {
    char type='n';
    std::int64_t integer=0;
    double real=0;
    std::string text;
    std::vector<Node> array;
    std::map<std::string,Node> object;
    const Node& at(const std::string& key) const {
        if(type!='o') throw std::runtime_error("Expected fixture object");
        return object.at(key);
    }
    const Node& at(std::size_t index) const {
        if(type!='a') throw std::runtime_error("Expected fixture array");
        return array.at(index);
    }
    std::int64_t number() const {
        if(type!='i') throw std::runtime_error("Expected fixture integer");
        return integer;
    }
    const std::string& string() const {
        if(type!='s') throw std::runtime_error("Expected fixture string");
        return text;
    }
};
class Reader {
    const seraph::Bytes& bytes;
    std::size_t pos=4;
    std::uint64_t little(unsigned count) {
        bytes.require(pos,count); std::uint64_t value=0;
        for(unsigned i=0;i<count;++i) value|=std::uint64_t(bytes.data[pos++])<<(i*8);
        return value;
    }
    Node node(unsigned depth) {
        if(depth>128) throw std::runtime_error("Fixture nesting limit");
        Node n; n.type=char(little(1));
        if(n.type=='n' || n.type=='f' || n.type=='t') return n;
        if(n.type=='i') {
            auto bits=little(8);
            n.integer=bits<=std::uint64_t(INT64_MAX) ? std::int64_t(bits)
                : -1-std::int64_t(~bits);
            return n;
        }
        if(n.type=='d') { auto bits=little(8); static_assert(sizeof(n.real)==8); std::memcpy(&n.real,&bits,8); return n; }
        if(n.type!='s' && n.type!='a' && n.type!='o') throw std::runtime_error("Unknown fixture node tag");
        auto count=std::size_t(little(4)); bytes.require(pos,count);
        if(n.type=='s') { n.text.assign(bytes.data.begin()+pos,bytes.data.begin()+pos+count); pos+=count; }
        else for(std::size_t i=0;i<count;++i) {
            auto child=node(depth+1);
            if(n.type=='a') n.array.push_back(std::move(child));
            else {
                auto key=child.string(); auto value=node(depth+1);
                if(!n.object.emplace(key,std::move(value)).second) throw std::runtime_error("Duplicate fixture key");
            }
        }
        return n;
    }
public:
    explicit Reader(const seraph::Bytes& b):bytes(b) {}
    Node read() {
        bytes.require(0,4);
        if(std::string(bytes.data.begin(),bytes.data.begin()+4)!="FOV1") throw std::runtime_error("Invalid fixture transport version");
        auto result=node(0);
        if(pos!=bytes.data.size()) throw std::runtime_error("Trailing fixture bytes");
        return result;
    }
};
inline Node load(const std::filesystem::path& path) {
    auto bytes=seraph::Bytes::load(path); return Reader(bytes).read();
}
}
