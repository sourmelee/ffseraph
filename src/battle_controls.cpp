#include "battle_controls.h"
#include <algorithm>
#include <cmath>

namespace seraph {
namespace {
unsigned slotOf(std::uint64_t h) {
    const auto n=battleActorSlot(h);if(!n || *n<0 || *n>=13) throw Unsupported("Battle controls lack an actual actor");return unsigned(*n);
}
void requireOwners(const BattleSceneWork& scene,const BattleState& b) {
    if(!scene.initialized || b.view().u64(0x6e50)!=BattleSceneWork::subListsHandle || b.view().u64(0x6e70)!=BattleSceneWork::subWidgetsHandle)
        throw Unsupported("Battle controls require original scene list/widget owners");
    for(unsigned i=0;i<6;++i) if(!scene.subLists[i] || !scene.subWidgets[i]) throw Unsupported("Missing battle control owner");
}
void initializeList(BattleMenuList& l) {
    // Initialize/Release preserve the base MenuItem id, visibility and enabled byte.
    l.buttons.clear();l.rect={};l.scroll={};l.velocity={};l.contentSize={};
    l.dragging=l.hovered=l.focused=false;l.initialized=true;
}
void prepareRows(BattleControls& c,BattleSceneWork& scene,unsigned index,int id,
    const std::vector<int>& values,const BattleTargetName& label,bool enabled) {
    auto& l=*scene.subLists[index];auto& w=*scene.subWidgets[index];
    w={};c.headings[index].reset();c.targetButtons[index].clear();initializeList(l);l.id=id;l.rect={498,54,140,220};
    auto& r=c.rows[index];r={};r.values=values;r.fontSize=(index==0 && c.language!=1 && c.language!=2)?18:14;
    for(const int value:values) {
        auto p=std::make_unique<BattleMenuButton>();p->id=value;p->text=label(value);p->active=enabled;
        p->rect={500,56+int(l.buttons.size())*r.itemHeight,136,r.itemHeight};l.buttons.push_back(std::move(p));
    }
    l.contentSize={136.0f,float(values.size()*r.itemHeight)};
    w.items.push_back(100+index); // Portable identity for borrowed scene list, not a new owner.
}
void heading(BattleControls& c,BattleSceneWork& scene,unsigned index,int id,int image,const std::string& text) {
    auto p=std::make_unique<BattleMenuButton>();p->style=3;p->id=id;p->image=image;p->text=text;p->rect={500,8,136,40};
    c.headings[index]=std::move(p);c.rows[index].heading=text;scene.subWidgets[index]->items.push_back(200+index);
}
std::optional<int> keyboardRow(BattleControls& c,BattleSceneWork& scene,unsigned index,const BattleMenuInput& input) {
    auto& r=c.rows[index];auto& l=*scene.subLists[index];auto& w=*scene.subWidgets[index];
    w.active=false;w.resultType=w.resultItem=w.resultParam=0;
    if(r.values.empty()) return {};
    const bool pointer=input.pointerOn(int(index),int(r.values.size()));
    if(pointer) r.cursor=input.row;
    else if(input.up!=input.down){
        // Wraps at both ends.
        const int count=int(r.values.size());
        r.cursor=((std::clamp(r.cursor,0,count-1)+(input.down?1:-1))%count+count)%count;
    }
    for(unsigned i=0;i<l.buttons.size();++i) l.buttons[i]->selected=int(i)==r.cursor;
    // Keep the selected row visible; this is the keyboard equivalent of the
    // original SetViewEnableItemID, not a change to the game's selection rule.
    const int top=r.cursor*r.itemHeight,bottom=top+r.itemHeight;
    if(top+l.scroll[1]<0) l.scroll[1]=float(-top);
    if(bottom+l.scroll[1]>l.rect[3]-4) l.scroll[1]=float(l.rect[3]-4-bottom);
    if(!input.confirm && !(pointer && input.pick)) return {};
    w.resultType=1;w.resultItem=l.id;w.resultParam=r.cursor;return r.cursor;
}
void resetResult(BattleMenuWidget& w) {w.resultType=w.resultItem=w.resultParam=0;w.active=false;}
void targetCursor(BattleControls& c,BattleSceneWork& scene,BattleState& b,int mode,unsigned partySlots,
    const std::array<BattlePlayerModel,13>& models,const BattleTargetName& label,const std::string& cancel) {
    const auto a=b.actor(slotOf(b.view().u64(0x6e20)));const int pass=a.i32(0x478);
    if(pass<0 || pass>=3) throw Unsupported("Target list exceeds original three pass widgets");
    auto v=b.view();v.put32(0x7c54,mode);v.put32(0x7c58,mode);
    prepareRows(c,scene,unsigned(pass+3),5,battleTargetIDs(b,partySlots,mode,v.u32(0x7c50),models),label,true);
    const unsigned index=unsigned(pass+3);const auto flags=v.u32(0x7c50);const bool mirror=v.u32(0x7de8)&4U;
    auto& items=scene.subWidgets[index]->items;items.clear();
    const auto add=[&](int id,int image,int x) {
        auto p=std::make_unique<BattleMenuButton>();p->style=0;p->id=id;p->image=image;p->rect={x,233,64,40};p->caption=true;p->alpha=160;
        items.push_back(400+index*16+c.targetButtons[index].size());c.targetButtons[index].push_back(std::move(p));
    };
    for(const int id:c.rows[index].values) if((id==-4 && (flags&4U)) || (id==-2 && (flags&1U))) add(id,0xa1,mirror?350:76);
    items.push_back(100+index);
    if(mode<2) {if(flags&4U) add(-5,0xa3,mirror?422:4);else if(flags&8U) add(-4,0xa3,mirror?422:4);}
    else if(mode==4 || mode==5) {if(flags&1U) add(-3,0xa3,mirror?422:4);else if(flags&2U) add(-2,0xa3,mirror?422:4);}
    heading(c,scene,index,2,1,cancel);
    // Original optional buttons are owned and ordered. Desktop arrows supply
    // their side switch; icon drawing/touch hit testing remain presentation seams.
}
void setTarget(BattleState& b,int id) {
    auto v=b.view();v.put32(0x7c5c,id);
    if(id==-6) v.put32(0x7c54,8);
    else if(id==-4) v.put32(0x7c54,5);
    else if(id==-2) v.put32(0x7c54,v.i32(0x7c58)==11?11:1);
    else if(id>=0 && id<13) {v.put64(0x7c60,battleActorHandle(id));v.put32(0x7c54,b.actor(unsigned(id)).i32(0x14)==0?0:4);}
}
int cursorInt(float f) {
    if(std::isnan(f)) return 0;
    if(double(f)>=2147483647.0) return INT32_MAX;
    if(double(f)<=-2147483648.0) return INT32_MIN;
    return int(f);
}
}
std::vector<std::vector<std::string>> battleLocalizedSection(const Bytes& b,unsigned header,int fields,int language) {
    if(language<0 || language>=6 || fields<1) throw Unsupported("Localized battle section shape");
    std::size_t at=b.le32(header),end=b.le32(header+4);
    if(at>=end || end>b.data.size()) throw Unsupported("Localized battle section bounds");
    const int count=b.sbe16(at);at+=2;if(count<0) throw Unsupported("Negative localized battle record count");
    std::vector<std::vector<std::string>> out(static_cast<std::size_t>(count),std::vector<std::string>(static_cast<std::size_t>(fields)));
    for(int i=0;i<count;++i) for(int lang=0;lang<6;++lang) for(int field=0;field<fields;++field) {
        if(at+2>end) throw Unsupported("Truncated localized battle string length");
        const int size=b.sbe16(at);at+=2;
        if(size<0 || std::size_t(size)+1>end-at || b.u8(at+size)!=0) throw Unsupported("Localized battle string bounds/terminator");
        if(lang==language) out[i][field]=std::string(b.data.begin()+at,b.data.begin()+at+size);
        at+=std::size_t(size)+1;
    }
    return out;
}
void loadBattleControlMessages(BattleControls& c,const Bytes& b,int language) {
    c.language=language;c.commands.clear();c.enemies.clear();c.items.clear();c.spells.clear();
    for(const auto& row:battleLocalizedSection(b,0x18,2,language)) c.commands.push_back({row[0],row[1]});
    for(const auto& row:battleLocalizedSection(b,0x1c,2,language)) c.items.push_back({row[0],row[1]});
    for(const auto& row:battleLocalizedSection(b,0x24,2,language)) c.spells.push_back({row[0],row[1]});
    for(const auto& row:battleLocalizedSection(b,0x34,1,language)) c.enemies.push_back(row[0]);
    for(const auto& row:battleLocalizedSection(b,0x20,2,language))c.jobs.push_back(row[0]);
    for(const auto& row:battleLocalizedSection(b,0x28,2,language))c.abilities.push_back(row[0]);
}
void releaseBattleControlList(BattleControls& c,BattleSceneWork& scene,unsigned i) {
    if(i>=6 || !scene.subLists[i]) throw Unsupported("Missing released command list");
    initializeList(*scene.subLists[i]);c.rows[i]={};
    // EndBattleMenu releases list strings. Widget-owned buttons survive until
    // its next Finalize, just as the original borrowed list attachment does.
}
void initializeBattleControlLists(BattleControls& c,BattleSceneWork& scene) {
    for(unsigned i=0;i<6;++i) releaseBattleControlList(c,scene,i);
}
void prepareBattleCommandList(BattleControls& c,BattleSceneWork& scene,BattleState& b,const std::string& name) {
    requireOwners(scene,b);auto v=b.view();if(!v.u8(0x6e0d) || !v.u64(0x6e20)) return;
    if(v.i32(0x6e80)<0 || v.i32(0x6e80)>64) throw Unsupported("Command count outside original enable owner");
    std::vector<int> ids;for(int i=0;i<v.i32(0x6e80);++i) ids.push_back(v.i32(0x6e84+4*i));
    prepareRows(c,scene,0,3,ids,[&](int id){return c.commands.at(std::size_t(id))[0];},false);
    heading(c,scene,0,7,-1,name);
    for(unsigned i=0;i<2;++i) {
        // Hidden move-button owners retain their source anchor. Icon-derived
        // extents are not used until queued actor switching is connected.
        auto p=std::make_unique<BattleMenuButton>();p->id=-1;p->image=-1;p->rect={i?634:502,28,0,0};
        p->visible=false;p->touch=false;c.actorSwitch[i]=std::move(p);
        scene.subWidgets[0]->items.push_back(300+i);v.put64(0x6e58+8*i,300+i);
    }
}
void updateBattleCommandRows(BattleControls&,BattleSceneWork& scene,const BattleState& b) {
    requireOwners(scene,b);auto& l=*scene.subLists[0];
    if(l.buttons.empty()) return;
    const auto v=b.view();const int count=v.i32(0x6e80);
    if(count<0 || std::size_t(count)>l.buttons.size()) throw Unsupported("CheckBattleMenuCommand exceeds allocated rows");
    for(int i=0;i<count;++i) {
        const int id=v.i32(0x6e84+4*i);if(id<0 || id>=64) throw Unsupported("Command row enable index outside original owner");
        l.buttons[i]->active=v.u8(0x6f84+unsigned(id))!=0;
    }
}
std::optional<int> selectBattleCommandRow(BattleControls& c,BattleSceneWork& scene,const BattleState& b,const BattleMenuInput& input) {
    requireOwners(scene,b);
    if((input.left || input.right) && c.retainActorSwitchBoundary) {
        if(b.view().u8(0x6e34) && b.view().i32(0x7fe8)!=b.view().i32(0x7fec))
            throw Unsupported("BattleMenuMain requires queued actor switching");
    }
    const auto result=keyboardRow(c,scene,0,input);resetResult(*scene.subWidgets[0]);return result;
}
void prepareBattleItemList(BattleControls& c,BattleSceneWork& scene,const BattleState& b,bool header,const std::string& equip,const std::string& back) {
    requireOwners(scene,b);const auto v=b.view();const auto a=b.actor(slotOf(v.u64(0x6e20)));const unsigned index=unsigned(a.i32(0x478)+1);
    if(index>=5)throw Unsupported("Item list widget depth");
    const int cols=v.i32(0x6fc4),n=v.i32(0x6fc8);std::vector<int> ids;
    if(header)ids.assign(cols,-2);
    for(int i=0;i<n;++i)ids.push_back(v.i32(0x6fcc+4*i));
    prepareRows(c,scene,index,4,ids,[&](int id){return id==-2?equip:id>0?(v.i32(0x6e18)==2?c.spells:c.items).at(id)[0]:std::string{};},false);
    auto& r=c.rows[index];auto& l=*scene.subLists[index];r.columns=cols;r.itemHeight=42;r.cursor=header?cols:0;
    l.rect={0,56,592,216};l.contentSize={592.0f,float((ids.size()+cols-1)/cols*r.itemHeight)};
    for(unsigned i=0;i<l.buttons.size();++i)l.buttons[i]->rect={4+int(i%cols)*(588/cols),58+int(i/cols)*r.itemHeight,588/cols,r.itemHeight};
    if(header){l.buttons[0]->rect[2]=588;for(int i=1;i<cols;++i)l.buttons[i]->visible=false;}
    heading(c,scene,index,2,1,back);
}
void updateBattleItemRows(BattleControls& c,BattleSceneWork& scene,const BattleState& b,const std::function<int(int)>& count) {
    requireOwners(scene,b);const auto v=b.view();const auto a=b.actor(slotOf(v.u64(0x6e20)));const unsigned index=unsigned(a.i32(0x478)+1);
    const bool spells=v.i32(0x6e18)==2;const int offset=(!spells&&(v.u32(0x6e14)&2U))?v.i32(0x6fc4):0;
    auto& l=*scene.subLists.at(index);
    for(unsigned i=0;i<l.buttons.size();++i){auto& row=*l.buttons[i];
        row.active=int(i)<offset || v.u8(0x79cc+i-offset);row.count=!spells&&row.id>0?count(row.id):-1;
        if(row.id>0)row.image=spells?-1:0x3a; // PC item glyph; Android atlas rendering remains separate.
    }
}
std::optional<int> selectBattleItemRow(BattleControls& c,BattleSceneWork& scene,const BattleState& b,const BattleMenuInput& input) {
    requireOwners(scene,b);const auto a=b.actor(slotOf(b.view().u64(0x6e20)));const unsigned index=unsigned(a.i32(0x478)+1);
    auto& r=c.rows.at(index);auto& l=*scene.subLists.at(index);if(r.values.empty())return {};
    const int cols=r.columns,n=int(r.values.size()),row=r.cursor/cols,col=r.cursor%cols;
    const bool pointer=input.pointerOn(int(index),n);
    if(pointer)r.cursor=input.row;
    else{
        // Every edge wraps.
        const int rows=(n-1)/cols+1;
        const int nextRow=((row+int(input.down)-int(input.up))%rows+rows)%rows;
        const int nextCol=((col+int(input.right)-int(input.left))%cols+cols)%cols;
        r.cursor=std::min(n-1,nextRow*cols+nextCol);
    }
    if(b.view().i32(0x6e18)!=2 && (b.view().u32(0x6e14)&2U) && r.cursor<cols)r.cursor=0;
    const int top=(r.cursor/cols)*r.itemHeight,bottom=top+r.itemHeight;
    if(top+l.scroll[1]<0)l.scroll[1]=float(-top);
    if(bottom+l.scroll[1]>l.rect[3]-4)l.scroll[1]=float(l.rect[3]-4-bottom);
    if(input.confirm || (pointer && input.pick))return r.cursor;return {};
}
void prepareBattleEquipmentList(BattleControls& c,BattleSceneWork& scene,BattleState& b,const std::string& remove,const std::string& back) {
    requireOwners(scene,b);const auto v=b.view();const int n=v.i32(0x6fc8);std::vector<int> ids;
    if(n<2 || n>640)throw Unsupported("Equipment widget candidate count");
    for(int i=0;i<n;++i)ids.push_back(v.i32(0x6fcc+4*i));
    prepareRows(c,scene,5,4,ids,[&](int id){return id==0?remove:id>0?c.items.at(id)[0]:std::string{};},false);
    auto& r=c.rows[5];auto& l=*scene.subLists[5];r.columns=2;r.itemHeight=42;
    l.rect={0,95,592,173};l.contentSize={592.0f,float((ids.size()+1)/2*r.itemHeight)};
    for(unsigned i=0;i<l.buttons.size();++i)l.buttons[i]->rect={4+int(i%2)*294,97+int(i/2)*r.itemHeight,294,r.itemHeight};
    heading(c,scene,5,2,1,back);
    // The equipment list is already attached by prepareRows. This alias is
    // retained in the battle image for replay compatibility.
    b.view().put64(0x6e68,500);
}
void updateBattleEquipmentRows(BattleControls& c,BattleSceneWork& scene,const BattleState& b,const std::function<int(int)>& count) {
    requireOwners(scene,b);const auto v=b.view();auto& l=*scene.subLists[5];
    if(l.buttons.size()!=std::size_t(v.i32(0x6fc8)))throw Unsupported("Equipment rows lost their native list");
    for(unsigned i=0;i<l.buttons.size();++i){auto& row=*l.buttons[i];row.active=v.u8(0x79cc+i)!=0;row.count=row.id>0?count(row.id):-1;}
    (void)c;
}
BattleEquipmentSelection selectBattleEquipmentRow(BattleControls& c,BattleSceneWork& scene,const BattleState& b,const BattleMenuInput& input) {
    requireOwners(scene,b);auto& r=c.rows[5];auto& l=*scene.subLists[5];BattleEquipmentSelection out;
    if(input.pointerOn(6,2)) {
        // A hand box: the other hand switches; the current hand highlights it, a lift uses it.
        if(input.row!=b.view().i32(0x6e18)-4){if(input.pick)out.hand=input.row;return out;}
        r.cursor=-1;out.useEquipped=input.pick;return out;
    }
    if(input.pointerOn(5,int(r.values.size()))) {
        r.cursor=input.row;
        const int top=r.cursor/2*r.itemHeight,bottom=top+r.itemHeight;
        if(top+l.scroll[1]<0)l.scroll[1]=float(-top);
        if(bottom+l.scroll[1]>l.rect[3]-4)l.scroll[1]=float(l.rect[3]-4-bottom);
        if(input.pick)out.row=r.cursor;return out;
    }
    if(r.cursor<0) {
        if(input.left!=input.right)out.hand=input.right?1:0;
        else if(input.down)r.cursor=0;
        else if(input.confirm)out.useEquipped=true;
        return out;
    }
    if(input.up && r.cursor<2){r.cursor=-1;return out;}
    const int row=r.cursor/2,col=r.cursor%2;
    // Down from the last row wraps to the first; Left and Right wrap in the row.
    const int lastRow=int((r.values.size()-1)/2);
    const int nextRow=row+int(input.down)-int(input.up)>lastRow?0:std::max(0,row+int(input.down)-int(input.up));
    r.cursor=std::min(int(r.values.size())-1,nextRow*2+((col+int(input.right)-int(input.left))%2+2)%2);
    const int top=r.cursor/2*r.itemHeight,bottom=top+r.itemHeight;
    if(top+l.scroll[1]<0)l.scroll[1]=float(-top);
    if(bottom+l.scroll[1]>l.rect[3]-4)l.scroll[1]=float(l.rect[3]-4-bottom);
    if(input.confirm)out.row=r.cursor;return out;
}
std::vector<int> battleTargetIDs(const BattleState& b,unsigned partySlots,int mode,unsigned flags,const std::array<BattlePlayerModel,13>& models) {
    if(partySlots>5) throw Unsupported("Target list party partition");
    std::vector<int> ids;
    const auto eligible=[&](unsigned slot) {
        const auto a=b.actor(slot);if(!a.u8(0) || !a.u64(0x648)) return false;
        return a.i32(0x14)==1?!(a.u32(0xb4)&0xc0U):a.i32(0x14)!=0 || !(a.u32(0xb8)&0x20400U);
    };
    if(mode==0 || mode==1) {
        if(flags&1U) for(unsigned i=0;i<partySlots;++i) if(eligible(i)) ids.push_back(int(i));
        if(flags&2U) ids.push_back(-2);
    } else if(mode==4 || mode==5) {
        if(flags&4U) {
            std::vector<std::pair<std::int32_t,int>> sorted;
            for(unsigned i=5;i<13;++i) if(eligible(i)) {
                const auto a=b.actor(i);const auto box=models[i].box;
                const auto x=std::uint32_t(cursorInt(float(a.i32(0x63c))-box[0]*0.5f));
                const auto y=std::uint32_t(cursorInt(box[1]*0.5f+float(a.i32(0x640))));
                sorted.emplace_back(std::int32_t((13U-i)|(x<<20)|(y<<8)),int(i));
            }
            std::sort(sorted.rbegin(),sorted.rend());for(auto [key,id]:sorted) ids.push_back(id);
        }
        if(flags&8U) ids.push_back(-4);
    } else if(mode==8) ids.push_back(-6);
    else if(mode==9) {if(b.view().u64(0x6e20)) ids.push_back(int(slotOf(b.view().u64(0x6e20))));}
    else if(mode==11) ids.push_back(-2);
    return ids;
}
void startBattleTargetSelection(BattleControls& c,BattleSceneWork& scene,BattleState& b,unsigned flags,unsigned partySlots,
    const std::array<BattlePlayerModel,13>& models,const BattleTargetName& label,const std::string& cancel) {
    requireOwners(scene,b);auto v=b.view();v.put64(0x7c60,0);v.put32(0x7c50,flags);v.put8(0x7c4c,1);
    int mode=0;
    if(flags&32U) {mode=9;v.put64(0x7c60,v.u64(0x6e20));v.put32(0x7c54,9);}
    else if(flags&64U) mode=8;
    else if(flags&128U) mode=flags&4U?4:flags&8U?5:0;
    else mode=flags&1U?0:flags&2U?1:flags&4U?4:flags&8U?5:flags&16U?11:0;
    if(v.u8(0x6e2d)) throw Unsupported("StartSelectTarget requires remembered target cursor");
    targetCursor(c,scene,b,mode,partySlots,models,label,cancel);v.put32(0x7c68,1);
}
bool stepBattleTargetSelection(BattleControls& c,BattleSceneWork& scene,BattleState& b,unsigned partySlots,
    const std::array<BattlePlayerModel,13>& models,const BattleTargetName& label,const std::string& cancel,
    const BattleMenuInput& input,const std::function<void(int)>& sound) {
    requireOwners(scene,b);auto v=b.view();const int index=b.actor(slotOf(v.u64(0x6e20))).i32(0x478)+3;
    if(index<3 || index>=6) throw Unsupported("SelectTargetExec pass owner");
    const auto ids=battleTargetIDs(b,partySlots,v.i32(0x7c54),v.u32(0x7c50),models);
    // Source compares COUNT, not identities; preserve its observable quirk.
    if(ids.size()!=c.rows[index].values.size()) {
        targetCursor(c,scene,b,v.i32(0x7c54),partySlots,models,label,cancel);v.put32(0x7c68,1);return false;
    }
    const bool backButton=input.list==8&&input.row==10&&input.pick;
    if(input.cancel||backButton) {if(!sound) throw Unsupported("Target cancellation sound service");sound(1);v.put8(0x7c4c,0);return false;}
    auto& r=c.rows[unsigned(index)];auto& l=*scene.subLists[unsigned(index)];
    const auto highlight=[&](int row) {
        r.cursor=row;for(unsigned i=0;i<l.buttons.size();++i)l.buttons[i]->selected=int(i)==row;
        const int top=row*r.itemHeight,bottom=top+r.itemHeight;
        if(top+l.scroll[1]<0)l.scroll[1]=float(-top);
        if(bottom+l.scroll[1]>l.rect[3]-4)l.scroll[1]=float(l.rect[3]-4-bottom);
    };
    const auto rowOf=[&](int id){const auto it=std::find(r.values.begin(),r.values.end(),id);return it==r.values.end()?-1:int(it-r.values.begin());};
    if(input.list==8 && input.pick) {
        // Widget events of SelectTargetExec (battle_menu.md §3.3); only buttons this cursor built.
        const int id=input.row-8;const auto& buttons=c.targetButtons[unsigned(index)];
        if(std::none_of(buttons.begin(),buttons.end(),[&](const auto& b){return b&&b->id==id;}))return false;
        if(id==-5||id==-3){targetCursor(c,scene,b,id==-5?4:0,partySlots,models,label,cancel);v.put32(0x7c68,1);return false;}
        if(id==-4||id==-2) {
            // ChangeTargetOne_or_All: an "All" row returns to the remembered single row, a single row to the first "All".
            if(r.values.empty())return false;
            const int current=std::clamp(r.cursor,0,int(r.values.size())-1);
            if(r.values[std::size_t(current)]<0)highlight(r.remembered>=0&&r.remembered<int(r.values.size())?r.remembered:0);
            else{const auto all=std::find_if(r.values.begin(),r.values.end(),[](int v){return v<0;});
                if(all==r.values.end())return false;r.remembered=current;highlight(int(all-r.values.begin()));}
            if(sound)sound(1);return false;
        }
        return false;
    }
    if(input.list==7 && input.row>=0 && input.row<13) {
        // A sprite (§3.5): an "All" row that covers it confirms on the lift with the sprite as cursor actor;
        // a sprite that is a row highlights on the press and confirms on the lift; a sprite of the
        // other side switches the list when the class allows a single target there.
        const int slot=input.row;const auto actor=b.actor(unsigned(slot));const bool party=actor.i32(0x14)==0;
        const int current=r.cursor>=0&&r.cursor<int(r.values.size())?r.values[std::size_t(r.cursor)]:0;
        if(current==-6||(current==-4&&!party)||(current==-2&&party)) {
            if(!input.pick)return false;
            setTarget(b,current);v.put64(0x7c60,battleActorHandle(unsigned(slot)));resetResult(*scene.subWidgets[unsigned(index)]);return true;
        }
        if(const int row=rowOf(slot);row>=0){highlight(row);if(!input.pick)return false;setTarget(b,slot);resetResult(*scene.subWidgets[unsigned(index)]);return true;}
        const int mode=v.i32(0x7c54);const auto flags=v.u32(0x7c50);
        if(input.pick && ((party&&(mode==4||mode==5)&&(flags&1U))||(!party&&mode<2&&(flags&4U)))) {
            targetCursor(c,scene,b,party?0:4,partySlots,models,label,cancel);v.put32(0x7c68,1);
            if(const int row=rowOf(slot);row>=0){highlight(row);setTarget(b,slot);resetResult(*scene.subWidgets[unsigned(index)]);return true;}
        }
        return false;
    }
    if(input.left!=input.right) {
        // Left and Right move across the battlefield. Opponents stand on the
        // left and allies on the right (a back attack mirrors them). Away
        // from the other side, past the last target, selects the whole side
        // when the command allows it; the opposite direction returns to the
        // one target. Toward the other side, past the last target, crosses
        // to it. (The original's touch buttons did both; see targetCursor.)
        const int mode=v.i32(0x7c54);const auto flags=v.u32(0x7c50);
        const bool allies=mode<2,opponents=mode==4||mode==5;
        if((!allies&&!opponents)||r.values.empty())return false;
        const bool mirror=v.u32(0x7de8)&4U;
        const bool outward=opponents?(input.left!=mirror):(input.right!=mirror);
        const int at=std::clamp(r.cursor,0,int(r.values.size())-1),current=r.values[std::size_t(at)];
        const auto move=[&](int row){highlight(row);if(sound)sound(1);};
        const auto cross=[&](int y){
            if(!((allies&&(flags&12U))||(opponents&&(flags&3U))))return;
            targetCursor(c,scene,b,allies?4:0,partySlots,models,label,cancel);v.put32(0x7c68,1);
            // Land in the column that faces the side just left, on the
            // target nearest in height to the one just left.
            int edge=0;bool any=false;
            if(allies)for(const int id:r.values)if(id>=0){
                const int x=b.actor(unsigned(id)).i32(0x63c);
                if(!any||(mirror?x<edge:x>edge)){edge=x;any=true;}
            }
            int best=-1,distance=0;
            for(int i=0;i<int(r.values.size());++i)if(r.values[std::size_t(i)]>=0){
                const auto other=b.actor(unsigned(r.values[std::size_t(i)]));
                if(any&&std::abs(other.i32(0x63c)-edge)>8)continue;
                const int d=std::abs(other.i32(0x640)-y);
                if(best<0||d<distance){best=i;distance=d;}
            }
            highlight(best<0?0:best);if(sound)sound(1);
        };
        if(current<0) {
            if(outward)return false;
            int back=r.remembered;
            if(back<0||back>=int(r.values.size())||r.values[std::size_t(back)]<0) {
                back=-1;
                for(int i=0;i<int(r.values.size());++i)if(r.values[std::size_t(i)]>=0){back=i;break;}
            }
            if(back>=0)move(back);
            else cross(192);
            return false;
        }
        const auto here=b.actor(unsigned(current));
        if(opponents) {
            // The nearest column of opponents in that direction, then the nearest row in it.
            const int x=here.i32(0x63c),y=here.i32(0x640);
            int column=0;bool found=false;
            for(const int id:r.values)if(id>=0&&id!=current){
                const int dx=b.actor(unsigned(id)).i32(0x63c)-x;
                if((input.right?dx:-dx)>8&&(!found||std::abs(dx)<std::abs(column))){column=dx;found=true;}
            }
            if(found) {
                int best=-1,distance=0;
                for(int i=0;i<int(r.values.size());++i)if(const int id=r.values[std::size_t(i)];id>=0&&id!=current){
                    const auto other=b.actor(unsigned(id));
                    if(std::abs(other.i32(0x63c)-x-column)>8)continue;
                    const int d=std::abs(other.i32(0x640)-y);
                    if(best<0||d<distance){best=i;distance=d;}
                }
                if(best>=0){move(best);return false;}
            }
        }
        if(outward) {
            const auto all=std::find_if(r.values.begin(),r.values.end(),[](int id){return id<0;});
            if(all!=r.values.end()){r.remembered=at;move(int(all-r.values.begin()));}
            return false;
        }
        cross(here.i32(0x640));
        return false;
    }
    if(const auto row=keyboardRow(c,scene,unsigned(index),input)) {
        setTarget(b,c.rows[index].values.at(std::size_t(*row)));resetResult(*scene.subWidgets[index]);return true;
    }
    return false;
}
}
