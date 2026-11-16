#include "field_effect_player.h"
#include "effect_sine_table.h"
#include <algorithm>
#include <cmath>

namespace seraph {
namespace {
struct Point {double x=0,y=0;};
struct Transform {
    Point origin{320,192},x{1,0},y{0,1};
    Point linear(double a,double b) const {return {x.x*a+y.x*b,x.y*a+y.y*b};}
    Point at(double a,double b) const {const auto p=linear(a,b);return {origin.x+p.x,origin.y+p.y};}
};

float effectSine(int index) {
    const auto angle=(index%2880+2880)%2880;
    const auto half=angle%1440;
    return (angle<1440?1.f:-1.f)*originalEffectSineTable[std::min(half,1440-half)];
}

std::array<float,2> circleDirection(float angle) {
    const float sine=angle*57.29578f;
    const float negativeCosineAngle=angle*-57.29578f;
    const float cosine=negativeCosineAngle+90.0f;
    return {effectSine(int(cosine*8)),effectSine(int(sine*8))};
}

// MtxGraphics blend modes (libjniproxy_c.c:43490): glBlendFunc(src,dst) per mode, mode 0 disables
// blending. Channels are 0..1; `alpha` is the source alpha. glAlphaFunc(GL_GREATER,0.01) applies
// whenever blending is on.
double blendChannel(int mode,double src,double alpha,double dst) {
    switch(mode) {
    case 1:case 3:return src*alpha+dst*(1-alpha);  // SRC_ALPHA, ONE_MINUS_SRC_ALPHA
    case 2:return src*alpha+dst;                  // SRC_ALPHA, ONE
    case 4:return dst*src;                        // ZERO, SRC_COLOR
    case 5:return src*(1-dst);                    // ONE_MINUS_DST_COLOR, ZERO
    case 6:return src*(1-dst)+dst;                // ONE_MINUS_DST_COLOR, ONE
    case 7:return src*(1-dst)+dst*(1-src);        // ONE_MINUS_DST_COLOR, ONE_MINUS_SRC_COLOR
    }
    return src;
}
double edge(Point a,Point b,Point p) {return (b.x-a.x)*(p.y-a.y)-(b.y-a.y)*(p.x-a.x);}
bool covered(double e,Point a,Point b) {return e>0 || (e==0&&(b.y<a.y||(b.y==a.y&&b.x>a.x)));}

template<class Vertex>
void drawColorFan(ImagePixels& out,Point o,int count,std::uint32_t rim,std::uint32_t centre,int blend,
                  const std::array<int,4>& clip,Vertex vertex) {
    const auto channel=[](std::uint32_t rgba,unsigned shift){return double((rgba>>shift)&255U)/255.0;};
    const auto render=[&](Point a,Point b) {
        for(auto p:{a,b,o}) if(!std::isfinite(p.x)||!std::isfinite(p.y)||std::abs(p.x)>1000000||std::abs(p.y)>1000000)
            throw Unsupported("Field effect circle is outside the supported coordinate range");
        auto area=edge(o,a,b);
        if(area==0) return;
        if(area<0) {std::swap(a,b);area=-area;}
        const int left=std::max(clip[0],int(std::floor(std::min({a.x,b.x,o.x}))));
        const int top=std::max(clip[1],int(std::floor(std::min({a.y,b.y,o.y}))));
        const int right=std::min(clip[2],int(std::ceil(std::max({a.x,b.x,o.x}))));
        const int bottom=std::min(clip[3],int(std::ceil(std::max({a.y,b.y,o.y}))));
        for(int y=top;y<bottom;++y) for(int x=left;x<right;++x) {
            const Point pixel{x+0.5,y+0.5};
            const double e0=edge(a,b,pixel),e1=edge(b,o,pixel),e2=edge(o,a,pixel);
            if(!covered(e0,a,b)||!covered(e1,b,o)||!covered(e2,o,a)) continue;
            const auto color=[&](unsigned shift){const auto outer=channel(rim,shift);return outer+(channel(centre,shift)-outer)*(e0/area);};
            const double alpha=color(0);
            if(blend!=0 && alpha<=0.01) continue;
            const auto offset=(std::size_t(y)*out.width+x)*4;
            for(unsigned c=0;c<3;++c) {
                const double ink=blendChannel(blend,color(24-8*c),alpha,double(out.rgba[offset+c])/255.0);
                out.rgba[offset+c]=std::uint8_t(std::lround(std::clamp(ink,0.,1.)*255));
            }
        }
    };
    const Point first=vertex(0);
    Point previous=first;
    for(int i=1;i<count;++i) {
        const auto next=vertex(i);
        render(previous,next);
        previous=next;
    }
    render(previous,first);
}
void drawCircleFan(ImagePixels& out,const Transform& m,double radius,int count,std::uint32_t rim,std::uint32_t centre,int blend,
                   bool originalAngles=false) {
    if(count<3 || count>64 || !std::isfinite(radius) || radius<0) throw Unsupported("Invalid field effect circle geometry");
    float angle=0;
    drawColorFan(out,m.origin,count,rim,centre,blend,{0,0,out.width,out.height},[&](int i){
        if(originalAngles) {
            const auto [x,y]=circleDirection(angle);
            angle+=0.3926991f; // FillCircle takes a fixed step even for a 32-point fan.
            return m.at(float(radius)*x,float(radius)*y);
        }
        return i==0?m.at(radius,0):m.at(radius*effectSine((i+4)*180),radius*effectSine(i*180));
    });
}
}

void drawEffectCircleFan(ImagePixels& out,const std::array<double,6>& transform,double radius,int vertices,
    std::uint32_t rim,std::uint32_t centre,int blend) {
    const auto [a,b,c,d,x,y]=transform;
    Transform m;m.x={a,b};m.y={c,d};m.origin={x,y};
    drawCircleFan(out,m,radius,vertices,rim,centre,blend);
}

const std::array<std::array<float,2>,16>& fieldVignetteRim() {
    static const auto vertices=[] {
        std::array<std::array<float,2>,16> rim{};
        float angle=0;
        for(auto& vertex:rim) {
            const auto [x,y]=circleDirection(angle);
            vertex={std::fma(x,381.1809f,320.0f),std::fma(y,381.1809f,192.0f)};
            angle+=0.3926991f;
        }
        return rim;
    }();
    return vertices;
}
void drawFieldVignette(ImagePixels& out,int originX,int originY,std::uint32_t centre,std::uint32_t rim) {
    const auto& vertices=fieldVignetteRim();
    const std::array<int,4> clip{std::max(0,-originX),std::max(0,-originY),std::min(out.width,640-originX),std::min(out.height,384-originY)};
    drawColorFan(out,{320.0-originX,192.0-originY},int(vertices.size()),rim,centre,1,clip,[&](int i){
        return Point{double(vertices[i][0])-originX,double(vertices[i][1])-originY};
    });
}

FieldEffectPlayer::FieldEffectPlayer(const std::filesystem::path& root,int language) {
    prepared_=std::make_shared<std::vector<std::shared_ptr<PreparedFieldEffect>>>();
    auto prepare=[p=prepared_,root,language](const FieldEffectCommand& command) {
        const int entry=localizedFieldEffect(command.bank,command.entry,language);
        for(const auto& asset:*p) if(asset->command.bank==command.bank && asset->resolvedEntry==entry) return asset;
        auto asset=std::make_shared<PreparedFieldEffect>(prepareFieldEffect(command,language,
            Bytes::load(root/"btlefc_sp.dat"),Bytes::load(root/"btlanm_sp.dat"),[&](const EffectImageKey& key){return loadEffectImage(root,key);}));
        p->push_back(asset);
        return asset;
    };
    prepare_=prepare;FieldEffectCommand c;c.bank=7;c.entry=72;prepare(c);
    // Shared ownership keeps callbacks valid even if a scene outlives this wrapper.
    auto p=prepared_;
    runtime=std::make_shared<FieldEffects>([p](int bank,int entry)->std::shared_ptr<const EffectData> {
        for(const auto& asset:*p) if(bank==asset->command.bank && entry==asset->resolvedEntry)
            return std::shared_ptr<const EffectData>(asset,&asset->data);
        throw Unsupported("Opening effect player has no binding for requested effect");
    },[p](int bank,int entry) {
        for(const auto& asset:*p) for(const auto& a:asset->animations) if(a.bank==bank && a.entry==entry) return a.data.imageReferences;
        throw Unsupported("Effect animation has no owned resource binding");
    });
    runtime->language=language;
    runtime->sine=&originalEffectSineTable;
    runtime->validateCommand=[prepare](const FieldEffectCommand& command,bool retainLegacyAnimation) {
        const bool attached=(command.sourceMode==0 || command.targetMode==0) &&
            unsigned(command.sourceMode)<=2 && unsigned(command.targetMode)<=2;
        const bool opening=command.bank==7 && (command.entry==72 || command.entry==8 || fieldTitleCardEffect(command.bank,command.entry) || fieldScreenLogoAnimation(command.bank,command.entry))
            && command.sourceMode==2 && command.targetMode==2;
        bool screenRect=false;
        if(!attached&&!opening&&command.variant==0&&command.sourceMode==2&&command.targetMode==2) {
            // Any other effect keeps its binding stop text, so a failed preparation is not a new stop.
            try {screenRect=fieldScreenRectEffect(prepare(command)->data);} catch(const std::exception&) {}
        }
        if(command.variant!=0 || (!attached&&!opening&&!screenRect))
            throw Unsupported(fieldEffectBindingBoundary(command));
        const auto asset=prepare(command); // Resolve assets before mutating the pools or acknowledging the script.
        if(attached) {
            for(std::size_t i=0;i<asset->data.layers.size();++i) {
                const auto& layer=asset->data.layers[i];
                if(layer.category!=0 || layer.type==0 || layer.type==7)continue;
                // Type 3 already draws through the attached affine animation path.
                if(layer.type==3 && asset->bindings.at(i).animation &&
                    (!retainLegacyAnimation||(command.bank==4&&asset->resolvedEntry==50)))continue;
                throw Unsupported(fieldAttachedAnimationLegacyBoundary);
            }
        }
    };
}
void FieldEffectPlayer::releaseSceneResources() {
    std::vector<int> attached;
    for(const auto& record:runtime->records)
        if(record.state&&(record.sourceCharacter>=0||record.targetCharacter>=0)) attached.push_back(record.index);
    if(runtime->active.size()!=attached.size() || runtime->controllerPool.used.size()!=attached.size() ||
       runtime->objectPool.used.size()!=2*attached.size())
        throw Unsupported("Field effect resource release requires completed controller/object owners");
    for(int index:attached) {
        const int controller=runtime->records[index].controller;
        if(controller<0 || std::find(runtime->active.begin(),runtime->active.end(),controller)==runtime->active.end())
            throw Unsupported("Attached effect release requires its controller owner");
    }
    for(int index:attached) {
        const int controller=runtime->records[index].controller;
        runtime->remove(index);
        runtime->releaseControlled(controller);
    }
    // textureReferences records image keys for prepared field effects; it is
    // not the shared battle texture manager's reference-counted slot table.
    // The prepared assets own these actual pixels/animations. No live binding
    // may borrow them when the scene releases this cache.
    prepared_->clear();runtime->textureReferences.clear();
}
int FieldEffectPlayer::playEncounter(int bank,int entry) {
    if(bank!=6 || (entry!=44 && entry!=45)) throw Unsupported("Encounter effect outside original effect table");
    FieldEffectCommand c;c.bank=bank;c.entry=entry;prepare_(c);
    return runtime->playControlled(bank,entry);
}
void FieldEffectPlayer::draw(ImagePixels& out,int originX,int originY) const {
    auto list=runtime->active;
    std::stable_sort(list.begin(),list.end(),[&](int a,int b){return runtime->controllers[a].drawOrder<runtime->controllers[b].drawOrder;});
    for(int id:list) drawEffect(id,out,originX,originY);
}
void FieldEffectPlayer::drawEffect(int id,ImagePixels& out,int originX,int originY) const {
    if(out.width<1 || out.height<1 || out.rgba.size()!=std::size_t(out.width)*out.height*4) throw Unsupported("Invalid opening effect canvas");
    auto integral=[](double x) {if(!std::isfinite(x) || x<INT32_MIN || x>INT32_MAX || x!=std::trunc(x)) throw Unsupported("Opening effect needs a noninteger transform");return int(x);};
    const auto& c=runtime->controllers.at(id);
    if(c.externallyDriven) return; // Encounter drawing is a separate presentation seam.
    EffectDrawControl dc;dc.variant=c.variant;dc.bound.resize(c.keys.size());
    const auto found=std::find_if(prepared_->begin(),prepared_->end(),[&](const auto& asset){return &asset->data==c.data.get();});
    if(found==prepared_->end()) throw Unsupported("Effect controller lacks prepared resources");
    const auto& prepared=**found;
    const bool logoReveal=fieldScreenLogoReveal(prepared.command.bank,prepared.resolvedEntry);
    const bool attached=std::any_of(runtime->records.begin(),runtime->records.end(),[&](const auto& record){
        return record.state&&record.controller==id&&(record.sourceCharacter>=0||record.targetCharacter>=0);
    });
    const bool affineAnimation=attached||fieldScreenLogoAnimation(prepared.command.bank,prepared.resolvedEntry);
    for(std::size_t i=0;i<dc.bound.size();++i) dc.bound[i]=c.animations[i]>=0 || prepared.bindings.at(i).image.has_value();
    std::vector<Transform> stack;Transform m;m.origin.x-=originX;m.origin.y-=originY;int blend=1;
    for(const auto& op:effectDrawOps(*c.data,c.keys,dc)) {
        const auto& a=op.args;
        if(op.name=="push") stack.push_back(m);
        else if(op.name=="pop") {if(stack.empty()) throw std::runtime_error("Effect matrix stack underflow");m=stack.back();stack.pop_back();}
        else if(op.name=="translate" || op.name=="transpose") {m.origin=m.at(a.at(0),a.at(1));if(a.at(2)!=0) throw Unsupported("Field effect depth transform");}
        else if(op.name=="flip") {const int f=integral(a.at(0));if(f<0 || f>3) throw Unsupported("Field effect quarter-turn transform");m.x=m.linear(f&1?-1.:1.,0);m.y=m.linear(0,f&2?-1.:1.);}
        else if(op.name=="rotate") {const auto sine=std::sin(a.at(0)),cosine=std::cos(a.at(0));const auto x=m.linear(cosine,sine);m.y=m.linear(-sine,cosine);m.x=x;}
        else if(op.name=="scale") {m.x=m.linear(a.at(0),0);m.y=m.linear(0,a.at(1));}
        else if(op.name=="blend") {blend=integral(a.at(0));if(blend<0 || blend>7) throw Unsupported("Field effect blend mode");}
        else if(op.name=="circle_fill") {
            const auto first=std::uint32_t(a.at(1)),second=std::uint32_t(a.at(2));
            // The retail graphics call takes the first colour at the centre.
            drawCircleFan(out,m,a.at(0),integral(a.at(3)),logoReveal?second:first,logoReveal?first:second,blend,logoReveal);
        }
        else if(op.name=="rect" || op.name=="rect_fill") {
            // Type-5 layer: a solid quad in the vertex colour (screen tints such as Map 1000's 6/37..39).
            const int ox=integral(m.origin.x),oy=integral(m.origin.y),sx=integral(m.x.x),sy=integral(m.y.y);
            if(sx!=1||sy!=1||m.x.y!=0||m.y.x!=0) throw Unsupported("Field effect rectangle transform");
            const int left=integral(a.at(0)),top=integral(a.at(1)),w=integral(a.at(2)),h=integral(a.at(3));
            const auto color=std::uint32_t(a.at(4));
            const double alpha=double(color&255U)/255.0;
            if(w<=0||h<=0||(blend!=0&&alpha<=0.01)) continue;
            const auto fill=[&](int x0,int y0,int width,int height) {
                for(int y=std::max(0,oy+y0);y<std::min(out.height,oy+y0+height);++y)
                    for(int x=std::max(0,ox+x0);x<std::min(out.width,ox+x0+width);++x) {
                        const auto dst=(std::size_t(y)*out.width+x)*4;
                        for(unsigned c=0;c<3;++c) {
                            const double ink=blendChannel(blend,double((color>>(24-8*c))&255U)/255.0,alpha,double(out.rgba[dst+c])/255.0);
                            out.rgba[dst+c]=std::uint8_t(std::lround(std::clamp(ink,0.,1.)*255));
                        }
                    }
            };
            if(op.name=="rect_fill") fill(left,top,w,h);
            else {fill(left,top,w,1);fill(left,top+h-1,w,1);fill(left,top,1,h);fill(left+w-1,top,1,h);}
        }
        else if(op.name=="image") {
            const int ox=integral(m.origin.x),oy=integral(m.origin.y),sx=integral(m.x.x),sy=integral(m.y.y);
            if(blend!=1||std::abs(sx)!=1||std::abs(sy)!=1||m.x.y!=0||m.y.x!=0) throw Unsupported("Field effect image transform");
            const auto& binding=prepared.bindings.at(std::size_t(op.layer));
            if(!binding.image) throw Unsupported("Effect image layer lacks texture");
            const auto& image=prepared.images.at(*binding.image).asset.pixels;
            const int left=integral(a.at(0)),top=integral(a.at(1)),w=integral(a.at(2)),h=integral(a.at(3)),u=integral(a.at(4)),v=integral(a.at(5)),flip=integral(a.at(6));
            const auto color=std::uint32_t(a.at(7));
            if((color>>8)!=0xffffffU || flip<0 || flip>3) throw Unsupported("Effect image tint/orientation");
            if(w<0 || h<0 || u<0 || v<0 || u>image.width || w>image.width-u || v>image.height || h>image.height-v) throw Unsupported("Effect image crop exceeds texture");
            for(int y=0;y<h;++y) for(int x=0;x<w;++x) {
                const int px=ox+sx*(left+x)+(sx<0 ? -1 : 0),py=oy+sy*(top+y)+(sy<0 ? -1 : 0);
                if(px<0 || py<0 || px>=out.width || py>=out.height) continue;
                const auto src=(std::size_t(v+((flip&2) ? h-1-y : y))*image.width+u+((flip&1) ? w-1-x : x))*4;
                const unsigned alpha=image.rgba.at(src+3)*(color&255U);if(alpha*100<=65025) continue;
                const auto dst=(std::size_t(py)*out.width+px)*4;
                for(int channel=0;channel<3;++channel) out.rgba[dst+channel]=std::uint8_t((image.rgba[src+channel]*alpha+out.rgba[dst+channel]*(65025-alpha)+32512)/65025);
            }
        }
        else if(op.name=="anm") {
            const auto li=std::size_t(integral(a.at(0)));const auto& binding=prepared.bindings.at(li);
            if(!binding.animation) throw Unsupported("Opening layer lacks animation");
            const auto& asset=prepared.animations.at(*binding.animation);const auto& seq=asset.data.sequences.at(std::size_t(integral(a.at(1))));
            const double time=a.at(2);
            if(!std::isfinite(time)||time<0||time>INT32_MAX)throw Unsupported("Field animation time outside the original frame range");
            const int tick=affineAnimation?int(time):integral(time);
            const auto& key=seq.keys.at(animationKeyAt(seq,tick));const int flip=integral(a.at(3));
            if(affineAnimation) {
                if(flip<0||flip>3)throw Unsupported("Field effect animation flip");
                const Point x=m.linear(flip&1?-1.:1.,0),y=m.linear(0,flip&2?-1.:1.);
                for(const auto& part:key.parts) {
                    if(part.sprite<0||std::size_t(part.sprite)>=asset.data.frames.size())continue;
                    const double angle=double(part.rotation)*0.017453292;
                    const double cosine=std::cos(angle),sine=std::sin(angle);
                    const Point origin{m.origin.x+x.x*part.x+y.x*part.y,m.origin.y+x.y*part.x+y.y*part.y};
                    const auto& frame=asset.data.frames[part.sprite];
                    const auto& image=prepared.images.at(asset.images.at(frame.texture)).asset.pixels;
                    drawAffineEffectSprite(out,image,{x.x*cosine+y.x*sine,x.y*cosine+y.y*sine,
                        -x.x*sine+y.x*cosine,-x.y*sine+y.y*cosine,origin.x,origin.y},
                        {int(frame.x),int(frame.y),int(frame.width),int(frame.height)},part.flip,std::uint32_t(a.at(4)),part.color,blend);
                }
                continue;
            }
            if(flip<0 || flip>3 || std::uint32_t(a.at(4))!=0xffffffffU) throw Unsupported("Opening animation flip/color");
            const int ox=integral(m.origin.x),oy=integral(m.origin.y);
            const int sx=integral(m.x.x)*((flip&1) ? -1 : 1),sy=integral(m.y.y)*((flip&2) ? -1 : 1);
            if(blend!=1||std::abs(sx)!=1||std::abs(sy)!=1||m.x.y!=0||m.y.x!=0) throw Unsupported("Field effect animation transform");
            for(const auto& part:key.parts) {
                if(part.sprite<0 || std::size_t(part.sprite)>=asset.data.frames.size()) continue;
                if(part.rotation!=0 || part.color!=0xffffffffU || part.flip<0 || part.flip>3) throw Unsupported("Opening sprite rotation/color/orientation");
                const auto& f=asset.data.frames[part.sprite];const auto& image=prepared.images.at(asset.images.at(f.texture)).asset.pixels;
                if(f.x>unsigned(image.width) || f.width>unsigned(image.width)-f.x || f.y>unsigned(image.height) || f.height>unsigned(image.height)-f.y) throw Unsupported("Opening sprite exceeds texture");
                for(unsigned y=0;y<f.height;++y) for(unsigned x=0;x<f.width;++x) {
                    const int px=ox+sx*(part.x+int(x))+(sx<0 ? -1 : 0),py=oy+sy*(part.y+int(y))+(sy<0 ? -1 : 0);
                    if(px<0 || py<0 || px>=out.width || py>=out.height) continue;
                    const auto src=(std::size_t(f.y+((part.flip&2) ? f.height-1-y : y))*image.width+f.x+((part.flip&1) ? f.width-1-x : x))*4;
                    const auto dst=(std::size_t(py)*out.width+px)*4;const unsigned alpha=image.rgba.at(src+3);if(alpha<=2) continue;
                    for(int channel=0;channel<3;++channel) out.rgba[dst+channel]=std::uint8_t((image.rgba[src+channel]*alpha+out.rgba[dst+channel]*(255-alpha)+127)/255);
                }
            }
        } else throw Unsupported("Opening effect draw primitive is not implemented");
    }
}
}
