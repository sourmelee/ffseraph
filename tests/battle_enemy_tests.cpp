#include "battle_enemy.h"
#include "battle_actors.h"
#include "battle_tables.h"
#include <fstream>
#include <iostream>

using namespace seraph;
namespace {
void require(bool ok,const char* why) {if(!ok) throw std::runtime_error(why);}
FieldEffects effects() {return FieldEffects([](int,int)->std::shared_ptr<const EffectData>{return {};},[](int,int){return std::vector<std::array<int,2>>{};});}
void sourceCases(const std::filesystem::path& path) {
    std::ifstream input(path);std::string magic;std::getline(input,magic);
    require(magic=="SERAPH_BATTLE_ENEMY_POSITION_SOURCE_V1","Enemy source fixture format");
    std::array<int,17> row{};unsigned count=0;
    while(input>>row[0]) {
        for(unsigned i=1;i<row.size();++i) require(bool(input>>row[i]),"Truncated enemy source case");
        BattlePersistentState game;auto m=game.monsters[48].view();
        m.put8(8,2);m.put32(0xc,43);m.put16(0x46,532);m.put8(0x48,5);m.put8(0x49,row[5]);
        game.items[0]={};auto e=effects();BattleState b;b.actor(5).put32(4,5);
        // Init preserves bytes outside its original partial reset; each
        // controller Initialize also preserves its untouched flag/rect words.
        b.actor(5).put32(0x740+0x40,0x420c0000);b.actor(5).put8(0x740+0x18,73);
        FieldResources r([&](const auto&,int,int) {
            FieldImage image;image.pixels={64,64,std::vector<std::uint8_t>(64*64*4)};
            image.logicalSize=std::array<int,2>{row[0],row[1]};return image;
        });BattleEnemyObject record;BattleEnemyModelWork templates;BattlePlayerModel object;
        const auto load=[](unsigned sub) {require(sub==2,"Source enemy sub selection differs");auto data=std::make_shared<BattleAnimation>();data->imageReferences={{{0,0}}};return data;};
        setBattleEnemy(record,templates,object,b,5,48,row[2],row[3],row[4],game,e,r,load);
        const auto a=b.actor(5);
        require(record.complete && record.index==31 && record.actorSlot==5 && record.enemyId==48 && !record.autoRelease && a.u64(0x648)==32,"Original enemy object allocation/binding differs");
        require(a.i32(0x63c)==row[8] && a.i32(0x640)==row[9] && object.box==std::array<float,2>{float(row[6]),float(row[7])},"Source float centre/box differs");
        require(a.i32(0x20)==row[10] && a.i32(0x24)==row[11] && b.view().i32(0x7e00)==row[12] && a.i32(0x30)==row[13] && a.u32(0xb4)==unsigned(row[14]) && a.u32(0xbc)==unsigned(row[15]) && a.u32(0xb8)==unsigned(row[16]),"Source enemy model/flags/count differs");
        require(a.i32(0x1c)==row[5]-1 && a.u8(0x628)==(row[5]>0) && a.u8(0x834)==0 && a.u32(0x838)==UINT32_MAX && a.i32(0x160)==1,"Original enemy model/completion/hand state differs");
        require(a.u8(0x740+0x18)==73 && a.u32(0x740+0x40)==0x420c0000 && a.u8(0x650+0x18)==0 && a.i32(0x830)==0,"Enemy Initialize lost untouched controller fields");
        require(object.textures==std::vector<int>{19} && templates.controllers[0].textures==object.textures && object.textures.data()!=templates.controllers[0].textures.data() && object.data==templates.controllers[0].data && object.animationPriority==1 && e.objects[31].x==0 && e.objects[31].y==0,"Copied binding list/immutable parent/position ownership differs");
        require(object.visible==(!(row[4]&1) || row[5]>0) && object.clock.sequence==((row[4]&1) && row[5]>0?9:0) && game.random.used()==0,"Reserve enemy pose/draw/RNG differs");
        ++count;
    }
    require(input.eof() && count==288,"Enemy source inventory differs");
    std::cout<<count<<" source-derived enemy model/centre/flag cases, 0 failures; not ARM cases\n";
}
void retail(const std::filesystem::path& root) {
    BattlePersistentState game;loadBattleTables(game,Bytes::load(root/"boot_data.dat"));
    const auto* monster=&game.monsters.at(48);const auto monsterWords=monster->words;
    BattleState b;initBattleSceneActorPrefix(b,3,5);b.view().put32(0x7dfc,1);auto e=effects();require(e.objectPool.allocate()==31,"Player predecessor allocation");
    FieldResources r([&](const auto& prefix,int id,int pal){return loadFieldImage(root,prefix,id,pal,prefix=="fldchr");});
    BattleEnemyObject record;BattleEnemyModelWork templates;BattlePlayerModel object;
    const auto load=[&](unsigned sub) {return std::make_shared<const BattleAnimation>(battleAnimation(Bytes::load(root/"btlanm_sp.dat"),0,sub));};
    setBattleEnemy(record,templates,object,b,5,48,140,116,0,game,e,r,load);const auto a=b.actor(5);
    require(record.index==30 && record.complete && !record.autoRelease && a.i32(0x10)==48 && a.i32(0x14)==1 && a.i32(0x18)==48 && a.u64(0x648)==31,"Retail enemy48 association differs");
    require(a.i32(0x28)==2 && a.i32(0x30)==43 && a.i32(0x38)==5 && a.i32(0x68)==11 && a.i32(0x20)==532 && a.i32(0x24)==0 && a.i32(0x1c)==2 && a.i32(0x63c)==156 && a.i32(0x640)==140,"Actual enemy stats/model/centre differs");
    require(r.battleEnemies()[0] && r.battleEnemies()[0]->source.filename()=="fldchr20_0.png" && r.palette.controllers.texture(19).valid && !r.battleEnemies()[1] && object.data && object.textures==std::vector<int>{19} && object.clock.phase==0 && object.clock.rate==1 && object.clock.enabled && object.visible,"Actual enemy image/template/object controller ownership differs");
    require(a.i32(0x164)==20 && a.i32(0x168)==0 && a.i32(0x16c)==2 && a.i32(0x160)==1 && b.view().u64(0x8198)==21 && b.view().u64(0x81a0)==0 && b.view().i32(0x7e00)==1 && b.view().i32(0x7dfc)==1,"Enemy count/equipment/cached item ownership differs");
    require(game.random.used()==0 && &game.monsters.at(48)==monster && monster->words==monsterWords && e.objectPool.used==std::vector<int>{31,30} && e.animationPool.free.size()==1024,"Real enemy setup changed immutable data/RNG/separate animation pool");
    std::cout<<"RETAIL enemy48 actor5/object30 texture19 image532=>fldchr20_0/sub2; centre156,140; level2 HP43 MP5 SPD11; hand20/type2; enemy count1; active/non-auto-release model owner; no RNG; animation frames="<<object.data->frames.size()<<" sequences="<<object.data->sequences.size()<<'\n';
}
void guards(const std::filesystem::path& root) {
    // Monsters use the exact requested resource; character images fall back.
    bool missing=false;try {loadFieldImage(root,"mon",66,9999);} catch(const std::runtime_error&) {missing=true;}
    require(missing,"Monster palette unexpectedly fell back to zero");
    require(loadFieldImage(root,"fldchr",20,9999).source.filename()=="fldchr20_0.png","Character-palette fallback lost");
    BattlePersistentState game;auto m=game.monsters[48].view();m.put16(0x46,532);m.put8(0x49,3);m.put32(0x38,4);game.items[0]={};
    auto e=effects();BattleState b;b.actor(5).put32(4,5);BattleEnemyObject record;BattleEnemyModelWork templates;BattlePlayerModel object;
    FieldResources r([&](const auto&,int,int){FieldImage image;image.pixels={32,48,std::vector<std::uint8_t>(32*48*4)};return image;});
    const auto load=[](unsigned){auto data=std::make_shared<BattleAnimation>();data->imageReferences={{{0,0}}};return data;};
    bool stopped=false;try {setBattleEnemy(record,templates,object,b,5,48,0,0,0,game,e,r,load);} catch(const Unsupported& error) {stopped=std::string(error.what()).find("SetMagicStatus(2,10)")!=std::string::npos;}
    require(stopped && !record.complete && b.view().i32(0x7e00)==1 && b.actor(5).i32(0x160)==1,"Automatic timed status was skipped or moved before equipment/count");
    {   // 0.1.315: the caller's timed-status owner receives SetMagicStatus(slot, k, 10) in bit order.
        auto e2=effects();BattleState b2;b2.actor(5).put32(4,5);BattleEnemyObject record2;BattleEnemyModelWork templates2;BattlePlayerModel object2;
        auto m2=game.monsters[48].view();m2.put32(0x38,4U|(1U<<13));std::vector<std::array<int,3>> calls;
        setBattleEnemy(record2,templates2,object2,b2,5,48,0,0,0,game,e2,r,load,[&](unsigned slot,unsigned type,int t){calls.push_back({int(slot),int(type),t});return true;});
        require(calls==std::vector<std::array<int,3>>{{5,2,10},{5,13,10}},"Enemy auto statuses must reach the timed-status owner in bit order with duration 10");
        bool refused=false;BattleState b3;b3.actor(5).put32(4,5);BattleEnemyObject record3;
        try{setBattleEnemy(record3,templates2,object2,b3,5,48,0,0,0,game,e2,r,load,[](unsigned,unsigned,int){return false;});}
        catch(const Unsupported& error){refused=std::string(error.what())=="SetBtlEnemyParam requires SetMagicStatus(2,10)";}
        require(refused,"A timed-status owner without that status keeps the named boundary");
        m2.put32(0x38,4);
    }
    const auto before=b.words;stopped=false;try {setBattleEnemy(record,templates,object,b,4,48,0,0,0,game,e,r,load);} catch(const Unsupported&) {stopped=true;}
    require(stopped && b.words==before,"Invalid enemy slot mutated state");
    r.initBattleTextureWork(35,511);require(r.battleEnemies()[0] && r.palette.controllers.texture(19).valid,"Unrelated texture release disposed enemy owner");
    r.initBattleTextureWork(19,19);require(!r.battleEnemies()[0] && !r.palette.controllers.texture(19).valid,"Enemy texture release left native image payload");
}
}
int main(int argc,char** argv) {
    try {if(argc!=3) throw std::runtime_error("Expected source enemy fixture and retail root");sourceCases(argv[1]);retail(argv[2]);guards(argv[2]);
        std::cout<<"2 grouped retail/guard enemy contracts, 0 failures; no new ARM conformance cases\n";return 0;
    } catch(const std::exception& error) {std::cerr<<error.what()<<'\n';return 1;}
}
