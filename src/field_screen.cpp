#include "field_screen.h"
#include "field_runtime.h"
#include "field_actors.h"
#include <algorithm>
namespace seraph {
namespace {
int add(int a,int b) {return fieldCalculate(a,1,b);}
int sub(int a,int b) {return fieldCalculate(a,2,b);}
int mul(int a,int b) {return fieldCalculate(a,3,b);}
int div(int a,int b) {return fieldCalculate(a,4,b);}
int triangle(int t,int amp,int period) {
    const int q=std::max(1,div(period,4));
    if(t<=q) return div(mul(t,amp),q);
    if(mul(2,q)>=t) return sub(amp,div(mul(sub(t,q),amp),q));
    if(t>mul(3,q)) return sub(div(mul(sub(t,mul(3,q)),amp),q),amp);
    return div(mul(sub(mul(2,q),t),amp),q);
}
int para(int t,int amp,int period,const FieldShakeHelpers& h) {
    const int half=std::max(1,div(period,2));
    return t<=half?h.parabola(amp,t,half):sub(0,h.parabola(amp,sub(t,half),half));
}
int asr8(int value) {return value>=0?value/256:int(-((-std::int64_t(value)+255)/256));}
void clear(std::array<int,16>& w) {w={};w[0]=-1;}
}
void fieldSetShake(std::array<int,16>& w,const std::vector<std::int32_t>& a,const FieldActors* actors) {
    if(a.size()<10 || a.at(9)<0 || a.size()!=10+std::size_t(a.at(9))) throw std::runtime_error("Invalid decoded shake packet");
    if(a.at(9) && !actors) throw Unsupported("Shake target list requires persistent actors");
    auto next=w;next[0]=a.at(0);next[1]=a.at(1);next[2]=a.at(8);next[4]=0;next[5]=a.at(2);
    next[6]=next[7]=0;next[8]=a.at(3);next[9]=a.at(5);next[10]=a.at(4);next[11]=a.at(6);
    next[12]=a.at(7)!=0;next[13]=next[14]=0;
    for(std::size_t i=10;i<a.size();++i) if(const auto slot=actors->find(a[i])) {
        const int index=actors->at(*slot)[FieldActor::slot];
        if(index<0 || index>=64) throw Unsupported("Shake actor mask outside original64 slots");
        const auto bits=std::uint32_t(next[13+index/32])|(1U<<(index%32));
        next[13+index/32]=bits<=0x7fffffffU?int(bits):int(std::int64_t(bits)-0x100000000LL);
    }
    if(a.at(9) && next[0]==-1) next[3]=0;
    if(next[12]==1 && next[5]==0) next[12]=0;
    w=next;
}
void fieldMoveShake(std::array<int,16>& w,std::vector<FieldTrigger>& queue,const FieldShakeHelpers& h,unsigned* overflow) {
    if(w[0]==-1) return;
    auto n=w;const int state=n[0],d=n[5],e=n[4];
    int c=add(n[3],1);c=sub(c,mul(div(c,INT32_MAX),INT32_MAX));n[3]=c;
    if((state==0 || state==2) && d==0) {clear(n);w=n;return;}
    int ax=0,ay=0;
    if(state==0 || state==2) {const int k=state==0?e:sub(d,e);ax=div(mul(k,n[8]),d);ay=div(mul(n[9],k),d);}
    else if(state==1) {ax=n[8];ay=n[9];}
    int x=n[6],y=n[7];const auto wave=std::uint32_t(n[1]);
    if(wave<=3) {
        const int px=n[10],py=n[11],tx=sub(c,mul(div(c,px),px)),ty=sub(c,mul(div(c,py),py));
        if(wave==0) {x=triangle(tx,ax,px);y=triangle(ty,ay,py);}
        else if(wave==1) {if(!h.sine) throw Unsupported("Live shake sine requires original presentation table");x=asr8(mul(h.sine(div(mul(tx,256),px)),ax));y=asr8(mul(h.sine(div(mul(ty,256),py)),ay));}
        else if(wave==2) {if(!h.parabola) throw Unsupported("Live shake parabola requires original presentation table");x=para(tx,ax,px,h);y=para(ty,ay,py,h);}
        else {if(!h.random) throw Unsupported(fieldRandomShakeLegacyBoundary);x=sub(h.random(add(mul(ax,2),1)),ax);y=sub(h.random(add(mul(ay,2),1)),ay);}
    }
    n[6]=x/2;n[7]=y/2;
    if(d==0 || e<d) n[4]=add(e,1);
    else {
        if(state==0) {n[5]=0;n[0]=1;} else clear(n);
        if(queue.size()<32) queue.push_back({0xf,0});else if(overflow) ++*overflow;
    }
    w=n;
}
namespace {
int signedWord(std::uint32_t v) {return v<=INT32_MAX?int(v):int(std::int64_t(v)-0x100000000LL);}
}
void fieldSetMapZoom(std::array<std::uint32_t,22>& w,int target,int frames,const Bytes& constants) {
    const auto bounded=std::min<int>(std::max<int>(target,constants.sbe16(0x9f)),constants.sbe16(0xa1));
    w[18]=w[17];w[19]=std::uint32_t(bounded);w[20]=0;w[21]=std::uint32_t(frames);
    if(frames==0) w[17]=std::uint32_t(bounded);
}
bool fieldMapZoomActive(const std::array<std::uint32_t,22>& w) {return signedWord(w[20])<signedWord(w[21]);}
void fieldSetOblique(std::array<std::uint32_t,22>& w,int target,int frames,const Bytes& constants) {
    const auto bounded=std::min(std::max(target,int(constants.u8(0x9a))),int(constants.u8(0x9b)));
    w[13]=w[12];w[14]=std::uint32_t(bounded);w[15]=0;w[16]=std::uint32_t(frames);
    if(frames==0) w[12]=std::uint32_t(bounded);
}
bool fieldObliqueActive(const std::array<std::uint32_t,22>& w) {return signedWord(w[15])<signedWord(w[16]);}
void fieldMoveOblique(std::array<std::uint32_t,22>& w,std::vector<FieldTrigger>& queue,unsigned* overflow) {
    if(!fieldObliqueActive(w)) return;
    const int count=signedWord(w[15]),frames=signedWord(w[16]),next=add(count,1);
    const int k=std::min(std::max(count,0),sub(frames,1));
    const int span=sub(signedWord(w[14]),signedWord(w[13]));
    const int step=sub(div(mul(span,next),frames),div(mul(span,k),frames));
    w[15]=std::uint32_t(next);w[12]=std::uint32_t(add(signedWord(w[12]),step));
    if(next==frames) {if(queue.size()<32) queue.push_back({0x18,0});else if(overflow) ++*overflow;}
}
void fieldMoveMapZoom(std::array<std::uint32_t,22>& w,std::vector<FieldTrigger>& queue,unsigned* overflow) {
    if(!fieldMapZoomActive(w)) return;
    const int count=signedWord(w[20]),frames=signedWord(w[21]),next=add(count,1);
    const int k=std::min(std::max(count,0),sub(frames,1));
    const int span=sub(signedWord(w[19]),signedWord(w[18]));
    const int step=sub(div(mul(span,next),frames),div(mul(span,k),frames));
    w[20]=std::uint32_t(next);w[17]=std::uint32_t(add(signedWord(w[17]),step));
    if(next==frames) {if(queue.size()<32) queue.push_back({0x21,0});else if(overflow) ++*overflow;}
}
}
