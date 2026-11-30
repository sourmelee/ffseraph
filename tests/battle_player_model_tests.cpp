#include "battle_models.h"
#include "battle_actors.h"
#include "battle_tables.h"
#include "field_name.h"
#include <fstream>
#include <iostream>

using namespace seraph;
namespace {
void require(bool ok,const char* why) {if(!ok) throw std::runtime_error(why);}
void appearances(const std::filesystem::path& path) {
    std::ifstream input(path);std::string magic;std::getline(input,magic);
    require(magic=="SERAPH_BATTLE_PLAYER_APPEARANCE_SOURCE_V1","Appearance source fixture format");
    std::array<std::uint32_t,17> r{};unsigned count=0;
    while(input>>r[0]) {
        for(unsigned i=1;i<r.size();++i) require(bool(input>>r[i]),"Truncated source appearance case");
        MemberStatusImage m;auto v=m.view();v.put8(0xb0,r[1]);v.put8(0x31,r[2]);
        BattleMemberTables t;t.jobs.resize(1);
        for(unsigned sex=0;sex<2;++sex) {t.jobs[0].images[sex]=std::uint8_t(r[3+sex]);t.jobs[0].animations[sex]=std::uint8_t(r[5+sex]);}
        v.put16(0xb6,r[7]);v.put8(0xb8,r[8]);v.put8(0xba,r[9]);v.put16(0xb2,r[10]);v.put8(0xb4,r[11]);v.put8(0xb5,r[12]);v.put8(0xbb,r[13]);
        const auto before=m.words;const auto appearance=battlePlayerAppearance(m,t,r[0],r[15]!=0,r[14]!=0);
        require(appearance.packed()==r[16] && m.words==before,"Source appearance packing or immutable member differs");++count;
    }
    require(input.eof() && count==256,"Appearance source case inventory changed");
    std::cout<<count<<" source-derived appearance branches, 0 failures; not ARM cases\n";
}
FieldEffects effects() {return FieldEffects([](int,int)->std::shared_ptr<const EffectData>{return {};},[](int,int){return std::vector<std::array<int,2>>{};});}
void ownership(const std::filesystem::path& root) {
    auto e=effects();const auto object=e.objectPool.allocate();
    BattleMemberTables t;t.jobs.resize(1);t.jobs[0].images[0]=1;
    MemberStatusImage m;m.view().put8(0xbb,9);m.view().put16(0xb6,4);
    BattleState b;auto a=b.actor(0);initBattleActor(a);a.put8(0,1);a.put64(0x648,unsigned(object)+1);
    std::vector<std::array<int,2>> loads;FieldResources* observer=nullptr;bool missing=false;
    FieldResources resources([&](const auto& prefix,int id,int pal) {
        require(prefix=="fldchr","Battle model loader prefix");
        if(pal==9) {
            loads.push_back({id,pal});
            require(!observer->palette.controllers.texture(14).valid && !observer->palette.controllers.controller(14).flags,"Dispose must precede LoadCharaImage");
            if(missing) return FieldImage{};
        }
        return loadFieldImage(root,prefix,id,pal,true);
    });observer=&resources;
    resources.palette.controllers.loadImage(14,true,3);resources.palette.controllers.setChange(14,1,{1,2,3,4},20,5,false);
    resources.setCharacterImage(0,1,0);const auto fieldOwner=resources.characters()[0].owners;
    resources.palette.controllers.loadImage(13,true,7);resources.palette.controllers.setChange(13,1,{1,2,3,4},20,5,false);
    BattlePlayerModel model;unsigned parses=0;
    const auto load=[&](unsigned sub) {++parses;return std::make_shared<const BattleAnimation>(battleAnimation(Bytes::load(root/"btlanm_sp.dat"),0,sub));};
    auto expected=b;expected.actor(0).put8(0x628,1);expected.actor(0).put32(0x20,1);expected.actor(0).put32(0x24,9);
    setBattlePlayerModel(model,a,m,t,5,e,resources,load);
    require(b.words==expected.words && loads==std::vector<std::array<int,2>>{{1,9}} && parses==1,"Complete caller actor mutation/source load key differs");
    require(model.data && model.textures==std::vector<int>{14} && model.clock.sequence==0 && model.clock.phase==0 && model.clock.rate==1 && model.clock.enabled && !model.mode18 && model.visible && !model.singleImage && model.sharedSizes,"Original embedded animation setup differs");
    require(model.box==std::array<float,2>{32,48} && model.objectPriority==2 && model.animationPriority==2 && e.objects[object].width==32 && e.objects[object].height==48,"Original object/controller dimensions/priority differ");
    require(resources.battleCharacters()[0]->source.filename()=="fldchr1_0.png" && resources.palette.controllers.texture(14).valid && !resources.palette.controllers.texture(14).references,"Requested-palette fallback or reserved texture ownership differs");
    require(resources.characters()[0].owners==fieldOwner && resources.characters()[0].asset && resources.palette.controllers.controller(13).duration==20 && resources.palette.controllers.texture(13).references==7,"Battle model damaged field registry/unrelated reserved texture");
    const auto* parent=model.data.get();const auto* pixels=resources.battleCharacters()[0]->pixels.rgba.data();const auto calls=model.calls;
    setBattlePlayerModel(model,a,m,t,5,e,resources,load);
    require(model.data.get()==parent && resources.battleCharacters()[0]->pixels.rgba.data()==pixels && model.calls==calls && loads.size()==1 && parses==1,"Unchanged packed appearance reloaded/reset controller");
    a.put32(0xb4,32);setBattlePlayerModel(model,a,m,t,5,e,resources,load);
    require(a.i32(0x20)==2 && a.i32(0x1c)==3 && a.i32(0x24)==9 && loads.back()==std::array<int,2>{2,9},"Toad image/sub/palette selection differs");
    const auto* frog=model.data.get();const auto beforeClock=model.clock;missing=true;a.put32(0xb4,16);
    setBattlePlayerModel(model,a,m,t,5,e,resources,load);
    require(a.i32(0x20)==4 && a.i32(0x1c)==0 && model.data.get()==frog && parses==2 && model.clock.sequence==beforeClock.sequence && !resources.battleCharacters()[0] && !resources.palette.controllers.texture(14).valid && model.textures[0]==14,"Failed image load did not preserve controller/rebind invalid texture");
    const auto noCalls=model.calls;a.put32(0x14,1);auto enemyBefore=b;
    setBattlePlayerModel(model,a,m,t,5,e,resources,load);require(b.words==enemyBefore.words && model.calls==noCalls,"Player model acted on enemy");
}
void palettes() {
    PaletteControllers p;p.loadImage(14,true,3);p.setChange(14,1,{10,20,30,40},27,9,false);
    const auto before=p.controller(14);p.resetEvent(14);
    require(p.controller(14).flags==before.flags && p.controller(14).loops==9 && p.controller(14).duration==0 && p.controller(14).elapsed==0 && !p.controller(14).reverse && p.controller(14).target.multiply==before.target.multiply,"ResetPaletteEvent changed unrelated flag/loop/color aliases");
    BattleState b;auto a=b.actor(0);initBattleActor(a);a.put8(0,1);a.put8(0x628,1);a.put8(0x62a,255);a.put32(0x138,16);
    BattlePlayerModel model;model.textures={14};setBattleStatusPalette(model,a,p);
    require(!a.u8(0x62a) && p.texture(14).valid && p.texture(14).references==3 && p.texture(14).color.multiply==std::array<float,4>{1,1,1,1} && !p.controller(14).flags && p.controller(14).duration==0,"Neutral live player palette did not restore original work");
    require(model.calls==std::vector<std::string>{"Status.ResetPaletteEvent","Status.SetOriginalPalette","Status.FlushPalette"},"Original neutral palette call order differs");
    a.put32(0xb4,128);setBattleStatusPalette(model,a,p);require(p.texture(14).color.blend==0x2100,"Stone original FlushPalette behavior differs");
    a.put32(0xb4,64);setBattleStatusPalette(model,a,p);
    require(p.texture(14).color.multiply[0]==112.f/255&&p.texture(14).color.add[0]==154.f/255&&p.controller(14).statusColor,"Stone palette uses original multiply/add colors");
    a.put32(0xb4,0x100);setBattleStatusPalette(model,a,p);
    require(p.texture(14).color.multiply[0]==219.f/255&&p.texture(14).color.add[0]==38.f/255&&p.controller(14).statusColor,"Fresh gradual Stone uses original count-zero grayscale");
}
void actualPlayer(const std::filesystem::path& root) {
    const auto boot=Bytes::load(root/"boot_data.dat");const auto tables=battleMemberTables(boot);BattlePersistentState game;loadBattleTables(game,boot);
    initializeNewGameMembers(game,tables,startingData(Bytes::load(root/"chara_set.dat")),scenarioStarts(boot).at(0),fieldMemberNames(Bytes::load(root/"system_message.msd"),1));
    for(const auto& [id,image]:std::array<std::pair<int,int>,2>{{{13,26},{17,3}}}) {
        auto guest=game.members.at(id);
        require(guest.view().u8(0x31)==2,"Retail guest uses the third appearance variant");
        require(battlePlayerAppearance(guest,tables,0).packed()==unsigned(image),"Retail guest uses the original own sheet");
        guest.view().put8(0x34,2); // A job with both replacement columns populated.
        require(tables.jobs.at(2).images[0]&&tables.jobs.at(2).images[1],"Cross-check a populated retail job");
        require(battlePlayerAppearance(guest,tables,0).packed()==unsigned(image),"Third variant ignores the two populated job columns");
        require(battlePlayerAppearance(guest,tables,0x20).image==2,"Toad retains priority over guest appearance");
    }
    auto& sol=game.members.at(0);const auto before=sol.words;const auto* owner=&sol;
    require(tables.jobs.at(1).images==std::array<std::uint8_t,2>{0,0} && tables.jobs.at(1).animations==std::array<std::uint8_t,2>{0,0} && sol.view().i16(0xb6)==13 && sol.view().u8(0xb8)==0 && sol.view().u8(0xba)==0,"Actual Jobless fallback appearance fields differ");
    auto e=effects();BattleState b;initBattleSceneActorPrefix(b,3,5);initBattleWorkPrefix(b,game);initBattlePartyPrefix(b,5);
    const auto object=setBattlePlayerBeforeModel(b,0,0,0,5,game,tables,e);
    FieldResources r([&](const auto& prefix,int id,int pal){return loadFieldImage(root,prefix,id,pal,true);});BattlePlayerModel model;
    const auto load=[&](unsigned sub){return std::make_shared<const BattleAnimation>(battleAnimation(Bytes::load(root/"btlanm_sp.dat"),0,sub));};
    setBattlePlayerModel(model,b.actor(0),sol,tables,5,e,r,load);setBattleStatusPalette(model,b.actor(0),r.palette.controllers);
    BattlePlayerObject record{object,0,0,true,true,false};finishBattlePlayer(model,record,b,game);
    const auto a=b.actor(0);require(record.complete && !record.autoRelease && a.u8(0x834)==1 && a.u32(0x838)==UINT32_MAX && a.i32(0x164)==20 && a.i32(0x168)==0 && a.i32(0x16c)==2 && a.i32(0x170)==0 && a.i32(0x160)==1,"Real Sol player tail/equipment differs");
    require(game.members.at(0).words==before && &game.members.at(0)==owner && game.random.used()==0 && b.view().u32(0x7dfc)==0,"Presentation replaced member/used RNG/incremented caller count");
    require(r.battleCharacters()[0] && r.battleCharacters()[0]->source.filename()=="fldchr13_0.png" && b.actor(0).i32(0x20)==13 && model.data && model.data->imageReferences.size()==1 && !model.data->sequences.empty(),"Actual image/animation resource not owned");
    std::cout<<"RETAIL player0/member0/object31 texture14 image13/palette0/sub0; image "<<r.battleCharacters()[0]->pixels.width<<'x'<<r.battleCharacters()[0]->pixels.height<<" frames="<<model.data->frames.size()<<" sequences="<<model.data->sequences.size()<<" controller box32x48/priority2; complete tail hand20/type2; active/non-auto-release model owner; no RNG\n";
}
}
int main(int argc,char** argv) {
    try {
        if(argc!=3) throw std::runtime_error("Expected source appearance fixture and retail root");
        appearances(argv[1]);ownership(argv[2]);palettes();actualPlayer(argv[2]);
        std::cout<<"3 grouped model/palette/retail contracts, 0 failures; no new ARM conformance cases\n";return 0;
    } catch(const std::exception& e) {std::cerr<<e.what()<<'\n';return 1;}
}
