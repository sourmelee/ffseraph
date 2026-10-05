#pragma once
#include "field_runtime.h"
#include "oracle_data.h"
namespace screen_test {
inline void require(bool b,const char* m) {if(!b) throw std::runtime_error(m);}
inline int word(std::int64_t n) {const auto b=std::uint32_t(n);return b<=0x7fffffffU?int(b):int(std::int64_t(b)-0x100000000LL);}
inline std::array<int,9> fadeWords(const seraph::FieldFade& f) {return {f.state,f.nextState,f.mode,f.type,word(f.color),f.progress,f.duration,word(f.flashColor),f.flashCount};}
inline int replay(const oracle::Node& doc) {
    int count=0;
    for(const auto& v:doc.at("vectors").array) {
        const auto& s=v.at("state");seraph::FieldFade fade;
        if(const auto p=s.object.find("fade_words");p!=s.object.end()) {const auto& f=p->second;
            fade.state=word(f.at(0).number());fade.nextState=word(f.at(1).number());fade.mode=word(f.at(2).number());fade.type=word(f.at(3).number());fade.color=std::uint32_t(f.at(4).number());fade.progress=word(f.at(5).number());fade.duration=word(f.at(6).number());}
        fade.flashCount=word(s.at("flash").number());const auto& f=s.at("fade");
        if(f.type=='a') fade.set(word(f.at(0).number()),word(f.at(1).number()),std::uint32_t(f.at(2).number()),word(f.at(3).number()));
        std::array<int,16> shake{};const auto& sh=s.at("shake");
        if(sh.object.empty()) shake[0]=-1;
        else {shake[0]=word(sh.at("state").number());shake[1]=word(sh.at("wave").number());shake[3]=word(sh.at("phase").number());shake[4]=word(sh.at("elapsed").number());shake[5]=word(sh.at("duration").number());
            for(unsigned i=0;i<2;++i) {shake[6+i]=word(sh.at("off").at(i).number());shake[8+i]=word(sh.at("amp").at(i).number());shake[10+i]=word(sh.at("period").at(i).number());}}
        std::vector<seraph::FieldTrigger> queue;for(const auto& t:s.at("trig").array) queue.push_back({word(t.at(0).number()),word(t.at(1).number())});
        std::vector<std::pair<std::string,std::vector<int>>> hooks;std::size_t used=0;seraph::FieldShakeHelpers h;
        h.random=[&](int n) {if(!n) return 0;const auto& seq=s.at("rand").array;const int value=used<seq.size()?int(std::uint32_t(seq[used].number())&0x7fffffffU):0;++used;return seraph::fieldCalculate(value,5,n);};
        h.sine=[&](int a) {hooks.push_back({"GameClass::GetSin",{a}});auto m=std::int64_t(a)*37%513;if(m<0) m+=513;return int(m)-256;};
        h.parabola=[&](int a,int x,int half) {hooks.push_back({"GameClass::GetParabolaY",{a,x,half}});return word(std::int64_t(a)*3+std::int64_t(x)*5-std::int64_t(half)*7);};
        unsigned prints=0;const auto& e=v.at("expect");require(e.at("frames").array.size()==std::size_t(s.at("frames").number()),"Screen frame inventory");
        for(const auto& frame:e.at("frames").array) {
            const auto before=queue.size();seraph::fieldMoveShake(shake,queue,h,&prints);fade.advance(queue,&prints);
            const auto fw=fadeWords(fade);for(unsigned i=0;i<9;++i) require(fw[i]==word(frame.at("fade").at(i).number()),"Native fade/flash state differs from screen ARM vector");
            for(unsigned i=0;i<16;++i) require(shake[i]==word(frame.at("shake").at(i).number()),"Native shake state differs from screen ARM vector");
            const auto& add=frame.at("new").array;require(queue.size()==before+add.size(),"Screen trigger capacity/order");
            for(std::size_t i=0;i<add.size();++i) require(queue[before+i].type==word(add[i].at(0).number()) && queue[before+i].parameter==word(add[i].at(1).number()),"Screen trigger differs from ARM");
        }
        const auto& eh=e.at("hooks").array;require(hooks.size()==eh.size(),"Screen helper-call inventory");
        for(std::size_t i=0;i<hooks.size();++i) {require(hooks[i].first==eh[i].at(0).string() && hooks[i].second.size()+1==eh[i].array.size(),"Screen helper name/arity");for(std::size_t j=0;j<hooks[i].second.size();++j) require(hooks[i].second[j]==word(eh[i].at(j+1).number()),"Screen helper argument differs from ARM");}
        require(used==std::size_t(e.at("rand_used").number()) && prints==unsigned(e.at("prints").number()) && e.at("null").number()==0,"Screen RNG/overflow diagnostics/ARM NULL inventory");++count;
    }
    require(count==300,"Screen vector inventory");return count;
}
}
