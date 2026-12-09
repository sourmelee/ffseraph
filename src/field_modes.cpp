#include "field_modes.h"
#include <algorithm>
namespace seraph {
unsigned fieldVorbisFrames(const Bytes& data) {
    std::size_t offset=0;std::uint32_t rate=0;std::uint64_t samples=0;bool ended=false;
    while(offset<data.data.size()&&!ended) {
        data.require(offset,27);
        if(data.le32(offset)!=0x5367674fU || data.u8(offset+4)!=0)
            throw Unsupported("Music wait requires an original Ogg page");
        const unsigned segments=data.u8(offset+26);
        data.require(offset+27,segments);
        std::size_t size=0;
        for(unsigned i=0;i<segments;++i)size+=data.u8(offset+27+i);
        const auto payload=offset+27+segments;data.require(payload,size);
        if(!offset) {
            if(size<16 || data.le32(payload)!=0x726f7601U || data.u8(payload+4)!='b' ||
               data.u8(payload+5)!='i' || data.u8(payload+6)!='s')
                throw Unsupported("Music wait requires the Vorbis identification packet");
            rate=data.le32(payload+12);
        }
        ended=(data.u8(offset+5)&4)!=0;
        if(ended)samples=data.le32(offset+6)|(std::uint64_t(data.le32(offset+10))<<32);
        offset=payload+size;
    }
    if(!ended || !rate || samples>std::uint64_t(rate)*86400)
        throw Unsupported("Music wait requires a bounded original clip duration");
    return unsigned((samples*30+rate-1)/rate);
}
void FieldMusicClock::reserve(int nextBank,int nextId,unsigned frame,bool restart) {
    const bool same=bank==nextBank&&id==nextId;
    if(!same || restart || (stoppedAt&&frame>=*stoppedAt)) {
        bank=nextBank;id=nextId;started=frame;
    }
    stoppedAt.reset();
}
void FieldMusicClock::fade(const FieldBgmFade& fade,unsigned frame) {
    if(fade.mode==0)stoppedAt=frame+unsigned(std::max(1,fade.duration));
    else stoppedAt.reset();
}
bool FieldMusicClock::playing(const std::filesystem::path& root,unsigned frame) const {
    if(id<=0 || (stoppedAt&&frame>=*stoppedAt))return false;
    const auto key=std::pair{bank,id};
    auto known=lengths_.find(key);
    if(known==lengths_.end()) {
        std::optional<unsigned> duration;
        bool loops=false;
        if(bank==0) {
            const auto data=Bytes::load(root/"bgm_loop.dat");
            const int count=data.be16(0);data.require(2,count);
            loops=id>=count || data.u8(2+id)!=0;
        }
        if(!loops)duration=fieldVorbisFrames(Bytes::load(root/("snd"+std::to_string(bank)+"_"+std::to_string(id)+".ogg")));
        known=lengths_.emplace(key,duration).first;
    }
    return !known->second || frame-started<*known->second;
}
void fieldUpdateMode(FieldEventMode& m,FieldModeWork& w,FieldBanks& banks,const Bytes& c) {
    const auto old=m.current;w.modeFrames=0;w.previous=old;m.current=m.next;m.currentParameter=m.nextParameter;
    if((std::uint32_t(old)^std::uint32_t(m.current))>65535) {
        w.pauseState=w.pauseFrames=0;
        const auto family=(std::uint32_t(m.current)-0x10000U)>>16;
        if(family==3) w.battleA=w.battleB=0;
        else if(family==2) banks.setVariable(0,c.u8(0x28),m.current&65535);
        if((std::uint32_t(m.current)>>16)==1) w.fieldFrames=w.mainFrames=0;
    }
}
void fieldModeEnd(FieldEventMode& m,const FieldModeWork& w,const std::function<int(const std::string&,const std::vector<int>&)>& call,unsigned* prints) {
    // FieldClass::ModeEnd (libjniproxy.so_new.c ModeEnd): 0x100000 (end_to_title), 0x100002 and
    // 0x100003 go to 0x101000 (end_end); end_end asks GameClass::SetWipe for the main function
    // DAT_0016f3c8[previous mode & 0xffff] = {1, 1, 1, 2} (1 = TitleScene), wipe types 0 and 0.
    if(m.current==0x100000 || m.current==0x100002 || m.current==0x100003) {m.next=0x101000;m.nextParameter=0;if(prints)*prints+=3;}
    else if(m.current==0x101000) {
        static constexpr std::array<int,4> scenes{1,1,1,2};
        const auto index=unsigned(w.previous)&0xffffU;
        if(index>=scenes.size()) throw Unsupported("Field end from an unknown mode");
        if(!call) throw Unsupported("Field end requires GameClass::SetWipe");
        call("GameClass::SetWipe",{scenes[index],0,0});
    }
}
void fieldModeFrame(FieldEventMode& m,FieldModeWork& w,FieldBanks& banks,const Bytes& c,
    int& miniMap,const int& nextMiniMap,std::vector<FieldTrigger>& queue,const FieldModeServices& s,unsigned* prints) {
    const auto diagnostic=[&](unsigned n){if(prints) *prints+=n;};
    const auto call=[&](const char* name,std::vector<int> args=std::vector<int>{}) {
        if(!s.call) throw Unsupported(std::string("Field mode requires ")+name+" provider");return s.call(name,args);
    };
    const auto next=[&](int mode){m.next=mode;m.nextParameter=0;diagnostic(3);};
    const auto trigger=[&](int t){if(queue.size()<32) queue.push_back({t,0});else diagnostic(1);};
    if(m.current!=m.next) {
        const auto old=m.current;fieldUpdateMode(m,w,banks,c);diagnostic(2);
        if((std::uint32_t(old)^std::uint32_t(m.current))>65535 && (std::uint32_t(m.current)>>16)==1 && s.updateInit) s.updateInit();
    }
    call("FieldClass::UpdateSoftkey");
    switch((std::uint32_t(m.current)-0x10000U)>>16) {
    case 0:if(!s.init) throw Unsupported("Field init mode requires its lifecycle");s.init();break;
    case 1:if(!s.main) throw Unsupported("Field main mode requires its runtime");s.main();break;
    case 2:
        if(w.pauseState==2) {if(w.pauseFrames>=7) next(0x20000);}
        else if(w.pauseState==0) {if(w.pauseFrames>=7) {w.pauseState=1;w.pauseFrames=0;}}
        else if(w.pauseState==1) {
            if((m.current>=0x30000 && m.current<=0x30004) || m.current==0x30007) {
                call("MenuClass::MenuInit",{m.current==0x30007?0x10:s.menuTable.at(unsigned(m.current)&65535)});next(0x31000);
            } else if(m.current==0x30005 || m.current==0x30006) {call("GameClass::StartSaveScene",{m.current==0x30005?0:5});next(0x31000);}
            else if(m.current==0x30100) {if(call("MenuClass::MenuFunc")) next(0x31000);}
            else if(m.current==0x31000) {
                w.pauseState=2;w.pauseFrames=0;banks.setFlag(0,c.u8(0x24),true);trigger(0x20);
                call("FieldClass::SetControlMember",{s.controlPosition});w.menuWait=0;w.hold=true;w.holdCount=0;w.holdDelay=7;next(0x20000);
            }
        }break;
    case 3:if(!s.battle) throw Unsupported("Battle pause requires its runtime");s.battle();break;
    case 4:
        if(m.current==0x51000) {trigger(0xb);next(w.connectResult==0xb?0x20000:0x100000);}
        else if(m.current==0x50001) {if(!call("FieldClass::MoveConnect")) next(0x51000);}
        else if(m.current==0x50000) next(0x50001);break;
    case 5:
        if(m.current==0x60000 || m.current==0x60001) next(0x60100);
        else if(m.current==0x61000) {trigger(0x22);next(0x20000);}
        else if(m.current==0x60100) {
            bool active=false;
            if(w.previous==0x60001) {call("FieldClass::MoveMessage");active=call("FieldClass::IsMessageActive")!=0;}
            else if(w.previous==0x60000) {const auto old=w.textboxFrames;w.textboxFrames=fieldCalculate(old,1,1);active=old<0x95 && call("SoundCtrlClass::IsPlayBGM")!=0;}
            if(!active) next(0x61000);
        }break;
    case 15:if(!s.end) throw Unsupported("Field end mode requires its runtime");s.end();break;
    }
    if(miniMap!=nextMiniMap) {miniMap=nextMiniMap;if(miniMap==0) call("FieldClass::ReleaseMiniMap");else if(miniMap==1) call("FieldClass::LoadMiniMap");}
    w.modeFrames=fieldCalculate(w.modeFrames,1,1);w.fieldFrames=fieldCalculate(w.fieldFrames,1,1);w.pauseFrames=fieldCalculate(w.pauseFrames,1,1);
    if(w.hold) {const auto old=w.holdCount;w.holdCount=fieldCalculate(old,2,1);if(w.holdCount==0 || old<1) w.hold=false;}
}
}
