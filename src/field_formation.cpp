#include "field_formation.h"
#include "field_runtime.h"
#include <algorithm>
#include <cstdlib>

namespace seraph {
namespace {
void note(FieldFormationServices& s,const std::string& name,int a=0,int b=0){if(s.hook)s.hook(name,a,b);}
MemberStatusImage* member(FieldFormationServices& s,int slot){
    if(slot<0 || slot>=8)throw Unsupported("Formation position outside original eight slots");
    const int id=s.party.slots().at(unsigned(slot));return id==-1?nullptr:s.party.member(id);
}
void owners(const FieldFormationServices& s){if(!s.party.slots||!s.party.member||!s.party.setControlMember)throw Unsupported("Formation requires original party/member/control owners");}
void span(unsigned positions){if(positions!=8&&positions!=fieldFormationPartySize)throw Unsupported("Unsupported formation cursor span");}
}
int openFieldFormation(BattleImageView v,FieldFormationServices& s,bool first,bool reset,unsigned positions){
    span(positions);owners(s);for(unsigned off:{0xbe4U,0xbe8U,0xc04U,0xc08U})v.put32(off,0);
    if(first){v.put32(0x5f0,0);v.put32(0x20,2);note(s,"InitMenuItemCtrl");}
    const auto ids=s.party.slots();
    for(unsigned k=0;k<8;++k)if(ids[k]!=-1){note(s,"JobModel",k);note(s,"SetAnimeID",0);v.put32(0x808+4*k,0);v.put32(0x54+4*k,k);}
    const auto end=ids.begin()+positions,at=std::find_if(ids.begin(),end,[](int id){return id!=-1;});
    v.put32(0x24,at==end?0:int(at-ids.begin()));v.put32(0x28,UINT32_MAX);
    const bool special=v.i32(0xc)==13;if(special){note(s,"InitMenuItemCtrl");v.put32(0x20,4);}
    v.put32(0xbd8,0);v.put64(0xbd0,0);v.put32(0x40,special?1:0);note(s,"ResetWidget");
    if(reset)v.put64(4,0);v.put32(0x18,0);return 1;
}
void stepFieldFormation(BattleImageView v,FieldFormationServices& s,std::uint32_t key,std::uint32_t repeat,FieldFormationWidget* widget,unsigned positions){
    const int state=v.i32(0x40);if(state>1)return;span(positions);owners(s);note(s,"ReserveSoft",0,1);
    if(widget){
        for(int k=0;k<8;++k)widget->marks[unsigned(k)]=state==1 && v.i32(0x28)==k;
        if(widget->active==1){
            const int target=widget->selected;if(target==widget->dragItem)throw Unsupported("Formation drag gesture requires its separate touch owner");
            if(unsigned(target)>=positions)throw Unsupported("Formation widget selection outside its slots");
            v.put32(0x24,target);
            if(state==0){note(s,"SE",1);v.put32(0x40,1);v.put32(0x28,target);note(s,"ResetWidget");return;}
            const int picked=v.i32(0x28);if(unsigned(picked)>=positions)throw Unsupported("Formation picked position outside its slots");
            auto* a=member(s,target);auto* b=member(s,picked);
            if(!a&&!b)note(s,"SE",3);
            else{
                note(s,"SE",1);
                if(target==picked){a->view().put32(0x134,a->view().u32(0x134)^1U);v.put32(0x28,UINT32_MAX);}
                else{
                    note(s,"ReserveSoft",0,0);v.put32(0x48,0);v.put32(0x4c,3*std::abs(target-picked));
                    const int ra=a?a->view().i32(0x134):0,rb=b?b->view().i32(0x134):0;
                    fieldSwapPartyMember(s.party,target,picked);
                    const auto ma=v.u32(0x54+4*unsigned(target));v.put32(0x54+4*unsigned(target),v.u32(0x54+4*unsigned(picked)));v.put32(0x54+4*unsigned(picked),ma);
                    if(auto* m=member(s,target))m->view().put32(0x134,rb);if(auto* m=member(s,picked))m->view().put32(0x134,ra);
                    v.put32(0x28,UINT32_MAX);
                }
                v.put32(0x40,0);note(s,"ResetWidget");
            }
            note(s,"InitMenuItemCtrlSelectParam",0);return;
        }
    }
    if((key&0x400000U)||v.i32(0xba8)==0x186){note(s,"SE",1);if(state==1){v.put32(0x40,0);v.put32(0x28,UINT32_MAX);note(s,"ResetWidget");}else v.put32(0x14,0);return;}
    const int cursor=v.i32(0x24);
    if(repeat&0x20004U){note(s,"SE",1);v.put32(0x24,fieldCalculate(cursor,1,int(positions)-1)%int(positions));return;}
    if(repeat&0x80100U){note(s,"SE",1);v.put32(0x24,fieldCalculate(cursor,1,1)%int(positions));return;}
    for(const auto& change:std::array<std::array<int,3>,2>{{{0x40040,0,1},{0x10010,1,0}}})if(key&unsigned(change[0])){
        if(state!=0 || (positions!=8&&unsigned(cursor)>=positions))return;auto* m=member(s,cursor);if(!m || m->view().i32(0x134)!=change[1])return;
        note(s,"SE",1);m->view().put32(0x134,change[2]);return;
    }
    if(v.u32(0xbac)-20000U<positions)v.put32(0x24,v.u32(0xbac)-20000U);
}
}
