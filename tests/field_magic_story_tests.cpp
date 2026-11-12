#include "story_save.h"
#include <algorithm>
#include <iostream>
using namespace seraph;
namespace {
void check(bool ok,const std::string& why){if(!ok)throw std::runtime_error(why);}
void configure(FieldStoryRuntime& s,const std::filesystem::path& root){const auto messages=std::make_shared<StoryMessages>(storyMessages(Bytes::load(root/"msg0.msd"),1));const auto width=[](const std::string& t){return int(t.size())*10;};s.fieldStringWidth=width;
 s.scene.sentenceLayout=[&s,messages,width](int id,int w){return sentenceLines(fieldNameText(messages->records.at(id).text,s.names),w,width);};
 s.scene.messageLayout=[&s,messages,width](int bank,int id,int w){check(bank==0,"Message bank");const auto& m=messages->records.at(id);return FieldMessageContent{sentenceLines(fieldNameText(m.text,s.names),w,width),fieldNameText(m.speaker,s.names)};};}
void depletion(const FieldStoryRuntime& original,const std::filesystem::path& root,int caster,int spell){
 // Explicitly prepared copied members; never written into the live journal.
 auto game=original.battlePersistent;game.random.inject(std::vector<std::uint32_t>(64,12345));auto bag=*original.banks.inventory;auto party=original.scene.partyMembers->ids();const int cost=game.magic.at(spell).view().u8(0x19);check(cost>0,"Cure must have a real MP cost");
 game.members.at(party[caster]).view().put32(0x11c,cost);for(int id:party)if(id!=-1)game.members.at(id).view().put32(0x118,1);FieldMenu menu;menu.open(root,party,game,original.memberTables);menu.itemsEnabled=menu.magicEnabled=true;auto v=menu.state.view();v.put32(4,1);v.put32(0x14,4);v.put32(0x38,caster);
 FieldItemServices services{game,bag,party,[&](int id){refreshFieldMagicMember(game,original.memberTables,id);},{},[](int,bool){},[&]{menu.reloadModels(root,party,game,original.memberTables);}};
 auto step=[&](unsigned key=0){menu.step(key,key,party,[](int){},[](int){},{},&services,&original.memberTables);};step();
 for(unsigned i=0;i<menu.magic.commands.size();++i){if(std::find(menu.magic.spells.begin(),menu.magic.spells.end(),spell)!=menu.magic.spells.end())break;step(0x80000);}
 const auto at=std::find(menu.magic.spells.begin(),menu.magic.spells.end(),spell);check(at!=menu.magic.spells.end(),"Prepared learned Cure list");const int cursor=int(at-menu.magic.spells.begin());step(0x100000);while(menu.magic.cursor<cursor)step(0x40000);step(0x100000);check(v.i32(0x40)==2,"Prepared Cure target");step(0x40000);check(v.i32(0x2b4)==1,"Prepared whole-party casting");step(0x100000);
 check(v.i32(0x40)==3&&game.members.at(party[caster]).view().i32(0x11c)==0&&game.members.at(party[0]).view().i32(0x118)>1,"Successful cast consumes the last MP exactly once");step();check(v.i32(0x40)==1&&!menu.magic.selectable.at(cursor),"MP depletion must return to the disabled spell list");step(0x100000);check(v.i32(0x40)==1&&game.members.at(party[caster]).view().i32(0x11c)==0&&!menu.notice.empty(),"Insufficient-MP confirmation remains navigable");
 for(int id:party)if(id!=-1)check(game.members.at(id).view().i32(0x118)>1,"Whole-party Cure must heal every real occupied position");std::cout<<"PREPARED_MP_DEPLETION whole-party cost="<<cost<<" remaining=0 return=spell_list no_repeat_cast\n";
}
}
int main(int argc,char** argv){try{
 std::cout<<std::unitbuf;check(argc==4,"Expected assets, reports and output folder");const std::filesystem::path root=argv[1],reports=argv[2],out=argv[3];const auto assets=storyAssetFingerprint(root);
 StoryJournal upgraded;auto restore=[&](const StoryCheckpoint& c){StoryReplay r(c,assets,10,root,[&](auto& s){configure(s,root);});while(!r.step()){}upgraded=r.checkpoint().journal;return r.take();};
 const auto previous=readStoryCheckpoint(reports/"field-items-list-119.ffs");auto old=restore(previous);check(storyStateFingerprint(*old)==previous.state&&old->fieldMenu.itemsEnabled&&!old->fieldMenu.magicEnabled,"Historical119 Items capability and full fingerprint");
 const auto source=readStoryCheckpoint(reports/"walking-poison-first-116.ffs");auto s=restore(source);StoryJournal journal=upgraded;
 auto tick=[&](unsigned key=0){StoryInput a;a.keys=key;a.confirm=key==0x100000;journal.append(a);check(!applyStoryInput(*s,a).service,"Unowned field service");};auto press=[&](unsigned key){tick(key);tick();};
 auto cp=[&]{StoryCheckpoint c;c.assets=assets;c.layout=10;c.seed=source.seed;c.frame=s->frame;c.map=s->mapId;c.generation=s->mapGeneration;c.state=storyStateFingerprint(*s);c.journal=journal;return c;};
 for(int i=0;i<30&&!s->canOpenFieldMenu();++i)tick();check(s->canOpenFieldMenu(),"Poisoned field must become controllable");
 const auto party=s->scene.partyMembers->ids();const auto actor=s->actors->at(0).words;const auto trace=s->loop->trace().size();const auto inventory=s->banks.inventory->counts;const auto slots=s->banks.inventory->slots;const auto money=s->scene.money->wallets;
 int caster=-1;for(int p=0;p<8;++p)if(party[p]==6)caster=p;check(caster>=0,"Real Diana must be present");auto diana=[&]{return s->battlePersistent.members.at(6).view();};const int initialHP=diana().i32(0x118),initialMP=diana().i32(0x11c);check(initialHP==23&&(diana().u32(0x120)&1),"Original injured/poisoned Diana witness");
 StoryInput open;open.kind=StoryInput::Kind::fieldMenuMagic;journal.append(open);applyStoryInput(*s,open);for(int i=0;i<30&&(!s->fieldMenu.active()||s->fieldMenu.state.view().i32(4)!=1);++i)tick();
 press(0x80000);press(0x100000);check(s->fieldMenu.state.view().i32(0x40)==1,"Magic must choose a party member");while(s->fieldMenu.state.view().i32(0x38)!=caster)press(0x80000);press(0x100000);check(s->fieldMenu.state.view().i32(0x10)==4,"Magic functional screen");
 std::cout<<"OPEN frame="<<s->frame<<" caster="<<caster<<" commands="<<s->fieldMenu.magic.commands.size()<<" hp="<<initialHP<<" mp="<<initialMP<<'\n';for(int id:s->fieldMenu.magic.spells)if(id)std::cout<<"SPELL "<<id<<' '<<s->fieldMenu.spells.at(id)[0]<<'\n';
 auto save=[&](const char* name){const auto c=cp();writeStoryCheckpoint(out/name,c);auto loaded=restore(readStoryCheckpoint(out/name));check(storyStateFingerprint(*loaded)==c.state,"Active Magic checkpoint replay");};save("field-magic-commands-120.ffs");
 // Real member keys must return to the same member and derived command list.
 press(0x200);check(s->fieldMenu.state.view().i32(0x38)!=caster,"Next occupied caster");press(0x80);check(s->fieldMenu.state.view().i32(0x38)==caster,"Previous occupied caster");
 auto select=[&](const std::string& name){
  while(s->fieldMenu.state.view().i32(0x40)>=2)press(0x400000);
  if(s->fieldMenu.state.view().i32(0x40)==1)press(0x400000);
  for(unsigned command=0;command<s->fieldMenu.magic.commands.size();++command){
   const auto& list=s->fieldMenu.magic.spells;const auto at=std::find_if(list.begin(),list.end(),[&](int id){return id&&s->fieldMenu.spells.at(id)[0]==name;});
   if(at!=list.end()){const auto index=int(at-list.begin());press(0x100000);while(s->fieldMenu.magic.cursor<index)press(0x40000);check(s->fieldMenu.magic.selectable.at(index),"Real learned spell must be castable: "+name);return;}
   press(0x80000);
  }
  throw std::runtime_error("Real learned spell missing: "+name);
 };
 select("Poisona");const int poisonSpell=s->fieldMenu.magic.spells.at(s->fieldMenu.magic.cursor);const int poisonCost=s->battlePersistent.magic.at(poisonSpell).view().u8(0x19);save("field-magic-list-120.ffs");
 press(0x100000);check(s->fieldMenu.state.view().i32(0x40)==2,"Poisona target selection");while(s->fieldMenu.state.view().i32(0x30)!=caster)press(0x80000);
 press(0x400000);check(diana().i32(0x11c)==initialMP&&(diana().u32(0x120)&1),"Target cancel preserves MP/status");press(0x100000);while(s->fieldMenu.state.view().i32(0x30)!=caster)press(0x80000);save("field-magic-target-120.ffs");
 tick(0x100000);check(s->fieldMenu.state.view().i32(0x40)==3&&!(diana().u32(0x120)&1)&&diana().i32(0x118)==initialHP&&diana().i32(0x11c)==initialMP-poisonCost,"Real Poisona must cure Poison and charge MP once");save("field-magic-poisona-120.ffs");tick();
 select("Cure");const int cureSpell=s->fieldMenu.magic.spells.at(s->fieldMenu.magic.cursor),cureCost=s->battlePersistent.magic.at(cureSpell).view().u8(0x19);press(0x100000);while(s->fieldMenu.state.view().i32(0x30)!=caster)press(0x80000);tick(0x100000);
 check(diana().i32(0x118)==diana().i32(0x1f0)&&diana().i32(0x11c)==initialMP-poisonCost-cureCost,"Real Cure must heal Diana and charge MP once");save("field-magic-cure-120.ffs");tick();
 const auto mp=diana().i32(0x11c);press(0x100000);check(s->fieldMenu.notice=="No effect."&&diana().i32(0x11c)==mp,"Full target must not consume MP");
 press(0x40000);check(s->fieldMenu.state.view().i32(0x2b4)==1,"Cure all-target toggle");press(0x10000);check(!s->fieldMenu.state.view().i32(0x2b4),"Cure single-target toggle");
 const auto fp=storyStateFingerprint(*s);const auto drawing=s->fieldMenu.presentation(party,s->battlePersistent,s->memberTables,money[0],[&](int id){return s->battleSystemMessage(id);},s->banks.inventory.get());check(!drawing.text.empty()&&storyStateFingerprint(*s)==fp,"Magic drawing must not change gameplay");
 check(s->actors->at(0).words==actor&&s->loop->trace().size()==trace&&s->banks.inventory->counts==inventory&&s->banks.inventory->slots==slots&&s->scene.money->wallets==money,"Magic must preserve suspended field/inventory/wallet owners");
 press(0x400000);press(0x400000);press(0x400000);check(s->fieldMenu.state.view().i32(0x10)==0,"Magic Back chain returns to main menu");press(0x400000);for(int i=0;i<25;++i)tick();check(s->canOpenFieldMenu(),"Magic must return to the controllable field");save("field-magic-return-120.ffs");
 const auto x=s->actors->at(0)[FieldActor::pixelX],y=s->actors->at(0)[FieldActor::pixelY];for(int i=0;i<10&&s->actors->at(0)[FieldActor::pixelX]==x&&s->actors->at(0)[FieldActor::pixelY]==y;++i)tick(0x10000);check(s->actors->at(0)[FieldActor::pixelX]!=x||s->actors->at(0)[FieldActor::pixelY]!=y,"Normal walking resumes after Magic");save("field-magic-walking-120.ffs");
 std::cout<<"REAL_CASTS Poisona="<<poisonSpell<<" cost="<<poisonCost<<" Cure="<<cureSpell<<" cost="<<cureCost<<" Diana HP="<<diana().i32(0x118)<<" MP="<<diana().i32(0x11c)<<" status="<<diana().u32(0x120)<<" frame="<<s->frame<<" map="<<s->mapId<<" generation="<<s->mapGeneration<<" state="<<storyStateFingerprint(*s)<<'\n';depletion(*s,root,caster,cureSpell);return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
