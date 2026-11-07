#include "battle_disappearance.h"
#include "battle_render.h"
#include <cstring>
#include <fstream>
#include <iostream>
#include <memory>
using namespace seraph;
namespace {
void check(bool ok,const std::string& why){if(!ok)throw std::runtime_error(why);}
std::uint32_t bits(float value){std::uint32_t n;std::memcpy(&n,&value,4);return n;}
float real(std::uint32_t n){float value;std::memcpy(&value,&n,4);return value;}
std::uint64_t hash(const Bytes& b){std::uint64_t n=14695981039346656037ULL;for(auto c:b.data)n=(n^c)*1099511628211ULL;return n;}
Bytes normalized(const ParticleImage& p){auto b=p.view().bytes();std::fill(b.data.begin()+8,b.data.begin()+24,0);return b;}
Bytes constants(){Bytes b;b.data.resize(12);return b;}
struct Case {
    FieldEffects effects{{},{}};PaletteControllers palettes;BattleState battle;FieldSceneServices scene{constants()};BattleDisappearanceSource source;BattleActionServices actions;
    bool visible=true;int animation=-1,profile=0;
    Case(int n,int width,int height,int capacity,bool animated,bool image,bool valid,float x,float y,std::uint32_t flags,int wait):profile(n){
        effects.particlePool=EffectPool(capacity);effects.particles.resize(std::size_t(capacity));
        palettes.loadImage(19,true,0);palettes.setOriginal(19);if(!valid)palettes.replaceTexture(19,false,0);
        source={image?std::vector<int>{19}:std::vector<int>{},width,height,{x,y}};
        auto a=battle.actor(5);auto b=battle.view();a.put8(0,1);a.put32(4,5);a.put32(0x14,1);a.put32(0x10,2);a.put32(0xbc,flags);a.put8(0x628,animated);
        a.put8(0x504,1);a.put32(0x508,24);a.put32(0x50c,43);b.put32(0x8130,42);b.put32(0x8134,1);b.put32(0x7df8,wait);b.put32(0x7df4,16);
        for(unsigned k=0;k<13;++k)b.put32(0x8138+4*k,k?UINT32_MAX:5);
        actions.startEnemyDisappearance=[this](unsigned slot){check(slot==5,"Native source actor");if(beginBattleDisappearance(effects,palettes,source))visible=false;};
        actions.setVisible=[this](unsigned,bool value){visible=value;};actions.setAnimation=[this](unsigned,int value){animation=value;};
        actions.reserveSecondarySE=[this](int id){scene.secondarySoundEffectReservation=FieldSoundEffectReservation{id,2,true,false};};
        actions.stopSecondarySE=[this]{scene.stopSecondarySound();};
    }
};
void raster(){
    PaletteControllers palettes;palettes.loadImage(19,true,0);palettes.setOriginal(19);palettes.setStaticDisappearance(19);
    const ImagePixels source{2,1,{0,0,0,255,255,255,255,255}};ImagePixels out{2,1,std::vector<std::uint8_t>(8)};
    BattleDrawCommand c{19,-1,0,0,{0,0,2,1},{0,0,2,1}};drawBattleRectangle(out,source,c,palettes.texture(19).color);
    check(out.rgba==std::vector<std::uint8_t>{64,32,64,255,255,64,255,255},"Original GL_BLEND start profile, dark/bright texels and alpha");
    for(int k=0;k<21;++k)palettes.exec();out.rgba.assign(8,0);drawBattleRectangle(out,source,c,palettes.texture(19).color);check(out.rgba==std::vector<std::uint8_t>(8),"Terminal disappearance must be transparent");
    const ImagePixels lines{1,4,{255,0,0,255,0,255,0,255,0,0,255,255,255,255,255,255}};out={1,2,std::vector<std::uint8_t>(8)};
    c={19,-1,0,0,{}, {0,0,1,2}};c.sourceUV=std::array<float,4>{0,0.5f,1,2};drawBattleRectangle(out,lines,c);
    check(out.rgba==std::vector<std::uint8_t>{0,255,0,255,0,0,255,255},"Fractional source edges must sample native texels without truncating the strip");
    FieldEffects unknown({},{});unknown.particlePool.allocate();const auto before=unknown.particlePool.used;bool rejected=false;try{execBattleParticles(unknown);}catch(const Unsupported&){rejected=true;}
    check(rejected&&unknown.particlePool.used==before,"Unowned particles must retain their manager boundary");
    FieldEffects release({},{});palettes.setOriginal(19);beginBattleDisappearance(release,palettes,{{19},48,64,{96,128}});
    check(release.particlePool.used.size()==8,"Original strip allocation before scene finalization");release.releaseBattleManagers({});
    check(release.particlePool.used.empty()&&release.particlePool.free.size()==512&&release.particlesReleased==8,"Scene finalization must release occupied known particles");
    FieldSceneServices sound{constants()};sound.secondarySoundEffectReservation=FieldSoundEffectReservation{13,2,false,true};sound.stopSecondarySound();
    check(sound.secondarySoundEffectReservation->id==0&&sound.secondarySoundEffectReservation->kind==-1&&sound.secondarySoundEffectReservation->pending&&sound.secondarySoundEffectReservation->reused,"Stop(2,false) must preserve reuse work");
}
void bossDeathFixture(const char* path) {
    std::ifstream in(path);std::string header;std::getline(in,header);
    check(header=="SERAPH_BOSS_DEATH_ARM_V1","Boss death fixture schema");
    struct Specimen {
        BattleState battle;
        BattlePlayerModel model;
        PaletteControllers palettes;
        BattleRandom random;
        FieldEffects effects{{},{}};
        BattleBossDeathServices services;
        unsigned elapsed=0,randomState=0,played=0;
        int sound=0,animation=-1;
    };
    std::unique_ptr<Specimen> specimen;
    unsigned cases=0,ticks=0;
    char row;
    while(in>>row) {
        if(row=='A') {
            unsigned id,seed,x,y;
            int width,height,capacity,animated,image,effect;
            in>>id>>width>>height>>capacity>>animated>>image>>effect>>seed>>x>>y;
            check(bool(in)&&id==cases++,"Boss death profile order");
            if(specimen)check(specimen->battle.view().u32(0x8134)==0,"Prior boss action never completed");
            specimen=std::make_unique<Specimen>();auto& s=*specimen;
            s.effects.particlePool=EffectPool(capacity);s.effects.particles.resize(capacity);
            s.randomState=seed;
            s.random.source([&s]{s.randomState=s.randomState*1664525U+1013904223U;return s.randomState;});
            s.palettes.loadImage(19,true,0);
            s.model.box={float(width),float(height)};
            s.model.placement.current={real(x),real(y),0};s.model.singleImage=!animated;
            if(image)s.model.textures={19};
            auto a=s.battle.actor(5);auto b=s.battle.view();
            a.put8(0,1);a.put32(4,5);a.put32(0x14,1);a.put32(0x17c,13);a.put8(0x504,1);
            a.put32(0x508,25);a.put32(0x50c,43);a.put8(0x628,animated);
            b.put32(0x8130,43);b.put32(0x8134,1);
            for(unsigned i=0;i<13;++i)b.put32(0x8138+4*i,i?UINT32_MAX:5);
            s.services.playEffect=[&s,effect](unsigned slot){check(slot==5&&s.played++==0,"Boss effect must play once for its actor");return effect?7:-1;};
            s.services.effectBeforeDisintegration=[&s](int effectId){check(effectId==7,"Boss effect clock ownership");return s.elapsed<120;};
            s.services.reserveSecondarySE=[&s](int id){s.sound=id;};
            s.services.setAnimation=[&s](unsigned slot,int id){check(slot==5,"Animated boss terminal pose owner");s.animation=id;};
            continue;
        }
        check(row=='T'&&bool(specimen),"Unknown boss-death fixture row");
        auto& s=*specimen;
        std::uint64_t expected;
        unsigned visible,draws,y,top,height,x,count;
        int anime,sound;
        in>>s.elapsed>>expected>>visible>>anime>>draws>>y>>top>>height>>x>>sound>>count;
        check(bool(in),"Truncated boss-death fixture");
        execBattleBossDeath(s.battle,5,s.model,s.effects,s.palettes,s.random,s.services);
        const auto context=" in boss case "+std::to_string(cases-1)+" tick "+std::to_string(ticks++);
        check(hash(s.battle.view().bytes())==expected,"Native battle state differs"+context);
        check(s.model.visible==bool(visible)&&s.animation==anime&&s.random.used()==draws&&s.sound==sound,"Native visibility, pose, RNG or sound differs"+context);
        check(bits(s.model.placement.current[1])==y,"Native boss origin differs"+context);
        if(s.model.disintegration) {
            const auto& crop=*s.model.disintegration;
            check(bits(crop.top)==top&&bits(crop.height)==height&&bits(crop.offsetX)==x,"Native boss crop or jitter differs"+context);
        }
        check(s.effects.particlePool.used.size()==count,"Native boss particle count differs"+context);
        for(unsigned i=0;i<count;++i) {
            int id;std::uint64_t expectedParticle;in>>id>>expectedParticle;
            check(bool(in)&&s.effects.particlePool.used[i]==id,"Native particle allocation order differs"+context);
            const auto& fragment=s.effects.particles.at(id);
            check(fragment.bossFragment&&hash(normalized(fragment.image))==expectedParticle,"Native boss particle image differs"+context);
        }
        execBattleParticles(s.effects);
    }
    check(in.eof()&&cases==6&&specimen&&specimen->battle.view().u32(0x8134)==0,"Incomplete native boss-death inventory");
    const ImagePixels image{2,1,{255,0,0,255,0,255,0,255}};
    ImagePixels result{2,1,std::vector<std::uint8_t>(8)};
    BattleDrawCommand command{19,-1,0,0,{}, {0,0,2,1}};
    command.sourceUV=std::array<float,4>{1,0,2,1};command.clampSource=true;
    drawBattleRectangle(result,image,command);
    check(result.rgba==std::vector<std::uint8_t>{0,255,0,255,0,255,0,255},"Boss fragment samples the original clamped edge");
    std::cout<<cases<<" original boss-death profiles, "<<ticks<<" native action ticks, full particle images and raster edge pass\n";
}
}
int main(int argc,char** argv){try{
    if(argc==3&&std::string(argv[1])=="--boss"){bossDeathFixture(argv[2]);return 0;}
    check(argc==2,"Expected original disappearance fixture");std::ifstream in(argv[1]);std::string header;std::getline(in,header);check(header=="SERAPH_DISAPPEARANCE_ARM_V1","Disappearance fixture schema");
    std::unique_ptr<Case> state;char tag;unsigned cases=0,colors=0,particles=0,draws=0,images=0;
    while(in>>tag){int profile;in>>profile;
        if(tag=='A'){int w,h,cap,animated,image,valid,wait;std::uint32_t x,y,flags;in>>w>>h>>cap>>animated>>image>>valid>>x>>y>>flags>>wait;
            check(profile==int(cases++),"Native case ordering");state=std::make_unique<Case>(profile,w,h,cap,animated!=0,image!=0,valid!=0,real(x),real(y),flags,wait);continue;}
        check(bool(state)&&state->profile==profile,"Native profile association");auto& s=*state;
        if(tag=='S'){int phase,visible,pending,reused;std::uint64_t expected;std::uint32_t kind,id;in>>phase>>expected>>visible>>pending>>kind>>id>>reused;
            execBattleEnemyDeathAction(s.battle,5,s.actions);check(hash(s.battle.view().bytes())==expected,"Original complete BattleClass image differs in profile "+std::to_string(profile)+" phase "+std::to_string(phase));
            check(s.visible==bool(visible),"Original model draw byte");const auto& r=s.scene.secondarySoundEffectReservation;
            check((r?r->pending:false)==bool(pending)&&std::uint32_t(r?r->kind:0)==kind&&std::uint32_t(r?r->id:0)==id&&(r?r->reused:false)==bool(reused),"Original secondary reservation/stop projection");
        }else if(tag=='M'){int frame,count;in>>frame>>count;if(frame>=0){execBattleParticles(s.effects);s.palettes.exec();}
            std::vector<int> used(std::size_t(count),0);for(auto& n:used)in>>n;in>>count;std::vector<int> free(std::size_t(count),0);for(auto& n:free)in>>n;
            check(used==s.effects.particlePool.used&&free==s.effects.particlePool.free,"Original particle allocation/retirement order in profile "+std::to_string(profile)+" frame "+std::to_string(frame));
        }else if(tag=='P'){int frame,index;std::uint64_t expected;in>>frame>>index>>expected;++particles;
            check(hash(normalized(s.effects.particles.at(index).image))==expected,"Original complete particle image differs in profile "+std::to_string(profile)+" frame "+std::to_string(frame)+" slot "+std::to_string(index));
        }else if(tag=='G'){int index;std::string expected;in>>index>>expected;++images;const auto actual=normalized(s.effects.particles.at(index).image);check(expected.size()==actual.data.size()*2,"Native initial image length");
            for(std::size_t i=0;i<actual.data.size();++i)check(actual.data[i]==unsigned(std::stoul(expected.substr(i*2,2),nullptr,16)),"Initial particle differs at byte "+std::to_string(i)+" profile "+std::to_string(profile)+" actual "+std::to_string(actual.data[i])+" expected "+expected.substr(i*2,2));
        }else if(tag=='D'){int frame,index,present;in>>frame>>index>>present;++draws;const auto command=battleParticleDraw(s.effects.particles.at(index).image);check(bool(command)==bool(present),"Original particle draw visibility");
            if(present){std::array<std::uint32_t,8> expected;for(auto& n:expected)in>>n;std::uint32_t color;int facing;in>>color>>facing;
                check(command->sourceUV.has_value()&&command->color==color&&facing==9&&command->flip==0,"Original particle draw color/facing");
                for(unsigned k=0;k<4;++k)check(bits(command->destination[k])==expected[k]&&bits((*command->sourceUV)[k])==expected[4+k],"Original particle DrawImageEx float arguments");}
        }else if(tag=='C'){int frame,elapsed,duration,reverse,mode,delay;std::array<std::uint32_t,9> expected;in>>frame>>elapsed>>duration>>reverse>>mode>>delay;for(auto& n:expected)in>>n;++colors;
            const auto& c=s.palettes.controller(19);const auto& color=s.palettes.texture(19).color;
            check(c.elapsed==elapsed&&c.duration==duration&&c.reverse==bool(reverse)&&c.eventMode==mode&&c.eventLoops==delay,"Original palette timing");check(color.blend==int(expected[0]),"Original palette mode");
            for(unsigned k=0;k<4;++k)check(bits(color.multiply[k])==expected[1+k]&&bits(color.add[k])==expected[5+k],"Original palette float bits in profile "+std::to_string(profile)+" frame "+std::to_string(frame));
        }else throw std::runtime_error("Unknown disappearance fixture row");check(bool(in),"Truncated disappearance projection");
    }
    check(in.eof()&&cases==40&&colors==920&&particles==2852&&draws==2852&&images==124,"All original disappearance profiles and frame projections");raster();
    std::cout<<"40 original disappearance actions;920 palette/manager frames;2852 complete particle images and native draw calls;124 full initial images; raster and retained-owner checks pass\n";return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
