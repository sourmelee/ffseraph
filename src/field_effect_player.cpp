#include "field_effect_player.h"
#include "effect_sine_table.h"
#include <algorithm>
#include <cmath>

namespace seraph {
FieldEffectPlayer::FieldEffectPlayer(const std::filesystem::path& root,int language) {
    prepared_=std::make_shared<std::vector<std::shared_ptr<PreparedFieldEffect>>>();
    auto prepare=[p=prepared_,root,language](const FieldEffectCommand& command) {
        const int entry=localizedFieldEffect(command.bank,command.entry,language);
        for(const auto& asset:*p) if(asset->command.bank==command.bank && asset->resolvedEntry==entry) return;
        p->push_back(std::make_shared<PreparedFieldEffect>(prepareFieldEffect(command,language,
            Bytes::load(root/"btlefc_sp.dat"),Bytes::load(root/"btlanm_sp.dat"),[&](const EffectImageKey& key){return loadEffectImage(root,key);})));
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
    runtime->validateCommand=[prepare](const FieldEffectCommand& command) {
        if(command.bank!=7 || (command.entry!=72 && command.entry!=8) || command.variant!=0 || command.sourceMode!=2 || command.targetMode!=2)
            throw Unsupported("Opening effect binding unavailable for "+std::to_string(command.bank)+"/"+std::to_string(command.entry)+" variant "+std::to_string(command.variant));
        prepare(command); // Resolve assets before mutating live pools or acknowledging the script.
    };
}
void FieldEffectPlayer::releaseSceneResources() {
    if(!runtime->active.empty() || !runtime->controllerPool.used.empty() || !runtime->objectPool.used.empty())
        throw Unsupported("Field effect resource release requires completed controller/object owners");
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
    if(out.width<1 || out.height<1 || out.rgba.size()!=std::size_t(out.width)*out.height*4) throw Unsupported("Invalid opening effect canvas");
    // Execute the native draw stream. This renderer deliberately supports only
    // the integer transforms and unit scales used by the opening logo.
    struct Transform {int x=320,y=192,sx=1,sy=1;};
    auto integral=[](double x) {if(!std::isfinite(x) || x<INT32_MIN || x>INT32_MAX || x!=std::trunc(x)) throw Unsupported("Opening effect needs a noninteger transform");return int(x);};
    auto list=runtime->active;
    std::stable_sort(list.begin(),list.end(),[&](int a,int b){return runtime->controllers[a].drawOrder<runtime->controllers[b].drawOrder;});
    for(int id:list) {
        const auto& c=runtime->controllers[id];
        if(c.externallyDriven) continue; // Encounter drawing is a separate presentation seam.
        EffectDrawControl dc;dc.variant=c.variant;dc.bound.resize(c.keys.size());
        const auto found=std::find_if(prepared_->begin(),prepared_->end(),[&](const auto& asset){return &asset->data==c.data.get();});
        if(found==prepared_->end()) throw Unsupported("Effect controller lacks prepared resources");
        const auto& prepared=**found;
        for(std::size_t i=0;i<dc.bound.size();++i) dc.bound[i]=c.animations[i]>=0 || prepared.bindings.at(i).image.has_value();
        std::vector<Transform> stack;Transform m;m.x-=originX;m.y-=originY;int blend=1;
        for(const auto& op:effectDrawOps(*c.data,c.keys,dc)) {
            const auto& a=op.args;
            if(op.name=="push") stack.push_back(m);
            else if(op.name=="pop") {if(stack.empty()) throw std::runtime_error("Effect matrix stack underflow");m=stack.back();stack.pop_back();}
            else if(op.name=="translate" || op.name=="transpose") {m.x+=m.sx*integral(a.at(0));m.y+=m.sy*integral(a.at(1));if(a.at(2)!=0) throw Unsupported("Opening effect depth transform");}
            else if(op.name=="flip") {const int f=integral(a.at(0));if(f<0 || f>3) throw Unsupported("Opening effect quarter-turn transform");if(f&1) m.sx=-m.sx;if(f&2) m.sy=-m.sy;}
            else if(op.name=="rotate") {if(a.at(0)!=0) throw Unsupported("Opening effect rotation");}
            else if(op.name=="scale") {for(double x:a) if(x!=1) throw Unsupported("Opening effect scale");}
            else if(op.name=="blend") {blend=integral(a.at(0));if(blend!=1) throw Unsupported("Opening effect blend mode");}
            else if(op.name=="image") {
                const auto& binding=prepared.bindings.at(std::size_t(op.layer));
                if(!binding.image) throw Unsupported("Effect image layer lacks texture");
                const auto& image=prepared.images.at(*binding.image).asset.pixels;
                const int left=integral(a.at(0)),top=integral(a.at(1)),w=integral(a.at(2)),h=integral(a.at(3)),u=integral(a.at(4)),v=integral(a.at(5)),flip=integral(a.at(6));
                const auto color=std::uint32_t(a.at(7));
                if((color>>8)!=0xffffffU || flip<0 || flip>3) throw Unsupported("Effect image tint/orientation");
                if(w<0 || h<0 || u<0 || v<0 || u>image.width || w>image.width-u || v>image.height || h>image.height-v) throw Unsupported("Effect image crop exceeds texture");
                for(int y=0;y<h;++y) for(int x=0;x<w;++x) {
                    const int px=m.x+m.sx*(left+x)+(m.sx<0 ? -1 : 0),py=m.y+m.sy*(top+y)+(m.sy<0 ? -1 : 0);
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
                const auto tick=integral(a.at(2));if(tick<0) throw Unsupported("Negative opening animation time");
                const auto& key=seq.keys.at(animationKeyAt(seq,tick));const int flip=integral(a.at(3));
                if(flip<0 || flip>3 || std::uint32_t(a.at(4))!=0xffffffffU) throw Unsupported("Opening animation flip/color");
                const int sx=m.sx*((flip&1) ? -1 : 1),sy=m.sy*((flip&2) ? -1 : 1);
                for(const auto& part:key.parts) {
                    if(part.sprite<0 || std::size_t(part.sprite)>=asset.data.frames.size()) continue;
                    if(part.rotation!=0 || part.color!=0xffffffffU || part.flip<0 || part.flip>3) throw Unsupported("Opening sprite rotation/color/orientation");
                    const auto& f=asset.data.frames[part.sprite];const auto& image=prepared.images.at(asset.images.at(f.texture)).asset.pixels;
                    if(f.x>unsigned(image.width) || f.width>unsigned(image.width)-f.x || f.y>unsigned(image.height) || f.height>unsigned(image.height)-f.y) throw Unsupported("Opening sprite exceeds texture");
                    for(unsigned y=0;y<f.height;++y) for(unsigned x=0;x<f.width;++x) {
                        const int px=m.x+sx*(part.x+int(x))+(sx<0 ? -1 : 0),py=m.y+sy*(part.y+int(y))+(sy<0 ? -1 : 0);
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
}
