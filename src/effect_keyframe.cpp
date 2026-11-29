#include "effect_keyframe.h"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <limits>

namespace seraph {
namespace {
int trunc32(float x) {if(std::isnan(x)) return 0;if(x>=2147483648.f) return INT32_MAX;if(x<=-2147483648.f) return INT32_MIN;return int(x);}
float readFloat(const Bytes& b,std::size_t p) {auto n=b.le32(p);float f;std::memcpy(&f,&n,4);return f;}
int readInt(const Bytes& b,std::size_t p) {auto n=b.le32(p);return n<=INT32_MAX ? int(n) : int(std::int64_t(n)-0x100000000LL);}
std::array<float,3> anchor(const EffectView& v,const Bytes& b,std::size_t p) {
    std::array<float,3> out{};
    for(unsigned axis=0;axis<2;++axis) {
        const int src=b.u8(p+axis*2),raw=b.u8(p+axis*2+1),align=raw>127 ? raw-256 : raw;
        const int full=axis ? v.height : v.width;
        float r=float(-(full/2)),size=0;
        if(src==0) {r+=float(full/2);size=float(full);}
        else if(src>=1 && src<=6) {
            const bool base=src==1 || src==3 || src==5;const auto& obj=base ? v.base : v.target;
            if(obj) {
                const float ref=(src==3 || src==4) ? (base ? v.baseStart : v.targetStart)[axis] : obj->origin ? (*obj->origin)[axis] : axis ? obj->y : obj->x;
                r=ref+r;size=axis ? obj->height : obj->width;
            }
        }
        out[axis]=r+(size*float(align-1))*0.5f;
    }
    return out;
}
float sine(const EffectView& v,float angle,bool cosine) {
    if(!v.sine) throw Unsupported("Effect polar offset requires original sine table");
    int i=trunc32((cosine ? 90.f-angle : angle)*8.f)%2880;if(i<0) i+=2880;
    if(i<=1440) return v.sine->at(i<721 ? i : 1440-i);
    return -v.sine->at(i<=2159 ? i-1440 : 2880-i);
}
std::uint32_t rgba(const std::array<float,4>& c) {
    return (std::uint32_t(trunc32(c[0]*255.f))<<24)|(std::uint32_t(trunc32(c[1]*255.f))<<16)
        |(std::uint32_t(trunc32(c[2]*255.f))<<8)|std::uint32_t(trunc32(c[3]*255.f));
}
}
float EffectKeyState::real(std::size_t p) const {float f;std::uint32_t n=std::uint32_t(integer(p));std::memcpy(&f,&n,4);return f;}
int EffectKeyState::integer(std::size_t p) const {std::uint32_t n=0;for(unsigned i=0;i<4;++i) n|=std::uint32_t(bytes.at(p+i))<<(8*i);return n<=INT32_MAX ? int(n) : int(std::int64_t(n)-0x100000000LL);}
int EffectKeyState::half(std::size_t p) const {int n=bytes.at(p)|(int(bytes.at(p+1))<<8);return n>32767 ? n-65536 : n;}
void EffectKeyState::integer(std::size_t p,int n) {for(unsigned i=0;i<4;++i) bytes.at(p+i)=std::uint8_t(std::uint32_t(n)>>(8*i));}
void EffectKeyState::real(std::size_t p,float f) {std::int32_t n;std::memcpy(&n,&f,4);integer(p,n);}
std::array<float,721> effectSineTable(const Bytes& b) {std::array<float,721> out{};for(std::size_t i=0;i<out.size();++i) out[i]=readFloat(b,0x317480+4*i);return out;}
void evaluateEffect(const EffectData& d,std::vector<EffectKeyState>& states,int frame,const EffectView& v,const std::function<void(std::size_t,const EffectKeyState&)>& afterLayer) {
    if(states.size()!=d.layers.size()) throw std::runtime_error("Effect layer state count mismatch");
    for(std::size_t li=0;li<d.layers.size();++li) {
        const auto& layer=d.layers[li];if(layer.category!=0) continue;auto& kp=states[li];
        std::fill(kp.bytes.begin(),kp.bytes.begin()+0x40,0);kp.integer(0x40,0x1000100);
        for(int p=0x44;p<0x60;p+=4) kp.real(p,0);
        for(int p=0x60;p<0x7c;p+=4) kp.real(p,1);
        kp.integer(0x7c,1);kp.real(0x90,0);std::fill(kp.bytes.begin()+0x98,kp.bytes.begin()+0xb0,0);kp.bytes[0xb0]=0;
        for(std::size_t ch=0;ch<layer.tracks.size();++ch) {
            const auto& track=layer.tracks[ch];const auto key=effectTrackKey(track,frame);
            if(!key || (v.nested && ch==1)) continue;
            const auto& k=track.keys[*key];if(k.value<0) throw Unsupported("Negative effect value index");
            const int f=effectTrackFrame(track,frame);int sec=-1,n=0,off=0;
            if(ch==0) {
                switch(layer.type) {case 1:sec=6;n=24;break;case 3:sec=8;n=16;break;case 4:sec=9;n=16;break;case 5:sec=10;n=20;break;case 7:sec=12;n=24;break;}
            } else if(ch==1) {sec=13;n=4;off=0x40;}
            else if(ch==2) {sec=14;n=12;off=0x44;}
            else if(ch==3) {sec=15;n=12;off=0x50;}
            else if(ch==4) {sec=18;n=16;off=0x6c;}
            else if(ch==5) {sec=17;n=12;off=0x60;}
            else if(ch==6) {sec=16;n=4;off=0x5c;}
            else if(ch==7) {sec=19;n=4;off=0x7c;}
            if(sec>=0) {
                const auto& b=d.record.data.empty() ? d.sections[sec] : d.record;
                const auto start=d.record.data.empty() ? 0 : std::size_t(b.le32(sec*4));
                const auto p=start+std::size_t(k.value)*n;b.require(p,n);
                std::copy_n(b.data.begin()+p,n,kp.bytes.begin()+off);
                if(ch==1) {const auto a=anchor(v,b,p);for(int j=0;j<3;++j) kp.real(0x98+4*j,a[j]);kp.bytes[0xb0]=1;}
                if(k.interpolate && k.frame<f && *key+1<track.keys.size() && ch<=6 && (ch!=0 || layer.type==5 || layer.type==7)) {
                    if(k.interpolate!=1) throw Unsupported("Undefined original effect interpolation flag");
                    const auto& next=track.keys[*key+1];if(next.value<0) throw Unsupported("Negative next effect value index");
                    const float weight=float(f-k.frame)/float(next.frame-k.frame);
                    if(ch==1) {
                        const auto a=anchor(v,b,start+std::size_t(next.value)*4);
                        for(int j=0;j<3;++j) {const float x=kp.real(0x98+4*j);kp.real(0x98+4*j,std::fma(weight,a[j]-x,x));}
                    } else {
                        const int count=ch==0 ? (layer.type==7 ? 4 : 3) : n/4;
                        const int dest=ch==0 ? 8 : off;
                        const auto q=ch==0 ? start+std::size_t(next.value)*n+8 : p+n;
                        for(int j=0;j<count;++j) {
                            const bool integer=ch==0 && layer.type==7 && j==1;
                            const float x=integer ? float(kp.integer(dest+4*j)) : kp.real(dest+4*j);
                            const float y=integer ? float(readInt(b,q+4*j)) : readFloat(b,q+4*j);
                            const float result=std::fma(weight,y-x,x);
                            if(integer) kp.integer(dest+4*j,trunc32(result));else kp.real(dest+4*j,result);
                        }
                    }
                }
            }
            if(ch==0) {kp.real(0x94,float(k.frame));kp.real(0x90,float(f));}
        }
        std::copy_n(kp.bytes.begin()+0x44,12,kp.bytes.begin()+0xa4);
        if(kp.real(0x54)!=0) kp.real(0xa4,std::fma(kp.real(0x54),sine(v,kp.real(0x50),true),kp.real(0xa4)));
        if(kp.real(0x58)!=0) kp.real(0xa8,std::fma(-kp.real(0x58),sine(v,kp.real(0x50),false),kp.real(0xa8)));
        if(afterLayer) afterLayer(li,kp);
    }
}
std::array<double,4> effectGraphicsFlip(int flip) {
    static constexpr std::array<std::array<double,4>,8> basis{{
        {1,0,0,1},{-1,0,0,1},{1,0,0,-1},{-1,0,0,-1},
        {0,-1,1,0},{0,1,1,0},{0,-1,-1,0},{0,1,-1,0}
    }};
    return basis[unsigned(flip)<basis.size()?unsigned(flip):0];
}

std::vector<EffectDrawOp> effectDrawOps(const EffectData& d,const std::vector<EffectKeyState>& states,const EffectDrawControl& c) {
    int layer=-1;
    std::vector<EffectDrawOp> out;auto op=[&](const char* name,std::initializer_list<double> a={}) {out.push_back({name,a,layer});};
    op("push");op("translate",{c.position[0]+(c.nested ? 0.f : float(c.width/2)),c.position[1]+(c.nested ? 0.f : float(c.height/2)),c.position[2]});
    std::array<float,4> base{};for(unsigned i=0;i<4;++i) base[i]=float((c.color>>(24-8*i))&255)/255.f;
    const EffectKeyState* parent=nullptr;
    for(std::size_t li=0;li<d.layers.size();++li) {
        const auto& l=d.layers[li];if(l.category!=0) continue;layer=int(li);
        const bool environment=c.variant>=0 && !c.nested && std::size_t(c.variant)<d.variants.size();
        if(environment) {
            const auto p=4+std::size_t(c.variant)*36;const auto& table=d.sections[23];table.require(p,36);
            out.push_back({"environment",{double(readInt(table,p)),readFloat(table,p+4),readFloat(table,p+8),readFloat(table,p+12),readFloat(table,p+16),readFloat(table,p+20),readFloat(table,p+24),readFloat(table,p+28),readFloat(table,p+32)},layer});
        }
        const auto& k=states.at(li);auto col=base;op("push");op("blend",{double(k.integer(0x7c))});
        const bool child=l.parent!=0;
        if(child && li>1) {
            if(!c.nested && parent && parent->bytes[0xb0]) op("translate",{parent->real(0x98),parent->real(0x9c),parent->real(0xa0)});
            op("flip",{double(c.flip)});
            op("translate",{parent ? parent->real(0xa4) : 0,parent ? parent->real(0xa8) : 0,parent ? parent->real(0xac) : 0});
            op("rotate",{(parent ? parent->real(0x5c) : 0)*0.017453292f});
            op("scale",{parent ? parent->real(0x60) : 1,parent ? parent->real(0x64) : 1,parent ? parent->real(0x68) : 1,1});
            if(parent) for(int j=0;j<4;++j) col[j]=parent->real(0x6c+4*j)*col[j];
        }
        if(!c.nested && k.bytes[0xb0]) op("translate",{k.real(0x98),k.real(0x9c),k.real(0xa0)});
        if(!child || li==0) op("flip",{double(c.flip)});
        op(c.matrix ? "transpose" : "translate",{k.real(0xa4),k.real(0xa8),k.real(0xac)});
        op("rotate",{k.real(0x5c)*0.017453292f});op("scale",{k.real(0x60),k.real(0x64),k.real(0x68),1});
        for(int j=0;j<4;++j) col[j]=k.real(0x6c+4*j)*col[j];
        const bool visible=k.integer(0)==1 && col[3]>0,bound=li<c.bound.size() && c.bound[li];
        if(visible) {
            const double color=double(rgba(col));
            if(l.type==1 && bound) op("image",{k.real(0xc)*-0.5f,k.real(0x10)*-0.5f,k.real(0xc),k.real(0x10),k.real(4),k.real(8),double(k.integer(0x14)),color});
            else if(l.type==3 && bound) {
                float f=float(k.half(8));if(k.half(4)==0) f=std::fma(k.real(0xc),k.real(0x90)-k.real(0x94),f);
                op("anm",{double(li),double(k.half(6)),f,double(k.half(0xa)),color});
            } else if(l.type==4 && !c.nested && bound) {
                if(!c.nestedDraw)throw Unsupported("Nested effect drawing is not implemented");
                float frame=float(k.integer(8));if(k.half(4)==0)frame=std::fma(k.real(0xc),k.real(0x90)-k.real(0x94),frame);
                op("nested",{double(li),frame,double(k.half(6)),color});
            }
            else if(l.type==5) op(k.integer(4) ? "rect_fill" : "rect",{double(trunc32(k.real(8)*-0.5f)),double(trunc32(k.real(0xc)*-0.5f)),double(trunc32(k.real(8))),double(trunc32(k.real(0xc))),color});
            else if(l.type==7) {
                if(!k.integer(4)) op("circle",{k.real(8),double(k.integer(0xc)),color});
                else {auto inner=col,outer=col;inner[3]=k.real(0x14)*col[3];outer[3]=k.real(0x10)*col[3];op("circle_fill",{k.real(8),double(rgba(outer)),double(rgba(inner)),double(k.integer(0xc))});}
            }
        }
        op("pop");if(!child) parent=&k;
        if(environment) op("environment_reset");
    }
    op("blend",{1});op("pop");return out;
}
}
