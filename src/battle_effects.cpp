#include "battle_effects.h"
#include "artwork_overlay.h"
#include "field_effect_player.h"
#include <algorithm>
#include <functional>
#include <cmath>
#include <cstring>
#include <set>
namespace seraph {
std::array<double,4> battleBoostEffectOrientation(int flip){
    if(flip<0||flip>=8)throw Unsupported("Boost effect orientation outside original eight matrices");
    return effectGraphicsFlip(flip);
}
std::array<unsigned,2> battleEffectBlendFactors(int mode){
    // Android MtxGraphics3D::SetBlendMode, source and destination factors.
    static constexpr std::array<std::array<unsigned,2>,8> factors{{
        {1,0},{0x302,0x303},{0x302,1},{0x302,0x303},
        {0,0x300},{0x307,0},{0x307,1},{0x307,0x301}
    }};
    if(unsigned(mode)>=factors.size())throw Unsupported("Battle effect raster blend "+std::to_string(mode));
    return factors[mode];
}
BattleEffectTextureColor battleEffectTextureColor(const PaletteColor& p,std::uint32_t rgba,const BattleEffectEnvironment& e) {
    BattleEffectTextureColor out;out.blend=(e.mode==1 || e.mode==2)?0xbe2:p.blend;
    std::array<float,4> tint{};for(unsigned k=0;k<4;++k)tint[k]=float((rgba>>(24-8*k))&255U)/255.f;
    std::array<float,4> mul{},add{};
    for(unsigned k=0;k<4;++k){mul[k]=p.multiply[k]*tint[k];add[k]=std::min(1.f,p.add[k]+e.add[k]);}
    for(unsigned k=0;k<3;++k) {
        if(e.mode==1) mul[k]=std::min(1.f,std::fmaf(mul[k],1.f-e.multiply[3],e.multiply[3]*e.multiply[k]));
        else if(e.mode==2) mul[k]=std::max(1.f,std::fmaf(e.multiply[3],e.multiply[k],mul[k]));
    }
    out.environment={mul[0],mul[1],mul[2],1};
    out.primary=out.blend==0xbe2?std::array<float,4>{add[0],add[1],add[2],mul[3]}:mul;return out;
}
namespace {
int actorSlot(std::uint64_t h) {const auto s=battleActorSlot(h);if(!s || *s<0 || *s>=13) throw Unsupported("Effect requires a real actor");return *s;}
int object(const BattleState& b,int slot,const FieldEffects& f) {
    if(slot<0) return -1;const auto h=b.actor(unsigned(slot)).u64(0x648);
    if(!h || h>f.objects.size() || std::find(f.objectPool.used.begin(),f.objectPool.used.end(),int(h-1))==f.objectPool.used.end())
        throw Unsupported("Battle effect lacks its live actor object");
    return int(h-1);
}
bool weaponAllowed(const Bytes& boot,int animation,int image) {
    const auto start=boot.le32(0x30);const auto end=boot.le32(0x34);boot.require(start,end-start);
    if(animation<0 || animation>=boot.be16(start)) return false;
    for(unsigned i=0;i<16;++i) {const int n=boot.u8(start+std::size_t(animation)*16+2+i);if(!n) break;if(n-1==image) return true;}
    return false;
}
std::uint32_t color(const EffectKeyState& k) {
    std::uint32_t c=0;for(unsigned i=0;i<4;++i) c|=std::uint32_t(int(k.real(0x6c+4*i)*255))<<(24-8*i);return c;
}
void putFloat(BattleImageView v,unsigned p,float f) {std::uint32_t n;std::memcpy(&n,&f,4);v.put32(p,n);}
const FieldImage* texture(const FieldResources& r,int id) {
    if(id<0) return nullptr;
    if(id==2) return r.systemNumberImage()?&*r.systemNumberImage():nullptr;
    if(id>=14 && id<19) {const auto& a=r.battleCharacters()[id-14];return a?&*a:nullptr;}
    if(id>=19 && id<35) {const auto& a=r.battleEnemies()[id-19];return a?&*a:nullptr;}
    return r.effectImage(id);
}
}
int BattleEffects::play(const std::filesystem::path& root,FieldEffects& f,FieldResources& resources,BattleState& b,
    const BattlePersistentState& game,std::array<BattlePlayerModel,13>& models,
    int bank,int entry,int baseSlot,int targetSlot,int variant,int priority,int weapon) {
    auto data=std::make_shared<EffectData>(effectData(*Bytes::shared(root/"btlefc_sp.dat"),unsigned(bank),unsigned(entry)));
    const int base=object(b,baseSlot,f),target=object(b,targetSlot,f);
    BattleEffectBinding binding;binding.bank=bank;binding.entry=entry;
    binding.animations.resize(data->layers.size());binding.textures.resize(data->layers.size());
    const auto archive=Bytes::shared(root/"btlanm_sp.dat");
    // Resolve data/unsupported ownership before mutating the shared pools.
    for(std::size_t i=0;i<data->layers.size();++i) {
        const auto& l=data->layers[i];if(l.category || l.bank<0 || l.entry<0) continue;
        if(l.type==4)continue;
        if(l.type!=3 || (l.bank==5 && retainLegacyLayerBoundary)) throw Unsupported("Battle effect requires additional layer ownership: "+std::to_string(bank)+"/"+std::to_string(entry)+" layer "+std::to_string(i));
        if(l.bank<2) {
            const auto slot=l.bank?targetSlot:baseSlot;
            if(slot>=0) {binding.animations[i]=models.at(slot).data;binding.textures[i]=models.at(slot).textures;}
        } else binding.animations[i]=std::make_shared<BattleAnimation>(battleAnimation(*archive,unsigned(l.bank),unsigned(l.entry)));
        if(l.bank==2 && binding.animations[i]->imageReferences.size()>1)
            throw Unsupported("Weapon multi-image reference lifetime needs a dedicated contract");
    }
    // BattleClass::EffectPlay recursively allocates type4 children from the
    // battle archive. The generic field resolver must not resolve those keys.
    // Keep the original record on the live controller after allocating its own
    // animation cells, then attach children with their actual texture owners.
    auto allocation=std::make_shared<EffectData>(*data);
    for(auto& l:allocation->layers)if(!l.category&&l.type==4){l.bank=-1;l.entry=-1;}
    const int id=f.playPrepared(allocation,base,target,variant,priority,[](int,int){return std::vector<std::array<int,2>>{};});
    if(id<0) return id;
    auto& controller=f.controllers[id];controller.data=data;
    // The shared 256-entry controller pool bounds parents and children alike.
    // A child allocation returns -1 when the original free list is exhausted.
    for(std::size_t i=0;i<data->layers.size();++i) {
        if(controller.animations[i]<0) continue;const auto& l=data->layers[i];const auto& animation=binding.animations[i];
        if(!animation) continue;
        if(l.bank<2) continue; // SetParentData borrows image pointers; no reference increment.
        if(l.bank==6 && l.entry==0) {binding.textures[i].assign(animation->imageReferences.size(),-1);continue;}
        if(l.bank==5) {
            // EffectPlay (libjniproxy.so_new.c:85770): the image list's second half-word names a monster
            // (< 0x200) or character image; a negative one leaves the cell empty.
            for(const auto& ref:animation->imageReferences) {
                const int t=ref[1]<0?-1:resources.acquireCharacterEffectImage(ref[1]);binding.textures[i].push_back(t);
                if(t>=0) binding.ownedReferences.push_back(t);
            }
            continue;
        }
        if(l.bank==2) {
            binding.textures[i].assign(animation->imageReferences.size(),-1);
            auto item=game.items.find(weapon);
            if(weapon>0 && item!=game.items.end()) {
                const auto it=item->second.view();const int image=it.i16(0x4e);
                if(image>=0 && weaponAllowed(*Bytes::shared(root/"boot_data.dat"),l.entry,image)) {
                    // Each weapon picture uses one boot-data swing layout.
                    // A crop can straddle a texture edge, so qualify its origin.
                    std::array<unsigned,2> minimumCanvas{};
                    for(const auto& frame:animation->frames) {
                        if(frame.width)minimumCanvas[0]=std::max(minimumCanvas[0],frame.x+1);
                        if(frame.height)minimumCanvas[1]=std::max(minimumCanvas[1],frame.y+1);
                    }
                    const int t=resources.acquireEffectImage(root,0,image,it.i16(0x50),minimumCanvas);
                    // The original reads once, then binds every image-list cell.
                    if(t>=0) {binding.ownedReferences.push_back(t);std::fill(binding.textures[i].begin(),binding.textures[i].end(),t);}
                }
            }
        } else for(const auto& ref:animation->imageReferences) {
            const int t=resources.acquireEffectImage(root,ref[0],ref[1],0);binding.textures[i].push_back(t);
            if(t>=0) binding.ownedReferences.push_back(t);
        }
    }
    bindings.emplace(id,std::move(binding));++played;history.push_back({bank,entry,id});
    for(std::size_t i=0;i<data->layers.size();++i){const auto& l=data->layers[i];if(l.category||l.type!=4||l.bank<0||l.entry<0)continue;
        const int child=play(root,f,resources,b,game,models,l.bank,l.entry,baseSlot,targetSlot,0,priority,weapon);
        controller.nested[i]=child;
        if(child>=0){const auto it=std::find(f.active.begin(),f.active.end(),child);if(it!=f.active.end())f.active.erase(it);
            auto& c=f.controllers[child];c.active=0;c.base=c.target=-1;c.baseStart=c.targetStart={};
        }
    }
    return id;
}
int BattleEffects::damageNumber(const std::filesystem::path& root,FieldEffects& f,FieldResources& resources,BattleState& b,
    const BattlePersistentState& game,std::array<BattlePlayerModel,13>& models,unsigned slot,bool hp) {
    const auto a=b.actor(slot);if(!(a.u32(0xbc)&(hp?0x10:0x20))) return -1;
    const int delta=a.i32(hp?0xc8:0xd0);
    if(delta==INT32_MIN) throw Unsupported("Damage number INT_MIN original signed absolute overflow");
    if(!resources.systemNumberImage()) throw Unsupported("Damage number lacks original texture2 startup owner");
    const int id=play(root,f,resources,b,game,models,0,b.view().u8(0x7db3)?3:0,int(slot),-1,-1,7,a.i32(0x17c));
    if(id<0) return id;
    auto& binding=bindings.at(id);auto& c=f.controllers[id];
    binding.flip=a.u8(0x83c)?1:0;if(models[slot].placement.reverse) binding.flip&=~1;
    if(b.view().u8(0x7de8)&4) binding.flip|=1;
    c.baseStart[1]=std::min(267.f-f.objects.at(c.base).height*.5f,std::max(16.f,c.baseStart[1]));
    int value=std::abs(delta),digits=1,divisor=1;while(value/divisor>=10) {++digits;divisor*=10;}
    binding.numberRects.resize(c.data->layers.size());
    for(std::size_t i=0;i<c.data->layers.size();++i) {
        if(c.data->layers[i].category) continue;
        auto& rect=binding.numberRects[i];rect.offset=float((int(c.data->layers.size())-digits)*8-8);
        if(i>std::size_t(digits) || c.animations[i]<0) continue;
        rect.visible=true;rect.x=(divisor?value/divisor%10:0)*16;rect.y=(hp?0:32)|(delta>0?16:0);divisor/=10;
        if(binding.textures[i].empty()) throw Unsupported("Damage animation lacks original image-list cell");
        binding.textures[i][0]=2; // Borrowed global texture; never effect-owned.
    }
    return id;
}
namespace {
struct WordEffect {const char* name;int entry,x,width;};
}
static int wordEffect(BattleEffects& effects,const WordEffect& word,const std::filesystem::path& root,FieldEffects& f,
    FieldResources& resources,BattleState& b,const BattlePersistentState& game,std::array<BattlePlayerModel,13>& models,
    unsigned slot,int language);
int BattleEffects::miss(const std::filesystem::path& root,FieldEffects& f,FieldResources& resources,BattleState& b,
    const BattlePersistentState& game,std::array<BattlePlayerModel,13>& models,unsigned slot,int language) {
    // PlayMissEfc (libjniproxy.so_new.c:94993): effect 0/1, cell x=8.0, width=56.0, height=16.0.
    return wordEffect(*this,{"Miss",1,8,56},root,f,resources,b,game,models,slot,language);
}
int BattleEffects::stun(const std::filesystem::path& root,FieldEffects& f,FieldResources& resources,BattleState& b,
    const BattlePersistentState& game,std::array<BattlePlayerModel,13>& models,unsigned slot,int language) {
    // PlayStanEfc (libjniproxy.so_new.c:95069) differs from PlayMissEfc in exactly three constants:
    // effect 0/2, cell x=80.0 (0x42a00000), width=72.0 (0x42900000). Height and row are the same.
    return wordEffect(*this,{"Stun",2,80,72},root,f,resources,b,game,models,slot,language);
}
static int wordEffect(BattleEffects& effects,const WordEffect& word,const std::filesystem::path& root,FieldEffects& f,
    FieldResources& resources,BattleState& b,const BattlePersistentState& game,std::array<BattlePlayerModel,13>& models,
    unsigned slot,int language) {
    auto& bindings=effects.bindings;const std::string name=word.name;
    // DAT_004187b0 (pinned ELF 0x3187b0).
    constexpr int languageRows[]{0,1,2,3,4,-1};
    if(language<0 || unsigned(language)>=std::size(languageRows)) throw Unsupported(name+" effect language outside original table");
    if(!resources.systemNumberImage()) throw Unsupported(name+" effect lacks original texture2 startup owner");
    // The retail word effects require one controller and one animation. The original
    // helper dereferences both; exhaustion must not become an invisible success.
    if(f.controllerPool.free.empty() || f.animationPool.free.empty())
        throw Unsupported(name+" effect requires an available controller and animation");
    const auto a=b.actor(slot);
    const int id=effects.play(root,f,resources,b,game,models,0,word.entry,int(slot),-1,-1,7,a.i32(0x17c));
    if(id<0) return id;
    auto& binding=bindings.at(id);auto& c=f.controllers[id];
    binding.flip=a.u8(0x83c)?1:0;if(models[slot].placement.reverse) binding.flip&=~1;
    if(b.view().u8(0x7de8)&4) binding.flip|=1;
    c.baseStart[1]=std::min(267.f-f.objects.at(c.base).height*.5f,std::max(16.f,c.baseStart[1]));
    binding.numberRects.resize(c.data->layers.size());
    for(std::size_t i=0;i<c.data->layers.size();++i) {
        if(c.data->layers[i].category || c.animations[i]<0) continue;
        if(binding.textures[i].empty()) throw Unsupported(name+" animation lacks original image-list cell");
        binding.textures[i][0]=2; // Borrowed global texture, same owner as digits.
        auto& rect=binding.numberRects[i];rect.visible=true;rect.x=word.x;rect.y=176+16*languageRows[language];rect.width=word.width;rect.height=16;
    }
    return id;
}
void BattleEffects::attackMotion(const std::filesystem::path& root,FieldEffects& f,FieldResources& resources,BattleState& b,
    const BattlePersistentState& game,std::array<BattlePlayerModel,13>& models,unsigned slot) {
    auto a=b.actor(slot);int entry=0,variant=0;
    if(!(a.u32(0xb4)&0x20)) {
        if(a.u32(0xb4)&0x10) entry=1;
        else {const auto hand=a.u32(0x178);if(hand>1) throw Unsupported("Attack motion hand outside two cells");entry=int(hand)+2;
            const auto item=game.items.find(a.i32(0x164+4*hand));
            if(a.i32(0x16c+4*hand) && item!=game.items.end()) {const auto it=item->second.view();entry=int(hand)+it.i16(0x56)*2+2;variant=it.i16(0x5a);}}
    }
    const auto v=b.view();if(v.u32(0x7e9c)>13) throw Unsupported("Motion target count outside actor list");
    for(unsigned i=0;i<v.u32(0x7e9c);++i) {
        const int target=actorSlot(v.u64(0x7ea0+8*i));
        const int id=play(root,f,resources,b,game,models,2,entry,int(slot),target,variant,a.i32(0x14)==0 && slot<5?int(slot)+2:1,a.i32(0x17c));
        a.put64(0x180,id<0?0:std::uint64_t(id)+1);
        if(id>=0 && (a.u8(0x83c) || (a.i32(0x14)==1 && !(models[slot].placement.flip&1)) || (a.i32(0x14)==0 && (models[slot].placement.flip&1)))) bindings.at(id).flip=1;
    }
}
void BattleEffects::attackEffect(const std::filesystem::path& root,FieldEffects& f,FieldResources& resources,BattleState& b,
    const BattlePersistentState& game,std::array<BattlePlayerModel,13>& models,unsigned slot,bool force) {
    const auto a=b.actor(slot);int entry=0,variant=-1;
    if(!(a.u32(0xb4)&0x30) && a.i32(0x17c)) {
        const auto item=game.items.find(a.i32(0x17c));if(item==game.items.end()) throw Unsupported("Impact effect has a missing item");
        const auto it=item->second.view();if(it.i16(0x58)<1) return;entry=it.i16(0x58)-1;variant=it.i16(0x5a);
    }
    const auto v=b.view();if(v.u32(0x7e9c)>13) throw Unsupported("Impact target count outside actor list");
    for(unsigned i=0;i<v.u32(0x7e9c);++i) {
        const int target=actorSlot(v.u64(0x7ea0+8*i));const auto t=b.actor(target);if(!force && !(t.u32(0xbc)&0x3f0)) continue;
        const int id=play(root,f,resources,b,game,models,v.u8(0x81a8)?v.i32(0x81ac):4,v.u8(0x81a8)?v.i32(0x81b0):entry,
            int(slot),target,v.u8(0x81a8)?v.i32(0x81b4):variant,7,a.i32(0x17c));
        if(id>=0 && (a.u8(0x83c) || t.i32(0x14)==0)) bindings.at(id).flip=1;
    }
}
void BattleEffects::checkAnimations(const FieldEffects& f) const {
    std::set<int> owned;
    for(const auto& [id,binding]:bindings) for(int animation:f.controllers.at(id).animations) if(animation>=0) owned.insert(animation);
    for(int id:f.animationPool.used) if(!owned.count(id)) throw Unsupported("Battle AnmManager has an unconnected standalone owner");
    // All these allocations have active byte19=0: EFD evaluation drives them.
}
void BattleEffects::releaseBindings(int id,const FieldEffects& f,FieldResources& resources) {
    for(int child:f.controllers.at(id).nested)if(child>=0)releaseBindings(child,f,resources);
    for(int texture:bindings.at(id).ownedReferences)resources.releaseEffectImage(texture);
    bindings.erase(id);++released;
}
void BattleEffects::releaseRemainingBindings(const FieldEffects& f,FieldResources& resources) {
    std::vector<int> ids;for(const auto& entry:bindings)ids.push_back(entry.first); // pool index order
    std::function<void(int)> finalize=[&](int id) {
        const auto found=bindings.find(id);if(found==bindings.end())return; // already finalized as a child
        if(std::size_t(id)>=f.controllers.size())throw Unsupported("Battle effect binding has no controller");
        for(int child:f.controllers[std::size_t(id)].nested)if(child>=0)finalize(child);
        for(int texture:found->second.ownedReferences)resources.releaseEffectImage(texture);
        bindings.erase(found);++released;
    };
    for(int id:ids)finalize(id);
}
void BattleEffects::release(int id,FieldEffects& f,FieldResources& resources) {
    releaseBindings(id,f,resources);f.releaseControlled(id);
}
void BattleEffects::exec(FieldEffects& f,FieldResources& resources,BattleState& b,std::array<BattlePlayerModel,13>& models,
    const std::function<void(int)>& reserveSound) {
    std::optional<int> sound;std::optional<std::array<float,4>> flash;
    // CalcAnchorPosition reads an actor object's +0x1c / +0x20 (ARM), which only MovePos callers
    // set (placement.home); the bound layers below write the drawn position. homeAnchors is that
    // rule (the default since 0.1.220); off, a layer bound to its own anchor object drifts, as
    // older journals recorded it (docs/BATTLE_RENDER.md).
    for(unsigned k=0;k<13;++k){const auto h=b.actor(k).u64(0x648);if(!h||h>f.objects.size())continue;
        const std::array<float,2> home{models[k].placement.home[0],models[k].placement.home[1]};
        if(homeAnchors)f.objects[h-1].origin=home;
        else if(!f.active.empty()&&(f.objects[h-1].x!=home[0]||f.objects[h-1].y!=home[1]))anchorsDiffered=true;}
    struct ClearOrigins{FieldEffects& f;~ClearOrigins(){for(auto& o:f.objects)o.origin.reset();}} clearOrigins{f};
    const auto active=f.active;
    for(int id:active) {
        auto& c=f.controllers.at(id);if(!c.active) continue;
        const auto found=bindings.find(id);
        if(found==bindings.end()) throw Unsupported("Battle EfcManager has an unconnected effect owner");
        if(!found->second.managerExec) continue; // byte 0x19 clear: BattleMain runs it
        evaluate(id,f,b,models,&sound,&flash);
        if(c.autoRelease && !c.releaseProtected && c.elapsed>=float(c.duration))release(id,f,resources);
    }
    if(sound) {if(!reserveSound) throw Unsupported("Battle effect sound has no reservation owner");reserveSound(std::max(0,*sound));}
    if(flash) for(unsigned i=0;i<4;++i) putFloat(b.view(),0xd4+4*i,(*flash)[i]);
}
void BattleEffects::execDirect(int id,FieldEffects& f,BattleState& b,std::array<BattlePlayerModel,13>& models) {
    // CalcAnchorPosition reads an actor object's +0x1c / +0x20 (ARM), which only MovePos callers
    // set (placement.home); the bound layers below write the drawn position. homeAnchors is that
    // rule (the default since 0.1.220); off, a layer bound to its own anchor object drifts, as
    // older journals recorded it (docs/BATTLE_RENDER.md).
    for(unsigned k=0;k<13;++k){const auto h=b.actor(k).u64(0x648);if(!h||h>f.objects.size())continue;
        const std::array<float,2> home{models[k].placement.home[0],models[k].placement.home[1]};
        if(homeAnchors)f.objects[h-1].origin=home;
        else if(!f.active.empty()&&(f.objects[h-1].x!=home[0]||f.objects[h-1].y!=home[1]))anchorsDiffered=true;}
    struct ClearOrigins{FieldEffects& f;~ClearOrigins(){for(auto& o:f.objects)o.origin.reset();}} clearOrigins{f};
    if(!bindings.count(id)||std::size_t(id)>=f.controllers.size()) throw Unsupported("Battle background effect has no effect owner");
    if(!f.controllers[std::size_t(id)].active) return;
    evaluate(id,f,b,models,nullptr,nullptr);
}
void BattleEffects::evaluate(int id,FieldEffects& f,BattleState& b,std::array<BattlePlayerModel,13>& models,
    std::optional<int>* sound,std::optional<std::array<float,4>>* flash) {
    auto& c=f.controllers.at(id);
    const int frame=int(c.elapsed);
    const EffectKeyState* parent=nullptr;
    f.executeControlled(id,[&](std::size_t i,const EffectKeyState& k,EffectView& evaluation) {
        const auto& layer=c.data->layers[i];const int obj=c.boundObjects[i];
        if(obj>=0 && !layer.tracks.empty() && effectTrackKey(layer.tracks[0],frame)) {
            auto it=std::find_if(models.begin(),models.end(),[&](const auto& m){return b.actor(unsigned(&m-models.data())).u64(0x648)==std::uint64_t(obj)+1;});
            if(it==models.end()) throw Unsupported("Effect borrowed object has no battle model");
            auto& m=*it;
            for(unsigned axis=0;axis<3;++axis) m.placement.current[axis]=k.real(0xa4+4*axis)+k.real(0x98+4*axis)+(layer.parent && parent?parent->real(0x98+4*axis)+parent->real(0xa4+4*axis):0);
            m.placement.current[0]+=320;m.placement.current[1]+=192;m.placement.current[2]=0;
            f.objects[obj].x=m.placement.current[0];f.objects[obj].y=m.placement.current[1];
            m.baseColor=color(k);m.rotation=k.real(0x5c);for(unsigned axis=0;axis<3;++axis) m.scale[axis]=k.real(0x60+4*axis);
            m.visible=k.integer(0)==1;m.clock.sequence=k.half(6);m.clock.phase=float(k.half(8));
            if(k.half(4)==0) m.clock.phase=std::fma(k.real(0xc),k.real(0x90)-k.real(0x94),m.clock.phase);
            m.placement.flip=std::uint32_t(k.half(10))^(m.placement.reverse?1U:0U);m.presentation.flip=m.placement.flip;
            if(m.visible) {
                for(unsigned axis=0;axis<3;++axis) m.presentation.position[axis]=m.placement.current[axis]+m.placement.offset[axis];
                m.presentation.color=m.baseColor;m.presentation.rotation=m.rotation;m.presentation.scale=m.scale;m.presentation.valid=true;
            }
        }
        if(!layer.parent) parent=&k;
        // Original anchors borrow object pointers: later layers observe
        // earlier bound-object writes in the same evaluation pass.
        if(c.base>=0) evaluation.base=f.objects.at(c.base);
        if(c.target>=0) evaluation.target=f.objects.at(c.target);
    });++executed;
    if(!c.data->layers.empty() && c.data->layers[0].category==1) {
        const auto& tracks=c.data->layers[0].tracks;
        for(std::size_t ch=0;ch<tracks.size();++ch) {
            const auto& tr=tracks[ch];const auto ix=effectTrackKey(tr,frame);if(!ix) continue;const auto& key=tr.keys[*ix];
            if(ch==1 && key.frame==frame) {const auto n=(c.data->sections[22].u8(std::size_t(key.value)*2)|(unsigned(c.data->sections[22].u8(std::size_t(key.value)*2+1))<<8));if(sound)*sound=n>32767?int(n)-65536:int(n);}
            if(ch==3 && key.frame<=frame) {
                const auto& values=c.data->sections[20];const auto p=std::size_t(key.value)*8;
                if(values.le32(p)==0) {
                    std::array<float,4> next{};const auto rgba=values.le32(p+4);
                    for(unsigned j=0;j<4;++j) next[j]=float(rgba>>(24-8*j)&255)/255;
                    if(key.interpolate && key.frame<frame && *ix+1<tr.keys.size()) {
                        const auto& k2=tr.keys[*ix+1];const auto rgba2=values.le32(std::size_t(k2.value)*8+4);const float weight=float(frame-key.frame)/float(k2.frame-key.frame);
                        for(unsigned j=0;j<4;++j) next[j]+=weight*(float(rgba2>>(24-8*j)&255)/255-next[j]);
                    }
                    if(flash)*flash=next;
                }
            }
        }
    }
}
namespace {
struct Matrix {double a=1,b=0,c=0,d=1,x=0,y=0;};
Matrix product(const Matrix& a,const Matrix& b) {return {a.a*b.a+a.c*b.b,a.b*b.a+a.d*b.b,a.a*b.c+a.c*b.d,a.b*b.c+a.d*b.d,a.a*b.x+a.c*b.y+a.x,a.b*b.x+a.d*b.y+a.y};}
std::uint32_t multiplyColor(std::uint32_t a,std::uint32_t b) {std::uint32_t c=0;for(unsigned sh:{0U,8U,16U,24U}) c|=((a>>sh&255)*(b>>sh&255)/255)<<sh;return c;}
void sprite(ImagePixels& dst,const ImagePixels& src,Matrix m,int x,int y,int width,int height,int flip,std::uint32_t rgba,const PaletteColor& palette,const BattleEffectEnvironment& environment,int blend) {
    // MtxTexture::CreateTexture / LoadTextureFromPNGFile (libjniproxy.so_new.c:58402, 58562) set
    // GL_CLAMP_TO_EDGE on both axes: a cell may run past the texture (summon images in btlanm bank 5
    // do by up to 4 rows) and samples its edge texel. A cell must still start inside the texture.
    if(x<0 || y<0 || width<0 || height<0 || (width && x>=src.width) || (height && y>=src.height) || flip<0 || flip>7)
        throw Unsupported("Effect sprite outside original image: rect "+std::to_string(x)+","+std::to_string(y)+","+
            std::to_string(width)+","+std::to_string(height)+" on "+std::to_string(src.width)+"x"+std::to_string(src.height)+
            ", flip "+std::to_string(flip));
    if(flip&4) {
        // DrawImageEx orients the destination quad about its top-left anchor.
        // Its source rectangle and UVs keep their original dimensions.
        const auto basis=battleBoostEffectOrientation(flip);
        m=product(m,{basis[0],basis[1],basis[2],basis[3],flip&2?double(height):0.,flip&1?0.:double(width)});
        flip=0;
    }
    const auto colors=battleEffectTextureColor(palette,rgba,environment);
    if(colors.blend!=0x2100 && colors.blend!=0xbe2) throw Unsupported("Effect palette requires original blend mode");
    const auto factors=battleEffectBlendFactors(blend);
    const double det=m.a*m.d-m.b*m.c;if(det==0) return;
    std::array<double,4> px{m.x,m.x+m.a*width,m.x+m.c*height,m.x+m.a*width+m.c*height},py{m.y,m.y+m.b*width,m.y+m.d*height,m.y+m.b*width+m.d*height};
    for(double n:px) if(!std::isfinite(n) || std::abs(n)>1000000) throw Unsupported("Effect transform is not finite/bounded");
    for(double n:py) if(!std::isfinite(n) || std::abs(n)>1000000) throw Unsupported("Effect transform is not finite/bounded");
    const int left=std::max(0,int(std::floor(*std::min_element(px.begin(),px.end())))),right=std::min(dst.width,int(std::ceil(*std::max_element(px.begin(),px.end()))));
    const int top=std::max(0,int(std::floor(*std::min_element(py.begin(),py.end())))),bottom=std::min(dst.height,int(std::ceil(*std::max_element(py.begin(),py.end()))));
    if(left>=right || top>=bottom)return;
    const auto channel=[&](unsigned k,float tex){
        const float primary=std::clamp(colors.primary[k],0.f,1.f);
        const float env=std::clamp(colors.environment[k],0.f,1.f);
        return unsigned(std::clamp(colors.blend==0xbe2?(255-tex)*primary+tex*env:tex*primary,0.f,255.f));
    };
    // Large effects repeat the same palette conversion for many pixels.
    // Modes 1 and 2 use source alpha with either inverse alpha or one.
    const bool cached=(blend==1 || blend==2) && std::size_t(right-left)*(bottom-top)>=4096;
    std::uint8_t channels[4][256];
    if(cached)for(unsigned i=0;i<256;++i){
        for(unsigned k=0;k<3;++k)channels[k][i]=std::uint8_t(channel(k,float(i)));
        channels[3][i]=std::uint8_t(std::clamp(float(i)*colors.primary[3],0.f,255.f));
    }
    const auto composite=[&](std::size_t si,std::size_t di){
        const auto* sample=src.rgba.data()+si;
        const unsigned alpha=channels[3][sample[3]];
        if(!alpha)return;
        const unsigned weight=blend==2?255:255-alpha;
        auto* pixel=dst.rgba.data()+di;
        for(unsigned k=0;k<3;++k)
            pixel[k]=std::uint8_t(std::min(255U,(channels[k][sample[k]]*alpha+pixel[k]*weight+127)/255));
        pixel[3]=std::uint8_t(std::min(255U,alpha+(pixel[3]*weight+127)/255));
    };
    // For ordinary scaled particle sheets, preserve the inverse transform
    // exactly but resolve each axis only once.
    if(cached&&m.b==0&&m.c==0){
        if(!channels[3][255])return;
        std::vector<int> columns(right-left);
        for(int col=left;col<right;++col){
            const double u=m.d*(col+.5-m.x)/det;
            columns[col-left]=u<0||u>=width?-1:std::min(src.width-1,x+((flip&1)?width-1-int(u):int(u)));
        }
        for(int row=top;row<bottom;++row){
            const double v=m.a*(row+.5-m.y)/det;
            if(v<0||v>=height)continue;
            const int sy=std::min(src.height-1,y+((flip&2)?height-1-int(v):int(v)));
            const auto base=std::size_t(sy)*src.width;
            auto di=(std::size_t(row)*dst.width+left)*4;
            for(int sx:columns){
                if(sx>=0)composite((base+sx)*4,di);
                di+=4;
            }
        }
        return;
    }
    // Rotated spell layers can cover the screen many times per frame.
    // Advance 32.32 texture coordinates across each scanline. At most 2048
    // truncated steps plus the row start lose <2049 fractional units.
    // Bound the inverse terms to keep double error well inside the remaining
    // margin. Re-evaluate texel boundaries with the original operation order.
    const double extent=std::max({std::abs(left+.5-m.x),std::abs(right+.5-m.x),
                                  std::abs(top+.5-m.y),std::abs(bottom+.5-m.y),1.});
    if(cached&&right-left<=2048&&std::isfinite(det)&&
       extent*std::max({std::abs(m.a),std::abs(m.b),std::abs(m.c),std::abs(m.d)})<1e6*std::abs(det)){
        constexpr double unit=4294967296.;
        const auto du=std::int64_t(m.d/det*unit),dv=std::int64_t(-m.b/det*unit);
        const auto boundary=[](std::int64_t n){return std::uint32_t(n)+4096U<=8192U;};
        for(int row=top;row<bottom;++row){
            const double dx=left+.5-m.x,dy=row+.5-m.y;
            auto u=std::int64_t((m.d*dx-m.c*dy)/det*unit);
            auto v=std::int64_t((-m.b*dx+m.a*dy)/det*unit);
            auto di=(std::size_t(row)*dst.width+left)*4;
            for(int col=left;col<right;++col,u+=du,v+=dv,di+=4){
                unsigned i=unsigned(std::uint64_t(u)>>32),j=unsigned(std::uint64_t(v)>>32);
                if(boundary(u)||boundary(v)){
                    const double columnX=col+.5-m.x;
                    const double a=(m.d*columnX-m.c*dy)/det,b=(-m.b*columnX+m.a*dy)/det;
                    if(a<0||b<0||a>=width||b>=height)continue;
                    i=unsigned(a);j=unsigned(b);
                }else if(i>=unsigned(width)||j>=unsigned(height))continue;
                const int sx=std::min(src.width-1,x+((flip&1)?width-1-int(i):int(i)));
                const int sy=std::min(src.height-1,y+((flip&2)?height-1-int(j):int(j)));
                composite((std::size_t(sy)*src.width+sx)*4,di);
            }
        }
        return;
    }
    for(int row=top;row<bottom;++row) for(int col=left;col<right;++col) {
        const double dx=col+.5-m.x,dy=row+.5-m.y,u=(m.d*dx-m.c*dy)/det,v=(-m.b*dx+m.a*dy)/det;
        if(u<0 || v<0 || u>=width || v>=height) continue;
        const int sy=std::min(src.height-1,y+((flip&2)?height-1-int(v):int(v))),sx=std::min(src.width-1,x+((flip&1)?width-1-int(u):int(u)));
        const auto si=(std::size_t(sy)*src.width+sx)*4,di=(std::size_t(row)*dst.width+col)*4;
        if(cached){composite(si,di);continue;}
        const auto opacity=std::clamp(float(src.rgba[si+3])*colors.primary[3],0.f,255.f);
        if((blend==0||blend>=3)&&opacity<=2.55f)continue;
        const auto alpha=unsigned(opacity);
        for(unsigned k=0;k<3;++k) {
            const auto ink=channel(k,float(src.rgba[si+k]));
            const unsigned base=dst.rgba[di+k];
            const auto factor=[&](unsigned gl) {
                switch(gl) {
                case 0:return 0U;
                case 1:return 255U;
                case 0x300:return ink;
                case 0x301:return 255-ink;
                case 0x302:return alpha;
                case 0x303:return 255-alpha;
                default:return 255-base; // GL_ONE_MINUS_DST_COLOR
                }
            };
            dst.rgba[di+k]=std::uint8_t(std::min(255U,(ink*factor(factors[0])+base*factor(factors[1])+127)/255));
        }
        // Presentation alpha tracks coverage when the software canvas is
        // composited into the window. The original blend factors govern RGB.
        dst.rgba[di+3]=std::uint8_t(blend==0?alpha:std::min(255U,alpha+(dst.rgba[di+3]*(blend==2?255:255-alpha)+127)/255));
    }
}
}
void drawAffineEffectSprite(ImagePixels& out,const ImagePixels& image,const std::array<double,6>& transform,
    const std::array<int,4>& crop,int flip,std::uint32_t layerColor,std::uint32_t partColor,int blend,const PaletteColor* texturePalette) {
    const auto [a,b,c,d,x,y]=transform;
    const auto [u,v,width,height]=crop;
    PaletteColor neutral;neutral.blend=0x2100;neutral.multiply={1,1,1,1};neutral.add={0,0,0,0};
    (void)battleEffectBlendFactors(blend);
    sprite(out,image,{a,b,c,d,x,y},u,v,width,height,flip,multiplyColor(layerColor,partColor),texturePalette?*texturePalette:neutral,{},blend);
}
void BattleEffects::draw(int id,ImagePixels& out,const FieldEffects& f,const FieldResources& resources,bool mirrored) const {
    std::function<void(int,Matrix,const std::vector<EffectKeyState>*,bool,int,std::uint32_t)> render;
    render=[&](int owner,Matrix initial,const std::vector<EffectKeyState>* local,bool nested,int drawFlip,std::uint32_t tint){
    const auto& c=f.controllers.at(owner);const auto& binding=bindings.at(owner);const auto& keys=local?*local:c.keys;
    EffectDrawControl control;control.variant=c.variant;control.flip=drawFlip;control.nested=nested;control.nestedDraw=true;control.color=tint;control.bound.resize(keys.size());
    for(std::size_t i=0;i<c.keys.size();++i) control.bound[i]=c.animations[i]>=0 || c.nested[i]>=0;
    Matrix m=initial;std::vector<Matrix> stack;BattleEffectEnvironment environment;int blend=1;
    for(const auto& op:effectDrawOps(*c.data,keys,control)) {
        const auto& a=op.args;
        if(op.name=="environment") {environment.mode=int(a[0]);for(unsigned k=0;k<4;++k){environment.multiply[k]=float(a[1+k]);environment.add[k]=float(a[5+k]);}}
        else if(op.name=="environment_reset") environment={};
        else if(op.name=="push") stack.push_back(m);
        else if(op.name=="pop") {m=stack.back();stack.pop_back();}
        else if(op.name=="translate" || op.name=="transpose") m=product(m,{1,0,0,1,a[0],a[1]});
        else if(op.name=="flip") {const int n=int(a[0]);if(n<0 || n>3) throw Unsupported("Effect quarter-turn flip");m=product(m,{n&1?-1.:1.,0,0,n&2?-1.:1.,0,0});}
        else if(op.name=="rotate") m=product(m,{std::cos(a[0]),std::sin(a[0]),-std::sin(a[0]),std::cos(a[0]),0,0});
        else if(op.name=="scale") m=product(m,{a[0],0,0,a[1],0,0});
        else if(op.name=="blend") {blend=int(a[0]);(void)battleEffectBlendFactors(blend);}
        else if(op.name=="anm") {
            const auto li=std::size_t(a[0]);
            if(!binding.numberRects.empty()) {
                const auto& r=binding.numberRects.at(li);if(!r.visible) continue;
                const auto* img=texture(resources,2);if(!img) throw Unsupported("Custom image draw lost borrowed texture2");
                const int flip=int(a[3]);if(flip<0 || flip>3) throw Unsupported("Custom image animation flip");
                auto nm=product(m,{flip&1?-1.:1.,0,0,flip&2?-1.:1.,r.offset,0});
                nm=product(nm,{1,0,0,1,-r.width*.5,-r.height*.5});
                sprite(out,artworkPixels(*img),nm,r.x,r.y,r.width,r.height,0,std::uint32_t(a[4]),resources.palette.controllers.texture(2).color,environment,blend);continue;
            }
            const auto& animation=binding.animations.at(li);if(!animation) continue;
            const int seq=int(a[1]);if(seq<0 || std::size_t(seq)>=animation->sequences.size()) continue;
            const auto& sequence=animation->sequences[seq];const auto& key=sequence.keys.at(animationKeyAt(sequence,int(a[2])));
            const int flip=int(a[3]);
            const auto basis=effectGraphicsFlip(flip);
            const Matrix orientation{basis[0],basis[1],basis[2],basis[3],0,0};
            const auto am=product(m,orientation);
            for(const auto& part:key.parts) {
                if(part.sprite<0 || std::size_t(part.sprite)>=animation->frames.size()) continue;
                const auto& frame=animation->frames[part.sprite];const int t=binding.textures.at(li).at(frame.texture);const auto* image=texture(resources,t);if(!image) continue;
                auto pm=product(am,{1,0,0,1,double(part.x),double(part.y)});const double angle=double(part.rotation)*0.017453292;
                pm=product(pm,{std::cos(angle),std::sin(angle),-std::sin(angle),std::cos(angle),0,0});
                sprite(out,artworkPixels(*image),pm,int(frame.x),int(frame.y),int(frame.width),int(frame.height),part.flip,multiplyColor(part.color,std::uint32_t(a[4])),resources.palette.controllers.texture(t).color,environment,blend);
            }
        } else if(op.name=="nested") {
            const int child=c.nested.at(std::size_t(a[0]));if(child<0)continue;
            const auto& childData=*f.controllers[child].data;std::vector<EffectKeyState> childKeys(childData.layers.size());EffectView view;view.nested=true;view.width=view.height=0;view.sine=f.sine;
            evaluateEffect(childData,childKeys,int(a[1]),view);render(child,m,&childKeys,true,int(a[2]),std::uint32_t(a[3]));
        } else if(op.name=="circle_fill") {
            drawEffectCircleFan(out,{m.a,m.b,m.c,m.d,m.x,m.y},a[0],int(a[3]),std::uint32_t(a[1]),std::uint32_t(a[2]),blend);
        } else if(op.name=="rect"||op.name=="rect_fill") {
            const int width=int(a[2]),height=int(a[3]);if(width<=0||height<=0)continue;
            ImagePixels white{1,1,{255,255,255,255}};PaletteColor neutral;neutral.blend=0x2100;neutral.multiply={1,1,1,1};neutral.add={0,0,0,0};
            const auto solid=[&](double x,double y,double w,double h){auto shape=product(m,{w,0,0,h,x,y});sprite(out,white,shape,0,0,1,1,0,std::uint32_t(a[4]),neutral,environment,blend);};
            if(op.name=="rect_fill")solid(a[0],a[1],width,height);
            else {solid(a[0],a[1],width,1);solid(a[0],a[1]+height-1,width,1);solid(a[0],a[1],1,height);solid(a[0]+width-1,a[1],1,height);}
        } else throw Unsupported("Battle effect draw primitive "+op.name);
    }
    };
    render(id,mirrored?Matrix{-1,0,0,1,490,0}:Matrix{},nullptr,false,bindings.at(id).flip,0xffffffffU);
}
}
