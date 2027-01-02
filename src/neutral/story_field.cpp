#include "story_field.h"
#include "../effect_sine_table.h"
#include "../field_actor_appearance.h"
#include "../field_auto.h"
#include "../field_camera.h"
#include "../field_dialog_control.h"
#include "../field_help.h"
#include "../field_map_name.h"
#include "../field_poison.h"
#include "../field_walk.h"
#include <algorithm>
#include <climits>
#include <stdexcept>
#include <utility>

namespace seraph::neutral {
namespace {
using A=FieldActor;
constexpr int english=1;
constexpr std::uint32_t acceptKey=0x100000U,upKey=0x20000U,downKey=0x80000U;
constexpr int firstEffectImage=0x4000; // of the numbers the shared resources know pictures of effects by; above every sheet of a person
const ScenarioStart& first(const std::vector<ScenarioStart>& all){
    if(all.empty())throw std::runtime_error("The module's story has no chapter to begin with.");
    return all.front();
}
Bytes kindsOfAnimation(const Bytes& start) {
    const auto begin=start.le32(0x38),end=start.le32(0x3c);
    if(end<begin)throw std::runtime_error("The module's story is damaged: its kinds of animation.");
    start.require(begin,end-begin);
    return {{start.data.begin()+std::ptrdiff_t(begin),start.data.begin()+std::ptrdiff_t(end)}};
}
void bindAnimation(StoryAnimation& b,std::shared_ptr<const BattleAnimation> data,std::vector<int> textures,int sequence,unsigned rate=16) {
    b.release();b.data=std::move(data);b.textures=std::move(textures);b.clock.select(sequence,rate);
}
// The box around every key and part, whatever flips or turns there is [HIGH: src/field_story.cpp, animeRect].
std::array<int,4> animeRect(const BattleAnimation& data) {
    int x=INT32_MAX,y=INT32_MAX,right=INT32_MIN,bottom=INT32_MIN;
    for(const auto& k:data.sequences.at(0).keys)for(const auto& p:k.parts){
        if(p.sprite<0||std::size_t(p.sprite)>=data.frames.size())continue;
        const auto& f=data.frames[std::size_t(p.sprite)];
        if(f.texture>data.imageReferences.size())continue;
        x=std::min(x,p.x);y=std::min(y,p.y);right=std::max(right,p.x+int(f.width));bottom=std::max(bottom,p.y+int(f.height));
    }
    if(x==INT32_MAX)throw Unsupported("Far animation has no rectangle");
    return {x,y,right-x,bottom-y};
}
}

// ------------------------------------------------------------------ songs
StorySongs::StorySongs(std::filesystem::path moduleFolder,const Tables& tables):folder_(std::move(moduleFolder)) {
    const auto* t=tables.find("songs");
    if(!t)return;
    const auto *number=t->find("number"),*file=t->find("file"),*repeats=t->find("repeats");
    if(!number||!file||file->kind!=ColumnKind::text)return;
    for(std::size_t row=0;row<t->rows;++row)songs_[int(number->number(row))]={file->text(row),!repeats||repeats->number(row)!=0};
}
bool StorySongs::playing(unsigned frame) const {
    if(clock_.id<=0||(clock_.stoppedAt&&frame>=*clock_.stoppedAt))return false;
    const std::pair key{clock_.bank,clock_.id};
    auto known=lengths_.find(key);
    if(known==lengths_.end()){
        const auto song=songs_.find(number(clock_.bank,clock_.id));
        const auto file=song==songs_.end()||song->second.file.empty()?std::filesystem::path{}:folder_/"music"/song->second.file;
        std::optional<unsigned> length;
        std::error_code none;
        // A song that comes round never ends. One that cannot be heard is over at once, so that nobody waits for it.
        if(!std::filesystem::is_regular_file(file,none)||file.extension()!=".ogg")length=0;
        else if(!song->second.repeats)length=fieldVorbisFrames(Bytes::load(file));
        known=lengths_.emplace(key,length).first;
    }
    return !known->second||frame-clock_.started<*known->second;
}

// ------------------------------------------------------------------ what the machine asks for
std::shared_ptr<FieldEffects> StoryField::effects() const {
    // What effects there are, and how long each layer of them lasts: the machine waits for them. They are not drawn yet.
    struct Book {std::shared_ptr<const Bytes> effects,motions;std::map<std::pair<int,int>,std::shared_ptr<const EffectData>> known;};
    auto book=std::make_shared<Book>();
    book->effects=files_.bytes("effects");book->motions=files_.bytes("motions");
    auto out=std::make_shared<FieldEffects>([book](int bank,int entry)->std::shared_ptr<const EffectData> {
        auto& data=book->known[{bank,entry}];
        if(!data)data=std::make_shared<const EffectData>(effectData(*book->effects,unsigned(bank),unsigned(entry)));
        return data;
    },[book](int bank,int entry){return battleAnimation(*book->motions,unsigned(bank),unsigned(entry)).imageReferences;});
    out->language=english;
    out->sine=&originalEffectSineTable;
    return out;
}
StoryField::StoryField(const Module& module,const Rules& rules,Game& theGame,std::uint32_t seed)
    :banks(0),scene(*StoryFiles(module.folder,module.tables).bytes("rules")),
     people(module,rules,theGame,scene.money.emplace()),
     resources([this](const std::string& what,int id,int variant) {
         if(id>=firstEffectImage)return FieldImage{{1,1,std::vector<std::uint8_t>(4)},{},{},{}};
         return files_.picture(what,id,variant,true);
     }),songs(module.folder,module.tables),
     module_(module),rules_(rules),game_(theGame),files_(module.folder,module.tables),
     constants_(*files_.bytes("rules")),characterData_(*files_.bytes("figures")),resourceData_(*files_.bytes("views")),
     random_(seed) {
    const auto start=files_.bytes("start");
    chapters_=scenarioStarts(*start);
    types_=kindsOfAnimation(*start);
    banks=scenarioFieldBanks(first(chapters_),0);
    banks.language=english;banks.story=0;
    systemWords_.reserve(1024);
    for(auto& row:files_.words(4,1,english))systemWords_.push_back(std::move(row[0]));
    for(auto& row:files_.words(0x1c,2,english))itemNames_.push_back(std::move(row[0]));
    const auto system=files_.bytes("system");
    names.defaults=fieldMemberNames(*system,english);names.members=names.defaults;
    mapNames=fieldMapNames(*system,english);
    scene.helpCatalog=fieldHelpCatalog(*system,english);
    resources.loadSystemNumberImage();
    meetMachine();
}
StoryField::~StoryField()=default;
int StoryField::random(int bound) {
    if(bound<0)throw Unsupported("The story asks for a number below nothing");
    if(!bound)return 0; // and draws none
    ++randomDraws;
    return int((random_()&0x7fffffffU)%unsigned(bound));
}
int StoryField::controlPosition() const {
    const auto& group=people.line();
    const auto found=std::find_if(group.begin(),group.end(),[](int who){return who!=-1;});
    return found==group.end()?0:int(found-group.begin());
}
std::string StoryField::itemName(int item) {
    if(item<0||std::size_t(item)>=itemNames_.size())throw Unsupported("The story names a thing the module does not have");
    return itemNames_[std::size_t(item)];
}
std::string StoryField::storyText(const std::string& text) {
    return fieldNameText(text,names,[this](int index){return banks.variable(2,index);},[this](int index){return itemName(index);});
}
FieldMessageContent StoryField::layout(int bank,int id,int width) {
    const auto measure=messageLetters?messageLetters(width):scene.choiceMeasure;
    if(bank==0){
        const auto& record=words_.records.at(std::size_t(id));
        return {sentenceLines(storyText(record.text),width,measure,false),storyText(record.speaker)};
    }
    const FieldSystemTextReferences refs{[this](int index){return banks.variable(2,index);},[this](int index){return itemName(index);}};
    return {sentenceLines(fieldSystemText(systemMessage(id),names,refs),width,measure,false),{}};
}
std::string StoryField::mapName() const {
    return work.mapNameEnabled&&work.mapNameId>=0&&std::size_t(work.mapNameId)<mapNames.size()?mapNames[std::size_t(work.mapNameId)]:std::string{};
}
std::string StoryField::said(int message) {
    return message>=0&&std::size_t(message)<words_.records.size()?storyText(words_.records[std::size_t(message)].text):std::string{};
}
std::string StoryField::shopTitle() {return said(shop_.title);}
// Every service the event loop knows, as Dimensions' own driver gives them [HIGH: src/field_story.cpp, the constructor and tick].
void StoryField::meetMachine() {
    banks.inventory=people.bags;
    scene.names=&names;
    scene.effects=effects();
    scene.actorPalette=&resources.palette;
    scene.choiceMeasure=[](const std::string& text){return int(text.size())*10;}; // until somebody who draws letters says better
    scene.sentenceLayout=[this](int id,int width) {
        return sentenceLines(storyText(words_.records.at(std::size_t(id)).text),width,scene.choiceMeasure,false);
    };
    scene.messageLayout=[this](int bank,int id,int width){return layout(bank,id,width);};
    scene.nameText=[this](int id,const FieldNames&){return storyText(words_.records.at(std::size_t(id)).text);};
    // --- the party, by the module's rules
    scene.addItem=[this](int item,int amount){people.add(item,amount);};
    scene.equipItem=[this](bool force,int place,int who,int item){people.equip(force,place,who,item);};
    scene.partyMembers=FieldPartyMembers{[this]{return people.line();},[this](unsigned slot)->MemberStatusImage* {
        const int who=people.line().at(slot);
        return who==-1?nullptr:people.member(who);
    }};
    scene.partyTable=FieldPartyTable{[this]()->std::array<int,8>& {return people.line();},[this](int who){return people.member(who);},[this](int position){setControlMember(position);}};
    scene.partyMemory=[this](unsigned flags,int which,int value){people.remember(flags,which,value);};
    scene.progression=&people.records;
    scene.setMemberLevel=[this](MemberStatusImage& member,int level,bool exactly){people.level(member.view().i8(0x30),level,exactly);};
    scene.changeMemberJob=[this](MemberStatusImage& member,int job){people.change(member.view().i8(0x30),job);};
    scene.refreshLearnedAbility=[](MemberStatusImage&,bool){}; // what is learned is read from the records (StoryPeople::take)
    scene.mergePartyData=[this]{people.unite();};
    scene.memberAppearance=[this](int who,int animation,int image){
        auto v=people.member(who)->view();
        v.put8(0xb9,std::uint8_t(animation));v.put16(0xb6,std::uint16_t(std::int16_t(std::int8_t(std::uint8_t(image)))));
        // The original compares a place of the party with who is led; so does this [HIGH: src/field_story.cpp, memberAppearance].
        const auto& group=people.line();
        const auto found=std::find(group.begin(),group.end(),who);
        const int position=controlPosition();
        if((found==group.end()?-1:int(found-group.begin()))==group[unsigned(position)])setControlMember(position);
    };
    scene.partyConfig=[this](unsigned flags,int side,int bag){
        if((flags&1)&&(side<0||side>=int(people.sides.groups.size())))throw Unsupported("The story leads a party there is none of");
        if((flags&2)&&(bag<0||bag>=int(people.bags->counts.size())))throw Unsupported("The story carries a bag there is none of");
        if(flags&1){people.lead(side);setControlMember(controlPosition());}
        if(flags&2)people.carry(bag);
    };
    names.memberChanged=[](int,const std::string&){};
    banks.memberReferences=std::make_shared<FieldMemberReferences>();
    banks.memberReferences->member=[this](int who)->const MemberStatusImage& {return *people.member(who);};
    banks.memberReferences->party=[this]{return people.line();};
    banks.memberReferences->sharedAbilities=[this]()->const std::array<std::uint8_t,16>& {return people.records.sharedAbilities.at(people.records.bagSide);};
    banks.itemReferences=std::make_shared<FieldItemReferences>();
    banks.itemReferences->item=[this](int id)->const BattleItemImage& {
        // Of a thing the scripts read its kind, price, use, elements, what it raises and who may wear it [HIGH: src/field_member_reference.cpp].
        auto& items=people.records.items;
        const auto known=items.find(id);
        if(known!=items.end())return known->second;
        const auto& t=module_.tables.table("items");
        if(id<0||std::size_t(id)>=t.rows)throw Unsupported("The story asks for a thing the module does not have");
        const auto of=[&](const char* column){const auto* c=t.find(column);return c?c->number(std::size_t(id)):0;};
        auto v=items[id].view();
        v.put8(0x10,std::uint8_t(of("item_type")));v.put32(0x14,std::uint32_t(of("price")));v.put8(0x18,std::uint8_t(of("use_category")));v.put8(0x31,std::uint8_t(of("race")));
        constexpr const char* elements[]{"element","elem_half","elem_null","elem_absorb"};
        for(unsigned i=0;i<4;++i)v.put8(0x28+i,std::uint8_t(of(elements[i])));
        constexpr const char* raised[]{"primary_stat","accuracy","mdef","mevade","str_bonus","spd_bonus","vit_bonus","int_bonus","mnd_bonus"};
        for(unsigned i=0;i<9;++i)v.put16(0x38+2*i,std::uint16_t(of(raised[i])));
        v.put32(0x5c,std::uint32_t(of("job_mask")));
        return items.at(id);
    };
    // --- the map
    banks.partyReferences=std::make_shared<FieldPartyReferences>();
    banks.partyReferences->map=&mapId;
    banks.partyReferences->dungeon=&scene.dungeon;
    banks.partyReferences->game=[this](const std::string& name,int arg) {
        const auto& group=people.line();
        if(name=="GameClass::GetPartyMemberID")return group.at(std::size_t(arg));
        if(name=="GameClass::GetControlMemberPos"){
            const auto found=std::find(group.begin(),group.end(),controlMember);
            return found!=group.end()?int(found-group.begin()):controlPosition();
        }
        if(name=="GameClass::GetMemberNum")return int(std::count_if(group.begin(),group.end(),[](int who){return who!=-1;}));
        if(name=="GameClass::IsLearnJob")return unsigned(arg)<20?int((people.records.learnedJobs>>unsigned(arg))&1U):0;
        if(name=="GameClass::GetMemory")return people.records.recollect.at(std::size_t(arg));
        if(name=="GameClass::IsLearnMagicGlobal")
            return int(fieldSharedMagicLearned(people.records.sharedMagic.at(people.records.bagSide),arg));
        if(name=="GameClass::GetMoney")return int(scene.money->wallets.at(scene.money->side));
        throw Unsupported("The story asks the party for "+name);
    };
    banks.randomReference=[this](std::int32_t bound){return random(bound);};
    banks.encounterRatioReference=[this](std::int32_t ratio){return game_.peace?0:ratio;};
    banks.encounterReference=[this](int area,int element) {
        if(!banks.map)throw Unsupported("The story asks who waits on a map before there is one");
        return fieldEncounterReference(*banks.map,area,element);
    };
    const auto there=[this](const std::vector<FieldCollisionActor>& collision,FieldCell cell){
        return fieldAppearingEventAt(local,collision,cell,[this](const FieldEvent& e){return fieldEventAppears(e,banks);});
    };
    banks.mapPositionReference=[this,there](int type,std::uint32_t packed) {
        if(type==1){
            const auto event=there(actors->collision(map,chipAttributes),{int((packed>>20)&15),int(packed&255),int((packed>>8)&255)});
            return event?event->id:-1;
        }
        return int(fieldMapPositionReference(map,chipAttributes,type,packed));
    };
    banks.battleReferences=&battle;banks.battleConstants=&constants_;
    banks.heldKeyReference=[this]{return scene.heldKeys.value_or(0);};
    banks.scriptKeyReference=[this](int index){return index==1?scriptKeys_.trigger:scriptKeys_.repeat;};
    banks.sceneEffectReference=[this]{return scene.sceneEffectActive();};
    banks.scriptButtonReference=[this]()->std::int32_t {return scene.pushedScriptButton.value_or(-1);};
    banks.saveSceneResultReference=[]()->std::int32_t {return 0;}; // the page for saving has no way to say "not saved" to a script
    banks.eventActiveReference=[this](const FieldBanks& read,int id){return loop->eventActiveState(read,id,scene.controlEventId);};
    banks.eventReference=[this](const FieldBanks& read,int id,int type,int index){return loop->eventReference(read,id,type,index,scene.controlEventId,&resources);};
    banks.passFlagsReference=[this,there](std::size_t slot,int layer,int x,int y)->std::uint32_t {
        const auto& a=actors->slots().at(slot);
        std::optional<FieldActorRect> rectangle;
        if(a[A::pattern]==2){const auto& h=local.at(std::size_t(a[A::eventIndex])).header;rectangle=FieldActorRect{h[2],h[3],h[4],h[5]};}
        auto snapshot=actors->collision(map,chipAttributes);snapshot.at(slot).cell={layer,x,y};
        const auto events=[&](FieldCell cell){return there(snapshot,cell);};
        return fieldActorPassFlags(map,a,{layer,x,y},15,rectangle,[&](unsigned d){return fieldMovePass(map,chipAttributes,snapshot,slot,0,d,events);});
    };
    FieldActorServices services;
    services.command=[this](FieldActor& a,int command) {
        if(command==0x90)fieldActorKeyboardCommand(a,characterAnimations.at(std::size_t(a[A::slot])).clock,command,constants_,types_);
        else fieldAppearanceCommand(a,command,constants_,types_,[this](unsigned slot,int seq,unsigned rate,bool preserve){characterAnimations.at(slot).clock.select(seq,rate,preserve);});
    };
    services.random=[this](int bound){return random(bound);};
    actors=std::make_unique<FieldActors>(constants_,resources,std::move(services));
    banks.partyReferences->player=&actors->at(0);
    scene.effects->field.emplace(EffectFieldScene{*actors,map,scroll,work.shake});
    scene.effects->acquireTexture=[this](const EffectImageKey& key){
        if(key.bank==EffectImageKey::characterBank)return resources.acquireCharacterEffectImage(key.entry);
        // Only the places of the pictures are kept, as a change of colours counts them; none is read or drawn yet.
        const auto packed=(unsigned(key.bank+1)<<24)|unsigned(key.entry)|(unsigned(key.variant)<<16);
        const auto number=effectImages_.emplace(packed,firstEffectImage+0x200+int(effectImages_.size())).first->second;
        return resources.acquireCharacterEffectImage(number);
    };
    actorCommands_=std::make_unique<FieldActorCommands>(FieldActorCommands{*actors,constants_,types_,map,chipAttributes,
        [this](std::size_t i)->FieldActorAnimationState& {return characterAnimations.at(i).clock;},
        [this,there](FieldCell cell){return there(actors->collision(map,chipAttributes),cell);},
        [this](int bound){return random(bound);}});
    actorCommands_->passiveContacts=&scene.nextFrameTriggers;
    scene.actorCommands=actorCommands_.get();
    scene.actorAppearance=[this](const FieldService& service){
        const auto& args=service.arguments;
        FieldActorAppearanceServices owner;
        const auto look=[](const MemberStatusImage& m){const auto v=m.view();return FieldActorAppearance{v.u8(0xb9),v.i16(0xb6),v.u8(0xb8),0};};
        owner.member=[this,look](int who){return look(*people.member(who));};
        owner.partyMember=[this,look](int slot){
            const auto* m=slot<0||slot>=8?nullptr:scene.partyMembers->member(unsigned(slot));
            if(!m)throw Unsupported("The story shows somebody of the party where nobody stands");
            return look(*m);
        };
        owner.loadImage=[this](unsigned slot,int id,int palette){actors->setAppearanceImage(slot,id,palette);};
        owner.resetCommand=[this](unsigned slot){fieldActorKeyboardCommand(actors->at(slot),characterAnimations.at(slot).clock,0x90,constants_,types_);};
        owner.bindAnimation=[this](unsigned slot){if(actors->at(slot)[A::header40]<0)throw Unsupported("Somebody is shown without an animation");bindCharacter(slot);};
        owner.defaultImage=[this](unsigned slot){
            if(slot==0){
                for(unsigned i=0;i<8;++i)if(const auto* m=scene.partyMembers->member(i)){const auto v=m->view();return std::array<int,2>{v.i16(0xb6),v.u8(0xb8)};}
                throw Unsupported("The story shows the one who leads, and nobody does");
            }
            const auto id=actors->at(slot)[A::id];
            const auto e=std::find_if(local.begin(),local.end(),[&](const auto& one){return one.id()==id;});
            if(e==local.end())throw Unsupported("The story shows somebody as they were, who is no event of the map");
            return std::array<int,2>{e->header[43],e->header[45]}; // the original compares these bytes, not the picture's whole number
        };
        changeFieldActorAppearance(*actors,resources,unsigned(args.at(0)),unsigned(args.at(1)),{args.at(2),args.at(3),args.at(4),args.at(5),args.at(6)},owner);
    };
    scene.view={actors.get(),&map,&lookActorSlot,&work.selection,&constants_,&work.miniMapMode,&work.nextMiniMapMode};
    scene.view.mapReferences=&banks.map;
    scene.layerScrollSpeed=[this](unsigned layer,int x,int y){scroll.at(layer).speed4096={x,y};};
    scene.moveTimer=[this]{fieldMoveTimer(banks.timer,std::int32_t(constants_.be32(0x5f)));};
    scene.movePlayer=[this](int to,int layer,int x,int y,int facing){actors->setCharaPosition(0,layer,x,y,facing);mapId=to;};
    scene.shake=&work.shake;
    scene.shakeHelpers.random=[this](int bound){return random(bound);};
    // --- what is said and heard
    scene.messageConstants=&constants_;
    scene.showMapName=[this](bool replace,int id){fieldShowMapName(work.mapNameEnabled,work.mapNameId,replace,id);};
    scene.dialogueControl=[this](unsigned opcode,int operand){
        if(opcode==0x30)fieldSetMessageSkipMode(work.messageSkipMode,unsigned(operand));
        else fieldResetMessageMode(work.messageSkipMode,work.mapNameEnabled,scene.message);
    };
    scene.observeMusic=[this](int bank,int id,bool restart){
        songs.reserve(bank,id,frame,restart);
        if(!bank)songNow_=id;
    };
    scene.observeMusicFade=[this](const FieldBgmFade& fade){songs.fade(fade,frame);};
    scene.musicPlaying=[this]{return songs.playing(frame);};
    scene.resetTextboxClock=[this]{modeWork.textboxFrames=0;};
    scene.scriptButtons.emplace();scene.bgmFade.emplace();
    scene.saveSceneOwned=true;scene.connect.emplace();
    scene.prepareShop=[this](FieldShopDefinition shop){shop_=std::move(shop);};
    // --- fights
    scene.battle=&battle;
    scene.formationSource.load=[]{};
    scene.formationSource.get=[file=files_.bytes("fights")]()->const Bytes& {return *file;};
    scene.formationSource.release=[]{};
    scene.heldKeys=0;scene.eventMode=FieldEventMode{0x20000,0x20000};scene.mapChange=FieldMapChange{true};
}
Bytes StoryField::readMap(int id) const {
    const auto e=std::find_if(index_.begin(),index_.end(),[&](const auto& row){return row.mapId==id;});
    if(e==index_.end())throw Unsupported("Chapter "+std::to_string(loadedChapter_)+" of the story has no map "+std::to_string(id));
    return mapPackChunk(*files_.bytes("place",loadedChapter_,int(e->pack)),*e);
}
void StoryField::loadChapter(int chapter,int destination) {
    if(chapter==loadedChapter_)return;
    if(chapter<0||std::size_t(chapter)>=chapters_.size()||!files_.has("places",chapter))
        throw Unsupported("The module's story has no chapter "+std::to_string(chapter));
    auto index=mapPackIndex(*files_.bytes("places",chapter));
    if(std::none_of(index.begin(),index.end(),[=](const auto& row){return row.mapId==destination;}))
        throw Unsupported("Chapter "+std::to_string(chapter)+" of the story has no map "+std::to_string(destination));
    if(loadedChapter_>=0)banks.resetForStoryLoad(chapters_[std::size_t(chapter)].metadata[7]);
    banks.messageBank=chapter;
    index_=std::move(index);
    words_=storyMessages(*files_.bytes("words",chapter),english);
    loadedChapter_=chapter;
}
void StoryField::loadCommon() {
    if(commonChapter_==loadedChapter_)return;
    common_=fieldEvents(readMap(constants_.sbe16(0x8d)));
    commonChapter_=loadedChapter_;
}
void StoryField::releaseProcess() {
    scene.scriptButtons->fill({});
    map.layers.clear();for(auto& c:chipAttributes)c.clear();mapBytes_.data.clear();
    work.miniMapMode=work.nextMiniMapMode=0;
    if(loop){observers_|=loop->appearanceObservers();loop->release();}
    local.clear();
    for(auto& a:characterAnimations)a.release();
    for(auto& f:farAnimations)f.reset();
    background.reset();
    if(scene.screenFilter)scene.screenFilter->kind=0;
    scene.message={};scene.message.words[FieldMessage::flags]=6;
    scene.yesNo={};
    scene.sentences={};
    scroll.clear();
}
// ------------------------------------------------------------------ the map, and who walks on it
// As Dimensions' own driver does it, step for step [HIGH: src/field_story.cpp, initInit to moveView].
void StoryField::initInit() {
    releaseProcess();
    actors->disposeImagesForMapInit();
    resources.disposeResourceImages();
    work.selection={};
    work.selection[0]=(unsigned(constants_.u8(0xa5))<<24)|(unsigned(constants_.u8(0xa6))<<16)|(unsigned(constants_.u8(0xa7))<<8)|255U;
    work.selection[12]=constants_.u8(0x9c);work.selection[17]=std::uint32_t(constants_.sbe16(0xa3));
    for(auto& f:farAnimations) f=std::make_unique<StoryAnimation>();
    work.farWork={};
    background=std::make_unique<StoryAnimation>();work.background={};
    // InitScrollInfo iterates the released layer count (zero). InitScroll
    // allocates the destination's array later during LoadMap.
    if(!map.layers.empty()) throw std::logic_error("InitScrollInfo after ReleaseMap");
    if(scene.screenFilter)scene.screenFilter->kind=0;
    work.messageSkipMode=false;
    work.select={};
    scene.sentences={};
    scene.effects->resetForFieldInit();
    work.shake={};work.shake[0]=-1;
    loadShadow();
}
std::shared_ptr<const BattleAnimation> StoryField::resourceParent(unsigned entry) {
    if(entry>=resourceData_.le32(0)) throw Unsupported("Field resource animation outside parent table");
    if(resourceParents_.empty()) resourceParents_.resize(resourceData_.le32(0));
    auto& parent=resourceParents_.at(entry);
    if(!parent) parent=std::make_shared<BattleAnimation>(fieldAnimation(resourceData_,entry));
    return parent;
}
void StoryField::loadShadow() {
    auto parent=resourceParent(constants_.u8(9));
    const int first=resources.loadResourceImage(constants_.u8(7),0);
    if(first<0) throw Unsupported("Shadow resource image registry exhausted");
    for(unsigned i=0;i<64;++i) bindAnimation(shadows[i],parent,{111+first},1);
    const int player=resources.loadResourceImage(constants_.u8(8),0);
    if(player<0) throw Unsupported("Player shadow resource registry exhausted");
    bindAnimation(shadows[64],parent,{111+player},2);
}
std::vector<int> StoryField::bindFieldResourceImages(const BattleAnimation& parent,int palette) {
    std::vector<int> textures;
    for(const auto& ref:parent.imageReferences) {
        const int image=resources.loadResourceImage(ref[1],palette);
        if(image<0) throw Unsupported("Field backdrop resource image registry exhausted");
        textures.push_back(111+image);
    }
    return textures;
}
void StoryField::loadFar(int entry,int palette) {
    auto parent=resourceParent(unsigned(entry));
    if(parent->sequences.size()>farAnimations.size()) throw Unsupported("Far animation exceeds original three controllers");
    const auto textures=bindFieldResourceImages(*parent,palette);
    for(unsigned i=0;i<parent->sequences.size();++i) bindAnimation(*farAnimations[i],parent,textures,int(i));
    const auto rect=animeRect(*parent);std::copy(rect.begin(),rect.end(),work.farWork.begin()+2);
}
void StoryField::loadBackground(int entry,int palette,int speedX,int speedY) {
    auto parent=resourceParent(unsigned(entry));
    const auto rect=animeRect(*parent);
    if(rect[2]<=0||rect[3]<=0)throw Unsupported("Field background animation has an empty rectangle");
    bindAnimation(*background,parent,bindFieldResourceImages(*parent,palette),0);
    work.background={speedX,speedY,rect[0],rect[1],rect[2],rect[3],0,0};
}
void StoryField::bindCharacter(unsigned i) {
    const auto& a=actors->at(i);int entry=a[A::header40];if(entry>=int(characterData_.le32(0))) entry=1;
    auto parent=std::make_shared<BattleAnimation>(fieldAnimation(characterData_,unsigned(entry)));
    bindAnimation(characterAnimations[i],std::move(parent),{44+a[A::image]},a[A::anime],constants_.u8(0x4a+std::size_t(a.words[11])));
}
void StoryField::setControlMember(int position) {
    const auto& group=people.line();
    if(position<0 || position>=8 || group[unsigned(position)]==-1) return;
    controlMember=group[unsigned(position)];
    const auto found=people.records.members.find(controlMember);
    if(found==people.records.members.end()) throw Unsupported("Control member lacks persistent status ownership");
    // Original guards both the image and animation refresh, not just texture load.
    if(!actors || actors->at(0)[A::id]==-1 || characterData_.data.empty() || (actors->at(0)[A::flags]&0x8000)) return;
    const auto appearance=found->second.view();
    actors->setControlImage(appearance.i16(0xb6),appearance.u8(0xb8),appearance.u8(0xb9));
    bindCharacter(0);
}
void StoryField::initScroll() {
    if(lookActorSlot<0 || lookActorSlot>=64) throw Unsupported("InitScroll requires retained look actor");
    const auto& look=actors->at(unsigned(lookActorSlot));
    scroll.assign(map.layers.size(),{});
    for(std::size_t i=0;i<scroll.size();++i) {
        const auto& l=map.layers[i];
        const std::array<int,2> base{fieldCameraPosition(map.start.width,640,look[A::pixelX],look[A::offsetX],l.scrollX,map.clampCamera,map.optionDc34),
            fieldCameraPosition(map.start.height,384,look[A::pixelY],look[A::offsetY],l.scrollY,map.clampCamera,map.optionDc34)};
        fieldScrollStep(scroll[i],base,{map.start.width,map.start.height},false,{});scroll[i].previousPresented=scroll[i].presented;
    }
}
void StoryField::loadMap(const std::array<std::int32_t,6>& request) {
    const bool reload=request[5]==1;
    if(request[5]!=0 && !reload) throw Unsupported("Invalid original map reload flag");
    if(!banks.story)throw Unsupported("Map load needs the requested story bank");
    if(request[0]<constants_.sbe16(0x89) || request[0]>constants_.sbe16(0x8b)) throw Unsupported("Map outside original field range");
    loadChapter(*banks.story,request[0]);
    const auto previousReferences=banks.map;
    if(reload && !previousReferences) throw Unsupported("Reload requires retained map reference owners");
    mapBytes_=readMap(request[0]);map=fieldTileMap(mapBytes_);banks.map=fieldMapReferences(mapBytes_);
    work.headerMapNameEnabled=mapBytes_.u8(5)!=0;work.mapNameId=fieldMapHeaderName(mapBytes_);
    if(!reload) work.mapNameEnabled=work.headerMapNameEnabled;
    if(reload) {
        for(unsigned i:{0U,4U,5U}) banks.map->values[i]=previousReferences->values[i];
        banks.map->scriptEnvironment=previousReferences->scriptEnvironment;
    }
    for(int i=0;i<2;++i) resources.setChipImage(i,map.images.ids[std::size_t(i)],map.images.palettes[std::size_t(i)]);
    const auto at=map.start.afterSpawn;
    if(map.images.farEnabled) loadFar(mapBytes_.u8(at+5),mapBytes_.u8(at+6));
    if(map.images.backgroundAnimationEnabled) {
        mapBytes_.require(at,14);
        loadBackground(mapBytes_.u8(at+8),mapBytes_.u8(at+9),mapBytes_.sbe16(at+10),mapBytes_.sbe16(at+12));
    }
    scene.currentMapBgm=banks.map->values[4];
    if(!reload) {
    actors->resetForLoadMap(constants_);
    const bool defaults=request[1]==-1;
    actors->initializePlayer(constants_,defaults?int(map.start.layer):request[1],defaults?map.start.x:request[2],defaults?map.start.y:request[3],defaults?int(map.start.direction):request[4]);
    const auto& player=actors->at(0);banks.controlMotion=FieldControlMotion{player[A::id],player[A::elapsed],player[A::duration],false};
    scene.controlEventId=player[A::id];scene.controlVisible=(player[A::flags]&0x400)!=0;
    lookActorSlot=player[A::slot];
    }
    initScroll();
    const auto attributes=files_.bytes("tiles");
    for(unsigned i=0;i<2;++i) if(map.images.ids[i]>=0) chipAttributes[i]=fieldChipAttributes(*attributes,unsigned(map.images.ids[i]));
    local=fieldEvents(mapBytes_);
    for(std::size_t i=0;i<local.size();++i) if(local[i].header[7]==0) {
        if(reload) actors->reloadImage(local[i]);
        else if(!actors->initialize(local[i],int(i))) throw Unsupported("Destination actor registry exhausted");
    }
    const auto& group=people.line();const auto member=std::find_if(group.begin(),group.end(),[](int id){return id!=-1;});
    if(member!=group.end()) setControlMember(int(member-group.begin()));
    for(unsigned i=0;i<64;++i) if(actors->at(i)[A::id]!=-1) bindCharacter(i);
    fieldPaletteChange(resources.palette.controllers,resources.palette.targets,0,{0,0,0,255},0,1,0,7);
    scene.nextFrameTriggers.clear();auto all=local;all.insert(all.end(),common_.begin(),common_.end());
    loop=std::make_unique<FieldEventLoop>(std::move(all),actors.get(),&map,observers_);
    observers_=loop->appearanceObservers();mapAge=0;
    banks.system5=0;banks.system6=1;banks.system7=0;mapId=request[0];++mapGeneration;
}
void StoryField::enter(const Spot& to) {
    asks_=Asks::nothing;
    // UpdateMode's family change runs InitInit; ModeInit 0x10001 then clears the
    // scratch banks, loads the saved map and sets variable 0:[0x27] to 1.
    scene.mapChange->load=std::array<std::int32_t,6>{to.map,to.layer,to.x,to.y,to.facing,0};
    auto& mode=*scene.eventMode;mode.next=0x10001;mode.nextParameter=0;
    const auto old=mode.current;fieldUpdateMode(mode,modeWork,banks,constants_);
    if((std::uint32_t(old)^std::uint32_t(mode.current))>65535) {initInit();}
    loading_=true;
    try {transition();} catch(...) {loading_=false;throw;}
    loading_=false;resources.palette.controllers.sync();
}
void StoryField::transition() {
    if(!scene.eventMode || (scene.eventMode->next!=0x10000 && scene.eventMode->next!=0x10003 &&
        !(loading_ && scene.eventMode->next==0x10001)) || !scene.mapChange || !scene.mapChange->load)
        throw Unsupported("Unowned field scene transition");
    const auto request=*scene.mapChange->load;
    auto& mode=*scene.eventMode;
    scene.scriptButtons->fill({});
    if(mode.current==0x10003) {banks.resetForReload();}
    else if(mode.current==0x10001) {banks.resetForLoad();}
    else {banks.resetForMapSelect();}
    loadMap(request);
    scene.mapChange->continuePending=false;banks.setVariable(0,constants_.u8(0x27),mode.current&65535);
    scene.fade={};scene.bgmFade=FieldBgmFade{};
    mode.next=0x20000;mode.nextParameter=0;scene.mapChange->load.reset();
}
void StoryField::movePlayer(unsigned slot,bool dash) {
    auto& a=actors->at(slot);auto& animation=characterAnimations[slot].clock;
    const auto read=[&]{return FieldControlActor{a[A::elapsed],a[A::duration],a[A::action],a[A::speed],a[A::normalSpeed],unsigned(a[A::facing])};};
    auto control=read();FieldControlContext context;
    context.foregroundEvents=banks.system5.value_or(0);context.mapAge=std::int32_t(mapAge);
    context.syncEvent=loop->synchronousActive();context.eventFlags=std::uint32_t(scene.eventMode->current);
    context.previousEventFlags=std::uint32_t(scene.eventMode->next);context.keys=scene.heldKeys.value_or(0);
    const auto events=[this](FieldCell cell){return fieldAppearingEventAt(local,actors->collision(map,chipAttributes),cell,[this](const FieldEvent& e){return fieldEventAppears(e,banks);});};
    const auto trigger=[this](const FieldTrigger& t){if(scene.nextFrameTriggers.size()<32)scene.nextFrameTriggers.push_back(t);};
    FieldControlServices services;
    services.passFlags=[&](unsigned directions) {
        unsigned raw=directions;const auto collision=actors->collision(map,chipAttributes);
        for(unsigned direction=0;direction<4;++direction)if(directions&(1U<<direction))
            if(fieldMovePass(map,chipAttributes,collision,slot,0,direction,events)!=FieldPass::open)raw|=16U<<direction;
        const auto allowed=loop->commonResult(constants_.sbe16(0x0c)|constants_.u8(0x1c),banks,scene);
        return fieldControlPassFlags(raw,unsigned(allowed));
    };
    services.random=[this](unsigned count){if(!count)throw Unsupported("Player direction selection requires a nonzero RNG bound");return random(int(count));};
    services.command=[&](int command) {
        a[A::speed]=control.speed;a[A::normalSpeed]=control.normalSpeed;
        fieldActorKeyboardCommand(a,animation,command,constants_,types_);
        if(command>=0 && command<4) {
            // Decide the speed when a tile is accepted. Keep the motor, its
            // collision checks and the move-end event on their normal paths.
            if(dash)a[A::duration]=(a[A::duration]+1)/2;
        }
        control=read();
    };
    services.activeHit=[&]{if(const auto hit=fieldActiveHit(map,chipAttributes,actors->collision(map,chipAttributes),slot,0,events))trigger(*hit);};
    services.moveAction=[&]{a[A::speed]=control.speed;a[A::normalSpeed]=control.normalSpeed;fieldActorMotor(a,animation,map,chipAttributes,types_,false);control=read();};
    services.moveEnd=[&]{trigger({0x13,0});if(scene.mapChange)scene.mapChange->continueSource=true;};
    fieldKeyboardStep(control,playerControl,context,services);
}
FieldEventSelection StoryField::playerSelection()const {
    const auto& player=actors->at(0);
    const auto collision=actors->collision(map,chipAttributes);
    return fieldSelectEvent(map,chipAttributes,collision,0,unsigned(player[A::moveDirection]),
        [&](FieldCell cell){return fieldAppearingEventAt(local,collision,cell,[this](const FieldEvent& e){return fieldEventAppears(e,banks);});});
}
void StoryField::finishPlayerInput(bool selectPressed) {
    auto& player=actors->at(0);
    const auto moving=player[A::action]>=0 && player[A::action]<9 && ((1U<<player[A::action])&0x196)!=0;
    if(scene.eventMode->current!=0x20000 || scene.eventMode->current!=scene.eventMode->next ||
        player[A::state]==4 || (moving && player[A::elapsed]<player[A::duration]) || loop->synchronousActive())return;
    if(playerControl.moveEnded) {
        if(player[A::flags]&0x40){
            const auto cell=fieldCellCollision(map,chipAttributes,unsigned(player[A::layer]),player[A::x],player[A::y]);
            if(fieldFloorDamageDue(player[A::flags],cell.effects,*scene.partyMembers)){
                damageFieldFloor(*scene.partyMembers,constants_.u8(0x84),[this](int id){
                    scene.secondarySoundEffectReservation=FieldSoundEffectReservation{id,2,true,false};
                });
            }
        }
        const bool disease=loop->commonResult(constants_.sbe16(0x0c)|constants_.u8(0x21),banks,scene)==1;
        const int steps=banks.variable(0,constants_.u8(0x2f)),period=constants_.u8(0x85);
        if(disease){
            if(!scene.partyMembers)throw Unsupported("Walking Poison requires persistent party ownership");
            if(fieldPoisonDue(steps,std::uint8_t(period),*scene.partyMembers)){
                damageFieldPoison(*scene.partyMembers,constants_.u8(0x83),[this](int id){scene.soundEffectReservation=FieldSoundEffectReservation{id,2,true,false};});
                // Original GameClass+169c8 requests a draw; PC already paints every tick.
            }
        }
    }
    if(player[A::action]==1 && selectPressed) {
        const auto hit=playerSelection();
        if(hit.trigger && scene.nextFrameTriggers.size()<32)scene.nextFrameTriggers.push_back(*hit.trigger);
        if(hit.look){auto& actor=actors->at(hit.look->actor);actor[A::previousLook]=int(hit.look->previous);actor[A::look]=int(hit.look->direction);}
    }
}
void StoryField::moveAutomatic(unsigned slot) {
    auto& owner=actors->at(slot);auto a=owner;auto clock=characterAnimations.at(slot).clock;
    const int maximumFrequency=int(constants_.u8(0x40))-1;
    const auto collision=[&] {
        auto snapshot=actors->collision(map,chipAttributes);auto& current=snapshot.at(slot);
        current.cell={a[A::layer],a[A::x],a[A::y]};current.flags=std::uint32_t(a[A::flags]);
        current.action=a[A::action];current.elapsed=a[A::elapsed];current.duration=a[A::duration];
        current.facing=unsigned(a[A::facing]);current.lookDirection=unsigned(a[A::look]);
        current.after=fieldActorDestination(a,map,chipAttributes);return snapshot;
    };
    FieldAutoServices services;
    services.eventActive=[this](int id){return loop->eventActive(id);};
    services.passFlags=[&] {
        std::optional<FieldActorRect> rectangle;
        if(a[A::pattern]==2) {
            if(a[A::eventIndex]<0 || std::size_t(a[A::eventIndex])>=local.size()) throw Unsupported("Automatic actor has no event-index rectangle");
            const auto& h=local[std::size_t(a[A::eventIndex])].header;
            rectangle=FieldActorRect{h[2],h[3],h[4],h[5]};
        }
        const auto snapshot=collision();
        const auto events=[&](FieldCell cell){return fieldAppearingEventAt(local,snapshot,cell,[this](const FieldEvent& e){return fieldEventAppears(e,banks);});};
        return fieldActorPassFlags(map,a,{a[A::layer],a[A::x],a[A::y]},15,rectangle,[&](unsigned d){return fieldMovePass(map,chipAttributes,snapshot,slot,0,d,events);});
    };
    services.random=[this](unsigned bound){if(!bound)throw Unsupported("Automatic actor requires nonzero RNG bound");return random(int(bound));};
    services.command=[&](int command){fieldAutoActorCommand(a,clock,command,constants_,types_);};
    services.passiveHit=[&](unsigned direction) {
        const auto snapshot=collision();
        const auto events=[&](FieldCell cell){return fieldAppearingEventAt(local,snapshot,cell,[this](const FieldEvent& e){return fieldEventAppears(e,banks);});};
        if(const auto hit=fieldPassiveHit(map,chipAttributes,snapshot,slot,0,direction,events)) {
            if(scene.nextFrameTriggers.size()<32)scene.nextFrameTriggers.push_back(*hit);
        }
    };
    services.motor=[&]{fieldActorMotor(a,clock,map,chipAttributes,types_);};
    fieldAutoStep(a,maximumFrequency,services);
    owner=a;characterAnimations[slot].clock=clock;
}
void StoryField::moveActors(bool dash) {
    playerControl.moveEnded=false;if(scene.mapChange)scene.mapChange->continueSource=false;
    const auto command=[&](A& a,FieldActorAnimationState& clock,int cmd) {
        if(cmd==0x90) fieldActorKeyboardCommand(a,clock,cmd,constants_,types_);
        else fieldAppearanceCommand(a,cmd,constants_,types_,[&](unsigned,int seq,unsigned rate,bool preserve){clock.select(seq,rate,preserve);});
    };
    for(unsigned i=0;i<64;++i) {
        auto& owner=actors->at(i);if(!(owner[A::flags]&0x800)) continue;
        if(owner[A::state]==4) {
            const auto trigger=actorCommands_->tick(i);
            if(trigger && scene.nextFrameTriggers.size()<32) scene.nextFrameTriggers.push_back(*trigger);
            continue;
        }
        if(owner[A::state]==3){
            movePlayer(i,dash);continue;
        }
        if(owner[A::state]==2 && (owner[A::pattern]&~1)==2) {moveAutomatic(i);continue;}
        auto a=owner;auto clock=characterAnimations[i].clock;
        switch(a[A::state]) {
        case 1:
            if(a[A::elapsed]>=a[A::duration]) throw Unsupported("Actor wait-state return requires full state service");
            break;
        case 2: {
            const bool active=loop->eventActive(a[A::id]);
            const bool moving=a[A::action]>=0 && a[A::action]<9 && ((1U<<a[A::action])&0x196)!=0;
            if(active) {if(!(moving && a[A::elapsed]<a[A::duration])) command(a,clock,0x90);}
            else if(a[A::elapsed]>=a[A::duration]) {
                command(a,clock,a[A::pattern]==1?0x45:0xb);
            }
            break;
        }
        case 5:break;
        default:continue; // Original switch has no action for other state values.
        }
        fieldActorMotor(a,clock,map,chipAttributes,types_);
        owner=a;characterAnimations[i].clock=clock;
        if(a[A::state]==3 && a[A::action]==2 && a[A::elapsed]==a[A::duration] && scene.nextFrameTriggers.size()<32)
            scene.nextFrameTriggers.push_back({0x13,0});
    }
    const auto& player=actors->at(0);
    banks.controlMotion=FieldControlMotion{player[A::id],player[A::elapsed],player[A::duration],false};
}
void StoryField::moveView() {
    if(lookActorSlot<0 || lookActorSlot>=64) throw Unsupported("Look actor slot outside registry");
    const auto& look=actors->at(std::size_t(lookActorSlot));
    for(std::size_t i=0;i<scroll.size();++i) {
        const auto& layer=map.layers.at(i);
        const std::array<int,2> base{
            fieldCameraPosition(map.start.width,640,look[A::pixelX],look[A::offsetX],layer.scrollX,map.clampCamera,map.optionDc34),
            fieldCameraPosition(map.start.height,384,look[A::pixelY],look[A::offsetY],layer.scrollY,map.clampCamera,map.optionDc34)};
        fieldScrollStep(scroll[i],base,{map.start.width,map.start.height},(work.shake[2]&1)!=0,{work.shake[6],work.shake[7]});
    }
    if(farAnimations[0] && farAnimations[0]->data)
        fieldFarScroll(work.farWork,int(farAnimations[0]->data->sequences.size()),constants_.u8(0x98),
            {map.start.width,map.start.height},scroll.at(0).base,scroll.at(0).previousPresented);
    // A bound far animation remains the same controller allocated at InitFar.
    for(auto& far:farAnimations) if(far && far->data) far->clock.advance();
    if(background && background->data) {
        auto& bg=work.background;
        const int width=map.start.width*32,height=map.start.height*32;
        bg[6]=(bg[6]+width-bg[0])%width;
        bg[7]=(bg[7]+height-bg[1])%height;
        background->clock.advance();
    }
}
bool StoryField::mayOpenMenu() const {
    if(asks_!=Asks::nothing||!(scene.appFlags&1U)||game.current!=3||!loop||!scene.eventMode)return false;
    const auto& mode=*scene.eventMode;const auto& player=actors->at(0);
    const bool moving=player[A::action]>=0&&player[A::action]<9&&((1U<<player[A::action])&0x196)!=0;
    return mode.current==0x20000&&mode.next==mode.current&&player[A::state]!=4&&
        (!moving||player[A::elapsed]>=player[A::duration])&&!loop->synchronousActive()&&
        !scene.message.active()&&!scene.nameInput.active&&!scene.helpInput.active&&!scene.fade.state&&
        banks.system5.value_or(0)<=0;
}
void StoryField::openMenu() {
    if(!mayOpenMenu())return;
    scene.eventMode->next=0x30000;scene.eventMode->nextParameter=0;
}
void StoryField::answered(bool) {
    if(asks_==Asks::name||asks_==Asks::battle)return;
    asks_=Asks::nothing;
    people.show();
}
// ------------------------------------------------------------------ a game begins, or goes on
namespace {
constexpr std::array<int,6> flagsOf{0,512,0,512,32,32};   // of the banks a saved game keeps: 1, 3 and 4 in six pages, 5 once
constexpr int pages=6,ownVariables=80,chapterVariables=8;
template<class Banks,class Flag,class Variable> void everyKept(Banks& banks,const Flag& flag,const Variable& variable) {
    const int now=banks.variable(5,2);
    for(int page=0;page<pages;++page){
        banks.setVariable(5,2,page);
        for(const int bank:{1,3,4})for(int word=0;word<flagsOf[std::size_t(bank)]/32;++word)flag(bank,word*32);
        for(int i=0;i<ownVariables;++i)variable(1,i);
        for(int i=0;i<chapterVariables;++i)variable(4,i);
    }
    banks.setVariable(5,2,now);
    flag(5,0);
}
}
std::vector<int> StoryField::chapters() const {
    std::vector<int> out;
    for(int i=0;std::size_t(i)<chapters_.size();++i)if(files_.has("places",i)&&chapters_[std::size_t(i)].map>=0)out.push_back(i);
    return out;
}
void StoryField::begin(int chapter) {
    if(chapter<0||std::size_t(chapter)>=chapters_.size())throw std::runtime_error("The module's story has no chapter "+std::to_string(chapter)+".");
    const auto& start=chapters_[std::size_t(chapter)];
    if(chapter){banks.resetForStoryLoad(start.metadata[7]);banks.story=chapter;}
    people.begin(scenarioInitialParty(start,game_.characters.size()),start.tail[8]);
    loadChapter(chapter,start.map);
    loadCommon();
    initInit();
    loadMap({start.map,-1,0,0,0,0});
}
StoryField::Spot StoryField::spot() const {
    const auto& p=actors->at(0);
    return {mapId,p[A::layer],p[A::x],p[A::y],p[A::facing]};
}
StoryField::Saved StoryField::saved() const {
    Saved out;
    out.chapter=loadedChapter_;
    FieldBanks copy=banks;
    everyKept(copy,[&](int bank,int from){
        std::uint32_t word=0;
        for(int i=0;i<32;++i)if(copy.flag(bank,from+i))word|=1U<<i;
        out.flags.push_back(word);
    },[&](int bank,int i){out.variables.push_back(copy.variable(bank,i));});
    out.dungeon=scene.dungeon;
    out.entered=people.records.entryMembers;out.appFlags=scene.appFlags;out.remembers=people.records.recollect;
    out.looks=people.looks();
    out.names=names.members;
    out.song=songNow_;
    out.spot=spot();
    return out;
}
namespace {
constexpr std::uint32_t taleForm=1; // of the bytes below; another form begins with another number
struct Put {
    std::vector<std::uint8_t> out;
    void number(std::int64_t v){for(int i=0;i<4;++i)out.push_back(std::uint8_t(std::uint32_t(v)>>(8*i)));}
    void text(const std::string& v){number(std::int64_t(v.size()));out.insert(out.end(),v.begin(),v.end());}
    template<class All> void all(const All& v){number(std::int64_t(v.size()));for(const auto x:v)number(std::int64_t(x));}
};
struct Get {
    const std::vector<std::uint8_t>& in;std::size_t at=0;
    [[noreturn]] static void wrong(){throw std::runtime_error("This saved game keeps the story in another form.");}
    std::uint32_t word(){if(in.size()-at<4)wrong();std::uint32_t v=0;for(int i=0;i<4;++i)v|=std::uint32_t(in[at++])<<(8*i);return v;}
    int number(){return std::int32_t(word());}
    std::size_t many(std::size_t each){const auto n=std::size_t(word());if(n>(in.size()-at)/each)wrong();return n;}
    std::string text(){const auto n=many(1);std::string v(in.begin()+std::ptrdiff_t(at),in.begin()+std::ptrdiff_t(at+n));at+=n;return v;}
    template<class All> void all(All& v){for(auto& x:v)x=static_cast<std::decay_t<decltype(x)>>(word());}
};
}
std::vector<std::uint8_t> StoryField::bytes(const Saved& s) {
    Put p;
    p.number(taleForm);p.number(s.chapter);p.all(s.flags);p.all(s.variables);
    p.number(s.dungeon?1:0);if(s.dungeon)for(const auto v:*s.dungeon)p.number(v);
    p.number(s.entered);p.number(s.appFlags);for(const int v:s.remembers)p.number(v);
    p.number(std::int64_t(s.looks.size()));for(const auto& look:s.looks){p.number(look.who);p.number(look.sheet);p.number(look.moves);}
    p.number(std::int64_t(s.names.size()));for(const auto& name:s.names)p.text(name);
    p.number(s.song);
    for(const int v:{s.spot.map,s.spot.layer,s.spot.x,s.spot.y,s.spot.facing})p.number(v);
    return p.out;
}
StoryField::Saved StoryField::fromBytes(const std::vector<std::uint8_t>& from) {
    Get g{from};Saved s;
    if(g.word()!=taleForm)Get::wrong();
    s.chapter=g.number();
    s.flags.resize(g.many(4));g.all(s.flags);s.variables.resize(g.many(4));g.all(s.variables);
    if(g.word()){s.dungeon.emplace();g.all(*s.dungeon);}
    s.entered=g.word();s.appFlags=g.word();g.all(s.remembers);
    s.looks.resize(g.many(12));for(auto& look:s.looks){look.who=g.number();look.sheet=g.number();look.moves=g.number();}
    s.names.resize(g.many(4));for(auto& name:s.names)name=g.text();
    s.song=g.number();
    s.spot.map=g.number();s.spot.layer=g.number();s.spot.x=g.number();s.spot.y=g.number();s.spot.facing=g.number();
    if(g.at!=from.size())Get::wrong();
    return s;
}
void StoryField::resume(const Saved& from) {
    if(from.chapter<0||std::size_t(from.chapter)>=chapters_.size())throw std::runtime_error("This saved game is of a chapter the module's story does not have.");
    std::size_t f=0,v=0;
    const std::size_t flags=pages*(16+16+1)+1,variables=pages*(ownVariables+chapterVariables);
    if(from.flags.size()!=flags||from.variables.size()!=variables)throw std::runtime_error("This saved game keeps the story in another form.");
    banks.resetForStoryLoad(chapters_[std::size_t(from.chapter)].metadata[7]);
    everyKept(banks,[&](int bank,int first){
        const auto word=from.flags[f++];
        for(int i=0;i<32;++i)banks.setFlag(bank,first+i,(word>>i&1)!=0);
    },[&](int bank,int i){banks.setVariable(bank,i,from.variables[v++]);});
    banks.story=from.chapter;
    loadedChapter_=-1;commonChapter_=-1;
    loadChapter(from.chapter,from.spot.map);
    loadCommon();
    scene.dungeon=from.dungeon;
    people.records.entryMembers=from.entered;scene.appFlags=from.appFlags;people.records.recollect=from.remembers;
    people.looks(from.looks);
    for(std::size_t i=0;i<names.members.size()&&i<from.names.size();++i)names.members[i]=from.names[i];
    fights_.clear();
    people.show();
    songNow_=-1;
    enter(from.spot);
    // What plays goes on as it was saved, when the map does not say something else at once.
    if(from.song>0&&songNow_<=0&&scene.observeMusic)scene.observeMusic(0,from.song,true);
}
// ------------------------------------------------------------------ what is heard
// The reservations of the shared field, taken as Dimensions' own sound does [HIGH: src/audio_runtime.cpp, synchronize].
StoryField::Heard StoryField::heard() {
    Heard out;
    auto& song=scene.soundReservation;
    if(song&&song->pending){
        fallsSilent_=false;loud_=1;
        if(scene.bgmFade)scene.bgmFade->mode=-1;
        out.song=song->mode<0?0:StorySongs::number(song->mode,song->id);
        out.anew=song->restart.value_or(false);
        scene.playingBgm=song->mode==0?song->id:0;
        song->pending=false;
    }else if(fallsSilent_){out.song=0;scene.playingBgm=0;fallsSilent_=false;}
    std::size_t voice=0;
    for(auto* one:{&scene.soundEffectReservation,&scene.secondarySoundEffectReservation}){
        if(*one&&(*one)->pending){out.sounds[voice]=(*one)->kind<0||(*one)->id<0?-1:(*one)->id;(*one)->pending=false;}
        ++voice;
    }
    if(scene.bgmFade&&scene.bgmFade->mode!=-1){
        auto& fade=*scene.bgmFade;
        fade.elapsed=fieldCalculate(fade.elapsed,1,1);
        const int left=fade.mode==1?fade.elapsed:fade.duration-fade.elapsed;
        if(fade.mode==1?fade.duration<=fade.elapsed:left<=0){
            fallsSilent_=fade.mode==0; // it ends with the next step
            fade.mode=-1;
        }else loud_=std::clamp(float(left)/float(std::max(1,fade.duration)),0.0F,1.0F);
    }
    out.loud=loud_;
    return out;
}
// ------------------------------------------------------------------ a fight
Met StoryField::encounter() {
    if(asks_!=Asks::battle)throw std::logic_error("No battle is pending.");
    Met out;
    out.battle=int(battle.at(0x7dc4));
    out.backdrop=int(battle.at(0x7dc8));
    out.script=int(battle.at(0x8bc0));
    out.initiative=battle.at(0x7de8)&15U;
    out.canFlee=!(battle.at(0x7de8)&16U);
    out.defeatReturns=(battle.at(0x7dd4)&2U)!=0;
    out.messages=systemWords_;
    out.draw=[this]{++randomDraws;return random_();};
    const auto count=battle.at(0x6cec);
    if(count>8)throw Unsupported("Too many monsters in the formation.");
    for(unsigned i=0;i<count;++i){
        const unsigned row=0x6cf0+16*i;
        out.enemies.push_back({int(battle.at(row)),int(battle.at(row+4)),int(battle.at(row+8)),int(battle.at(row+12))});
    }
    return out;
}
void StoryField::fight() {
    // What the original does as it leaves the field for a battle [HIGH: src/field_story.cpp, endFieldScene]; it comes back to the map it left.
    fights_.push_back({int(battle.at(0x7dc4)),int(battle.at(0x7dc8)),true});
    releaseProcess();
    scene.effects->resetForFieldInit();
    resources.disposeFieldSceneImages();
    for(unsigned i=0;i<64;++i){auto& a=actors->at(i);a[A::image]=-1;a[A::flags]&=~0x8000;}
    game.previous=3;game.current=4;game.requestFlag=0;
    asks_=Asks::battle;
    fieldSong_=songNow_;
    if(!(battle.at(0x7dd4)&4U))scene.reserveBgm(int(battle.at(0x7dd0)),false);
}
void StoryField::finishFight(Battle::End how) {
    if(asks_!=Asks::battle||how==Battle::End::no)throw std::logic_error("No completed battle to return from.");
    battle.at(0x7dec)=how==Battle::End::won?0x100U:how==Battle::End::lost?0x200U:how==Battle::End::escaped?0x400U:0;
    battle.at(0x7de8)=0;
    battle.party.reset();
    people.show();
    if(how==Battle::End::lost&&!(battle.at(0x7dd4)&2U)){
        asks_=Asks::theEnd;
        game.previous=4;game.current=game.requested=1;
        return;
    }
    asks_=Asks::nothing;
    if(!(battle.at(0x7dd4)&4U))scene.reserveBgm(std::max(0,fieldSong_),false);
    loadCommon();
    game.previous=4;game.current=3;game.requested=3;game.requestFlag=0;
}
// ------------------------------------------------------------------ one step
FieldDispatch StoryField::tick(std::uint32_t keys,bool confirm) {
    if(asks_==Asks::theEnd)return {FieldOutcome::transition,{}};
    if(asks_!=Asks::nothing&&asks_!=Asks::name&&asks_!=Asks::help&&asks_!=Asks::worldMap)return {FieldOutcome::waiting,{}};
    const auto result=step(keys,confirm);
    people.take();
    return result;
}
FieldDispatch StoryField::step(std::uint32_t keys,bool confirm) {
    const bool dash=(keys&fieldDashInput)!=0;
    keys&=~(fieldDashInput|fieldSafeDashMotorInput);
    const auto triggered=keys&~previousKeys_,pressed=triggered|(confirm?acceptKey:0U);
    previousKeys_=keys;
    scriptKeys_.advance(keys,(keys&~scriptKeys_.held)|(confirm?acceptKey:0U));
    scene.heldKeys=keys;
    scene.messageInput={confirm||(triggered&0x1f03feU)!=0,0,0,0,keys};
    const auto sound=[this](int id){scene.apply(FieldService{{0,0,0},0x36,{id}});};
    if(scene.nameInput.active){
        scene.nameInput.tick(scene.nameAction!=FieldNameAction::none?scene.nameAction:scene.messageInput.key?FieldNameAction::accept:FieldNameAction::none,names,sound);
        scene.nameAction=FieldNameAction::none;
        if(!scene.nameInput.active)asks_=Asks::nothing;
        ++frame;
        return {FieldOutcome::waiting,{}};
    }
    if(worldMap){
        if(worldMap->step(pressed,sound)){worldMap.reset();asks_=Asks::nothing;}
        ++frame;
        return {FieldOutcome::waiting,{}};
    }
    if(scene.helpInput.active){
        scene.helpInput.tick({pressed,pressed},scene.helpCatalog,sound);
        if(scene.helpInput.stage==1){
            if(pressed&upKey)scene.helpInput.scrollBy(-24,scene.helpCatalog);
            if(pressed&downKey)scene.helpInput.scrollBy(24,scene.helpCatalog);
        }
        if(!scene.helpInput.active)asks_=Asks::nothing;
        ++frame;
        return {FieldOutcome::waiting,{}};
    }
    FieldDispatch result{FieldOutcome::running,{}};
    FieldModeServices modes;
    modes.menuTable={0,7,13,15,11}; // [HIGH: src/field_story.cpp, tick]
    modes.controlPosition=controlPosition();
    modes.call=[this,pressed](const std::string& name,const std::vector<int>& args) {
        if(name=="FieldClass::UpdateSoftkey"||name=="FieldClass::ReleaseMiniMap")return 0;
        if(name=="FieldClass::IsMessageActive")return int(scene.message.scriptActive());
        if(name=="SoundCtrlClass::IsPlayBGM")return int(scene.musicPlaying());
        if(name=="FieldClass::MoveMessage"){
            scene.message.advance(constants_,scene.messageInput,scene.nextFrameTriggers);
            scene.heldKeys=scene.messageInput.keys;
            return 0;
        }
        if(name=="MenuClass::MenuInit"){
            switch(args.at(0)){
            case 0:asks_=Asks::menu;break;
            case 7:asks_=Asks::lineUp;break;
            case 11:scene.helpInput.open();asks_=Asks::help;break;
            case 13:asks_=Asks::shop;break;
            case 15:scene.nameInput.open();asks_=Asks::name;break;
            case 16:
                worldMap=fieldWorldMap(local,[this](const FieldEvent& e){return fieldEventAppears(e,banks);},[this](const FieldEvent& e)->std::optional<std::array<int,2>>{
                    const auto slot=actors->find(e.id());
                    if(!slot)return std::nullopt;
                    const auto cell=fieldActorDestination(actors->at(*slot),map,chipAttributes);
                    return std::array<int,2>{cell.x,cell.y};
                },{map.start.width,map.start.height},files_.has("chart")?files_.picture("chart",0,0,true).pixels:ImagePixels{});
                worldMap->player={actors->at(0)[A::x],actors->at(0)[A::y]};
                asks_=Asks::worldMap;break;
            default:throw Unsupported("The story opens a page nobody knows: "+std::to_string(args.at(0)));
            }
            return 0;
        }
        if(name=="FieldClass::SetControlMember"){setControlMember(args.at(0));return 0;}
        if(name=="GameClass::StartSaveScene"){asks_=args.at(0)==5?Asks::chapterEnd:Asks::save;return 0;}
        if(name=="FieldClass::MoveConnect"){
            const bool busy=mapId==9&&scene.connect->scenario==0&&scene.connect->type==0?fieldMoveConnect(*scene.connect,pressed):fieldMoveConnect(*scene.connect);
            modeWork.connectResult=scene.connect->current;
            return int(busy);
        }
        if(name=="GameClass::SetWipe"){asks_=Asks::theEnd;return 0;}
        if(name=="FieldClass::LoadMiniMap"){resources.loadMiniMap(map,chipAttributes,constants_);return 0;}
        throw Unsupported("The story asks for "+name);
    };
    modes.updateInit=[this]{initInit();};
    modes.end=[this,&modes]{fieldModeEnd(*scene.eventMode,modeWork,modes.call);};
    modes.init=[this,&result]{transition();resources.palette.controllers.sync();result={FieldOutcome::transition,{}};};
    modes.battle=[this,&result] {
        FieldBattlePauseServices services;
        // The picture breaks up before a battle: it takes its time, and is not drawn yet.
        services.play=[this](int bank,int id)->std::optional<int> {
            breaking_=scene.effects->playControlled(bank,id);
            if(breaking_<0)return {};
            return scene.effects->controllers.at(std::size_t(breaking_)).duration;
        };
        services.execute=[this]{scene.effects->executeControlled(breaking_);};
        services.release=[this]{scene.effects->releaseControlled(breaking_);breaking_=-1;};
        services.sound=[this](int id){scene.apply(FieldService{{0,0,0},0x36,{id}});};
        services.modeChange=[this](int mode){game.requested=mode;game.requestFlag=1;};
        services.initializeEvents=[]{};
        fieldBattlePause(*scene.eventMode,*scene.encounterEffect,game,mapId,breaks_,*scene.mapChange,scene.nextFrameTriggers,services);
        result={FieldOutcome::transition,{}};
    };
    modes.main=[this,confirm,triggered,dash,&result] {
        scene.moveMapName=[this,triggered]{
            const bool ended=std::any_of(scene.nextFrameTriggers.begin(),scene.nextFrameTriggers.end(),[](const auto& t){return t.type==0x13&&t.parameter==0;});
            fieldMoveMapName(work.mapNameEnabled,triggered,ended,ended?banks.variable(0,constants_.u8(0x2f)):0,constants_.u8(0x87));
        };
        const auto& player=actors->at(0);
        const bool moveEnded=std::any_of(scene.nextFrameTriggers.begin(),scene.nextFrameTriggers.end(),[](const FieldTrigger& t){return t.type==0x13&&t.parameter==0;});
        const bool selected=confirm||(triggered&0x100020U)!=0;
        result=loop->tick(banks,fieldRangeTriggers(local,banks,player[A::layer],player[A::x],player[A::y],moveEnded,selected),scene);
        if(result.service)throw Unsupported("Event "+std::to_string(result.service->location.event)+" of map "+std::to_string(mapId)+" asks for something the story field does not know (command "+std::to_string(result.service->opcode)+")");
        moveActors(dash&&scene.eventMode->current==0x20000&&scene.eventMode->next==0x20000);
        if(banks.system5)banks.system5=fieldCalculate(*banks.system5,2,1);
        if(banks.system7&&*banks.system7>1)mapAge=0;
        if(banks.system7)banks.system7=fieldCalculate(*banks.system7,2,1);
        scene.finishFrame(confirm,[this]{moveView();});
        scene.heldKeys=scene.messageInput.keys;
        if(work.miniMapMode==1){fieldMoveOblique(work.selection,scene.nextFrameTriggers);fieldMoveMapZoom(work.selection,scene.nextFrameTriggers);}
        auto& mode=*scene.eventMode;
        if(mode.current==0x20101&&scene.yesNo.advance(triggered,confirm,scene.message,scene.nextFrameTriggers)){mode.next=0x20000;mode.nextParameter=0;}
        if(mode.current==0x20100&&(std::uint32_t(mode.next)^std::uint32_t(mode.current))<65536&&!loop->rootWaiting(mode.currentParameter)){mode.next=0x20000;mode.nextParameter=0;}
        modeWork.mainFrames=fieldCalculate(modeWork.mainFrames,1,1);
        ++mapAge;
        finishPlayerInput(selected);
    };
    fieldModeFrame(*scene.eventMode,modeWork,banks,constants_,work.miniMapMode,work.nextMiniMapMode,scene.nextFrameTriggers,modes);
    if(game.requestFlag){
        if(game.current!=3||game.requested!=4)throw Unsupported("The story leaves the field for something nobody knows");
        fight();
    }
    ++frame;
    return result;
}
}
