#include "battle_actors.h"
#include "battle_physical.h"
#include "battle_damage_apply.h"
#include "battle_effects.h"
#include "battle_tables.h"
#include "field_resources.h"
#include <algorithm>
#include <fstream>
#include <iostream>

using namespace seraph;
namespace {
void check(bool ok,const char* message){if(!ok)throw std::runtime_error(message);}
std::uint64_t fingerprint(const BattleState& b){
    std::uint64_t h=14695981039346656037ULL;
    for(auto byte:b.view().bytes().data)h=(h^byte)*1099511628211ULL;
    return h;
}
BattleState scenario(BattlePersistentState& game,unsigned price,unsigned flags,unsigned status,unsigned action,bool undead,int hp){
    BattleState b;auto a=b.actor(0),t=b.actor(5);
    for(auto actor:{a,t}){actor.put8(0,1);actor.put32(0x2c,1000);}
    a.put64(8,1);a.put32(0x160,1);a.put32(0x164,28);a.put32(0x16c,2);
    a.put32(0xc0,action);a.put32(0xb4,status);a.put32(0xb8,0x2000);
    a.put8(0x154,1);a.put32(0x158,609);a.put32(0x30,hp);
    t.put32(4,5);t.put32(0x14,1);t.put32(0x30,504);t.put32(0x84,undead?0x80:0);
    game.items[28].view().put32(0x14,price);game.items[28].view().put16(0x26,flags);game.members[0];
    return b;
}
void armProfiles(const std::filesystem::path& file){
    std::ifstream in(file);std::string tag;in>>tag;check(tag=="SERAPH_WEAPON_FLAGS_ARM_V1","Weapon ARM fixture header");
    unsigned price,flags,status,action,undead,hp,cases=0;
    while(in>>price>>flags>>status>>action>>undead>>hp){
        std::uint64_t weaponImage,attackImage;in>>weaponImage>>attackImage;check(bool(in),"Truncated weapon ARM profile");
        BattlePersistentState game;auto b=scenario(game,price,flags,status,action,undead!=0,int(hp));
        setBattleUseWeaponParam(b.actor(0),&game.members.at(0),game,-1);
        check(fingerprint(b)==weaponImage,"Weapon flag setup differs from original ARM");
        setBattleNormalPhysicalAttack(b,game,0,5,false);
        check(fingerprint(b)==attackImage&&!game.random.used(),"Weapon attack image or RNG differs from original ARM");++cases;
    }
    check(cases==128,"Complete original weapon flag matrix");
    std::cout<<cases<<" original ARM weapon/attack full-image profiles passed\n";
}
void retailWeapons(const std::filesystem::path& root){
    BattlePersistentState game;loadBattleTables(game,Bytes::load(root/"boot_data.dat"));
    unsigned count=0,priceDifferences=0;
    for(const auto& [id,item]:game.items){
        const auto data=item.view();if(data.u8(0x10)<1||data.u8(0x10)>15)continue;
        BattleState b;auto a=b.actor(0);a.put32(0x160,1);a.put32(0x164,id);a.put32(0x16c,data.u8(0x10));a.put32(0xc0,0x38000);
        MemberStatusImage member;setBattleUseWeaponParam(a,&member,game,-1);
        const auto expected=((data.u16(0x26)&0x800)?0x20000U:0U)|((data.u16(0x26)&0x1000)?0x10000U:0U);
        check((a.u32(0xc0)&0x30000)==expected&&a.i32(0x17c)==id,"Retail weapon uses item flags and clears stale flags");
        ++count;if((data.u32(0x14)&0x1800)!=(data.u16(0x26)&0x1800))++priceDifferences;
    }
    check(count>200&&priceDifferences>90,"Whole retail weapon corpus was exercised");
    {
        BattlePersistentState replay;replay.legacyWeaponPriceFlags=true;
        auto b=scenario(replay,5200,6,0,0x8000,false,400);
        setBattleUseWeaponParam(b.actor(0),&replay.members.at(0),replay,-1);
        check((b.actor(0).u32(0xc0)&0x10000)&&replay.legacyWeaponPriceFlagsEncountered,"Old replay retains its price-derived weapon flags");
        replay.legacyWeaponPriceFlags=false;
        setBattleUseWeaponParam(b.actor(0),&replay.members.at(0),replay,-1);
        check(!(b.actor(0).u32(0xc0)&0x30000),"Resumed play clears old weapon flags and adopts current semantics");
    }
    const auto iron=game.items.at(22),mythril=game.items.at(28),blood=game.items.at(496);
    for(int id:{22,28,496})for(int hp:{1000,400})for(bool undead:{false,true}){
        const auto item=id==22?iron:id==28?mythril:blood;auto b=scenario(game,0,0,0,0x8000,undead,hp);
        game.items[28]=item;setBattleUseWeaponParam(b.actor(0),&game.members.at(0),game,-1);
        setBattleNormalPhysicalAttack(b,game,0,5,false);
        const int own=id==496?(undead?-609:504):0,enemy=id==496&&undead?std::min(hp,609):-609;
        check(b.actor(0).i32(0xc8)==own&&b.actor(5).i32(0xc8)==enemy,"Retail Iron, Mythril or Blood Lance pending HP differs");
        FieldResources resources([&](const std::string& name,int n,int palette){return loadFieldImage(root,name,n,palette);});
        resources.loadSystemNumberImage();FieldEffects field({},{});BattleEffects effects;std::array<BattlePlayerModel,13> models;
        for(unsigned k:{0U,5U}){const auto obj=field.objectPool.allocate();field.objects[obj]={400.f-float(k)*50,80,32,48};b.actor(k).put64(0x648,obj+1);}
        const int number=effects.damageNumber(root,field,resources,b,game,models,0,true);
        check((number>=0)==(own!=0),"Recovery number appears only for a real HP transfer");
        if(number>=0)for(const auto& rect:effects.bindings.at(number).numberRects)if(rect.visible)
            check(rect.y==(own>0?16:0),"HP number uses the original recovery or damage row");
        BattleDamageApplyServices apply;apply.waitAnimation=[](unsigned){};apply.deadCharacter=[](unsigned,bool){};
        apply.startAction=[](unsigned,int action,bool keep){check(action==16&&keep,"HP application requests the original action continuation");};
        reflectBattleDamageOne(b,game,0,apply);reflectBattleDamageOne(b,game,5,apply);
        check(b.actor(0).i32(0x30)==std::clamp(hp+own,0,1000)&&b.actor(5).i32(0x30)==std::clamp(504+enemy,0,1000),
            "Applied HP agrees with pending deltas and maximum HP clipping");
    }
    std::cout<<count<<" retail weapons checked, "<<priceDifferences<<" differ from price-derived flags; Iron/Mythril/Blood Lance damage, HP and number rows passed\n";
}
}
int main(int argc,char** argv){try{
    check(argc==3,"Expected ARM fixture and retail assets");armProfiles(argv[1]);retailWeapons(argv[2]);return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
