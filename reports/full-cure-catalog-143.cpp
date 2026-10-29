#include "full-cure-legacy-143-src/battle_full_cure_live_helpers.h"
#include "full-cure-legacy-143-src/battle_equipment.h"
int main(int argc,char** argv){try{
 check(argc==3,"Expected assets/reports");std::cout<<std::unitbuf;
 Session session(readStoryCheckpoint(std::filesystem::path(argv[2])/"debug-party-prepared-122.ffs"),argv[1],{});auto& s=*session.s;
 const auto names=battleLocalizedSection(Bytes::load(s.assetsRoot()/"system_message.msd"),0x1c,2,1);
 auto game=s.battlePersistent;const auto original=game.members.at(0);const auto job=s.memberTables.jobs.at(original.view().u8(0x34)).equipClass;
 BattleState b;auto a=b.actor(0);a.put8(0,1);a.put32(0x14,0);a.put64(8,1);
 for(unsigned item=1;item<game.itemCount;++item)if(game.items.at(item).view().u8(0x18)==8)std::cout<<"MP_ITEM "<<item<<" name="<<names.at(item)[0]<<" amount="<<game.items.at(item).view().i16(0x38)<<" unavailable="<<fieldItemUnavailable(game,item)<<" stock="<<s.banks.inventory->counts.at(s.banks.inventory->activeBag).at(item)<<'\n';
 for(unsigned part=2;part<5;++part)for(unsigned item=1;item<game.itemCount;++item){
  if(!equipmentAllowed(game,original.view(),job,int(item),int(part),false))continue;
  auto m=original; m.view().put16(0x4e+part*2,item);game.members.at(0)=m;refreshBattleMember(game,game.members.at(0),s.memberTables);m=game.members.at(0);
  const auto cost=battleMagicCost(game,a,game.magic.at(201).view());
  if(cost<150||m.view().i32(0x1f4)>=150)std::cout<<"ITEM "<<item<<" part="<<part<<" name="<<names.at(item)[0]<<" maxMP="<<m.view().i32(0x1f4)<<" cost="<<cost<<" reduce="<<m.view().i32(0x154)<<" mod="<<m.view().i32(0x190)<<'\n';
 }
 return 0;}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
