// The looks' battle list pages and band windows (battle_page.h,
// battle_strip.h): everything stays on the screen, nothing overlaps, and
// the cursor's row is always shown.
#include "battle_page.h"
#include "battle_strip.h"
#include <iostream>
#include <stdexcept>
#include <string>
using namespace seraph;
namespace {
using Rect=std::array<int,4>;
void check(bool ok,const std::string& why){if(!ok)throw std::runtime_error(why);}
bool shown(const Rect& r){return r[2]>0&&r[3]>0;}
bool apart(const Rect& a,const Rect& b,int seam=3){
    return !shown(a)||!shown(b)||a[0]+a[2]<=b[0]||b[0]+b[2]<=a[0]||a[1]+a[3]<=b[1]+seam||b[1]+b[3]<=a[1]+seam;
}
bool within(const Rect& r,int W,int H){return !shown(r)||(r[0]>=0&&r[1]>=0&&r[0]+r[2]<=W&&r[1]+r[3]<=H);}
void separate(const std::vector<Rect>& all,int W,int H,const std::string& what){
    for(std::size_t i=0;i<all.size();++i){
        check(within(all[i],W,H),what+": window "+std::to_string(i)+" is on the screen");
        for(std::size_t k=i+1;k<all.size();++k)check(apart(all[i],all[k]),what+": windows "+std::to_string(i)+" and "+std::to_string(k)+" overlap");
    }
}
BattlePageText page(int glyph,int columns,bool hands,bool pointer,bool spells){
    BattlePageText t;t.line=glyph>8?19:12;t.step=t.line+3;t.handTip=glyph>8?15:9;t.handBody=glyph>8?23:14;
    t.columns=columns;t.entries=60;t.name=16*glyph;t.count=spells?0:2*glyph;t.hands=hands;t.pointer=pointer;t.back=(pointer?4:11)*glyph;
    t.helpLines=[glyph](int width){return (117*glyph+width-1)/width;};t.cost=spells?12*glyph:0;return t;
}
void lists(const BattlePage& p,const std::string& what){
    check(p.visible>=2&&p.gridY>=p.list[1]&&p.gridY+p.visible*p.rowHeight<=p.list[1]+p.list[3],what+": rows fit the list");
    for(int i=0;i<p.columns;++i){
        const auto c=p.cell(i,0);
        check(c[0]>=p.list[0]&&c[0]+c[2]<=p.list[0]+p.list[2],what+": column "+std::to_string(i)+" is in the list");
        if(i)check(p.cell(i-1,0)[0]+p.cell(i-1,0)[2]<=c[0],what+": columns do not overlap");
    }
    int first=0;
    for(const int cursor:{0,59,30,31,2,58,0}){
        first=p.scroll(first,cursor,60);
        check(first>=0&&p.rowOf(cursor)>=first&&p.rowOf(cursor)<first+p.visible,what+": the cursor's row is shown");
    }
}
}
int main(){try{
    int kept=0;
    for(const int look:{0,1,2})for(const int glyph:{6,8,13})for(const int columns:{2,3})for(const bool hands:{false,true})for(const bool pointer:{false,true})for(const bool spells:{false,true}){
        const auto what="look "+std::to_string(look)+" glyph "+std::to_string(glyph)+" columns "+std::to_string(columns)+(hands?" hands":"")+(pointer?" pointer":"")+(spells?" spells":"");
        const auto t=page(glyph,columns,hands,pointer,spells);
        const int partyX=390;
        for(const int H:{360,384}){
            const auto p=battlePage(look,t,640,H,partyX);
            separate({p.title,p.back,p.help,p.list,p.hands[0],p.hands[1]},640,H,what);lists(p,what);
            check(shown(p.back)==pointer,what+": Back shows for the pointer only");
            if(p.party){++kept;check(p.list[0]+p.list[2]<=partyX&&p.help[0]+p.help[2]<=partyX,what+": the page leaves the party window alone");}
            if(look==1)check(p.help[1]==0&&p.list[1]+p.list[3]==H,what+": description on top, list at the bottom");
        }
        // Bands: a New 3DS lower screen, a dual-screen phone, a portrait phone.
        if(glyph<=8)for(const auto& size:{std::array<int,2>{320,240},{360,413},{540,780}}){
            const auto p=battleBandPage(look,t,size[0],size[1]);
            separate({p.title,p.status,p.back,p.help,p.list,p.hands[0],p.hands[1]},size[0],size[1],what+" band");
            if(!hands)lists(p,what+" band");
            check(shown(p.back),what+": a band always has Back");
        }
    }
    check(kept>0,"The Remaster page keeps the party window where the columns fit");
    for(const int look:{0,1,2})for(const int glyph:{6,8})for(const bool command:{true,false})for(const bool targets:{false,true})for(const auto& size:{std::array<int,2>{320,240},{360,413},{540,780}}){
        if(command&&targets)continue;
        BattleStripText t;t.width=[glyph](const std::string& s){return int(s.size())*glyph;};
        t.names={"Sol","Diana","Glaive"};t.commands={"Attack","Black Magic","Item","Defend","Change"};t.enemies={"Hornet"};t.actor="Glaive";
        t.hint=6*glyph;t.commandShown=command;t.targetName=targets?16*glyph:0;
        const auto s=battleBandStrip(look,t,size[0],size[1]);
        const auto what="band look "+std::to_string(look)+" glyph "+std::to_string(glyph)+" width "+std::to_string(size[0])+(command?"":" target")+(targets?" list":"");
        separate({s.party,s.enemy,command?s.command:Rect{}},size[0],size[1],what);
        check(s.nameX+s.nameWidth<s.hpRight-s.numberWidth&&s.maxRight<s.mpRight-s.mpWidth&&s.mpRight<=s.party[0]+s.party[2]-4,what+": party columns do not touch");
        check(s.gaugeX+s.gaugeWidth<=s.party[0]+s.party[2]-4,what+": the gauge is in the window");
        for(int i=0;i<5;++i){const auto r=s.partyRow(i);check(r[1]>=s.party[1]&&r[1]+r[3]<=s.party[1]+s.party[3]+1&&s.top+i*s.row>=r[1]&&s.top+i*s.row+t.line<=r[1]+r[3]+1,what+": party row "+std::to_string(i)+" holds its text");}
        if(command)check(s.commandTop>=s.command[1]+18&&s.commandTop+s.commandRows*s.commandRow<=s.command[1]+s.command[3]&&s.commandRows>=4,what+": command rows fit");
        if(!targets)continue;
        BattlePageText list;list.name=t.targetName;
        for(const int names:{1,4,9}){
            const auto p=battleTargetPage(list,s.enemy,names,{4*glyph,7*glyph,3*glyph});
            std::vector<Rect> all{p.list};for(const auto& b:p.buttons)all.push_back(b);
            separate(all,size[0],size[1],what+" targets");
            for(int i=0;i<names;++i){const auto c=p.cell(i,0);check(c[2]>=20&&c[1]>=p.list[1]&&c[1]+c[3]<=p.list[1]+p.list[3]&&c[0]+c[2]<=p.list[0]+p.list[2],what+": target "+std::to_string(i)+" of "+std::to_string(names)+" can be tapped");}
        }
    }
    std::cout<<"battle page OK\n";return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
