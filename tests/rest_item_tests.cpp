// Tent and Cottage (save-point items, FFOracle formats/field_use.md 3.1 / 3.3):
// selectable only with the Save command's enable bit and IsSaveEnabled; UseItem
// calls the item event, consumes the item and closes the menu.
#include "story_save.h"
#include "field_items.h"
#include "debug_profile.h"
#include "help_story_evidence.h"
#include <iostream>
#include <set>
using namespace seraph;
namespace {
void check(bool ok,const std::string& why){if(!ok)throw std::runtime_error(why);}
std::function<void(FieldStoryRuntime&)> configurer(std::shared_ptr<StoryMessages> messages) {
    return [messages](FieldStoryRuntime& s) {
        const auto width=[](const std::string& t){return int(t.size())*10;};auto* owner=&s;s.fieldStringWidth=width;
        s.scene.sentenceLayout=[owner,messages,width](int id,int w){return sentenceLines(fieldNameText(messages->records.at(id).text,owner->names),w,width);};
        s.scene.messageLayout=[owner,messages,width](int,int id,int w){const auto& m=messages->records.at(id);return FieldMessageContent{sentenceLines(fieldNameText(m.text,owner->names),w,width),fieldNameText(m.speaker,owner->names)};};
    };
}
struct Game {
    std::unique_ptr<FieldStoryRuntime> s;StoryJournal journal;
    void apply(const StoryInput& a){journal.append(a);check(!applyStoryInput(*s,a).service,"Unexpected field service");}
    void tick(std::uint32_t keys=0,bool confirm=false){StoryInput a;a.keys=keys;a.confirm=confirm;apply(a);}
    void kind(StoryInput::Kind k,int amount=0){StoryInput a;a.kind=k;a.amount=amount;apply(a);}
    BattleImageView menu(){return s->fieldMenu.state.view();}
    int count(int item){const auto& bag=*s->banks.inventory;return bag.counts.at(bag.activeBag).at(std::size_t(item));}
    void open(StoryInput::Kind profile){
        check(s->canOpenFieldMenu(),"Menu needs an idle field");kind(profile);
        for(int i=0;i<60&&(!s->fieldMenu.active()||menu().i32(4)!=1);++i)tick();
        check(s->fieldMenu.active()&&s->fieldMenu.itemsEnabled,"Party menu did not open");
    }
    void openItems(){
        for(int i=0;i<10&&menu().i32(0x20)!=2;++i){const int at=menu().i32(0x20);tick((at/2!=1?(at/2<1?0x80000U:0x20000U):(at%2?0x10000U:0x40000U))|fieldMenuGridInput);tick();}
        check(menu().i32(0x20)==2,"Could not select Items");tick(0,true);tick();
        check(menu().i32(0x10)==3,"Item screen did not open");
    }
    void cursorTo(int item){
        const auto& bag=*s->banks.inventory;const auto& slots=bag.slots.at(bag.activeBag);
        const int target=int(std::find(slots.begin(),slots.end(),item)-slots.begin());check(target<menu().i32(0x2c8),"Item is not in the bag list");
        for(int i=0;i<700&&menu().i32(0x28)!=target;++i){const int at=menu().i32(0x28);tick(target-at>=2?0x80000U:target>at?0x40000U:at-target>=2?0x20000U:0x10000U);tick();}
        check(menu().i32(0x28)==target,"Could not reach the item");
    }
    void close(){for(int i=0;i<8&&s->fieldMenu.active();++i){tick(0x400000U);tick();}for(int i=0;i<60&&!s->canOpenFieldMenu();++i)tick();check(s->canOpenFieldMenu(),"Menu did not return field control");}
};
}
int main(int argc,char** argv) {
    try {
        check(argc==2,"Expected the asset directory");const std::filesystem::path root=argv[1];
        const auto configure=configurer(std::make_shared<StoryMessages>(storyMessages(Bytes::load(root/"msg0.msd"),1)));
        Game g;g.s=std::make_unique<FieldStoryRuntime>(root);configure(*g.s);
        // Established opening route to the first controllable world-map frame.
        const std::set<unsigned> opening{533,700,800,1360,2000,2200,3000,3200,3600,3800,4000,4200},menuFrames{4488,4510,4686,4708,4862,4884};
        bool named=false,scrolled=false;
        while(g.s->frame<7866) {
            const auto frame=g.s->frame;auto& s=*g.s;
            if(s.scene.nameInput.active&&s.scene.nameInput.stage==1&&!named){StoryInput e;e.kind=StoryInput::Kind::name;e.text="SERAPH";g.apply(e);named=true;}
            if(s.scene.helpInput.active&&s.scene.helpInput.stage==1&&!scrolled){StoryInput e;e.kind=StoryInput::Kind::scroll;e.amount=72;g.apply(e);scrolled=true;}
            const bool confirm=opening.count(frame)||menuFrames.count(frame)||(s.battleSceneEnd.completed&&frame>=5040U&&frame%120==0);
            g.tick(confirm?0x100000U:0U,confirm);
        }
        check(worldMapInputReady(*g.s),"Route did not reach the world map");
        g.kind(StoryInput::Kind::debugProfileSolNacht);
        auto& s=*g.s;int tent=0,cottage=0;
        for(const auto& [id,item]:s.battlePersistent.items){const auto v=item.view();
            if((v.u16(0x20)&0x39U)==0x38U&&v.u16(0x1a)){if(v.u8(0x18)==10)tent=id;if(v.u8(0x18)==11)cottage=id;}}
        check(tent&&cottage,"Retail Tent and Cottage records (use categories 10 and 11)");
        const auto tentView=s.battlePersistent.items.at(tent).view(),cottageView=s.battlePersistent.items.at(cottage).view();
        check(tentView.u16(0x1a)==1&&cottageView.u16(0x1a)==2,"Tent / Cottage item events 0 / 1");
        check(fieldItemSelectable(tentView,false,true,true)&&!fieldItemSelectable(tentView,false,true,false)&&!fieldItemSelectable(tentView,false,false,true),"IsItemSelect save-point rule");
        const int tents=g.count(tent),cottages=g.count(cottage);check(tents>0&&cottages>0,"Debug bag holds both items");
        // 1. The earlier Job profile keeps its historical behaviour: unavailable, nothing consumed.
        g.open(StoryInput::Kind::fieldMenuJob);g.openItems();g.cursorTo(tent);g.tick(0,true);g.tick();
        check(s.fieldMenu.active()&&!s.fieldMenu.notice.empty()&&g.count(tent)==tents,"Job-profile menu changed its Tent behaviour");g.close();
        // 2. Without the save permission (a town): refused, nothing consumed, menu stays.
        g.open(StoryInput::Kind::fieldMenuRest);check(s.fieldMenu.restItemsEnabled&&s.fieldMenu.saveAllowed,"World map must allow saving");
        const auto mapBefore=s.mapId;
        {g.openItems();g.cursorTo(tent);auto probe=s.fieldMenu.saveAllowed;s.fieldMenu.saveAllowed=false; // As in a town: the eligibility common said no.
            const auto frameBefore=s.frame;StoryInput a;a.confirm=true;check(!applyStoryInput(s,a).service,"service");
            (void)frameBefore;check(s.fieldMenu.active(),"Refused Tent closed the menu");check(g.count(tent)==tents,"Refused Tent was consumed");check(!s.fieldMenu.notice.empty(),"Refused Tent gave no notice");
            // That probe frame is not journaled as allowed; rebuild the journaled state exactly.
            s.fieldMenu.saveAllowed=probe;g.journal.append(a);}
        // 3. Damage the party (test-only), then use the Tent through the menu.
        std::vector<int> party;for(int id:s.scene.partyMembers->ids())if(id!=-1)party.push_back(id);
        for(int id:party){auto m=s.battlePersistent.members.at(id).view();m.put32(0x118,1);m.put32(0x11c,0);}
        g.tick(0,true);
        check(g.count(tent)==tents-1,"Tent was not consumed exactly once");
        std::string stop;unsigned frames=0;
        try{for(;frames<1200&&(s.fieldMenu.active()||!s.canOpenFieldMenu());++frames)g.tick(frames%40==20?0x100000U:0U,frames%40==20);}catch(const Unsupported& e){stop=e.what();}
        check(stop.empty(),"Tent event stopped: "+stop);
        check(!s.fieldMenu.active()&&s.canOpenFieldMenu()&&s.mapId==mapBefore,"Tent did not return field control on the same map");
        // Retail item event 0 (common 265): status repair, then +1000 HP and +100 MP for every slot.
        for(int id:party){const auto m=s.battlePersistent.members.at(id).view();
            check(m.i32(0x118)==std::min(1001,m.i32(0x1f0))&&m.i32(0x11c)==std::min(100,m.i32(0x1f4)),"Tent did not add 1000 HP / 100 MP to member "+std::to_string(id)+": HP "+std::to_string(m.i32(0x118))+"/"+std::to_string(m.i32(0x1f0))+" MP "+std::to_string(m.i32(0x11c))+"/"+std::to_string(m.i32(0x1f4)));}
        std::cout<<"Tent (item "<<tent<<"): refused without save permission; consumed once; event 0 ran "<<frames<<" frames; +1000 HP / +100 MP for "<<party.size()<<" members\n";
        // 4. Cottage.
        for(int id:party){auto m=s.battlePersistent.members.at(id).view();m.put32(0x118,1);m.put32(0x11c,0);}
        g.open(StoryInput::Kind::fieldMenuRest);g.openItems();g.cursorTo(cottage);g.tick(0,true);
        check(g.count(cottage)==cottages-1&&g.count(tent)==tents-1,"Cottage was not consumed exactly once");
        frames=0;try{for(;frames<1200&&(s.fieldMenu.active()||!s.canOpenFieldMenu());++frames)g.tick(frames%40==20?0x100000U:0U,frames%40==20);}catch(const Unsupported& e){stop=e.what();}
        check(stop.empty(),"Cottage event stopped: "+stop);
        for(int id:party){const auto m=s.battlePersistent.members.at(id).view();check(m.i32(0x118)==m.i32(0x1f0)&&m.i32(0x11c)==m.i32(0x1f4),"Cottage (FullHeal) did not restore the party");}
        std::cout<<"Cottage (item "<<cottage<<"): consumed once; event 1 ran "<<frames<<" frames; party restored\n";
        std::cout<<"REST_ITEMS: pass (frame "<<s.frame<<", RNG draws "<<s.randomDraws<<")\n";return 0;
    }catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}
}
