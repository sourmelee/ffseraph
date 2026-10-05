#pragma once
#include "field_runtime.h"
#include "oracle_data.h"
namespace message_test {
inline void require(bool b,const char* s) {if(!b) throw std::runtime_error(s);}
inline int word(std::int64_t n) {const auto u=std::uint32_t(n);return u<=0x7fffffffU?int(u):int(std::int64_t(u)-0x100000000LL);}
inline std::vector<std::uint8_t> unhex(const std::string& s) {std::vector<std::uint8_t> out;for(std::size_t i=0;i<s.size();i+=2) out.push_back(std::uint8_t(std::stoul(s.substr(i,2),nullptr,16)));return out;}
inline int replay(const oracle::Node& document) {
    int count=0;for(const auto& v:document.at("vectors").array) {
        const auto& s=v.at("state");seraph::Bytes c{std::vector<std::uint8_t>(512)};
        for(const auto& [key,value]:s.at("const").object) c.data.at(std::stoul(key))=std::uint8_t(value.number());
        seraph::FieldMessage m;const char* names[]{"mode","next","style","flags","page","lines","chars","timer","auto","count"};
        for(unsigned i=0;i<10;++i) m.words[i]=word(s.at("words").at(names[i]).number());
        for(const auto& text:s.at("text").array) {const auto b=unhex(text.string());m.lines.emplace_back(b.begin(),b.end());}
        std::vector<seraph::FieldTrigger> queue;for(const auto& t:s.at("trig").array) queue.push_back({word(t.at(0).number()),word(t.at(1).number())});
        const auto& frames=s.at("frames").array;const auto& expected=v.at("expect").at("frames").array;
        require(frames.size()==expected.size(),"message frame inventory");
        std::uint32_t keys=0;
        for(std::size_t i=0;i<frames.size();++i) {
            const auto& f=frames[i];seraph::FieldMessageInput input{bool(f.at(0).number()),word(f.at(1).number()),word(f.at(2).number()),word(f.at(3).number()),keys};
            const auto before=queue.size();m.advance(c,input,queue);const auto& e=expected[i];
            keys=input.keys;
            for(unsigned j=0;j<10;++j) require(m.words[j]==word(e.at("w").at(j).number()),"message state differs from original ARM vector");
            require(input.tapped==word(e.at("touch14").number()) && input.keys==std::uint32_t(e.at("keys").number()),"message input effects differ from ARM");
            const auto& added=e.at("new").array;require(queue.size()==before+added.size(),"message trigger queue capacity/order mismatch");
            for(std::size_t k=0;k<added.size();++k) require(queue[before+k].type==word(added[k].at(0).number()) && queue[before+k].parameter==word(added[k].at(1).number()),"message trigger differs from ARM");
        }
        ++count;
    }
    require(count==300,"message vector inventory");return count;
}
}
