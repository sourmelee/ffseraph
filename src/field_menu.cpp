#include "field_menu.h"
#include "battle_render.h"
#include <algorithm>

namespace seraph {
namespace {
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
    FieldMenu next;next.layout=Bytes::load(root/"layout.dat");const auto msd=Bytes::load(root/"system_message.msd");
    next.jobs=battleLocalizedSection(msd,0x20,2,1);next.items=battleLocalizedSection(msd,0x1c,2,1);
    next.abilities=battleLocalizedSection(msd,0x28,2,1);next.commands=battleLocalizedSection(msd,0x18,2,1);
    next.systemAnimation=fieldAnimation(Bytes::load(root/"sysanm.dat"),0);
    for(unsigned i=0;i<4;++i){const auto path=root/("sysimg"+std::to_string(i)+"_0.png");next.systemImages[i]=decodeFieldImage(Bytes::load(path));next.systemImages[i].source=path;}
    const auto animation=std::make_shared<const BattleAnimation>(battleAnimation(Bytes::load(root/"btlanm_sp.dat"),0,9));
    auto v=next.state.view();v.put8(0,1);v.put32(0x1c,0xffffffff);v.put32(0x20,2);v.put32(0x44,0xffffffff);
    for(unsigned slot=0;slot<8;++slot){v.put32(0x808+4*slot,0xffffffff);if(ids[slot]==-1)continue;
        const auto& m=game.members.at(ids[slot]);auto appearance=battlePlayerAppearance(m,tables,m.view().u32(0x120)&0x80,true,false);appearance.animation=9;
        const auto path=root/("fldchr"+std::to_string(appearance.image)+"_"+std::to_string(appearance.palette)+"_1.png");
        next.images[slot]=decodeFieldImage(Bytes::load(path));next.images[slot].source=path;
        auto& model=next.models[slot];model.data=animation;model.singleImage=false;model.textures={int(slot)};model.clock.sequence=0;
        v.put32(0x808+4*slot,appearance.packed());v.put32(0x54+4*slot,slot);
    }
    *this=std::move(next);
}
void FieldMenu::close(){*this=FieldMenu{};}
void FieldMenu::step(std::uint32_t key,std::uint32_t repeat,const std::array<int,8>& ids,
    const std::function<void(int)>& refresh,const std::function<void(int)>& sound,
    const std::function<ConstBattleImageView(int)>& member) {
    auto v=state.view();if(!active())throw Unsupported("MenuFunc requires its active owner");v.put8(2,0);
    if(v.i32(0x14)!=v.i32(0x10)){
        v.put32(0x10,v.u32(0x14));v.put32(0x18,0);v.put32(0x40,0);
        if(v.i32(0x10)==6){refresh(v.i32(0x38));v.put32(0x3ec,0);}
        else if(v.i32(0x10)!=0)throw Unsupported("Menu mode requires its native functional screen");
    }
    const auto se=[&](int id){if(sound)sound(id);};
    if(v.i32(4)==2){if(v.i32(8)>4)v.put8(2,1);}
    else if(v.i32(4)==0){if(v.i32(8)>4){v.put32(4,1);v.put32(8,v.u32(8)+1);}}
    else if(v.i32(4)==1){
        if(v.i32(0x10)==0){
            if(v.i32(0x40)==0){
                if(key&0x100020){const auto selected=v.u32(0x20);
                    // Availability is an explicit PC seam, independent of the original enable mask.
                    if(selected!=5 || !(v.u32(0x1c)&(1U<<((selected+1)&31)))){notice="This screen is not available yet.";se(3);}
                    else if(std::all_of(ids.begin(),ids.end(),[](int id){return id==-1;})){notice="No party members.";se(3);}
                    else{notice.clear();se(1);v.put32(0x40,1);v.put32(0x38,fieldMenuNextMember(ids,0,1));}
                }else if(key&0x400000){se(1);v.put64(4,2);}
                else if(repeat&0x20004){notice.clear();se(1);v.put32(0x20,(v.u32(0x20)+9)%10);}
                else if(repeat&0x80100){notice.clear();se(1);v.put32(0x20,(v.u32(0x20)+1)%10);}
            }else if(v.i32(0x40)==1){
                if(key&0x100020){se(1);v.put32(0x14,v.u32(0x20)+1);}
                else if(key&0x400000){se(1);v.put32(0x40,0);}
                else if(repeat&0x20004)v.put32(0x38,fieldMenuNextMember(ids,v.i32(0x38)-1,-1));
                else if(repeat&0x80100)v.put32(0x38,fieldMenuNextMember(ids,v.i32(0x38)+1,1));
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
    for(auto& model:models)if(model.data)model.clock.phase=float(v.i32(0x18));
}
FieldMenuPresentation FieldMenu::presentation(const std::array<int,8>& ids,const BattlePersistentState& game,
    const BattleMemberTables& tables,int money,const std::function<std::string(int)>& message)const {
    FieldMenuPresentation p;p.sprites={640,384,std::vector<std::uint8_t>(640*384*4)};const auto v=state.view();
    auto text=[&](std::string s,int x,int y,int w=0,int flags=0,std::uint32_t color=0xffffffff,int height=20){p.text.push_back({std::move(s),x,y,w,height,flags,color});};
    auto memberText=[&](int slot,int kind){return fieldMenuMemberText(game.members.at(ids.at(slot)).view(),tables,kind,jobs,message);};
    auto sprite=[&](int slot,int x,int y){auto model=models.at(slot);const auto m=game.members.at(ids.at(slot)).view();
        model.clock.sequence=(m.i32(0x118)==0 || m.i8(0x120)<0)?9:m.i32(0x118)<=m.i32(0x1f0)/8?3:0;
        for(const auto& cmd:battleModelDraw(model,{float(x),float(y)},0))drawBattleRectangle(p.sprites,images.at(slot).pixels,cmd);
    };
    auto layoutText=[&](unsigned id,int slot){const auto r=fieldMenuLayout(layout,id);std::string value;
        if(r.type==1)value=message(r.value);else if(r.type==5)value=memberText(slot,r.value);else return;
        text(value,r.x,r.y,r.width,r.flags);
    };
    if(v.i32(0x10)==0){
        p.windows={{{0,0,375,336}},{{375,0,265,279}},{{375,279,265,57}},{{0,336,640,48}}};
        for(unsigned i=0;i<10;++i){const auto r=fieldMenuLayout(layout,0x33+i);
            if(v.u32(0x20)==i && v.i32(0x40)==0)p.selections.push_back({r.x,r.y,r.width,r.height});
            text(message(23+i),r.x+14,r.y,r.width-14,0x10,i==5 && (v.u32(0x1c)&0x40)?0xffffffff:0x8295b2ff,r.height);
        }
        for(int slot=0;slot<8;++slot)if(ids[slot]!=-1){const int y=slot*66;
            if(v.i32(0x40)==1 && v.i32(0x38)==slot)p.selections.push_back({4,y+2,367,64});
            sprite(slot,38,y+34);text(memberText(slot,0),68,y+5);text(memberText(slot,1),208,y+5);
            text("Lv "+memberText(slot,2),68,y+25);text("HP "+memberText(slot,4)+" / "+memberText(slot,5),156,y+25);
            text("MP "+memberText(slot,6)+" / "+memberText(slot,7),156,y+43);
            const auto status=game.members.at(ids[slot]).view().u32(0x120);if(status&1)text("Poison",68,y+43,0,0,0xf2a3ffff);
            else if(status&0x80)text("KO",68,y+43,0,0,0xff6868ff);
        }
        text(message(0x74),392,291);text(std::to_string(money),620,291,0,4);
        text(notice.empty()?(v.i32(0x40)==1?"Choose a party member.":"Choose a command. Status is available."):notice,14,348);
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
            for(const auto& icon:fieldMenuEquipmentIcons(mask,iconLayout.x,iconLayout.y)){
                const auto& r=systemAnimation.frames.at(icon[0]);const int texture=systemAnimation.imageReferences.at(r.texture)[1];
                if(texture<0 || texture>=4)throw Unsupported("Status equipment icon requires its original system texture");
                BattleDrawCommand cmd;cmd.source={int(r.x),int(r.y),int(r.width),int(r.height)};cmd.destination={float(icon[1]),float(icon[2]),float(r.width),float(r.height)};
                drawBattleRectangle(p.sprites,systemImages[texture].pixels,cmd);
            }
        }else{
            p.windows.push_back({232,56,344,104});p.windows.push_back({64,88,133,240});
            for(unsigned i=0;i<5;++i){const auto item=m.u16(0x4e+2*i);text(message(0x4a+i),246,60+20*i);text(items.at(item)[0],360,60+20*i);}
            text(message(0x5a),76,91,0,0,0xffe8a9ff);
            const auto n=m.i16(0x412);if(n<0 || n>64)throw Unsupported("Status command list outside original owner");
            for(int i=0;i<n && i<10;++i)text(commands.at(m.u16(0x414+2*i))[0],76,114+20*i);
            const int innate=m.i16(0x2f4),capacity=m.i16(0x302);
            if(innate<0 || innate>6 || capacity<0 || capacity>6)throw Unsupported("Status ability slots outside original owner");
            int y=176;for(unsigned section=0;section<2;++section){const int count=section?capacity:innate;if(!count)continue;
                p.windows.push_back({232,y,344,count*20+4});text(message(section?24:0x1d2),246,y+2);
                for(int i=0;i<count;){const int id=m.i16((section?0x304:0x2f6)+2*i);
                    const int width=section && id>0?tables.initial.passives.at(id).body[0]:1;
                    if(width<1 || i+width>count)throw Unsupported("Status ability span outside original slot owner");
                    text(id>0?abilities.at(id)[0]:message(12),360,y+2+20*i+(width-1)*10,0,0,section?0xffffffff:0xffcc00ff);i+=width;
                }
                y+=count*20+4;
            }
        }
        text("Up/Down: member    Left/Right: page    Esc/Backspace: back",14,348);
    }
    return p;
}
}
