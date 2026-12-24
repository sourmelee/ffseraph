#include "field_menu.h"
#include <functional>
#include "artwork_overlay.h"
#include "battle_hud.h"
#include "battle_render.h"
#include "field_equipment_auto.h"
#include "menu_canvas.h"
#include <algorithm>

namespace seraph {
namespace {
constexpr char jobChangedNotice[]="Job changed. Set abilities, then press Esc to equip.";
std::uint32_t viewAttack(ConstBattleImageView m){
    auto strength=m.u32(0x1f8);if(m.i32(0x1f8)>99)strength=100+((strength-100)>>1);
    const auto lv=std::uint32_t(m.i8(0x114)+1);const int level=std::int32_t(lv+((lv&0xc000)>>14));
    return m.u32(0x20c)+std::uint32_t(level>=0?level/4:(level-3)/4)+strength+3;
}
}
FieldMenuLayout fieldMenuLayout(const Bytes& b,unsigned id) {
    if(id>=b.be16(0))throw Unsupported("Menu layout outside original table");
    const auto p=2+14*id;b.require(p,14);
    return {b.u8(p),b.be16(p+1),b.be16(p+3),b.be16(p+5),b.be16(p+9),b.be16(p+11),b.u8(p+13)};
}
int fieldMenuGridCursor(int current,int count,int columns,std::uint32_t repeat,int* preferredColumn) {
    if(current<0||current>=count||columns<1)return current;
    // Every edge wraps: Up from the first row reaches the last, Left from the
    // first column the row's last cell, and the reverse.
    const int column=current%columns,row=current/columns,lastRow=(count-1)/columns;
    if(repeat&0xa0104U){
        int nextRow=row+((repeat&0x20004U)?-1:1);
        if(nextRow<0)nextRow=lastRow;else if(nextRow>lastRow)nextRow=0;
        if(nextRow==row)return current;
        int want=column;
        if(preferredColumn){
            if(*preferredColumn<0)*preferredColumn=column;
            want=std::clamp(*preferredColumn,0,columns-1);
        }
        return std::min(nextRow*columns+want,count-1);
    }
    if(preferredColumn&&(repeat&0x50050U))*preferredColumn=-1;
    const int cells=row==lastRow?count-row*columns:columns;
    if(repeat&0x10010U)return row*columns+(column?column-1:cells-1);
    if(repeat&0x40040U)return row*columns+(column+1<cells?column+1:0);
    return current;
}
namespace {
constexpr int visiblePartyRows=int(fieldFormationPartySize);

int rosterPositions(const std::array<int,8>& ids) {
    for(int slot=int(ids.size())-1;slot>=visiblePartyRows;--slot)
        if(ids[slot]>=0)return slot+1;
    return visiblePartyRows;
}
}

int fieldMenuNextMember(const std::array<int,8>& ids,int start,int direction) {
    if(start < -8 || start>15 || (direction!=1 && direction!=-1))throw Unsupported("Menu member selection requires original party alias ownership");
    int slot=(start+8)%8;
    for(int i=0;i<8;++i){if(ids[slot]!=-1)return slot;slot=(slot+direction+8)%8;}
    return slot;
}
std::vector<std::array<int,3>> fieldMenuEquipmentIcons(std::uint32_t mask,int x,int y){
    std::vector<std::array<int,3>> out;for(unsigned bit=0;bit<22;++bit)if(mask&(1U<<bit)){out.push_back({int(0x3c+2*bit),x,y});x+=16;}return out;
}
std::string fieldMenuMemberText(ConstBattleImageView m,const BattleMemberTables& t,int kind,
    const std::vector<std::vector<std::string>>& jobs,const std::function<std::string(int)>& message) {
    const auto job=m.u8(0x34);const auto& j=t.jobs.at(job);const auto jl=m.i8(0xc4+job),cap=m.i8(0xd8+job);
    const auto number=[](std::uint32_t n){return std::to_string(std::int32_t(n));};
    switch(kind){
    case 0:{std::string name;for(unsigned i=0;i<0x30 && m.u8(i);++i)name+=char(m.u8(i));return name;}
    case 1:return jobs.at(job)[0];
    case 2:return std::to_string(m.i8(0x114)+1);
    case 3:if(!(j.flags&1))return job==1 && (m.u8(0xbc)&1) && m.i8(0xc5)>=20?message(0x69):"--";
        return jl>=20?message(0x69):std::to_string(jl);
    case 4:return number(m.u32(0x118));case 5:return number(m.u32(0x1f0));
    case 6:return number(m.u32(0x11c));case 7:return number(m.u32(0x1f4));
    case 8:case 9:case 0x23:
        if(!(j.flags&1) || jl>=20 || jl>=cap)return "----";
        if(jl<0)throw Unsupported("Status AP requires native negative job-level alias ownership");
        return std::to_string(kind==8?m.i16(0xec+2*job):kind==9?j.learn[jl].threshold:j.learn[jl].threshold-m.i16(0xec+2*job));
    case 0xf:return number(m.u32(0x38));
    case 0x10:if(m.i8(0x114)>=98)return message(0x77);
        return number(std::uint32_t(t.initial.levels.at(std::clamp(m.i8(0x114)+1,0,98)).experience)-m.u32(0x38));
    case 0x1a:return number(viewAttack(m));
    case 0x20:return number(m.u32(0xc0));
    case 0x21:return j.flags&1?std::to_string(cap):"--";
    default:if(kind>=0x13 && kind<=0x1f)return number(m.u32(0x1f0+4*(kind-0x13)));return {};
    }
}
void FieldMenu::open(const std::filesystem::path& root,const std::array<int,8>& ids,
    const BattlePersistentState& game,const BattleMemberTables& tables) {
    if(active())throw Unsupported("Menu already owns its resources");
    // Load transactionally: a failed resource load cannot leave a half-open menu.
    FieldMenu next;next.layout=Bytes::load(root/"layout.dat");const auto text=Bytes::shared(root/"system_message.msd");const auto& msd=*text;
    next.jobs=battleLocalizedSection(msd,0x20,2,1);next.items=battleLocalizedSection(msd,0x1c,2,1);
    next.abilities=battleLocalizedSection(msd,0x28,2,1);next.commands=battleLocalizedSection(msd,0x18,2,1);
    next.spells=battleLocalizedSection(msd,0x24,2,1);
    next.systemAnimation=fieldAnimation(Bytes::load(root/"sysanm.dat"),0);
    for(unsigned i=0;i<4;++i){const auto path=root/("sysimg"+std::to_string(i)+"_0.png");next.systemImages[i]=decodeFieldImage(Bytes::load(path));next.systemImages[i].source=path;}
    const auto animation=std::make_shared<const BattleAnimation>(battleAnimation(*Bytes::shared(root/"btlanm_sp.dat"),0,9));
    auto v=next.state.view();v.put8(0,1);v.put32(0x1c,0xffffffff);v.put32(0x20,2);v.put32(0x44,0xffffffff);
    for(unsigned slot=0;slot<8;++slot){v.put32(0x808+4*slot,0xffffffff);if(ids[slot]==-1)continue;
        const auto& m=game.members.at(ids[slot]);const auto status=m.view().u32(0x120)&0x80;
        auto appearance=battlePlayerAppearance(m,tables,status,true,true);appearance.animation=9;
        const auto path=root/("fldchr"+std::to_string(appearance.image)+"_"+std::to_string(appearance.palette)+"_1.png");
        next.images[slot]=decodeFieldImage(Bytes::load(path));next.images[slot].source=path;
        auto& model=next.models[slot];model.data=animation;model.singleImage=false;model.textures={int(slot)};model.clock.sequence=0;
        // Keep the original menu's logical model key in replay state. Desktop
        // party portraits show the current job when opening or reloading.
        auto menuKey=battlePlayerAppearance(m,tables,status,true,false);menuKey.animation=9;
        v.put32(0x808+4*slot,menuKey.packed());v.put32(0x54+4*slot,slot);
    }
    *this=std::move(next);
}
void FieldMenu::close(){*this=FieldMenu{};}
void FieldMenu::reloadModels(const std::filesystem::path& root,const std::array<int,8>& ids,const BattlePersistentState& game,const BattleMemberTables& tables){
    FieldMenu next;next.open(root,ids,game,tables);models=std::move(next.models);images=std::move(next.images);
    auto v=state.view();for(unsigned i=0;i<8;++i)if(ids[i]!=-1){v.put32(0x808+4*i,next.state.view().u32(0x808+4*i));v.put32(0x54+4*i,i);}
}
void FieldMenu::loadJobModel(const std::filesystem::path& root,int position,const MemberStatusImage& member,
    const BattleMemberTables& tables,int previewJob){
    auto costume=member;
    if(previewJob>=0)costume.view().put8(0x34,previewJob);
    auto appearance=battlePlayerAppearance(costume,tables,previewJob>=0?0:costume.view().u32(0x120)&0x80,true,true);
    appearance.animation=9;
    const auto path=root/("fldchr"+std::to_string(appearance.image)+"_"+std::to_string(appearance.palette)+"_1.png");
    auto image=decodeFieldImage(Bytes::load(path));image.source=path;
    auto v=state.view();
    const unsigned physical=v.u32(0x54+4*position);
    auto model=models.at(physical);
    model.clock.sequence=0;
    if(previewJob>=0){jobPreviewModel=std::move(model);jobPreviewImage=std::move(image);}
    else{
        models.at(physical)=std::move(model);
        images.at(physical)=std::move(image);
        v.put32(0x808+4*position,appearance.packed());
    }
}
void FieldMenu::step(std::uint32_t key,std::uint32_t repeat,const std::array<int,8>& ids,
    const std::function<void(int)>& refresh,const std::function<void(int)>& sound,
    const std::function<ConstBattleImageView(int)>& member,FieldItemServices* itemServices,const BattleMemberTables* magicTables,
    FieldSystemMenuServices* system,FieldFormationServices* formation,bool desktopGrid,bool consoleGrid,bool itemsSort,bool reserves) {
    reserveNavigation=reserves;
    if(itemServices)itemServices->reserveNavigation=reserves;
    const auto positions=reserves?rosterPositions(ids):visiblePartyRows;
    auto v=state.view();if(!active())throw Unsupported("MenuFunc requires its active owner");v.put8(2,0);
    if(v.i32(0x14)!=v.i32(0x10)){
        preferredColumn=-1;itemSortFocus=false;commandFocus=-1;
        v.put32(0x10,v.u32(0x14));v.put32(0x18,0);v.put32(0x40,0);
        if(v.i32(0x10)==6){refresh(v.i32(0x38));v.put32(0x3ec,0);}
        else if(v.i32(0x10)==3&&itemServices){v.put64(0x24,0);v.put64(0x2c,0);v.put32(0x2bc,0);v.put8(0x2c4,0);fieldItemListCount(v,itemServices->bag);}
        else if(v.i32(0x10)==4&&magicTables&&itemServices){
            const int id=ids.at(v.i32(0x38));itemServices->equipment(id);v.put32(0x28,0);fieldMagicCommands(magic,itemServices->game,*magicTables,id);
            fieldMagicSpells(magic,itemServices->game,*magicTables,id,magic.commands.empty()?0:magic.commands[0],itemServices->bag,true,itemServices->teleportEnabled);v.put32(0xbe8,magic.commands.size());v.put32(0xbfc,magic.columns);
        }
        else if(v.i32(0x10)==5&&equipmentEnabled&&magicTables&&itemServices){
            const int id=ids.at(v.i32(0x38));
            if(jobFollow&&v.i32(0x44)==3){
                const bool optimized=optimizeFieldEquipment(*itemServices,*magicTables,id);
                notice=optimized?"Equipment optimized for the new job.":"There is no room for the returned equipment.";
                v.put32(0x44,0);
            }
            itemServices->equipment(id);v.put32(0x28,0);v.put32(0x2d4,0);setFieldEquipmentStats(v,itemServices->game.members.at(id).view());for(unsigned i=0;i<13;++i)v.put32(0x308+4*i,v.u32(0x33c+4*i));
        }
        else if(v.i32(0x10)==1&&jobEnabled&&magicTables&&itemServices)openFieldJob(v,*itemServices,*magicTables);
        else if(v.i32(0x10)==2&&abilityEnabled&&magicTables&&itemServices){
            if(jobEnabled&&v.i32(0x44)==2){
                commitFieldJob(v,*itemServices,*magicTables);
                jobFollow=true;
                if(itemServices->jobModel)itemServices->jobModel(v.i32(0x38),-1);
                notice=jobChangedNotice;
                jobPreviewModel={};
                jobPreviewImage={};
            }
            openFieldAbility(v,ability,*itemServices,*magicTables);
        }
        else if(v.i32(0x10)==7&&formationEnabled&&formation){if(!itemServices||!itemServices->models)throw Unsupported("Formation requires its menu model reload owner");itemServices->models();openFieldFormation(v,*formation,false,false,positions);formationWidget={};}
        else if(v.i32(0x10)==8&&systemEnabled&&system){v.put32(0x24,0);v.put32(0x28,0);configRow=0;}
        else if(v.i32(0x10)==9&&systemEnabled&&system){v.put32(0x34,1);confirmSelection=1;}
        else if(v.i32(0x10)==10&&systemEnabled&&system){v.put32(0x14,0);system->request(FieldMenuHostAction::save);}
        else if(v.i32(0x10)==0)jobFollow=false;
        else throw Unsupported("Menu mode requires its native functional screen");
    }
    const auto se=[&](int id){if(sound)sound(id);};
    // A row of commands above a list, reached with Up from the list's first
    // row or Down from its last (FFSeraph's own; the original has touch
    // buttons). `model` is the page's own step; `atTop`/`atBottom` tell
    // whether its cursor is on the first/last row.
    const auto commandRow=[&](int count,const std::function<bool(int)>& enabled,const std::function<void(int)>& run,
        const std::function<void(unsigned,unsigned)>& model,const std::function<bool()>& atTop,const std::function<bool()>& atBottom){
        constexpr unsigned up=0x20004U,down=0x80100U,left=0x10010U,right=0x40040U,ok=0x100020U,back=0x400000U;
        const auto first=[&]{for(int i=0;i<count;++i)if(enabled(i))return i;return -1;};
        if(commandFocus>=count||(commandFocus>=0&&!enabled(commandFocus)))commandFocus=itemsSort?first():-1;
        if(!itemsSort)commandFocus=-1;
        if(commandFocus<0){
            const bool vertical=!(key&(ok|back))&&(repeat&(up|down));
            if(itemsSort&&vertical&&first()>=0&&((repeat&up)?atTop():atBottom())){commandFocus=first();se(1);notice.clear();return;}
            model(key,repeat);return;
        }
        if(key&back){commandFocus=-1;model(key,repeat);return;}
        if(key&ok){run(commandFocus);return;}
        if(repeat&(left|right)){
            const int step=repeat&left?-1:1;int next=commandFocus;
            do next=(next+step+count)%count;while(!enabled(next));
            if(next!=commandFocus){commandFocus=next;se(1);notice.clear();}
            return;
        }
        if(repeat&(up|down)){
            // Up leaves for the list's last row, Down for its first.
            const bool last=repeat&up;const unsigned walk=last?0x80000U:0x20000U;
            commandFocus=-1;se(1);notice.clear();
            for(int i=0;i<512&&!(last?atBottom():atTop());++i)model(walk,walk);
            return;
        }
        // Member switching passes through.
        const unsigned mine=up|down|left|right|ok;
        if((key|repeat)&~mine)model(key&~mine,repeat&~mine);
    };
    if(v.i32(4)==2){if(v.i32(8)>4)v.put8(2,1);}
    else if(v.i32(4)==0){if(v.i32(8)>4){v.put32(4,1);v.put32(8,v.u32(8)+1);}}
    else if(v.i32(4)==1){
        if(v.i32(0x10)==0){
            auto choices=ids;
            if(!reserves&&((jobEnabled&&v.u32(0x20)==0)||(abilityEnabled&&v.u32(0x20)==1)))
                std::fill(choices.begin()+fieldFormationPartySize,choices.end(),-1);
            if(v.i32(0x40)==0){
                if(key&0x100020){const auto selected=v.u32(0x20);
                    // Availability is an explicit PC seam, independent of the original enable mask.
                    if((selected!=5 && !(selected==0&&jobEnabled&&itemServices&&magicTables) && !(selected==1&&abilityEnabled&&itemServices&&magicTables) && !(selected==2&&itemServices) && !(selected==3&&magicTables&&itemServices) && !(selected==4&&equipmentEnabled&&magicTables&&itemServices) && !(selected==6&&formationEnabled&&formation) && !(systemEnabled&&system&&selected>=7&&selected<=9)) || !(v.u32(0x1c)&(1U<<((selected+1)&31)))){notice="This screen is not available yet.";se(3);}
                    else if(selected==9&&!system->saveEnabled()){notice="Save is available on the world map and at save points. Quick Save is available here.";se(3);}
                    else if(selected>=6){notice.clear();se(1);v.put32(0x14,selected+1);}
                    else if(selected==2){notice.clear();se(1);v.put32(0x14,3);}
                    else if(std::all_of(choices.begin(),choices.end(),[](int id){return id==-1;})){notice="No party members.";se(3);}
                    else{notice.clear();se(1);v.put32(0x40,1);v.put32(0x38,fieldMenuNextMember(choices,consoleGrid&&!reserves?v.i32(0x38):0,1));}
                }else if(key&0x400000){se(1);v.put64(4,2);}
                else if(desktopGrid||consoleGrid){
                    const int current=v.i32(0x20),next=fieldMenuGridCursor(current,10,2,repeat);
                    if(next!=current){notice.clear();se(1);v.put32(0x20,next);}
                }
                else if(repeat&0x20004){notice.clear();se(1);v.put32(0x20,(v.u32(0x20)+9)%10);}
                else if(repeat&0x80100){notice.clear();se(1);v.put32(0x20,(v.u32(0x20)+1)%10);}
            }else if(v.i32(0x40)==1){
                if(key&0x100020){
                    if(abilityEnabled&&v.u32(0x20)==1&&!canChangeFieldAbilities(itemServices->game.members.at(ids.at(v.i32(0x38))).view())){
                        notice="This member has no editable abilities.";se(3);
                    }else{if(abilityEnabled&&v.u32(0x20)==1)notice.clear();se(1);v.put32(0x14,v.u32(0x20)+1);}
                }
                else if(key&0x400000){se(1);v.put32(0x40,0);}
                else if(repeat&0x20004)v.put32(0x38,fieldMenuNextMember(choices,v.i32(0x38)-1,-1));
                else if(repeat&0x80100)v.put32(0x38,fieldMenuNextMember(choices,v.i32(0x38)+1,1));
            }
        }else if(v.i32(0x10)==1&&jobEnabled&&magicTables&&itemServices){
            const int prior=v.i32(0x40);
            const int priorMember=v.i32(0x38);
            stepFieldJob(v,*itemServices,*magicTables,key,repeat,notice,desktopGrid||consoleGrid,consoleGrid?&preferredColumn:nullptr);
            if(priorMember!=v.i32(0x38)||v.i32(0x40)==0)preferredColumn=-1;
            if(prior!=2&&v.i32(0x40)==2&&itemServices->jobModel)itemServices->jobModel(v.i32(0x38),fieldJobChoice(v));
        }else if(v.i32(0x10)==2&&abilityEnabled&&magicTables&&itemServices){
            const auto picking=[&]{return v.i32(0x40)==1||v.i32(0x40)==0x15;};
            commandRow(1,[&](int){return picking();},
                [&](int){stepFieldAbility(v,ability,*itemServices,*magicTables,0x200000U,0,notice,jobFollow);},
                [&](unsigned k,unsigned r){stepFieldAbility(v,ability,*itemServices,*magicTables,k,r,notice,jobFollow);},
                [&]{return v.i32(0x2c)<=0;},[&]{return v.i32(0x2c)>=itemServices->game.selectAbilityCount;});
        }else if(v.i32(0x10)==7&&formationEnabled&&formation){
            formationWidget.active=(key&0x100020U)?1:0;formationWidget.selected=v.i32(0x24);
            stepFieldFormation(v,*formation,key,repeat,&formationWidget,positions);formationWidget.active=0;
            if(reserves&&v.i32(0x40)==0)
                v.put32(0x24,std::min(v.i32(0x24),rosterPositions(ids)-1));
        }else if(v.i32(0x10)==3&&itemServices){
            const auto& slots=itemServices->bag.slots.at(itemServices->bag.activeBag);const int cursor=v.i32(0x28);const int id=slots.at(cursor);
            const int phase=v.i32(0x40);
            if(phase==10){v.put32(0x48,v.u32(0x48)-1);if(v.i32(0x48)<=0){v.put32(0x40,0);v.put8(0x2c4,0);}}
            else if(phase==4){if(key&(0x100020|0x400000)){se(1);notice.clear();v.put32(0x40,0);}}
            else if(phase==5){
                if(key&0x400000){se(1);notice.clear();v.put32(0x40,0);v.put8(0x2c4,0);}
                else if(key&0x100020){
                    v.put32(0x2b4,v.u8(0x2c4));
                    if(!fieldItemEffect(v,*itemServices,id,v.i32(0x30))){notice="No effect.";se(3);}else notice="Used "+items.at(id)[0]+".";
                    if(itemServices->bag.counts.at(itemServices->bag.activeBag).at(id)<1){v.put32(0x50,id);v.put32(0x48,6);v.put32(0x40,10);}
                    fieldItemListCount(v,itemServices->bag);
                }else if(!v.u8(0x2c4)){
                    const int direction=repeat&0x20004?-1:repeat&0x80100?1:0;if(direction){const int next=fieldMenuNextMember(ids,v.i32(0x30)+direction,direction);if(next!=v.i32(0x30)){se(1);v.put32(0x30,next);notice.clear();}}
                }
            }else if(phase==0){
                // IsItemSelect: a save-point item (use bit 3) with the Save command's enable bit
                // (+0x1c bit 10 = byte +0x1d bit 2) and IsSaveEnabled; then UseItem closes the menu.
                const bool restItem=restItemsEnabled&&id>0&&itemServices->game.items.count(id)&&
                    (itemServices->game.items.at(id).view().u16(0x20)&0x28U)==0x28U&&!(itemServices->game.items.at(id).view().u16(0x20)&1U);
                if(itemsSort&&((key&0x200000)||(itemSortFocus&&(key&0x100020)))){
                    se(1);fieldSortItemScreen(v,itemServices->bag,itemServices->game);itemSortFocus=true;notice="Items sorted.";
                }else if(itemsSort&&!(key&0x400000)&&itemSortFocus){
                    if(repeat&0x80100){se(1);notice.clear();itemSortFocus=false;}
                }else if(itemsSort&&cursor<2&&(repeat&0x20004)&&!(key&0x500020)){
                    se(1);notice.clear();itemSortFocus=true;
                }else if((key&0x100020)&&restItem){
                    se(1);
                    if(!fieldItemSelectable(itemServices->game.items.at(id).view(),false,(v.u32(0x1c)>>10)&1U,saveAllowed)){notice="This item requires a save point.";se(3);}
                    else if(fieldUseEventItem(*itemServices,id)){notice.clear();v.put64(4,2);}
                }
                else if(key&0x100020){notice=fieldItemUnavailable(itemServices->game,id);
                    if(!notice.empty())se(3);
                    else{se(1);const auto item=itemServices->game.items.at(id).view();const auto t=item.u8(0x10);
                        if(t>=1&&t<=23&&t!=15)v.put32(0x40,4);
                        else if(std::all_of(ids.begin(),ids.end(),[](int id){return id==-1;})){notice="No party members.";se(3);}
                        else{v.put8(0x2c4,item.u8(0x18)==4);v.put32(0x30,fieldMenuNextMember(ids,0,1));v.put32(0x40,5);if(itemServices->models)itemServices->models();}
                    }
                }else if(key&0x200000){se(1);notice.clear();fieldSortItemScreen(v,itemServices->bag,itemServices->game);v.put32(0x40,12);}
                else if(key&0x400000){se(1);notice.clear();v.put32(0x14,0);}
                else{const int delta=repeat&0x10010?-1:repeat&0x40040?1:repeat&0x20004?-2:repeat&0x80100?2:0;
                    const int next=consoleGrid?fieldMenuGridCursor(cursor,v.i32(0x2c8),2,repeat):cursor+delta;
                    if(next!=cursor&&next>=0&&next<v.i32(0x2c8)){se(1);notice.clear();v.put32(0x28,next);}
                }
            }else if(phase==12){
                // Just sorted: Sort again (the original's Sort button), any other key returns to the list.
                if(key&0x200000){se(1);fieldSortItemScreen(v,itemServices->bag,itemServices->game);}
                else if(key&0x7f03fe)v.put32(0x40,0);
            }else throw Unsupported("Field item screen requires its original phase owner");
        }else if(v.i32(0x10)==4&&magicTables&&itemServices){
            auto& s=*itemServices;const int caster=v.i32(0x38),id=ids.at(caster),phase=v.i32(0x40);
            auto build=[&]{fieldMagicSpells(magic,s.game,*magicTables,ids.at(v.i32(0x38)),magic.commands.empty()?0:magic.commands.at(v.i32(0x28)),s.bag,true,s.teleportEnabled);v.put32(0xbfc,magic.columns);};
            if(phase<=1){
                if(key&0x400000){se(1);notice.clear();if(!phase)v.put32(0x14,0);else{v.put32(0x40,0);magic.cursor=0;v.put32(0xbe8,magic.commands.size());}}
                else if(repeat&(0x82|0x208)){const int direction=repeat&0x82?-1:1,next=fieldMenuNextMember(ids,caster+direction,direction);
                    if(next!=caster){se(1);notice.clear();v.put32(0x38,next);s.equipment(ids[next]);fieldMagicCommands(magic,s.game,*magicTables,ids[next]);v.put32(0x28,phase?0:std::min(v.i32(0x28),std::max(0,int(magic.commands.size())-1)));build();v.put32(0x40,0);v.put32(0xbe8,magic.commands.size());}
                }else if(!phase){
                    if(key&0x100020){if(magic.commands.empty()){notice="No magic commands.";se(3);}else{se(1);notice.clear();v.put32(0x40,1);magic.cursor=0;v.put32(0x2b4,0);v.put32(0xbe8,magic.spells.size()/magic.columns);}}
                    else if(!magic.commands.empty()){const int delta=repeat&0x20004?-1:repeat&0x80100?1:0;const int next=std::clamp(v.i32(0x28)+delta,0,int(magic.commands.size())-1);if(next!=v.i32(0x28)){preferredColumn=-1;se(1);notice.clear();v.put32(0x28,next);build();}}
                }else if(key&0x100020){
                    if(magic.spells.empty()){notice="No spells.";se(3);}
                    else{const int spell=magic.spells.at(magic.cursor);const auto definition=s.game.magic.at(spell).view();
                        auto casterData=s.game.members.at(id).view();const int event=definition.u8(0x3c);
                        const bool eventAllowed=event&&fieldMagicSelectable(casterData,definition,spell,true,s.teleportEnabled);
                        notice=fieldMagicUnavailable(s.game,spell,bool(s.callItemEvent));
                        if(event&&s.callItemEvent)magic.selectable.at(magic.cursor)=eventAllowed;
                        if(!magic.selectable.at(magic.cursor)||!notice.empty()){if(notice.empty())notice="This spell cannot be cast now.";se(3);}
                        else if(event){
                            se(1);se(1);notice.clear();s.callItemEvent(event-1);
                            casterData.put32(0x11c,std::uint32_t(std::clamp(casterData.i32(0x11c)-definition.u8(0x19),0,casterData.i32(0x1f4))));
                            if(definition.u8(0x20)&0x10U)v.put64(4,2);
                        }
                        else{se(1);se(1);notice.clear();v.put32(0x40,2);v.put32(0x30,fieldMenuNextMember(ids,0,1));if(s.models)s.models();}
                    }
                }else{const int delta=repeat&0x10010?-1:repeat&0x40040?1:repeat&0x20004?-magic.columns:repeat&0x80100?magic.columns:0;
                    const int next=consoleGrid?fieldMenuGridCursor(magic.cursor,int(magic.spells.size()),magic.columns,repeat,&preferredColumn):magic.cursor+delta;
                    if(next!=magic.cursor&&next>=0&&next<int(magic.spells.size())){se(1);notice.clear();magic.cursor=next;}
                }
            }else if(phase==3){const int spell=magic.spells.at(magic.cursor);if(s.game.members.at(id).view().i32(0x11c)<s.game.magic.at(spell).view().u8(0x19)){v.put32(0x40,1);v.put32(0x2b4,0);}else v.put32(0x40,2);
            }else if(phase==2){
                const int spell=magic.spells.at(magic.cursor);const auto definition=s.game.magic.at(spell).view();
                if(key&0x100020){
                    if(!fieldMagicUnavailable(s.game,spell).empty()){notice=fieldMagicUnavailable(s.game,spell);se(3);}
                    else if(fieldMagicEffect(v,s,spell,true)){notice="Cast "+spells.at(spell)[0]+".";const int cursor=magic.cursor;build();magic.cursor=cursor;v.put32(0x40,3);}
                    else{notice="No effect.";se(3);}
                }else if(key&0x400000){se(1);notice.clear();v.put32(0x40,1);v.put32(0x2b4,0);}
                else if(key&0x250050){if(definition.u8(0x44)&2){se(1);notice.clear();v.put32(0x2b4,v.u32(0x2b4)^1U);}}
                else if(!v.i32(0x2b4)){const int delta=repeat&0x20004?-1:repeat&0x80100?1:0;if(delta){se(1);notice.clear();v.put32(0x30,fieldMenuNextMember(ids,v.i32(0x30)+delta,delta));}}
            }else throw Unsupported("Magic screen requires its original phase owner");
        }else if(v.i32(0x10)==5&&equipmentEnabled&&magicTables&&itemServices){
            const auto slots=[&]{return v.i32(0x40)==1||v.i32(0x40)==10;};
            const auto automatic=[&](bool optimal){
                const int id=ids.at(v.i32(0x38));const bool ok=optimal?optimizeFieldEquipment(*itemServices,*magicTables,id):removeAllFieldEquipment(*itemServices,v.i32(0x38));
                if(optimal||ok)se(ok?1:3);notice=ok?(optimal?"Equipment optimized.":"Equipment removed."):"There is no room for the returned equipment.";
                setFieldEquipmentStats(v,itemServices->game.members.at(id).view());for(unsigned i=0;i<13;++i)v.put32(0x308+4*i,v.u32(0x33c+4*i));v.put32(0x40,0);stepFieldEquipment(v,equipment,*itemServices,*magicTables,0,0,notice);
            };
            const auto model=[&](unsigned k,unsigned r){stepFieldEquipment(v,equipment,*itemServices,*magicTables,k,jobFollow?r&~0x28aU:r,notice);};
            if(equipmentAutoEnabled&&(key&0xc00)&&slots())automatic(key&0x400);
            else commandRow(3,[&](int i){return i==2||(equipmentAutoEnabled&&slots());},
                [&](int i){if(i==2)model(0x200000U,0);else automatic(i==0);},model,
                [&]{return slots()?v.i32(0x2c)<=0:equipment.cursor<=0;},
                [&]{return slots()?v.i32(0x2c)>=4:equipment.cursor>=int(equipment.ids.size())-1;});
        }else if(v.i32(0x10)==8&&systemEnabled&&system){
            if(key&0x400000){se(1);v.put32(0x14,0);}
            else if(repeat&0xa0000){configRow=(configRow+((repeat&0x20000)?6:1))%7;se(1);}
            else if((key|(repeat&0x50000U))&0x150070){
                // A held Left or Right keeps changing the value.
                auto& g=system->game;const int delta=((key|repeat)&0x10010)?-1:1;
                const auto next=[&](int value,int count){return (value+delta+count)%count;};
                if(configRow==0)fieldConfigVolumes(g,std::clamp<int>(g.configBgmVolume+10*delta,0,100),g.configSeVolume);
                else if(configRow==1)fieldConfigVolumes(g,g.configBgmVolume,std::clamp<int>(g.configSeVolume+10*delta,0,100));
                else if(configRow==2)fieldConfigChoice(g,0x1b9+next(g.configActive,2));
                else if(configRow==3)fieldConfigChoice(g,0x1bb+next(g.configCommandMemory,2));
                else if(configRow==4)fieldConfigChoice(g,0x1bd+next(g.configBattleSpeed,6));
                else if(configRow==5)fieldConfigChoice(g,0x1c3+next(g.configMessageSpeed,6));
                else {configSoundtrackDisplay=next(g.configSoundtrack<0?configSoundtrackDisplay:g.configSoundtrack,2);fieldConfigChoice(g,0x1cf+configSoundtrackDisplay);}
                se(1);
            }
        }else if(v.i32(0x10)==9&&systemEnabled&&system){
            if(v.i32(0x40)==0){v.put32(0x40,1);confirmSelection=1;}
            else if(key&0x400000){se(1);v.put32(0x14,0);}
            else if(repeat&0xf0000){confirmSelection^=1;se(1);}
            else if(key&0x100020){
                if(confirmSelection){se(1);v.put32(0x14,0);}
                else {se(2);system->request(FieldMenuHostAction::quickSave);v.put64(4,2);}
            }
        }else if(v.i32(0x10)==6){
            if(!(key&0x100020)){
                if(key&0x400000){se(1);v.put32(0x14,0);}
                else{int slot=v.i32(0x38);
                    if(repeat&0x82)slot=fieldMenuNextMember(ids,slot-1,-1);
                    else if(repeat&0x208)slot=fieldMenuNextMember(ids,slot+1,1);
                    if(slot!=v.i32(0x38)){se(1);refresh(slot);v.put32(0x38,slot);
                        if(!member)throw Unsupported("Status member switching requires its actual refreshed member image");
                        const auto m=member(slot);for(unsigned i=0;i<13;++i){const auto value=i==7?viewAttack(m):m.u32(0x1f0+4*i);v.put32(0x33c+4*i,value);v.put32(0x308+4*i,value);}
                    }
                }
            }
            if(key&0x50050){v.put32(0x3ec,(v.u32(0x3ec)+1)%2);se(1);}
        }
    }
    v.put32(0x18,v.u32(0x18)+1);v.put32(8,v.u32(8)+1);
    // IsSaveEnabled is a real VM call in DrawMainMenu. Execute its logical draw
    // query here, once per menu frame; rasterization remains read-only.
    if(systemEnabled&&system&&v.i32(0x10)==0)saveAllowed=(v.u32(0x1c)&(1U<<10))&&system->saveEnabled();
    for(auto& model:models)if(model.data)model.clock.phase=float(v.i32(0x18));
}
FieldMenuPresentation FieldMenu::presentation(const std::array<int,8>& ids,const BattlePersistentState& game,
    const BattleMemberTables& tables,int money,const std::function<std::string(int)>& message,const FieldItemInventory* bag,
    std::array<int,2> spriteCanvas,std::array<int,2> compact)const {
    FieldMenuPresentation p;
    const auto v=state.view();
    const bool drawSprites=spriteCanvas[0]>0&&spriteCanvas[1]>0;
    // The compact main page uses its own design space (see field_menu.h).
    const bool small=v.i32(0x10)==0&&compact[0]>=fieldMenuCompactMinimum[0]&&compact[1]>=fieldMenuCompactMinimum[1];
    if(small)p.space=compact;
    const MenuCanvas spriteSpace{{0,0,p.space[0],p.space[1]},{0,0,spriteCanvas[0],spriteCanvas[1]}};
    if(drawSprites)p.sprites={spriteCanvas[0],spriteCanvas[1],std::vector<std::uint8_t>(std::size_t(spriteCanvas[0])*spriteCanvas[1]*4)};
    auto drawModel=[&](const BattlePlayerModel& model,const FieldImage& image,int x,int y){
        const std::array<float,2> point{float(std::lround(spriteSpace.x(x))),float(std::lround(spriteSpace.y(y)))};
        const auto& pixels=artworkPixels(image);
        for(const auto& cmd:battleModelDraw(model,point,0))drawBattleRectangle(p.sprites,pixels,cmd);
    };
    auto text=[&](std::string s,int x,int y,int w=0,int flags=0,std::uint32_t color=0xffffffff,int height=20){p.text.push_back({std::move(s),x,y,w,height,flags,color});};
    const auto icon=[&](int frame,int x,int y){if(frame>=0)p.icons.push_back({frame,x,y});};
    const auto itemIcon=[&](int id,int x,int y,bool enabled=true){if(id>0)icon(battleItemListIcon(game.items.at(id).view().u8(0x10),enabled),x,y);};
    auto memberText=[&](int slot,int kind){return fieldMenuMemberText(game.members.at(ids.at(slot)).view(),tables,kind,jobs,message);};
    auto sprite=[&](int slot,int x,int y){if(!drawSprites)return;const auto physical=formationEnabled?v.u32(0x54+4*unsigned(slot)):unsigned(slot);auto model=models.at(physical);const auto m=game.members.at(ids.at(slot)).view();
        model.clock.sequence=(m.i32(0x118)==0 || m.i8(0x120)<0)?9:m.i32(0x118)<=m.i32(0x1f0)/8?3:0;
        drawModel(model,images.at(physical),x,y);
    };
    auto layoutText=[&](unsigned id,int slot){const auto r=fieldMenuLayout(layout,id);std::string value;
        if(r.type==1)value=message(r.value);else if(r.type==5)value=memberText(slot,r.value);else return;
        text(value,r.x,r.y,r.width,r.flags);
    };
    const auto scrollHints=[&](int first,int count,int x,int top,int bottom){
        if(first>0)p.scrollArrows.push_back({{x,top,16,12},false});
        if(first+visiblePartyRows<count)p.scrollArrows.push_back({{x,bottom,16,12},true});
    };
    const auto commandEnabled=[&](unsigned i){
        return ((i==0&&jobEnabled)||i==5||(i==1&&abilityEnabled)||(i==2&&itemsEnabled)||(i==3&&magicEnabled)||(i==4&&equipmentEnabled)||
            (i==6&&formationEnabled)||(systemEnabled&&(i==7||i==8||(i==9&&saveAllowed))))&&(v.u32(0x1c)&(1U<<(i+1)));
    };
    const auto mainHelp=[&]{
        return notice.empty()?(v.i32(0x40)==1?"{members}: change member    {confirm}: select    {cancel}: back":abilityEnabled?"Choose a command.":formationEnabled?"Choose a command. Row, Config and Quick Save are available.":systemEnabled?"Choose a command. Config and Quick Save are available.":equipmentEnabled?"Choose a command. Items, Magic, Equipment and Status are available.":magicEnabled?"Choose a command. Items, Magic and Status are available.":itemsEnabled?"Choose a command. Items and Status are available.":"Choose a command. Status is available."):notice;
    };
    if(small){
        // Compact main page, one UI pixel per design pixel. Tall screens
        // (portrait phones) get two-line rows with sprites and the commands
        // near the bottom; short ones (New 3DS) one-line rows under the
        // commands. The command grid keeps the native 2 x 5 order, so
        // pointer navigation by direction still matches the cursor.
        const int W=p.space[0],H=p.space[1];
        const bool tall=H>=420;
        const int helpH=tall?48:22,cmdRow=tall?52:20,partyRow=tall?68:22;
        const int cmdH=5*cmdRow+8,partyH=visiblePartyRows*partyRow+8,gilH=tall?32:0;
        const int helpY=H-helpH;
        const int partyY=tall?0:cmdH,cmdY=tall?helpY-gilH-cmdH:0;
        p.windows={{{0,partyY,W,partyH}},{{0,cmdY,W,cmdH}},{{0,helpY,W,helpH}}};
        if(tall)p.windows.push_back({0,helpY-gilH,W,gilH});
        const int colW=(W-8)/2;
        for(unsigned i=0;i<10;++i){
            const std::array<int,4> r{4+int(i%2)*colW,cmdY+4+int(i/2)*cmdRow,colW,cmdRow};
            if(v.u32(0x20)==i&&v.i32(0x40)==0)p.selections.push_back(r);
            text(message(23+i),r[0]+10,r[1]+(cmdRow-20)/2,colW-14,0x10,commandEnabled(i)?0xffffffff:0x8295b2ff);
        }
        const bool choosing=v.i32(0x40)==1;
        const int selected=v.i32(0x38);
        const int first=choosing?std::max(0,selected-visiblePartyRows+1):0;
        if(choosing){
            const bool legacyLimited=!reserveNavigation&&((jobEnabled&&v.u32(0x20)==0)||(abilityEnabled&&v.u32(0x20)==1));
            scrollHints(first,legacyLimited?visiblePartyRows:rosterPositions(ids),W-20,partyY+3,partyY+partyH-15);
        }
        constexpr auto detail=0xb6ccebff;
        for(int slot=first;slot<first+visiblePartyRows;++slot)if(ids[slot]!=-1){
            const int y=partyY+4+(slot-first)*partyRow;
            if(choosing&&selected==slot)p.selections.push_back({4,y,W-28,partyRow});
            const auto status=game.members.at(ids[slot]).view().u32(0x120);
            const std::uint32_t hp=status&0x80?0xff6868ff:0xffffffff;
            const char* ailment=status&0x80?"KO":status&1?"Poison":"";
            if(tall){
                sprite(slot,32,y+31);
                text(memberText(slot,0),60,y+2,150);p.text.back().fontSize=16;
                text(memberText(slot,1),60,y+22,150,0,detail);
                text("Lv "+memberText(slot,2),60,y+41,55,0,detail);
                if(*ailment)text(ailment,120,y+41,70,0,status&0x80?0xff6868ff:0xf2a3ffff);
                text("HP",W-170,y+8,25,0,detail);text(memberText(slot,4)+" / "+memberText(slot,5),W-140,y+8,112,4,hp);
                text("MP",W-170,y+30,25,0,detail);text(memberText(slot,6)+" / "+memberText(slot,7),W-140,y+30,112,4);
            }else{
                // name | Lv | HP value | MP value | status, on one 20-pixel line
                text(memberText(slot,0),8,y+1,62);
                text("Lv"+memberText(slot,2),70,y+1,34,0,detail);
                text("HP",104,y+1,16,0,detail);text(memberText(slot,4)+"/"+memberText(slot,5),120,y+1,66,4,hp);
                text("MP",202,y+1,16,0,detail);text(memberText(slot,6)+"/"+memberText(slot,7),218,y+1,46,4);
                if(*ailment)text(ailment,264,y+1,W-288,0,status&0x80?0xff6868ff:0xf2a3ffff);
            }
        }
        if(tall){
            text(message(0x74),14,helpY-gilH+6);text(std::to_string(money),W-14,helpY-gilH+6,0,4);
            text(mainHelp(),12,helpY+4,W-24);
        }else{
            const auto gil=message(0x74)+" "+std::to_string(money);
            const int gilW=int(gil.size())*6+8;
            text(gil,W-8-gilW,helpY+1,gilW,4);
            text(mainHelp(),8,helpY+1,W-24-gilW);
        }
    }else if(v.i32(0x10)==0){
        p.windows={{{0,0,375,336}},{{375,0,265,279}},{{375,279,265,57}},{{0,336,640,48}}};
        for(unsigned i=0;i<10;++i){const auto r=fieldMenuLayout(layout,0x33+i);
            if(v.u32(0x20)==i && v.i32(0x40)==0)p.selections.push_back({r.x,r.y,r.width,r.height});
            text(message(23+i),r.x+14,r.y,r.width-14,0x10,((i==0&&jobEnabled)||i==5||(i==1&&abilityEnabled)||(i==2&&itemsEnabled)||(i==3&&magicEnabled)||(i==4&&equipmentEnabled)||(i==6&&formationEnabled)||(systemEnabled&&(i==7||i==8||(i==9&&saveAllowed)))) && (v.u32(0x1c)&(1U<<(i+1)))?0xffffffff:0x8295b2ff,r.height);
        }
        const bool choosing=v.i32(0x40)==1;
        const int selected=v.i32(0x38);
        const int first=choosing?std::max(0,selected-visiblePartyRows+1):0;
        if(choosing){
            const bool legacyLimited=!reserveNavigation&&((jobEnabled&&v.u32(0x20)==0)||(abilityEnabled&&v.u32(0x20)==1));
            scrollHints(first,legacyLimited?visiblePartyRows:rosterPositions(ids),351,5,320);
        }
        for(int slot=first;slot<first+visiblePartyRows;++slot)if(ids[slot]!=-1){
            const int y=(slot-first)*64;
            if(choosing&&selected==slot)p.selections.push_back({4,y+3,367,62});
            const auto status=game.members.at(ids[slot]).view().u32(0x120);
            constexpr auto detail=0xb6ccebff;
            sprite(slot,36,y+34);
            text(memberText(slot,0),65,y+5,150);p.text.back().fontSize=16;
            text(memberText(slot,1),65,y+26,150,0,detail);
            text("Lv "+memberText(slot,2),65,y+44,55,0,detail);
            text("HP",216,y+10,25,0,detail);
            text(memberText(slot,4)+" / "+memberText(slot,5),245,y+10,110,4,status&0x80?0xff6868ff:0xffffffff);
            text("MP",216,y+32,25,0,detail);
            text(memberText(slot,6)+" / "+memberText(slot,7),245,y+32,110,4);
            if(status&0x80)text("KO",124,y+44,65,0,0xff6868ff);
            else if(status&1)text("Poison",124,y+44,65,0,0xf2a3ffff);
        }
        text(message(0x74),392,291);text(std::to_string(money),620,291,0,4);
        text(notice.empty()?(v.i32(0x40)==1?"{members}: change member    {confirm}: select    {cancel}: back":abilityEnabled?"Choose a command.":formationEnabled?"Choose a command. Row, Config and Quick Save are available.":systemEnabled?"Choose a command. Config and Quick Save are available.":equipmentEnabled?"Choose a command. Items, Magic, Equipment and Status are available.":magicEnabled?"Choose a command. Items, Magic and Status are available.":itemsEnabled?"Choose a command. Items and Status are available.":"Choose a command. Status is available."):notice,14,348);
    }else if(v.i32(0x10)==1&&jobEnabled){
        const int position=v.i32(0x38),phase=v.i32(0x40),job=fieldJobChoice(v);
        const auto m=game.members.at(ids.at(position)).view();
        const auto catalogName=[](const auto& catalog,int id,const char* fallback){
            if(id>=0&&std::size_t(id)<catalog.size()&&!catalog[id].empty()&&!catalog[id][0].empty())return catalog[id][0];
            return std::string(fallback)+std::to_string(id);
        };
        const auto jobName=[&](int id){return catalogName(jobs,id,"Job #");};
        const auto level=[&](int id){return int(m.i8(0xc4+id));};
        const auto cap=[&](int id){return int(m.i8(0xd8+id));};
        p.windows={{{0,0,640,51}},{{0,51,640,41}},{{0,92,640,240}},{{0,332,640,52}}};
        sprite(position,31,26);
        text(memberText(position,0),59,6);
        text(jobName(m.u8(0x34)),59,27);
        text("JP  "+std::to_string(m.i32(0xc0)),510,16);
        if(phase==0)p.selections.push_back({10+310*v.i32(0x24),58,310,25});
        text("Change Job",23,62);
        text("Raise Job Level Cap",333,62);
        if(phase==2){
            if(drawSprites&&jobPreviewModel.data)drawModel(jobPreviewModel,jobPreviewImage,32,121);
            text(jobName(job),58,112);
            if(job>=2)text("Lv "+std::to_string(level(job))+" / "+std::to_string(cap(job)),263,112);
            if(v.i32(0x2c)==0){
                text("Now",293,140);text("Preview",450,140);
                const std::array<const char*,7> labels{"Max HP","Max MP","Strength","Agility","Vitality","Intellect","Mind"};
                for(unsigned i=0;i<labels.size();++i){
                    const int y=158+22*i,now=v.i32(0x308+4*i),after=v.i32(0x33c+4*i);
                    text(labels[i],72,y);text(std::to_string(now),293,y);
                    text(std::to_string(after),450,y,100,0,after==now?0xffffffff:after>now?0x8de8bbff:0xf6a49bff);
                }
            }else{
                text("Party best  "+std::to_string(v.i32(0x6c8)),469,112);
                for(int i=0;i<20;++i){
                    const auto& entry=tables.jobs.at(job).learn[i];
                    std::string reward;
                    if(entry.kind==1)reward=catalogName(abilities,entry.id,"Ability #");
                    else if(entry.kind==2)reward=catalogName(spells,entry.id,"Spell #");
                    else if(entry.kind==3&&entry.id==1)reward="Ability cell";
                    else if(entry.kind==3&&entry.id==2)reward="Job mastered";
                    if(reward.empty())continue;
                    text("Lv "+std::to_string(i+1)+"   "+reward,18+313*(i/10),148+18*(i%10),295,0,
                        i<level(job)?0xffffffff:0x8295b2ff);
                }
            }
        }else if(phase==10){
            p.windows.push_back({139,157,362,105});
            text("Spend 1 JP to raise "+jobName(job)+"'s cap?",153,170,335);
            p.selections.push_back({164+156*v.i32(0x34),209,146,32});
            text("Yes",178,214);text("No",334,214);
        }else{
            const auto physical=v.u32(0x54+4*position);
            const auto& member=game.members.at(ids.at(position));
            auto model=models.at(physical);model.clock.sequence=0;
            for(int i=0;i<v.i32(0x3c0);++i){
                const int id=v.i32(0x370+4*i),x=10+157*(i%4),y=105+42*(i/4);
                if(phase!=0&&v.i32(0x28)==i)p.selections.push_back({x,y,151,39});
                if(drawSprites&&model.data){
                    auto costume=member;costume.view().put8(0x34,id);
                    const auto appearance=battlePlayerAppearance(costume,tables,0,true,true);
                    auto [art,fresh]=jobGridImages.try_emplace({appearance.image,appearance.palette});
                    if(fresh){
                        const auto path=images.at(physical).source.parent_path()/("fldchr"+std::to_string(appearance.image)+"_"+std::to_string(appearance.palette)+"_1.png");
                        if(std::filesystem::is_regular_file(path)){art->second=decodeFieldImage(Bytes::load(path));art->second.source=path;}
                    }
                    if(!art->second.pixels.rgba.empty())drawModel(model,art->second,x+21,y+21);
                }
                text(jobName(id),x+40,y+1,108);
                text((m.u8(0x34)==id?"Current  ":"")+std::string(id>=2?"Lv "+std::to_string(level(id))+"/"+std::to_string(cap(id)):""),x+40,y+18,108,0,0xa9bcd4ff);
            }
            if(!v.i32(0x3c0))text("No jobs available for this member.",23,111);
        }
        const char* controls=phase==0?"{horizontal}: mode    {members}: member    {confirm}: choose    {cancel}: back":
            phase==1?"{move}: job    {members}: member    {confirm}: choose    {cancel}: back":
            phase==2?"{horizontal}: job levels    {confirm}: change job    {cancel}: back":
            "{move}: choose    {confirm}: select    {cancel}: back";
        const int describedJob=phase==1&&v.i32(0x28)<v.i32(0x3c0)?v.i32(0x370+4*v.i32(0x28)):phase==2?job:-1;
        const std::string jobText=describedJob>=0&&std::size_t(describedJob)<jobs.size()&&jobs[std::size_t(describedJob)].size()>1?jobs[std::size_t(describedJob)][1]:"";
        if(notice.empty()&&!jobText.empty())text(jobText,14,336,612,0,0xffffffff,44);
        else text(notice.empty()?controls:notice,14,347);
    }else if(v.i32(0x10)==2&&abilityEnabled){
        const int position=v.i32(0x38);
        const auto m=game.members.at(ids.at(position)).view();
        const int innate=m.i16(0x2f4);
        const auto slots=readAbilitySlots(m);
        const bool picking=v.i32(0x40)==1||v.i32(0x40)==0x15;
        const auto label=[&](int id){
            if(std::size_t(id)<abilities.size()&&!abilities[id].empty()&&!abilities[id][0].empty())return abilities[id][0];
            return "Ability #"+std::to_string(id);
        };
        p.windows={{{0,0,640,48}},{{0,48,300,284}},{{300,48,340,284}},{{0,332,640,52}}};
        sprite(position,32,26);
        text(memberText(position,0),58,5);
        text(memberText(position,1),58,25);
        text(message(24),315,12);
        const bool onCommand=commandFocus>=0&&picking;
        if(picking){
            const char* orders[]{"Job","Type","Cost"};
            const std::array<int,4> sortRect{468,10,164,26};
            if(onCommand)p.selections.push_back(sortRect);
            text(std::string("Sort: ")+orders[std::clamp(v.i32(0x2d0),0,2)],480,12,148);
            p.commands.push_back({sortRect,0x200000U});
        }
        for(int row=0;row<innate+int(slots.capacity);++row){
            const int id=row<innate?m.i16(0x2f6+2*row):slots.cells.at(row-innate);
            const int y=57+row*22;
            if(v.i32(0x28)==row)p.selections.push_back({7,y-1,284,22});
            const auto name=id>0?label(id):id<0?"  Continued":"Empty";
            text(name,15,y,200,0,id>0?0xffffffff:0x8295b2ff);
            if(row<innate)text("Innate",229,y,65,0,0xa9bcd4ff);
        }
        if(!innate&&!slots.capacity)text("No abilities or cells.",15,57);
        if(picking){
            const int top=v.i32(0xbe4)/24;
            for(int row=top;row<=game.selectAbilityCount&&row<top+11;++row){
                const int y=58+24*(row-top),id=row?game.selectAbilities.at(row-1):0;
                if(v.i32(0x2c)==row&&!onCommand)p.selections.push_back({306,y-2,326,24});
                text(id?label(id):"Remove",316,y,235,0,ability.covered(id)?0x8295b2ff:0xffffffff);
                if(id){
                    const int cost=tables.initial.passives.at(id).body[0];
                    text(std::to_string(cost)+(cost==1?" cell":" cells"),562,y,62);
                }
            }
        }else text("Choose a cell to set or remove an ability.",314,59,312);
        const int describedRow=picking?v.i32(0x2c):v.i32(0x28);
        const int described=picking?(describedRow>0&&describedRow<=game.selectAbilityCount?game.selectAbilities.at(describedRow-1):0):
            (describedRow<innate?m.i16(0x2f6+2*describedRow):describedRow-innate<int(slots.cells.size())?slots.cells.at(describedRow-innate):0);
        const std::string abilityText=described>0&&std::size_t(described)<abilities.size()&&abilities[std::size_t(described)].size()>1?abilities[std::size_t(described)][1]:"";
        if(!notice.empty())
            text(notice==jobChangedNotice?"Job changed. Set abilities, then press {cancel} to equip.":notice,14,321,612);
        else if(onCommand)text("Change the order of the list.",14,312,612);
        else if(!abilityText.empty())text(abilityText,14,321,612);
        text(onCommand?"{confirm}: sort    {cancel}: back":picking?"{confirm}: set or remove    {cancel}: back":
            jobFollow?"{confirm}: edit    {cancel}: optimize equipment":
            "{confirm}: edit    {members}: member    {cancel}: back",14,355,612);
    }else if(v.i32(0x10)==7&&formationEnabled){
        p.windows={{{0,0,640,32}},{{0,32,640,280}},{{0,312,640,72}}};text(message(29),14,5);
        const int count=reserveNavigation?rosterPositions(ids):visiblePartyRows;
        const int first=std::max(0,v.i32(0x24)-visiblePartyRows+1);
        scrollHints(first,count,604,36,294);
        for(int slot=first;slot<first+visiblePartyRows;++slot){
            const int y=46+(slot-first)*49;
            const bool picked=v.i32(0x40)==1&&v.i32(0x28)==slot;
            if(v.i32(0x24)==slot)p.selections.push_back({4,y,632,48});
            text(std::to_string(slot+1)+(picked?" >":""),12,y+15,0,0,picked?0xffdf88ff:0xffffffff);
            if(ids[slot]==-1){text("Empty",105,y+15,0,0,0x8295b2ff);continue;}
            const auto m=game.members.at(ids[slot]).view();const int row=m.i32(0x134);
            sprite(slot,48+(row?16:0),y+25);text(memberText(slot,0),105,y+15);text(memberText(slot,1),245,y+15);
            text("HP "+memberText(slot,4)+" / "+memberText(slot,5),390,y+15);
            text(slot>=visiblePartyRows?"Reserve":row?"Back":"Front",620,y+15,0,4);
        }
        text(v.i32(0x40)==1?"{confirm}: swap or change row    {cancel}: cancel pick":"{confirm}: pick    {horizontal}: front/back    {cancel}: back",14,321,612);
        text("{vertical}: choose slot. Rows stay with members when swapping.",14,347,612,0,0xa9bcd4ff);
    }else if(v.i32(0x10)==8&&systemEnabled){
        p.windows={{{0,0,640,32}},{{0,32,640,280}},{{0,312,640,72}}};text(message(30),14,5);
        static constexpr int labels[]{0x1a7,0x1a8,0x1ab,0x1ac,0x1ad,0x1ae,0x1b0};
        const std::array<std::string,7> values{std::to_string(game.configBgmVolume)+"%",std::to_string(game.configSeVolume)+"%",
            message(169+game.configActive),message(173+game.configCommandMemory),std::to_string(game.configBattleSpeed+1),std::to_string(game.configMessageSpeed+1),
            (game.configSoundtrack<0?configSoundtrackDisplay:game.configSoundtrack)?"Chiptune":"Original"};
        for(int row=0;row<7;++row){const int y=43+row*36;const auto r=fieldMenuLayout(layout,labels[row]);
            if(configRow==row)p.selections.push_back({8,y-3,624,32});text(message(r.value),24,y);text("<  "+values[row]+"  >",614,y,0,4);
        }
        text("{vertical}: select    {horizontal}: change    {cancel}: back",14,326);
    }else if(v.i32(0x10)==9&&systemEnabled){
        p.windows={{{0,0,640,384}},{{64,92,512,200}}};text(message(31),20,16);
        text("Create a Quick Save and return to the title?",84,118);
        text("Your numbered save slots will be kept.",84,150);
        text("{confirm}: select    {cancel}: back",84,266,470);
        for(int row=0;row<2;++row){const int y=192+row*36;if(confirmSelection==row)p.selections.push_back({84,y-3,472,32});text(row?"No":"Yes",104,y);}
    }else if(v.i32(0x10)==3&&bag){
        const auto& slots=bag->slots.at(bag->activeBag);const int cursor=v.i32(0x28),id=slots.at(cursor),phase=v.i32(0x40);const bool targets=phase==5||phase==10;
        p.windows={{{0,0,640,32}},{{0,32,640,280}},{{0,312,640,72}}};text(message(25),14,5);text("{cancel}: back",626,5,0,4);
        const auto sortName=[](int mode){return mode==1?"Weapons first":mode==2?"Armor first":"Items first";};
        if(phase==0){if(itemSortFocus)p.selections.push_back(fieldItemsSortRect);text(std::string("Sort (")+sortName(bag->sortMode)+")",210,5,216);}
        else if(phase==12)text(std::string("Sorted: ")+sortName(v.i32(0x2cc)),210,5,216,0,0xa9bcd4ff);
        if(targets){
            const int used=phase==10?v.i32(0x50):id;itemIcon(used,20,42);text(items.at(used)[0]+"  x"+std::to_string(bag->counts.at(bag->activeBag).at(used)),42,39);
            for(int slot=0;slot<8;++slot)if(ids[slot]!=-1){const int col=slot%2,row=slot/2,x=col*320,y=68+row*59;
                if(phase==5&&(v.u8(0x2c4)||v.i32(0x30)==slot))p.selections.push_back(fieldTargetCard(false,slot));
                sprite(slot,x+35,y+30);text(memberText(slot,0),x+65,y+3);text("HP "+memberText(slot,4)+" / "+memberText(slot,5),x+65,y+22);text("MP "+memberText(slot,6)+" / "+memberText(slot,7),x+65,y+39);
                const auto st=game.members.at(ids[slot]).view().u32(0x120);std::string label;if(st&0x80)label="KO";else if(st&0x40)label="Stone";else if(st&1)label="Poison";text(label,x+225,y+3,0,0,0xffcc88ff);
            }
            text(notice.empty()?(v.u8(0x2c4)?"Use on the whole party?":"Choose a party member. {confirm}: use"):notice,14,320,612,0,0xffffffff,56);
        }else if(phase==4&&id){
            const auto item=game.items.at(id).view();itemIcon(id,24,57);text(items.at(id)[0],46,54);text(items.at(id).at(1),24,92,592,0,0xffffffff,84);
            text("STR "+std::to_string(item.i16(0x40))+"   AGI "+std::to_string(item.i16(0x42))+"   VIT "+std::to_string(item.i16(0x44))+"   INT "+std::to_string(item.i16(0x46))+"   MND "+std::to_string(item.i16(0x48)),24,204);
            text("Equipment details. {confirm} or {cancel}: return to Items",14,320,612,0,0xffffffff,56);
        }else{
            const int top=(cursor/2/10)*20,end=std::min(top+20,v.i32(0x2c8));bool any=false;
            for(int k=top;k<end;++k){const int x=(k%2)*320,y=42+((k-top)/2)*26,item=slots[k];if(k==cursor&&!itemSortFocus)p.selections.push_back({x+4,y-1,312,25});if(!item)continue;any=true;
                const bool rest=restItemsEnabled&&game.items.count(item)&&(game.items.at(item).view().u16(0x20)&0x29U)==0x28U;const bool available=rest?saveAllowed:fieldItemUnavailable(game,item).empty();itemIcon(item,x+19,y+3,available);text(items.at(item)[0],x+39,y,229,0,available?0xffffffff:0x8295b2ff);text(std::to_string(bag->counts.at(bag->activeBag).at(item)),x+304,y,0,4,available?0xffffffff:0x8295b2ff);
            }
            if(!any)text("No items.",24,90);text(std::to_string(cursor/2+1)+" / "+std::to_string(v.i32(0xbe8)),626,285,0,4);
            text(!notice.empty()?notice:itemSortFocus?"Sort the inventory.":id?items.at(id).at(1):"{move}: select    {confirm}: use",14,320,612,0,0xffffffff,56);
        }
    }else if(v.i32(0x10)==4){
        const int caster=v.i32(0x38),phase=v.i32(0x40);const auto m=game.members.at(ids.at(caster)).view();
        p.windows={{{0,0,640,32}},{{0,32,640,60}},{{0,312,640,72}}};text(message(26),14,5);text("{cancel}: back",626,5,0,4);
        sprite(caster,35,63);text(memberText(caster,0),65,42);text(memberText(caster,1),210,42);text("MP "+memberText(caster,6)+" / "+memberText(caster,7),620,42,0,4);
        if(phase>=2){
            const int spell=magic.spells.at(magic.cursor);const auto definition=game.magic.at(spell).view();const int frame=magic.icons.at(magic.cursor);
            if(frame)icon(frame,65,68);text(spells.at(spell)[0]+"   MP "+std::to_string(definition.u8(0x19)),frame?84:65,65);
            p.windows.push_back({0,92,640,220});
            for(int slot=0;slot<8;++slot)if(ids[slot]!=-1){const int x=(slot%2)*320,y=94+(slot/2)*54;
                if(v.i32(0x2b4)||v.i32(0x30)==slot)p.selections.push_back(fieldTargetCard(true,slot));sprite(slot,x+34,y+30);text(memberText(slot,0),x+65,y+2);
                text("HP "+memberText(slot,4)+" / "+memberText(slot,5),x+65,y+19);text("MP "+memberText(slot,6)+" / "+memberText(slot,7),x+65,y+36);
                const auto st=game.members.at(ids[slot]).view().u32(0x120);std::string status;
                if(st&0x80)status="KO";else if(st&0x40)status="Stone";else if(st&0x20)status="Toad";else if(st&0x10)status="Mini";else if(st&8)status="Silence";else if(st&4)status="Zombie";else if(st&2)status="Blind";else if(st&1)status="Poison";
                text(status,x+225,y+2,0,0,0xffcc88ff);
            }
            text(notice.empty()?(v.i32(0x2b4)?"All party members. {confirm}: cast":"Choose a party member. {confirm}: cast"):notice,14,320,612);
            if(definition.u8(0x44)&2)text("{horizontal}: one target or all party members",14,346,612,0,0xa9bcd4ff);
        }else{
            p.windows.push_back({0,92,180,220});p.windows.push_back({180,92,460,220});text("{members}: change member",65,65,0,0,0xa9bcd4ff);
            const int command=v.i32(0x28),top=(command/8)*8;
            for(int i=top;i<std::min(top+8,int(magic.commands.size()));++i){const int id=magic.commands[i],y=100+(i-top)*26;if(!phase&&i==command)p.selections.push_back({4,y-1,172,25});text(commands.at(id)[0],20,y,154,0,magic.commandEnabled.at(id)?0xffffffff:0x8295b2ff);}
            if(magic.commands.empty())text("No commands.",16,115);
            const int cell=452/magic.columns,first=(magic.cursor/(8*magic.columns))*(8*magic.columns);
            for(int i=first;i<std::min(first+8*magic.columns,int(magic.spells.size()));++i){const int id=magic.spells[i],x=184+(i%magic.columns)*cell,y=100+((i-first)/magic.columns)*26;
                if(phase==1&&i==magic.cursor)p.selections.push_back({x,y-1,cell-4,25});if(!id)continue;
                const bool enabled=magic.selectable[i]&&fieldMagicUnavailable(game,id,true).empty();const auto color=enabled?0xffffffff:0x8295b2ff;
                const int frame=magic.icons.at(i),inset=frame?34:16;
                if(frame)icon(frame+(enabled?0:1),x+14,y+3);text(spells.at(id)[0],x+inset,y,cell-inset-32,0,color);text(std::to_string(game.magic.at(id).view().u8(0x19)),x+cell-10,y,0,4,color);
            }
            if(magic.spells.empty())text("No spells.",200,115);
            const int chosen=magic.spells.empty()?0:magic.spells.at(magic.cursor);
            text(!notice.empty()?notice:chosen?spells.at(chosen)[1]:"Choose a command, then a spell.",14,320,612,0,0xffffffff,56);
        }
    }else if(v.i32(0x10)==5&&bag){
        const int slot=v.i32(0x38),part=v.i32(0x2c),phase=v.i32(0x40),sort=v.i32(0x2d4);const bool choosing=phase==2||phase==11;const auto m=game.members.at(ids.at(slot)).view();
        p.windows={{{0,0,640,32}},{{0,32,640,60}},{{0,92,360,220}},{{360,92,280,220}},{{0,312,640,72}}};text(message(27),14,5);if(!choosing&&!jobFollow)text("{members}: member",190,5,300,0,0xa9bcd4ff);text("{cancel}: back",626,5,0,4);
        sprite(slot,35,63);text(memberText(slot,0),65,42);text(memberText(slot,1),220,42);text("HP "+memberText(slot,4)+" / "+memberText(slot,5),620,42,0,4);text("MP "+memberText(slot,6)+" / "+memberText(slot,7),620,65,0,4);
        const std::string sortName=sort==2?"Type":part<2?(sort==0?"Attack":"Shields first"):(sort==0?"Defense":"Magic defense");
        // The command row: Optimize and Remove all act on the slots, Sort on the list.
        const bool onCommand=commandFocus>=0;
        {
            struct Entry {std::string label;int x,width;std::uint32_t key;bool shown,enabled;};
            const Entry entries[]{{"Optimize",88,100,0x400U,equipmentAutoEnabled,!choosing},{"Remove all",200,116,0x800U,equipmentAutoEnabled,!choosing},
                {"Sort: "+sortName,328,196,0x200000U,true,true}};
            for(int i=0;i<3;++i){
                const auto& e=entries[i];
                if(!e.shown)continue;
                const std::array<int,4> r{e.x,62,e.width,26};
                if(commandFocus==i&&e.enabled)p.selections.push_back(r);
                text(e.label,e.x+8,65,e.width-12,0,e.enabled?0xffffffff:0x8295b2ff);
                if(e.enabled)p.commands.push_back({r,e.key});
            }
        }
        if(choosing){const int first=(equipment.cursor/8)*8;for(int i=first;i<std::min(first+8,int(equipment.ids.size()));++i){const int id=equipment.ids[i],y=100+25*(i-first);if(i==equipment.cursor&&!onCommand)p.selections.push_back({4,y-1,352,24});
                const bool enabled=id?bag->counts.at(bag->activeBag).at(id)>0:m.i16(0x4e +2*part)!=0;const auto color=enabled?0xffffffff:0x8295b2ff;
                itemIcon(id,20,y+3,enabled);text(id?items.at(id)[0]:"Remove",id?39:20,y,id?269:288,0,color);if(id)text(std::to_string(bag->counts.at(bag->activeBag).at(id)),340,y,0,4,color);
            }
        }else for(int i=0;i<5;++i){const int y=100+40*i,id=m.u16(0x4e +2*i);if(i==part&&!onCommand)p.selections.push_back({4,y-1,352,36});const bool enabled=equipmentPartSelectable(game,m,i);const auto color=enabled?0xffffffff:0x8295b2ff;text(message(0x4a+i),20,y,96,0,color);itemIcon(id,120,y+3,enabled);text(id?items.at(id)[0]:message(12),id?139:120,y,id?207:226,0,color);}
        const char* labels[]{"Max HP","Max MP","Strength","Agility","Stamina","Intellect","Spirit","Attack","Accuracy","Defense","Evasion","Magic DEF","Magic EVA"};
        text("Now",531,94,0,4,0xffe8a9ff,16);p.text.back().fontSize=12;text("After",626,94,0,4,0xffe8a9ff,16);p.text.back().fontSize=12;
        const auto current=fieldEquipmentStats(m);for(unsigned i=0;i<13;++i){const int y=111+15*i,after=v.i32(0x33c+4*i);text(labels[i],372,y,120,0,0xffffffff,16);p.text.back().fontSize=12;text(std::to_string(current[i]),531,y,0,4,0xffffffff,16);p.text.back().fontSize=12;
            text(choosing?std::to_string(after):"--",626,y,0,4,!choosing||after==current[i]?0xffffffff:after>current[i]?0x73ed93ff:0xff8f8fff,16);p.text.back().fontSize=12;
        }
        const int selected=choosing?equipment.ids.at(equipment.cursor):m.u16(0x4e +2*part);
        const char* commandHelp[]{"Equip the strongest equipment in the bag.","Remove all equipment.","Change the order of the list."};
        text(!notice.empty()?notice:onCommand?commandHelp[std::clamp(commandFocus,0,2)]:selected?items.at(selected)[1]:choosing?"Remove the selected slot's equipment.":"Nothing equipped.",14,320,612,0,0xffffffff,56);
    }else if(v.i32(0x10)==6){
        const int slot=v.i32(0x38);const auto m=game.members.at(ids.at(slot)).view();
        p.windows={{{0,24,640,312}},{{0,336,640,48}}};text(message(0x97+v.i32(0x3ec)),12,0,640,0x10,0xffffffff,24);
        text(memberText(slot,0),112,48);sprite(slot,72,56);
        if(!v.i32(0x3ec)){
            for(unsigned id=0xd5;id<=0x106;++id){if(id>=0xe7 && id<=0xe8)continue;
                const auto r=fieldMenuLayout(layout,id);if(r.type!=1 && r.type!=5)continue;
                if(id>=0xdf && id<=0xe2){const bool eligible=tables.jobs.at(m.u8(0x34)).flags&1;if((id==0xe2)==eligible)continue;}
                layoutText(id,slot);auto& t=p.text.back();if(id==0xdc)t.color=0x00e9ffff;
                if(id==0xea && m.i32(0x118)<=m.i32(0x1f0)/8)t.color=m.i32(0x118)?0xf26522ff:0xff0000ff;
                if(id>=0xf2 && id<=0xfa && !(id&1)){const unsigned index=(id-0xf2)/2+2;
                    const auto delta=std::int32_t(m.u32(0x1f0+4*index)-m.u32(0x1d4+4*index));if(delta)t.color=delta>0?0x00ff00ff:0xff0000ff;
                }
            }
            const auto iconLayout=fieldMenuLayout(layout,0x106);
            const auto mask=tables.jobs.at(m.u8(0x34)).base.flags;
            if(drawSprites)for(const auto& icon:fieldMenuEquipmentIcons(mask,iconLayout.x,iconLayout.y)){
                const auto& r=systemAnimation.frames.at(icon[0]);const int texture=systemAnimation.imageReferences.at(r.texture)[1];
                if(texture<0 || texture>=4)throw Unsupported("Status equipment icon requires its original system texture");
                BattleDrawCommand cmd;cmd.source={int(r.x),int(r.y),int(r.width),int(r.height)};
                cmd.destination={float(std::lround(spriteSpace.x(icon[1]))),float(std::lround(spriteSpace.y(icon[2]))),float(r.width),float(r.height)};
                drawBattleRectangle(p.sprites,artworkPixels(systemImages[texture]),cmd);
            }
        }else{
            p.windows.push_back({232,56,344,104});p.windows.push_back({64,88,133,240});
            for(unsigned i=0;i<5;++i){const auto item=m.u16(0x4e +2*i);const int y=60+20*i;text(message(0x4a+i),246,y);itemIcon(item,360,y+3);text(items.at(item)[0],item?379:360,y);}
            text(message(0x5a),76,91,0,0,0xffe8a9ff);
            const auto n=m.i16(0x412);if(n<0 || n>64)throw Unsupported("Status command list outside original owner");
            for(int i=0;i<n && i<10;++i)text(commands.at(m.u16(0x414+2*i))[0],76,114+20*i);
            const int innate=m.i16(0x2f4),capacity=m.i16(0x302);
            if(innate<0 || innate>6 || capacity<0 || capacity>6)throw Unsupported("Status ability slots outside original owner");
            // Keep both six-slot groups above the navigation footer.
            constexpr int abilityTop=166,abilityWidth=196,rowHeight=22;
            const int columns=innate&&capacity?2:1;
            for(unsigned section=0;section<2;++section){
                const int count=section?capacity:innate;if(!count)continue;
                const int x=232+(columns==2?int(section)*200:0),width=columns==2?abilityWidth:344;
                p.windows.push_back({x,abilityTop,width,28+count*rowHeight});
                text(message(section?24:0x1d2),x+12,abilityTop+5,width-24,0,0xffe8a9ff);
                for(int i=0;i<count;){
                    const int id=m.i16((section?0x304:0x2f6)+2*i);
                    const int span=section&&id>0?tables.initial.passives.at(id).body[0]:1;
                    if(span<1||i+span>count)throw Unsupported("Status ability span outside original slot owner");
                    text(id>0?abilities.at(id)[0]:message(12),x+12,abilityTop+26+rowHeight*i+(span-1)*rowHeight/2,
                        width-24,0,section?0xffffffff:0xffcc00ff);
                    i+=span;
                }
            }
        }
        text("{members}: member    {horizontal}: page    {cancel}: back",14,348);
    }
    return p;
}
}
