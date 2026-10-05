#pragma once
#include "field_modes.h"
#include "oracle_data.h"
namespace modes_test {
inline int word(std::int64_t v) {const auto n=std::uint32_t(v);return n<=0x7fffffffU?int(n):int(std::int64_t(n)-0x100000000LL);}
inline void require(bool ok,const char* why) {if(!ok) throw std::runtime_error(why);}
inline int replay(const oracle::Node& doc) {
    int count=0;
    for(const auto& v:doc.at("vectors").array) {
        const auto& s=v.at("state");seraph::FieldBanks banks(0);seraph::Bytes c;
        for(const auto& n:s.at("const").array) c.data.push_back(std::uint8_t(n.number()));
        seraph::FieldEventMode mode{word(s.at("mode").number()),word(s.at("next").number())};seraph::FieldModeWork w;w.previous=word(s.at("prev").number());
        const auto fc=[&](const char* k){const auto it=s.at("fc").object.find(k);return it==s.at("fc").object.end()?0:word(it->second.number());};
        w.pauseState=fc("0xc38");w.pauseFrames=fc("0xc3c");w.holdCount=fc("0xc44");w.modeFrames=fc("0xc24");w.fieldFrames=fc("0xc30");w.menuWait=fc("0xc4c");
        w.connectResult=fc("0xfbb0");w.textboxFrames=fc("0xfca8");w.battleA=fc("0xfba8");w.hold=s.at("c40").number()!=0;
        int miniMap=fc("0xaf0"),nextMiniMap=fc("0xaf4");std::vector<seraph::FieldTrigger> queue;
        for(const auto& t:s.at("trig").array) queue.push_back({word(t.at(0).number()),word(t.at(1).number())});
        using Hook=std::pair<std::string,std::vector<int>>;std::vector<Hook> hooks;unsigned prints=0;seraph::FieldModeServices services;
        for(unsigned i=0;i<5;++i) services.menuTable[i]=word(s.at("menu_table").at(i).number());services.controlPosition=word(s.at("control").number());
        services.main=[&]{hooks.push_back({"FieldClass::MovePlayer",{}});w.mainFrames=seraph::fieldCalculate(w.mainFrames,1,1);};
        // These routines are prescribed empty callees in the original scene gate.
        services.init=services.battle=services.end=[]{};
        unsigned i=0;const auto& expect=v.at("expect");
        for(const auto& fr:s.at("frames").array) {
            services.call=[&](const std::string& name,const std::vector<int>& args) {
                if(name!="FieldClass::IsMessageActive") hooks.push_back({name,args});
                const auto answer=[&](const char* key){return fr.at(key).type=='t'?1:0;};
                if(name=="MenuClass::MenuFunc") return answer("menu_done");
                if(name=="FieldClass::IsMessageActive") return answer("message_active");
                if(name=="SoundCtrlClass::IsPlayBGM") return answer("bgm_playing");
                if(name=="FieldClass::MoveConnect") return answer("connect_busy");return 0;
            };
            seraph::fieldModeFrame(mode,w,banks,c,miniMap,nextMiniMap,queue,services,&prints);
            const auto& e=expect.at("frames").at(i++);
            const std::pair<const char*,int> words[]{
                {"0xc18",mode.current},{"0xc1c",w.previous},{"0xc20",mode.next},{"0xc24",w.modeFrames},{"0xc28",mode.currentParameter},{"0xc2c",mode.nextParameter},
                {"0xc30",w.fieldFrames},{"0xc34",w.mainFrames},{"0xc38",w.pauseState},{"0xc3c",w.pauseFrames},{"0xc44",w.holdCount},{"0xc48",w.holdDelay},{"0xc4c",w.menuWait},
                {"0xaf0",miniMap},{"0xfca8",w.textboxFrames},{"0xfba8",w.battleA},{"0xfbac",w.battleB}};
            for(const auto& [key,value]:words) if(value!=word(e.at("w").at(key).number())) throw std::runtime_error(std::string("Scene ARM word differs: ")+key+" case "+std::to_string(count)+" frame "+std::to_string(i));
            require(w.hold==(e.at("c40").number()!=0),"Scene hold byte differs from ARM");
            for(unsigned k=0;k<4;++k) {std::uint32_t flags=0;for(unsigned b=0;b<32;++b) if(banks.flag(0,int(k*32+b))) flags|=1U<<b;require(flags==std::uint32_t(e.at("flags0").at(k).number()),"Scene flags differ from ARM");}
            for(unsigned k=0;k<64;++k) require(banks.variable(0,int(k))==word(e.at("vars0").at(k).number()),"Scene variables differ from ARM");
            require(queue.size()==e.at("trig").array.size(),"Scene trigger count differs from ARM");
            for(std::size_t k=0;k<queue.size();++k) require(queue[k].type==word(e.at("trig").at(k).at(0).number()) && queue[k].parameter==word(e.at("trig").at(k).at(1).number()),"Scene trigger order differs from ARM");
        }
        require(i==expect.at("frames").array.size(),"Scene frame inventory");const auto& eh=expect.at("hooks").array;require(hooks.size()==eh.size(),"Scene hook count differs from ARM");
        for(std::size_t k=0;k<hooks.size();++k) {require(hooks[k].first==eh[k].at(0).string() && hooks[k].second.size()+1==eh[k].array.size(),"Scene helper name/arity");for(std::size_t n=0;n<hooks[k].second.size();++n) require(hooks[k].second[n]==word(eh[k].at(n+1).number()),"Scene helper arguments differ from ARM");}
        require(prints==unsigned(expect.at("prints").number()) && expect.at("null").number()==0,"Scene diagnostic/NULL scope differs from ARM");++count;
    }
    require(count==200,"Scene vector inventory");return count;
}
}
