#include "story_save.h"
#include <iostream>
using namespace seraph;
namespace {
void check(bool ok,const std::string& why){if(!ok)throw std::runtime_error(why);}
void configure(FieldStoryRuntime& s,const std::filesystem::path& root){const auto messages=std::make_shared<StoryMessages>(storyMessages(Bytes::load(root/"msg0.msd"),1));const auto width=[](const std::string& t){return int(t.size())*10;};s.fieldStringWidth=width;
 s.scene.sentenceLayout=[&s,messages,width](int id,int w){return sentenceLines(fieldNameText(messages->records.at(id).text,s.names),w,width);};
 s.scene.messageLayout=[&s,messages,width](int bank,int id,int w){check(bank==0,"Message bank");const auto& m=messages->records.at(id);return FieldMessageContent{sentenceLines(fieldNameText(m.text,s.names),w,width),fieldNameText(m.speaker,s.names)};};}
// Explicit test inventories, never appended to the live story or its journal.
// Retail boot records and refreshed real members drive the complete menu flow.
void consumables(const FieldStoryRuntime& original,const std::filesystem::path& root){
 unsigned covered=0;for(const auto& [id,record]:original.battlePersistent.items){
  const auto item=record.view();const int cat=item.u8(0x18);if(cat<1||cat>8||!fieldItemUnavailable(original.battlePersistent,id).empty()||item.u8(0x10)!=0)continue;
  auto game=original.battlePersistent;game.random.inject(std::vector<std::uint32_t>(64,12345));auto party=original.scene.partyMembers->ids();party[2]=-1;FieldItemInventory bag;bag.activeBag=2;bag.catalog=original.banks.inventory->catalog;bag.counts[0][id]=42;bag.slots[0][0]=id;bag.counts[2][id]=1;bag.slots[2][0]=id;
  auto target=game.members.at(party[0]).view();if(cat==1||cat==3||cat==4)target.put32(0x118,1);if(cat==2||cat==3||cat==4)target.put32(0x11c,0);if(cat==5){target.put32(0x118,0);target.put32(0x120,0x80);}if(cat==6)target.put32(0x120,game.magic.at(item.u16(0x1c)).view().u16(0x40)&~0x80U);
  const auto before=target.bytes().data;FieldMenu menu;menu.open(root,party,game,original.memberTables);menu.itemsEnabled=true;menu.state.view().put32(4,1);
  std::vector<int> sounds;FieldItemServices services{game,bag,party,[&](int id){refreshBattleMemberEquipment(game,game.members.at(id),original.memberTables);},[&](int id){refreshBattleMember(game,game.members.at(id),original.memberTables);},[&](int id,bool){sounds.push_back(id);},[&]{menu.reloadModels(root,party,game,original.memberTables);}};
  auto step=[&](unsigned key=0){menu.step(key,key,party,[](int){},[&](int id){sounds.push_back(id);},{},&services);};
  step(0x100000);step();check(menu.state.view().i32(0x10)==3,"Fixture Items open");step(0x100000);check(menu.state.view().i32(0x40)==5,"Retail consumable target screen "+std::to_string(id));
  const auto stock=bag.counts;step(0x400000);check(menu.state.view().i32(0x40)==0&&bag.counts==stock,"Target cancel must preserve stock");step(0x100000);
  if(cat!=4){step(0x80000);check(menu.state.view().i32(0x30)==1,"Next actual target");step(0x80000);check(menu.state.view().i32(0x30)==3,"Skip empty party target");step(0x20000);step(0x20000);}
  const auto fp=game.members.at(party[0]).words;const auto drawing=menu.presentation(party,game,original.memberTables,0,[](int){return "message";},&bag);check(!drawing.selections.empty()&&game.members.at(party[0]).words==fp,"Target presentation must be read-only");
  step(0x100000);check(bag.counts[2][id]==0&&bag.slots[2][0]==0&&bag.counts[0][id]==42,"Successful field item must consume one from its actual bag "+std::to_string(id));check(menu.state.view().i32(0x40)==10,"Exhausted stack must retain native six-frame delay");
  for(int i=0;i<6;++i)step();check(menu.state.view().i32(0x40)==0,"Exhausted stack must return to Items");check(game.members.at(party[0]).view().bytes().data!=before,"Retail item must affect its persistent target");
  std::cout<<"RETAIL_TEST_INVENTORY item="<<id<<" category="<<cat<<" used=1 bag=2 unchanged_bag0=42 rng="<<game.random.used()<<'\n';++covered;
 }
 check(covered>=12,"Retail consumable inventory coverage");
 // No-effect, unavailable services and equipment details use the same UI owner.
 auto game=original.battlePersistent;game.random.inject(std::vector<std::uint32_t>(64,12345));auto party=original.scene.partyMembers->ids();FieldItemInventory bag;bag.catalog=original.banks.inventory->catalog;int heal=0,equip=0,blocked=0;
 for(const auto& [id,r]:game.items)if(id){const auto i=r.view();if(!heal&&i.u8(0x18)==1&&i.u8(0x10)==0&&fieldItemUnavailable(game,id).empty())heal=id;if(!equip&&i.u8(0x10)==1)equip=id;if(!blocked&&i.u8(0x18)==17)blocked=id;}
 check(heal&&equip&&blocked,"Retail menu coverage records");bag.slots[0][0]=heal;bag.slots[0][1]=equip;bag.slots[0][2]=blocked;for(int id:{heal,equip,blocked})bag.counts[0][id]=2;
 FieldMenu menu;menu.open(root,party,game,original.memberTables);menu.state.view().put32(4,1);FieldItemServices services{game,bag,party,[&](int id){refreshBattleMemberEquipment(game,game.members.at(id),original.memberTables);},{},[](int,bool){},[&]{menu.reloadModels(root,party,game,original.memberTables);}};
 auto step=[&](unsigned key=0){menu.step(key,key,party,[](int){},[](int){},{},&services);};step(0x100000);step();step(0x100000);step(0x100000);check(menu.notice=="No effect."&&bag.counts[0][heal]==2,"Full target must not consume a healing item");step(0x400000);step(0x40000);step(0x100000);check(menu.state.view().i32(0x40)==4,"Equipment details");step(0x100000);step(0x40000);const auto counts=bag.counts;step(0x100000);check(!menu.notice.empty()&&menu.state.view().i32(0x40)==0&&bag.counts==counts,"Unowned Memory screen stays navigable without consumption");
 std::cout<<"Retail consumables="<<covered<<"; target cancel/navigation/hole; one stack depletion; bag isolation; no-effect refusal; equipment details; unowned Memory refusal\n";
}
}
int main(int argc,char** argv){try{
 std::cout<<std::unitbuf;check(argc==4,"Expected assets, checkpoint and output directory");const std::filesystem::path root=argv[1],out=argv[3];const auto source=readStoryCheckpoint(argv[2]);
 StoryJournal upgraded;auto restore=[&](const StoryCheckpoint& c){StoryReplay r(c,c.assets,10,root,[&](auto& s){configure(s,root);});while(!r.step()){}upgraded=r.checkpoint().journal;return r.take();};auto s=restore(source);check(s->canOpenFieldMenu(),"Original returned field must be menu ready");StoryJournal journal=upgraded;
 auto cp=[&]{StoryCheckpoint c;c.assets=source.assets;c.layout=10;c.seed=source.seed;c.frame=s->frame;c.map=s->mapId;c.generation=s->mapGeneration;c.state=storyStateFingerprint(*s);c.journal=journal;return c;};
 auto tick=[&](unsigned key=0){StoryInput a;a.keys=key;a.confirm=key==0x100000;journal.append(a);check(!applyStoryInput(*s,a).service,"Unhandled field service");};auto press=[&](unsigned key){tick(key);tick();};
 StoryInput open;open.kind=StoryInput::Kind::fieldMenuItems;journal.append(open);applyStoryInput(*s,open);for(unsigned i=0;i<30&&(!s->fieldMenu.active()||s->fieldMenu.state.view().i32(4)!=1);++i)tick();check(s->fieldMenu.active(),"Menu must open");
 const auto actor=s->actors->at(0).words;const auto rng=s->battlePersistent.random.used();const auto fieldRng=s->randomDraws;const auto money=s->scene.money->wallets;
 const auto& ids=s->scene.partyMembers->ids();for(int p=0;p<8;++p)if(ids[p]!=-1){const auto m=s->battlePersistent.members.at(ids[p]).view();std::cout<<"PARTY "<<p<<' '<<ids[p]<<" hp="<<m.i32(0x118)<<'/'<<m.i32(0x1f0)<<" mp="<<m.i32(0x11c)<<'/'<<m.i32(0x1f4)<<" status="<<m.u32(0x120)<<'\n';}
 const auto& bag=*s->banks.inventory;for(int slot=0;slot<640;++slot)if(const int id=bag.slots.at(bag.activeBag)[slot]){const auto i=s->battlePersistent.items.at(id).view();std::cout<<"BAG "<<slot<<' '<<id<<' '<<s->fieldMenu.items.at(id)[0]<<" x"<<bag.counts.at(bag.activeBag)[id]<<" category="<<int(i.u8(0x18))<<" flags="<<i.u16(0x20)<<" spell="<<i.u16(0x1c)<<'\n';}
 press(0x100000);check(s->fieldMenu.state.view().i32(0x10)==3,"Items must open without a party-selection detour");writeStoryCheckpoint(out/"field-items-list-119.ffs",cp());
 const auto fingerprint=storyStateFingerprint(*s);const auto image=s->fieldMenu.presentation(ids,s->battlePersistent,s->memberTables,money[0],[&](int id){return s->battleSystemMessage(id);},s->banks.inventory.get());check(!image.text.empty()&&storyStateFingerprint(*s)==fingerprint,"Items presentation must be read-only");
 auto loaded=restore(cp());check(storyStateFingerprint(*loaded)==fingerprint,"Items save replay");
 press(0x100000);check(!s->fieldMenu.notice.empty()&&s->fieldMenu.state.view().i32(0x40)==0,"Empty bag confirmation must remain navigable");
 // Sort through the live tick path (S = 0x200000): state 12, the mode cycles, any key returns, and it replays.
 press(0x200000);check(s->fieldMenu.state.view().i32(0x40)==12&&s->banks.inventory->sortMode==1,"Item Sort must reach the just-sorted state");
 loaded=restore(cp());check(storyStateFingerprint(*loaded)==storyStateFingerprint(*s),"Item Sort replay");
 press(0x200000);check(s->fieldMenu.state.view().i32(0x40)==12&&s->banks.inventory->sortMode==2,"Sort again from the just-sorted state");
 press(0x400000);check(s->fieldMenu.state.view().i32(0x10)==3&&s->fieldMenu.state.view().i32(0x40)==0,"Any key leaves the just-sorted state for the list");
 const auto stock=s->banks.inventory->counts;
 press(fieldItemsSortInput|0x20000);check(s->fieldMenu.itemSortFocus,"Up from the first row focuses Sort");
 press(fieldItemsSortInput|0x100000);check(s->fieldMenu.itemSortFocus&&s->fieldMenu.state.view().i32(0x40)==0&&
     s->banks.inventory->sortMode==0&&s->banks.inventory->counts==stock,"Sort confirms immediately with the current retail mode");
 loaded=restore(cp());check(loaded->fieldMenu.itemSortFocus&&storyStateFingerprint(*loaded)==storyStateFingerprint(*s),"Sort row and inventory replay");
 press(fieldItemsSortInput|0x80000);check(!s->fieldMenu.itemSortFocus&&s->fieldMenu.state.view().i32(0x28)==0,"Down restores item focus");
 press(0x400000);check(s->fieldMenu.state.view().i32(0x10)==0,"Items Back returns to main");press(0x400000);for(int i=0;i<25;++i)tick();check(s->canOpenFieldMenu(),"Menu must restore field control");
 check(s->actors->at(0).words==actor&&s->battlePersistent.random.used()==rng&&s->randomDraws==fieldRng&&s->scene.money->wallets==money,"Browsing advanced field or RNG owners");
 writeStoryCheckpoint(out/"field-items-return-119.ffs",cp());loaded=restore(cp());check(storyStateFingerprint(*loaded)==storyStateFingerprint(*s),"Returned-field replay");
 const auto x=s->actors->at(0)[FieldActor::pixelX],y=s->actors->at(0)[FieldActor::pixelY];for(int i=0;i<10&&s->actors->at(0)[FieldActor::pixelX]==x&&s->actors->at(0)[FieldActor::pixelY]==y;++i)tick(0x80000);
 check(s->actors->at(0)[FieldActor::pixelX]!=x||s->actors->at(0)[FieldActor::pixelY]!=y,"Ordinary walking must resume after Items");writeStoryCheckpoint(out/"field-items-walking-119.ffs",cp());loaded=restore(cp());check(storyStateFingerprint(*loaded)==storyStateFingerprint(*s),"Mid-step replay after Items");
 std::cout<<"LIVE_EMPTY_BAG list save/replay, refusal, field return and mid-step replay frame="<<s->frame<<" map="<<s->mapId<<" generation="<<s->mapGeneration<<" state="<<storyStateFingerprint(*s)<<'\n';
 consumables(*s,root);
 return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
