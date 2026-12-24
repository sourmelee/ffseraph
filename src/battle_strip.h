#pragma once
// The battle windows of each menu look (ui_look.h), measured for the font
// in use instead of fixed columns: the enemy window, the party window with
// its name, HP, MP, gauge and status columns, and the command window.
// FFSeraph's own arrangement; the original's widgets are touch buttons.
//
//   FFD       enemy | command | party, side by side
//   Advance   enemy | party; the command window pops up against the party
//             window, over the enemy names
//   Remaster  enemy | party; the command window opens at the left edge, and
//             the gauge is a thin bar under each name
//
// When three windows do not fit (a wide font on a small screen), FFD pops
// its command window up the same way as Advance.
#include <algorithm>
#include <array>
#include <functional>
#include <string>
#include <vector>

namespace seraph {
struct BattleStripText {
    std::function<int(const std::string&)> width; // design units at the HUD text size
    std::vector<std::string> names;    // party members in the battle
    std::vector<std::string> commands; // the command rows shown
    std::vector<std::string> enemies;  // enemy window rows, as drawn ("Hornet")
    std::string actor;                 // command window heading
    int hint=0;                        // width of the heading's small hint, 0 for none
    int gauge=52;                      // the ATB frame's width
    int line=12;                       // height of a text line
    bool commandShown=true;            // the command window is up (a member is choosing)
    int targetName=0;                  // a second screen's target list: its widest name, 0 for none
    // The pointing hand, from a row's left edge: how far its fingertip
    // reaches into the row, and how far its body extends to the left.
    int handTip=9,handBody=14;
};
struct BattleStrip {
    std::array<int,4> enemy{},party{},command{};
    int top=280,row=21;                // first text line and row pitch (shared by both windows)
    int lead=3;                        // room above the text in a row
    // Party columns.
    int nameX=0,nameWidth=0,hpRight=0,slashX=0,maxRight=0,numberWidth=0,mpRight=0,mpWidth=0,gaugeX=0,gaugeWidth=0,statusX=0,statusWidth=0;
    // Enemy columns.
    int enemyNameX=0,enemyNameWidth=0,enemyCountRight=0;
    bool enemyCounts=true;             // room for how many there are of each
    int enemyTop=280,enemyRow=21;      // the enemy window's first line and pitch
    // Command window.
    int commandTop=0,commandRow=20,commandRows=4,commandLabelWidth=0,commandHint=0;
    int commandRowX=0,commandRowWidth=0,commandInset=8; // a row's left edge and width, and its label's inset
    int gaugeDrop=0,gaugeThick=4;                       // the thin gauge's offset below a row's text top
    enum class Anchor {centre,left,right} commandAnchor=Anchor::centre;
    bool commandOverlaps=false,thinGauge=false;
    // The bar or frame around a party or enemy row.
    std::array<int,4> partyRow(int i)const{
        const int first=party[1]+(party[3]-5*row)/2; // evenly inside the window
        return row<=21?std::array<int,4>{party[0]+2,top-lead+i*row,party[2]-6,row}:std::array<int,4>{party[0]+2,first+i*row,party[2]-6,row};
    }
    std::array<int,4> enemyRowRect(int i)const{return {enemy[0]+2,enemyTop-lead+i*enemyRow,enemy[2]-4,enemyRow};}
};
inline BattleStrip battleStrip(int look,const BattleStripText& t,std::array<int,2> space={640,384}){
    const auto w=[&](const std::string& s){return t.width?t.width(s):int(s.size())*6;};
    const auto widest=[&](const std::vector<std::string>& all,int least){int m=least;for(const auto& s:all)m=std::max(m,w(s));return m;};
    BattleStrip s;
    // On a small screen a line of text takes more of the design's rows: they
    // grow with it, so that a row's bar never cuts its text.
    s.row=s.enemyRow=std::max(21,t.line+1);s.commandRow=std::max(20,t.line+1);
    s.lead=std::clamp((s.row-t.line)/2,0,3);
    const int height=5*s.row+4,y=space[1]-height,full=space[0];
    s.top=s.enemyTop=y+2+s.lead;s.thinGauge=look==2;
    // Party window, right to left: status icons, gauge, MP, HP, name.
    const int number=w("9999"),slash=w("/"),mp=w("999"),name=widest(t.names,w("AAAA"));
    constexpr int pad=8,statusIcons=7*14;
    int gap=10;
    // The thin gauge runs under the name when a row has room below its
    // text, else beside the MP like the framed one.
    const bool under=s.thinGauge&&t.line<=s.row-7;
    const int sideGauge=s.thinGauge?40:t.gauge;
    const auto partyWidth=[&](int status,int g){
        return 12+name+g+number+3+slash+2+number+g+mp+(under?0:5+sideGauge)+(status?5+status:0)+pad;
    };
    // The windows left of the party need room for a command list; give up
    // status columns, then gaps, before the party window squeezes them out.
    const int commandLabel=widest(t.commands,w("AAAAAA"));
    const bool leftEdge=look==2;
    s.commandInset=std::max(8,t.handTip+2);
    const int handRoom=leftEdge?std::max(0,t.handBody-2):0;
    const int commandBody=4+handRoom+s.commandInset+commandLabel+12;
    int status=statusIcons;
    const int least=std::min(full/2,commandBody+24);
    while(full-partyWidth(status,gap)<least&&status>0)status-=14;
    while(full-partyWidth(status,gap)<least&&gap>4)--gap;
    const int party=std::min(partyWidth(status,gap),full-std::min(least,full/3));
    s.party={full-party,y,party,height};
    s.nameX=s.party[0]+12;s.nameWidth=name;
    s.hpRight=s.nameX+name+gap+number;s.numberWidth=number;
    s.slashX=s.hpRight+3;s.maxRight=s.slashX+slash+2+number;
    s.mpRight=s.maxRight+gap+mp;s.mpWidth=mp;
    s.gaugeWidth=sideGauge;s.gaugeThick=s.thinGauge?2:4;
    if(under){s.gaugeX=s.nameX;s.gaugeWidth=s.mpRight-s.nameX;s.gaugeDrop=t.line+1;s.statusX=s.mpRight+5;}
    else{s.gaugeX=s.mpRight+5;s.gaugeDrop=std::max(0,t.line/2-1);s.statusX=s.gaugeX+sideGauge+5;}
    s.statusWidth=std::max(0,s.party[0]+s.party[2]-pad-s.statusX);
    // Command window: the heading (actor and hint) over four rows.
    const int heading=10+w(t.actor)+(t.hint?8+t.hint:0)+8;
    int command=std::max({commandBody,heading,96});
    s.commandHint=t.hint;
    const int left=s.party[0];
    const int enemyLeast=6+widest(t.enemies,w("AAAAAA"))+8+w("8")+6;
    bool overlap=look!=0;
    if(!overlap&&left-command<enemyLeast){
        // Without the hint first; then pop up over the enemy window.
        if(t.hint&&left-std::max(commandBody,heading-8-t.hint)>=enemyLeast){command=std::max({commandBody,heading-8-t.hint,96});s.commandHint=0;}
        else overlap=true;
    }
    // A pop-up that would hide the enemy names gives up its hint first.
    if(overlap&&t.hint&&left-command<enemyLeast){command=std::max({commandBody,heading-8-t.hint,96});s.commandHint=0;}
    if(command>left){command=left;s.commandHint=0;}
    s.commandOverlaps=overlap;
    if(!overlap){
        s.enemy={0,y,left-command,height};
        s.command={left-command,y,command,height};
        s.commandAnchor=BattleStrip::Anchor::centre;
    }else{
        s.enemy={0,y,left,height};
        // Advance and FFD: raised a little against the party window.
        s.command=leftEdge?std::array<int,4>{0,y,command,height}:std::array<int,4>{left-command,y-6,command,height+6};
        s.commandAnchor=leftEdge?BattleStrip::Anchor::left:BattleStrip::Anchor::right;
    }
    s.commandTop=s.command[1]+(s.command[3]-s.commandRows*s.commandRow)-5;
    s.commandRowX=s.command[0]+4+handRoom;s.commandRowWidth=s.command[2]-12-handRoom;
    s.commandLabelWidth=s.commandRowWidth-s.commandInset;
    // Enemy names keep clear of a command window that covers part of
    // their window, where the rest of it has the room.
    // With no command window up, the enemy window has the whole left side.
    if(!t.commandShown){s.enemy={0,y,left,height};overlap=false;}
    s.enemyNameX=6;s.enemyCountRight=s.enemy[2]-6;
    if(overlap){
        const int covered=s.command[2],rest=s.enemy[2]-covered;
        if(rest>=enemyLeast){
            if(leftEdge)s.enemyNameX=covered+6;
            else s.enemyCountRight=rest-6;
        }else{
            // Too narrow for both: the names alone, or as much of them as
            // shows beside the pop-up, which goes away while a target is chosen.
            s.enemyCounts=false;
            if(rest-6>=w("AAA")){if(leftEdge)s.enemyNameX=covered+4;s.enemyCountRight=s.enemyNameX+rest-6;}
        }
    }
    s.enemyNameWidth=s.enemyCounts?std::max(0,s.enemyCountRight-w("8")-8-s.enemyNameX):s.enemyCountRight-s.enemyNameX;
    return s;
}
// The same windows in a band of W x H units with nothing beside it: the
// area under the picture on a portrait phone, or a second (touch) screen.
//
//   FFD       party on top; command and enemies share the row under it
//   Advance   enemies and command on top, party under them, no gaps
//   Remaster  command over enemies on the left, a tall party window beside
//             them (as FFD where the band is too narrow for that)
//
// Tall bands get taller rows, for fingers.
inline BattleStrip battleBandStrip(int look,const BattleStripText& t,int W,int H){
    const auto w=[&](const std::string& s){return t.width?t.width(s):int(s.size())*6;};
    const auto widest=[&](const std::vector<std::string>& all,int least){int m=least;for(const auto& s:all)m=std::max(m,w(s));return m;};
    BattleStrip s;s.thinGauge=look==2;s.commandAnchor=BattleStrip::Anchor::left;
    const bool tall=H>=400,middle=!tall&&H>=280;
    const int m=look==1?0:4,gap=look==1?0:4;
    const int number=w("9999"),slash=w("/"),mp=w("999"),name=widest(t.names,w("AAAA"));
    const int numbers=name+number+3+slash+2+number+mp;
    const int handRoom=std::max(0,t.handBody-2);
    s.commandInset=std::max(8,t.handTip+2);
    const int body=std::max({4+handRoom+s.commandInset+widest(t.commands,w("AAAAAA"))+12,18+w(t.actor),96});
    const int enemyLeast=6+widest(t.enemies,w("AAAAAA"))+8+w("8")+6;
    // Beside each other: the left column and a party window of at least
    // name, HP and MP.
    int leftColumn=std::max(body,enemyLeast);
    // A target list may take what the party window can spare.
    if(t.targetName)leftColumn=std::max(leftColumn,std::min(t.targetName+t.handBody+t.handTip+20,W-2*m-gap-(12+numbers+2*6+8)));
    if(look==2&&W-2*m-gap-leftColumn<12+numbers+2*6+8)look=0;
    s.commandRows=tall||middle?std::clamp(int(t.commands.size()),4,6):4;
    int commandRow=tall?38:middle?30:20,partyRow=tall?32:middle?28:20;
    const int enemyHeight=5*21+10;
    const auto commandHeight=[&]{return 24+s.commandRows*commandRow+6;};
    const auto rowHeight=[&]{return std::max(commandHeight(),enemyHeight);};
    if(look==2){
        while(commandRow>16&&2*m+gap+commandHeight()+enemyHeight>H)--commandRow;
        const int lower=std::max(5*18+10,std::min(enemyHeight,H-2*m-gap-commandHeight()));
        const int all=commandHeight()+gap+lower;
        s.command={m,m,leftColumn,commandHeight()};
        s.enemy=t.commandShown?std::array<int,4>{m,m+commandHeight()+gap,leftColumn,lower}:std::array<int,4>{m,m,leftColumn,all};
        s.party={m+leftColumn+gap,m,W-2*m-gap-leftColumn,all};
        partyRow=(all-10)/5;
        s.enemyRow=std::min(21,(lower-10)/5);
    }else{
        while((partyRow>16||commandRow>16)&&2*m+gap+5*partyRow+10+rowHeight()>H){if(partyRow>=commandRow&&partyRow>16)--partyRow;else if(commandRow>16)--commandRow;else --partyRow;}
        while(!tall&&!middle&&partyRow<24&&2*m+gap+5*(partyRow+1)+10+rowHeight()<=H)++partyRow;
        const int party=5*partyRow+10,row=rowHeight(),inner=W-2*m;
        const int half=std::clamp((inner-gap)/2,std::min(body,inner-gap),std::max(body,inner-gap-enemyLeast));
        const int partyY=look==1?m+row+gap:m,rowY=look==1?m:m+party+gap;
        s.party={m,partyY,inner,party};
        // FFD: command left, enemies right; Advance the other way round.
        s.command={look==1?m+inner-half:m,rowY,half,row};
        s.enemy=t.commandShown?std::array<int,4>{look==1?m:m+half+gap,rowY,inner-gap-half,row}:std::array<int,4>{m,rowY,inner,row};
        s.enemyRow=21;
    }
    // Text sits in the middle of its row (with the thin gauge under it).
    s.row=partyRow;
    s.top=partyRow<=21?s.party[1]+5:s.party[1]+(s.party[3]-5*partyRow)/2+std::max(2,(partyRow-t.line-(s.thinGauge&&t.line<=partyRow-7?4:0))/2);
    s.enemyTop=s.enemy[1]+5;
    // Party columns: even gaps, the status icons' room first.
    const bool under=s.thinGauge&&t.line<=partyRow-7;
    const int side=under?0:5+(s.thinGauge?40:t.gauge);
    const int room=s.party[2]-12-numbers-side-8;
    int status=std::clamp(room-3*8-5,0,7*14);status-=status%14;
    const int between=std::clamp((room-(status?status+5:0))/3,4,tall?28:16);
    s.nameX=s.party[0]+12;s.nameWidth=name;s.numberWidth=number;s.mpWidth=mp;
    s.hpRight=s.nameX+name+between+number;
    s.slashX=s.hpRight+3;s.maxRight=s.slashX+slash+2+number;
    s.mpRight=s.maxRight+between+mp;
    s.gaugeThick=s.thinGauge?2:4;s.gaugeWidth=s.thinGauge?40:t.gauge;
    if(under){s.gaugeX=s.nameX;s.gaugeWidth=s.mpRight-s.nameX;s.gaugeDrop=t.line+1;s.statusX=s.mpRight+5;}
    else{s.gaugeX=s.mpRight+5;s.gaugeDrop=std::max(0,t.line/2-1);s.statusX=s.gaugeX+s.gaugeWidth+5;}
    s.statusWidth=std::max(0,s.party[0]+s.party[2]-8-s.statusX);
    // Command rows and the heading's hint, where it fits.
    s.commandRow=commandRow;s.commandTop=s.command[1]+s.command[3]-s.commandRows*commandRow-5;
    s.commandRowX=s.command[0]+4+handRoom;s.commandRowWidth=s.command[2]-12-handRoom;
    s.commandLabelWidth=s.commandRowWidth-s.commandInset;
    s.commandHint=t.hint&&18+w(t.actor)+8+t.hint<=s.command[2]?t.hint:0;
    s.enemyNameX=6;s.enemyCountRight=s.enemy[2]-6;
    s.enemyNameWidth=std::max(0,s.enemyCountRight-w("8")-8-s.enemyNameX);
    return s;
}
}
