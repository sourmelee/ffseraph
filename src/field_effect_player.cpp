#include "field_effect_player.h"
#include "artwork_overlay.h"
#include "effect_sine_table.h"
#include <algorithm>
#include <cmath>
#include <functional>

namespace seraph {
namespace {
struct Point {double x=0,y=0;};
struct Transform {
    Point origin{320,192},x{1,0},y{0,1};
    float depth=0,depthScale=1;
    Point linear(double a,double b) const {return {x.x*a+y.x*b,x.y*a+y.y*b};}
    Point at(double a,double b) const {const auto p=linear(a,b);return {origin.x+p.x,origin.y+p.y};}
    bool depthVisible() const {return depth>=-1024.f && depth<=0.f;}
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

void drawEffectFillRect(ImagePixels& out,const Transform& m,int x,int y,int w,int h,
                        std::uint32_t color,int blend) {
    const double alpha=double(color&255U)/255.0;
    if(w<=0||h<=0||(blend!=0&&alpha<=0.01))return;
    const double right=double(x)+w,bottom=double(y)+h;
    std::array<Point,4> corners{m.at(x,y),m.at(right,y),m.at(right,bottom),m.at(x,bottom)};
    for(const auto& p:corners)
        if(!std::isfinite(p.x)||!std::isfinite(p.y)||std::abs(p.x)>1000000||std::abs(p.y)>1000000)
            throw Unsupported("Field effect rectangle is outside the supported coordinate range");
    const auto area=edge(corners[0],corners[1],corners[2]);
    if(area==0)return;
    if(area<0)std::swap(corners[1],corners[3]);
    const auto [leftmost,rightmost]=std::minmax_element(corners.begin(),corners.end(),[](Point a,Point b){return a.x<b.x;});
    const auto [topmost,bottommost]=std::minmax_element(corners.begin(),corners.end(),[](Point a,Point b){return a.y<b.y;});
    const int left=std::max(0,int(std::floor(leftmost->x))),rightPixel=std::min(out.width,int(std::ceil(rightmost->x)));
    const int top=std::max(0,int(std::floor(topmost->y))),bottomPixel=std::min(out.height,int(std::ceil(bottommost->y)));
    const auto inside=[&](Point p) {
        for(unsigned i=0;i<corners.size();++i) {
            const auto a=corners[i],b=corners[(i+1)%corners.size()];
            if(!covered(edge(a,b,p),a,b))return false;
        }
        return true;
    };
    for(int row=top;row<bottomPixel;++row) for(int col=left;col<rightPixel;++col) {
        if(!inside({col+.5,row+.5}))continue;
        const auto dst=(std::size_t(row)*out.width+col)*4;
        for(unsigned c=0;c<3;++c) {
            const auto rgb=double((color>>(24-8*c))&255U)/255.0;
            const auto ink=blendChannel(blend,rgb,alpha,double(out.rgba[dst+c])/255.0);
            out.rgba[dst+c]=std::uint8_t(std::lround(std::clamp(ink,0.,1.)*255));
        }
    }
}

template<class Vertex,class Pixel>
void visitFanPixels(Point o,int count,const std::array<int,4>& clip,Vertex vertex,Pixel visit) {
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
            visit(x,y,e0/area);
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

struct FanColor {
    std::array<double,4> outer,delta;
    FanColor(std::uint32_t rim,std::uint32_t centre) {
        for(unsigned c=0;c<4;++c){
            const auto shift=24-8*c;
            outer[c]=double((rim>>shift)&255U)/255.0;
            delta[c]=double((centre>>shift)&255U)/255.0-outer[c];
        }
    }
    void draw(std::uint8_t* pixel,double weight,int blend) const {
        const double alpha=outer[3]+delta[3]*weight;
        if(blend!=0&&alpha<=0.01)return;
        for(unsigned c=0;c<3;++c){
            const double color=outer[c]+delta[c]*weight;
            const double ink=blendChannel(blend,color,alpha,double(pixel[c])/255.0);
            // The input is nonnegative. Round halves up using the fractional
            // part so this is exact even just below a half-integer.
            const double level=std::clamp(ink,0.,1.)*255;
            const auto whole=unsigned(level);
            pixel[c]=std::uint8_t(whole+(level-whole>=0.5));
        }
    }
};

template<class Vertex>
void drawColorFan(ImagePixels& out,Point o,int count,std::uint32_t rim,std::uint32_t centre,int blend,
                  const std::array<int,4>& clip,Vertex vertex) {
    const FanColor color(rim,centre);
    visitFanPixels(o,count,clip,vertex,[&](int x,int y,double weight){
        color.draw(out.rgba.data()+(std::size_t(y)*out.width+x)*4,weight,blend);
    });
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
    std::uint32_t centre,std::uint32_t rim,int blend) {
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
            vertex={std::fmaf(x,381.1809f,320.0f),std::fmaf(y,381.1809f,192.0f)};
            angle+=0.3926991f;
        }
        return rim;
    }();
    return vertices;
}
void drawFieldVignette(ImagePixels& out,int originX,int originY,std::uint32_t centre,std::uint32_t rim) {
    if(std::max(centre&255U,rim&255U)<=2)return;
    // The screen filter always uses the same canonical fan and pixel centers.
    // Keep exact interpolation weights. Translation by an integer view origin
    // preserves the same covered pixels in windowed and expanded scenes.
    static const auto weights=[] {
        std::vector<double> result(640*384,-1);
        const auto& vertices=fieldVignetteRim();
        visitFanPixels({320,192},int(vertices.size()),{0,0,640,384},[&](int i){
            return Point{vertices[i][0],vertices[i][1]};
        },[&](int x,int y,double weight){result[y*640+x]=weight;});
        return result;
    }();
    const int left=std::max(0,-originX),top=std::max(0,-originY);
    const int right=std::min(out.width,640-originX),bottom=std::min(out.height,384-originY);
    if(left>=right||top>=bottom)return;
    const FanColor color(rim,centre);
    // Black vignettes only attenuate existing RGB. One shared multiplier
    // replaces three double-precision blends on small CPUs. Keep the original
    // double path near rounding ties (the fixed product errs by <256 units).
    if(((centre|rim)>>8)==0){
        constexpr unsigned unit=1U<<23,half=unit/2;
        for(int y=top;y<bottom;++y){
            const auto* weight=weights.data()+(y+originY)*640+left+originX;
            auto* p=out.rgba.data()+(std::size_t(y)*out.width+left)*4;
            for(int x=left;x<right;++x,++weight,p+=4){
                if(*weight<0)continue;
                const double alpha=color.outer[3]+color.delta[3]* *weight;
                if(alpha<=0.01)continue;
                const unsigned mul=unsigned(std::max(0.,1-alpha)*unit);
                const unsigned r=p[0]*mul,g=p[1]*mul,b=p[2]*mul;
                const auto nearHalf=[](unsigned product){return ((product+half+256)&(unit-1))<=512;};
                if(nearHalf(r)||nearHalf(g)||nearHalf(b))color.draw(p,*weight,1);
                else{
                    p[0]=std::uint8_t((r+half)/unit);
                    p[1]=std::uint8_t((g+half)/unit);
                    p[2]=std::uint8_t((b+half)/unit);
                }
            }
        }
        return;
    }
    for(int y=top;y<bottom;++y){
        const auto* weight=weights.data()+(y+originY)*640+left+originX;
        auto* pixel=out.rgba.data()+(std::size_t(y)*out.width+left)*4;
        for(int x=left;x<right;++x,++weight,pixel+=4)
            if(*weight>=0)color.draw(pixel,*weight,1);
    }
}
namespace {
bool filledRectangleLayer(const EffectData& effect,const EffectLayer& layer) {
    if(layer.type!=5||layer.bank>=0||layer.entry>=0||layer.tracks.empty())return false;
    const auto& keys=layer.tracks.front().keys;
    return !keys.empty()&&std::all_of(keys.begin(),keys.end(),[&](const EffectKey& key){
        return key.value>=0&&effect.sections[10].le32(std::size_t(key.value)*20+4)!=0;
    });
}
bool screenEffectWithoutSprites(const EffectData& effect) {
    // FieldClass::MoveEffect passes a null event controller to EfcCtrlWorkExec.
    // Event-only effects still own a clock and endpoints. Draw emits no layers.
    const bool eventOnly=!effect.layers.empty()&&std::all_of(effect.layers.begin(),effect.layers.end(),
        [](const auto& layer){return layer.category==1;});
    return eventOnly||fieldScreenRectEffect(effect);
}
bool coordinateAnimation(const PreparedFieldEffect& effect,unsigned flags,
    const std::vector<std::shared_ptr<PreparedFieldEffect>>& definitions,unsigned depth=0) {
    // Modes 1 and 2 bind map tiles and absolute screen points respectively.
    // AddEffect discards these bits if neither endpoint is enabled.
    if(!(flags&12U)||depth>64)return false;
    const auto endpoints=flags&0x3300U;
    const bool screen=endpoints==0x3000U;
    if(!screen&&endpoints!=0x0300U&&endpoints!=0x1200U&&endpoints!=0x2100U)return false;
    bool animation=false;
    for(std::size_t i=0;i<effect.data.layers.size();++i) {
        const auto& layer=effect.data.layers[i];
        if(layer.category!=0)continue;
        if(layer.type==3&&effect.bindings[i].animation)animation=true;
        else if(layer.type==4&&layer.bank>=0&&layer.entry>=0) {
            // EffectPlay binds the child with the parent's endpoints. The
            // field presenter already uses the parent's affine transform in Draw.
            const auto child=std::find_if(definitions.begin(),definitions.end(),[&](const auto& asset){
                return asset->command.bank==layer.bank&&asset->command.entry==layer.entry;
            });
            if(child==definitions.end()||!coordinateAnimation(**child,flags,definitions,depth+1))return false;
            animation=true;
        }
        else if(screen&&layer.bank<0&&layer.entry<0&&layer.type==5)continue;
        else if(layer.bank>=0||layer.entry>=0||layer.type!=0)return false;
    }
    return animation;
}

// Prepares an effect and, for its kind-4 layers, the effects they play as nested controllers
// (EffectPlay's recursion), so the runtime's definition lookup finds them.
std::shared_ptr<PreparedFieldEffect> preparedFieldAsset(std::vector<std::shared_ptr<PreparedFieldEffect>>& p,
    const std::filesystem::path& root,int language,const FieldEffectCommand& command,unsigned depth) {
    if(depth>64) throw Unsupported("Nested effect depth exceeds safety bound");
    const int entry=localizedFieldEffect(command.bank,command.entry,language);
    for(const auto& asset:p) if(asset->command.bank==command.bank && asset->resolvedEntry==entry) return asset;
    auto asset=std::make_shared<PreparedFieldEffect>(prepareFieldEffect(command,language,
        *Bytes::shared(root/"btlefc_sp.dat"),*Bytes::shared(root/"btlanm_sp.dat"),[&](const EffectImageKey& key){
            if(key.bank==EffectImageKey::characterBank)
                return loadFieldImage(root,key.entry<0x200?"mon":"fldchr",key.entry<0x200?key.entry:key.entry-0x200,0);
            return loadEffectImage(root,key);
        }));
    p.push_back(asset);
    for(const auto& layer:asset->data.layers)
        if(layer.category==0&&layer.type==4&&layer.bank>=0&&layer.entry>=0) {
            FieldEffectCommand nested;nested.bank=layer.bank;nested.entry=layer.entry;preparedFieldAsset(p,root,language,nested,depth+1);
        }
    return asset;
}
}

FieldEffectPlayer::FieldEffectPlayer(const std::filesystem::path& root,int language) {
    prepared_=std::make_shared<std::vector<std::shared_ptr<PreparedFieldEffect>>>();
    auto prepare=[p=prepared_,root,language](const FieldEffectCommand& command){
        const auto initial=p->size();
        try{return preparedFieldAsset(*p,root,language,command,0);}
        catch(...){p->resize(initial);throw;}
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
    runtime->validateCommand=[prepare,p,rt=runtime.get()](const FieldEffectCommand& command,bool retainLegacyAnimation) {
        const bool attached=(command.sourceMode==0 || command.targetMode==0) &&
            unsigned(command.sourceMode)<=2 && unsigned(command.targetMode)<=2;
        const bool opening=command.bank==7 && (command.entry==72 || command.entry==8 || fieldTitleCardEffect(command.bank,command.entry) || fieldScreenLogoAnimation(command.bank,command.entry))
            && command.sourceMode==2 && command.targetMode==2;
        const bool coordinateEndpoints=command.sourceMode>=1&&command.sourceMode<=2&&command.targetMode>=1&&command.targetMode<=2;
        if(!attached&&!opening&&!coordinateEndpoints)
            throw Unsupported(fieldEffectBindingBoundary(command));
        const auto asset=prepare(command); // Resolve assets before mutating the pools or acknowledging the script.
        // A real environment-color selection still requires a field renderer.
        if(effectVariantIndex(command.variant,asset->data.variants.size())>=0)
            throw Unsupported(fieldEffectBindingBoundary(command));
        bool coordinate=false;
        if(!attached&&!opening) {
            coordinate=coordinateAnimation(*asset,command.flags,*p)||
                (command.sourceMode==2&&command.targetMode==2&&screenEffectWithoutSprites(asset->data));
        }
        if(!attached&&!opening&&!coordinate)
            throw Unsupported(fieldEffectBindingBoundary(command));
        const auto boundObject=[](const EffectLayer& l){return l.category==0&&(l.type==2||l.type==3)&&l.bank>=0&&l.bank<2&&l.entry>=0;};
        if(rt->retainLegacyBoundObjectBoundary&&std::any_of(asset->data.layers.begin(),asset->data.layers.end(),boundObject))
            throw Unsupported(fieldBoundObjectImageLegacyBoundary);
        const auto nestedLayer=[](const EffectLayer& l){return l.category==0&&l.type==4&&l.bank>=0&&l.entry>=0;};
        if(rt->retainLegacyNestedBoundary&&std::any_of(asset->data.layers.begin(),asset->data.layers.end(),nestedLayer))
            throw Unsupported(fieldNestedEffectLegacyBoundary);
        if(attached) {
            std::function<void(const PreparedFieldEffect&,int,unsigned)> check=[&](const PreparedFieldEffect& owned,int bank,unsigned depth) {
                for(std::size_t i=0;i<owned.data.layers.size();++i) {
                    const auto& layer=owned.data.layers[i];
                    if(layer.category!=0 || layer.type==0 || layer.type==7 || boundObject(layer))continue;
                    if(nestedLayer(layer)) {
                        // Nested controllers draw through the same attached affine paths.
                        FieldEffectCommand nested;nested.bank=layer.bank;nested.entry=layer.entry;
                        if(depth>64)throw Unsupported("Nested effect depth exceeds safety bound");
                        check(*prepare(nested),layer.bank,depth+1);continue;
                    }
                    // Type 3 already draws through the attached affine animation path.
                    // EffectPlay leaves negative animation references unbound. Draw has no controller for them.
                    if(!retainLegacyAnimation&&layer.type==3&&(layer.bank<0||layer.entry<0))continue;
                    if(layer.type==3 && owned.bindings.at(i).animation &&
                        (!retainLegacyAnimation||(bank==4&&owned.resolvedEntry==50)))continue;
                    if(!retainLegacyAnimation&&layer.type==1&&owned.bindings.at(i).image)continue;
                    if(!retainLegacyAnimation&&filledRectangleLayer(owned.data,layer))continue;
                    throw Unsupported(fieldAttachedAnimationLegacyBoundary);
                }
            };
            check(*asset,command.bank,0);
        }
    };
}
void FieldEffectPlayer::releaseSceneResources() {
    std::vector<int> attached;
    std::vector<int> owned;
    const auto retain=[&](auto&& retainChild,int id)->void {
        if(std::find(owned.begin(),owned.end(),id)!=owned.end())throw Unsupported("Field effect controller has multiple owners");
        owned.push_back(id);
        for(int child:runtime->controllers.at(id).nested)if(child>=0)retainChild(retainChild,child);
    };
    std::size_t roots=0;
    for(const auto& record:runtime->records) {
        if(!record.state)continue;
        const int controller=record.controller;
        if(record.sourceCharacter>=0||record.targetCharacter>=0) {
            if(controller<0)throw Unsupported("Attached effect release requires its controller owner");
            attached.push_back(record.index);retain(retain,controller);++roots;
        } else if(std::find(runtime->active.begin(),runtime->active.end(),controller)!=runtime->active.end()) {
            const auto* data=runtime->controllers.at(controller).data.get();
            const auto asset=std::find_if(prepared_->begin(),prepared_->end(),[&](const auto& a){return &a->data==data;});
            if(asset!=prepared_->end()&&(coordinateAnimation(**asset,record.flags,*prepared_)||
                ((record.flags&0x3300U)==0x3000U&&screenEffectWithoutSprites((*asset)->data)))){
                retain(retain,controller);++roots;
            }
        }
    }
    std::sort(owned.begin(),owned.end());auto allocated=runtime->controllerPool.used;std::sort(allocated.begin(),allocated.end());
    if(runtime->active.size()!=roots || allocated!=owned ||
       runtime->objectPool.used.size()!=2*roots+runtime->leakedObjects.size())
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
    // textureReferences records image keys for prepared field effects. The prepared assets own
    // their pixels and animations. Held screen controllers retain the asset through their
    // definition until ReleaseEffectWork. Texture-manager references (FieldResources) stay:
    // effect teardown never returns them in the original.
    prepared_->clear();runtime->textureReferences.clear();
}
int FieldEffectPlayer::playTitle() {
    // TitleSceneInit uses the localized direct-image effect without field actors.
    FieldEffectCommand command{};command.bank=7;command.entry=runtime->language?75:71;
    prepare_(command);
    titleController_=runtime->playControlled(command.bank,command.entry);
    if(titleController_<0)throw Unsupported("Could not allocate the title effect");
    return titleController_;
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
bool FieldEffectPlayer::isScreenCounter(int controller) const {
    // Bank 7 entry 45 supplies the edge backdrop for the field currency counter.
    // Keep placements away from the screen origin in the scene renderer.
    const auto record=std::find_if(runtime->records.begin(),runtime->records.end(),[&](const auto& r){
        return r.state&&r.controller==controller&&r.flags==0x3004U&&r.position==std::array<int,4>{};
    });
    if(record==runtime->records.end())return false;
    const auto& c=runtime->controllers.at(controller);
    return std::any_of(prepared_->begin(),prepared_->end(),[&](const auto& p){
        return p->command.bank==7&&p->resolvedEntry==45 && &p->data==c.data.get();
    });
}
void FieldEffectPlayer::drawEffect(int id,ImagePixels& out,int originX,int originY) const {
    if(out.width<1 || out.height<1 || out.rgba.size()!=std::size_t(out.width)*out.height*4) throw Unsupported("Invalid opening effect canvas");
    auto integral=[](double x) {if(!std::isfinite(x) || x<INT32_MIN || x>INT32_MAX || x!=std::trunc(x)) throw Unsupported("Opening effect needs a noninteger transform");return int(x);};
    const auto& root=runtime->controllers.at(id);
    if(root.externallyDriven&&id!=titleController_) return; // Encounters draw separately.
    const auto preparedOf=[&](const EffectController& c)->const PreparedFieldEffect& {
        const auto found=std::find_if(prepared_->begin(),prepared_->end(),[&](const auto& asset){return &asset->data==c.data.get();});
        if(found==prepared_->end()) throw Unsupported("Effect controller lacks prepared resources");
        return **found;
    };
    const auto& rootPrepared=preparedOf(root);
    const bool logoReveal=fieldScreenLogoReveal(rootPrepared.command.bank,rootPrepared.resolvedEntry);
    const auto record=std::find_if(runtime->records.begin(),runtime->records.end(),[&](const auto& record){
        return record.state&&record.controller==id;
    });
    const bool attached=record!=runtime->records.end()&&(record->sourceCharacter>=0||record->targetCharacter>=0);
    const bool affineAnimation=attached||(record!=runtime->records.end()&&coordinateAnimation(rootPrepared,record->flags,*prepared_))||
        fieldScreenLogoAnimation(rootPrepared.command.bank,rootPrepared.resolvedEntry);
    // MtxEfcCtrl::Draw draws a kind-4 layer's nested controller at the layer's frame inside the
    // layer's transform (battle_effects.cpp render; FFOracle effects.md §3.4).
    std::function<void(int,const std::vector<EffectKeyState>*,bool,int,std::uint32_t,Transform)> render;
    render=[&](int owner,const std::vector<EffectKeyState>* local,bool nestedDraw,int drawFlip,std::uint32_t tint,Transform m) {
    const auto& c=runtime->controllers.at(owner);const auto& keys=local?*local:c.keys;
    const auto& prepared=preparedOf(c);
    EffectDrawControl dc;dc.variant=c.variant;dc.flip=drawFlip;dc.nested=nestedDraw;dc.nestedDraw=true;dc.color=tint;dc.bound.resize(keys.size());
    for(std::size_t i=0;i<dc.bound.size();++i) dc.bound[i]=c.animations[i]>=0 || c.nested[i]>=0 || prepared.bindings.at(i).image.has_value();
    std::vector<Transform> stack;int blend=1;
    // The palette slot colour of an image EffectPlay referenced; nullptr while it is unchanged.
    const auto texturePalette=[&](const EffectImageKey& key)->const PaletteColor* {
        if(!palettes)return nullptr;const int slot=runtime->textureSlot(key);if(slot<0)return nullptr;
        const auto& p=palettes->texture(slot).color;
        const bool neutral=p.blend==0x2100&&p.multiply==std::array<float,4>{1,1,1,1}&&p.add[0]==0&&p.add[1]==0&&p.add[2]==0;
        return neutral?nullptr:&p;
    };
    for(const auto& op:effectDrawOps(*c.data,keys,dc)) {
        const auto& a=op.args;
        if(op.name=="push") stack.push_back(m);
        else if(op.name=="pop") {if(stack.empty()) throw std::runtime_error("Effect matrix stack underflow");m=stack.back();stack.pop_back();}
        else if(op.name=="translate" || op.name=="transpose") {
            // In the flat field view the transpose basis is identity. The Z axis
            // affects orthographic clipping but has no influence on screen X/Y.
            m.origin=m.at(a.at(0),a.at(1));
            m.depth=std::fma(m.depthScale,float(a.at(2)),m.depth);
        }
        else if(op.name=="flip") {const int f=integral(a.at(0));if(f<0 || f>3) throw Unsupported("Field effect quarter-turn transform");m.x=m.linear(f&1?-1.:1.,0);m.y=m.linear(0,f&2?-1.:1.);}
        else if(op.name=="rotate") {const auto sine=std::sin(a.at(0)),cosine=std::cos(a.at(0));const auto x=m.linear(cosine,sine);m.y=m.linear(-sine,cosine);m.x=x;}
        else if(op.name=="scale") {m.x=m.linear(a.at(0),0);m.y=m.linear(0,a.at(1));m.depthScale*=float(a.at(2));}
        else if(op.name=="blend") {blend=integral(a.at(0));if(blend<0 || blend>7) throw Unsupported("Field effect blend mode");}
        // The field disables depth testing before each sorted entry. Its flat
        // projection still clips geometry between the near (0) and far (1024)
        // planes. Nested effects must step into their children before clipping.
        else if((op.name=="image" || op.name=="anm" || op.name=="rect" || op.name=="rect_fill" ||
                 op.name=="circle" || op.name=="circle_fill") && !m.depthVisible()) continue;
        else if(op.name=="circle_fill") {
            const auto first=std::uint32_t(a.at(1)),second=std::uint32_t(a.at(2));
            // The retail graphics call takes the first colour at the centre.
            drawCircleFan(out,m,a.at(0),integral(a.at(3)),second,first,blend,logoReveal);
        }
        else if(op.name=="nested") {
            const int child=c.nested.at(std::size_t(integral(a.at(0))));if(child<0)continue;
            const auto& childData=*runtime->controllers.at(child).data;std::vector<EffectKeyState> childKeys(childData.layers.size());
            EffectView view;view.nested=true;view.width=view.height=0;view.sine=runtime->sine;
            evaluateEffect(childData,childKeys,int(a.at(1)),view);
            render(child,&childKeys,true,integral(a.at(2)),std::uint32_t(a.at(3)),m);
        }
        else if(op.name=="rect" || op.name=="rect_fill") {
            const int left=integral(a.at(0)),top=integral(a.at(1)),w=integral(a.at(2)),h=integral(a.at(3));
            const auto color=std::uint32_t(a.at(4));
            if(op.name=="rect_fill"&&(attached||nestedDraw)) {
                drawEffectFillRect(out,m,left,top,w,h,color,blend);
                continue;
            }
            // Screen tints use the axis-aligned fill path. Native DrawRect uses a line loop.
            const int ox=integral(m.origin.x),oy=integral(m.origin.y),sx=integral(m.x.x),sy=integral(m.y.y);
            if(sx!=1||sy!=1||m.x.y!=0||m.y.x!=0) throw Unsupported("Field effect rectangle transform");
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
            if(op.name=="rect_fill")fill(left,top,w,h);
            else {fill(left,top,w,1);fill(left,top+h-1,w,1);fill(left,top,1,h);fill(left+w-1,top,1,h);}
        }
        else if(op.name=="image") {
            const auto& binding=prepared.bindings.at(std::size_t(op.layer));
            if(!binding.image) throw Unsupported("Effect image layer lacks texture");
            const auto& texture=prepared.images.at(*binding.image);
            const auto& image=artworkPixels(texture.asset);
            const int w=integral(a.at(2)),h=integral(a.at(3)),u=integral(a.at(4)),v=integral(a.at(5)),flip=integral(a.at(6));
            const auto color=std::uint32_t(a.at(7));
            if(attached||id==titleController_) {
                // DrawImageEx positions a direct image at its centred quad in
                // the current layer matrix, just like the animation parts.
                const auto origin=m.at(a.at(0),a.at(1));
                drawAffineEffectSprite(out,image,{m.x.x,m.x.y,m.y.x,m.y.y,origin.x,origin.y},
                    {u,v,w,h},flip,color,0xffffffffU,blend,texturePalette(texture.key));
                continue;
            }
            const int ox=integral(m.origin.x),oy=integral(m.origin.y),sx=integral(m.x.x),sy=integral(m.y.y);
            if(blend!=1||std::abs(sx)!=1||std::abs(sy)!=1||m.x.y!=0||m.y.x!=0) throw Unsupported("Field effect image transform");
            if(texturePalette(texture.key))throw Unsupported("Field effect image with a changed texture palette");
            const int left=integral(a.at(0)),top=integral(a.at(1));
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
            const auto& layer=prepared.data.layers.at(li);
            // A second bank-0 / bank-1 layer gets a child MtxAnmCtrl of the object's empty animation.
            if(!binding.animation&&layer.bank>=0&&layer.bank<2)continue;
            if(!binding.animation) throw Unsupported("Opening layer lacks animation");
            const auto& asset=prepared.animations.at(*binding.animation);const auto& seq=asset.data.sequences.at(std::size_t(integral(a.at(1))));
            const double time=a.at(2);
            if(!std::isfinite(time)||time<0||time>INT32_MAX)throw Unsupported("Field animation time outside the original frame range");
            const int tick=affineAnimation?int(time):integral(time);
            const auto& key=seq.keys.at(animationKeyAt(seq,tick));const int flip=integral(a.at(3));
            if(affineAnimation) {
                const auto [a00,a10,a01,a11]=effectGraphicsFlip(flip);
                const Point x=m.linear(a00,a10),y=m.linear(a01,a11);
                for(const auto& part:key.parts) {
                    if(part.sprite<0||std::size_t(part.sprite)>=asset.data.frames.size())continue;
                    const double angle=double(part.rotation)*0.017453292;
                    const double cosine=std::cos(angle),sine=std::sin(angle);
                    const Point origin{m.origin.x+x.x*part.x+y.x*part.y,m.origin.y+x.y*part.x+y.y*part.y};
                    const auto& frame=asset.data.frames[part.sprite];
                    const auto index=asset.images.at(frame.texture);if(!index)continue;
                    const auto& texture=prepared.images.at(*index);const auto& image=artworkPixels(texture.asset);
                    drawAffineEffectSprite(out,image,{x.x*cosine+y.x*sine,x.y*cosine+y.y*sine,
                        -x.x*sine+y.x*cosine,-x.y*sine+y.y*cosine,origin.x,origin.y},
                        {int(frame.x),int(frame.y),int(frame.width),int(frame.height)},part.flip,std::uint32_t(a.at(4)),part.color,blend,
                        texturePalette(texture.key));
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
                const auto& f=asset.data.frames[part.sprite];
                const auto index=asset.images.at(f.texture);if(!index)continue;
                const auto& texture=prepared.images.at(*index);
                if(texturePalette(texture.key))throw Unsupported("Field effect animation with a changed texture palette");
                const auto& image=artworkPixels(texture.asset);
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
    };
    Transform origin;origin.origin.x-=originX;origin.origin.y-=originY;
    render(id,nullptr,false,0,0xffffffffU,origin);
}
}
