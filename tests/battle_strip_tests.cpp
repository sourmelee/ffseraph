// The looks' measured battle windows (battle_strip.h): they fit the screen
// and keep their columns apart for a narrow and a wide font.
#include "battle_strip.h"
#include <iostream>
#include <stdexcept>
using namespace seraph;
namespace {
void check(bool ok,const std::string& why){if(!ok)throw std::runtime_error(why);}
BattleStripText text(int glyph,int line,int hint=true){
    BattleStripText t;
    t.width=[glyph](const std::string& s){return int(s.size())*glyph;};
    t.names={"Sol","Diana","Glaive"};t.commands={"Attack","Focus","Item","Defend"};t.enemies={"Hornet"};
    t.actor="Glaive";t.hint=hint?6*glyph:0;t.gauge=52;t.line=line;
    t.handTip=glyph>8?15:9;t.handBody=glyph>8?23:14;
    return t;
}
void sound(const BattleStrip& s,const std::string& what,int line){
    check(s.party[0]+s.party[2]==640&&s.party[0]>=0&&s.enemy[0]==0,what+": the windows span the screen");
    check(s.enemy[0]+s.enemy[2]<=s.party[0],what+": the enemy window stops at the party window");
    check(s.command[0]>=0&&s.command[0]+s.command[2]<=s.party[0],what+": the command window stays left of the party window");
    check(s.nameX+s.nameWidth<s.hpRight-s.numberWidth+1&&s.hpRight<=s.slashX&&s.slashX<s.maxRight-s.numberWidth+1&&
          s.maxRight<s.mpRight-s.mpWidth+1,what+": name, HP and MP columns do not touch");
    check(s.mpRight<=s.party[0]+s.party[2]-8,what+": the MP column is inside the window");
    check(s.partyRow(0)[1]>=s.party[1]&&s.partyRow(4)[1]+s.row<=s.party[1]+s.party[3]&&s.enemyRowRect(4)[1]+s.enemyRow<=s.enemy[1]+s.enemy[3],what+": five rows are inside their windows");
    check(s.partyRow(1)[1]<=s.top+s.row&&s.top+s.row+line<=s.partyRow(1)[1]+s.partyRow(1)[3],what+": a row's bar holds its text");
    if(!s.thinGauge||s.gaugeDrop<s.row-7)check(s.gaugeX+s.gaugeWidth<=s.party[0]+s.party[2]-4,what+": the gauge is inside the window");
    check(s.commandRowX>=s.command[0]+4&&s.commandRowX+s.commandRowWidth<=s.command[0]+s.command[2]&&
          s.commandInset+s.commandLabelWidth<=s.commandRowWidth,what+": command rows are inside their window");
    check(s.commandTop>=s.command[1]+18&&s.commandTop+s.commandRows*s.commandRow<=s.command[1]+s.command[3],what+": four command rows fit under the heading");
    check(s.enemyNameX+s.enemyNameWidth<=s.enemyCountRight&&s.enemyCountRight<=s.enemy[2],what+": enemy name and count stay in their window");
}
}
int main(){try{
    // A 6-unit glyph is PixelMplus12 at 1280x720; 13 is Press Start 2P on a New 3DS.
    for(const int look:{0,1,2})for(const int glyph:{6,8,10,13,16})for(const bool shown:{true,false}){
        auto t=text(glyph,glyph>13?24:glyph>8?19:12);t.commandShown=shown;
        sound(battleStrip(look,t),"look "+std::to_string(look)+" glyph "+std::to_string(glyph)+(shown?"":" (target)"),t.line);
    }
    const auto ffd=battleStrip(0,text(6,12));
    check(!ffd.commandOverlaps&&ffd.enemy[0]+ffd.enemy[2]==ffd.command[0]&&ffd.command[0]+ffd.command[2]==ffd.party[0]&&ffd.commandHint>0,
        "FFD: three windows side by side, with the hint");
    const auto tight=battleStrip(0,text(13,19));
    check(tight.commandOverlaps&&tight.commandAnchor==BattleStrip::Anchor::right&&tight.commandHint==0&&
          tight.enemy[2]-tight.command[2]>=6+6*13,"FFD with a wide font: the command window pops up, without its hint, clear of the enemy name");
    const auto advance=battleStrip(1,text(6,12));
    check(advance.commandOverlaps&&advance.command[0]+advance.command[2]==advance.party[0]&&advance.command[1]<advance.party[1]&&
          advance.enemyCountRight<=advance.command[0]-advance.enemy[0],"Advance: a raised pop-up against the party window; the count stays visible");
    const auto remaster=battleStrip(2,text(6,12));
    check(remaster.commandOverlaps&&remaster.command[0]==0&&remaster.thinGauge&&remaster.gaugeX==remaster.nameX&&remaster.gaugeDrop>=12&&
          remaster.enemyNameX>=remaster.command[2]&&remaster.commandRowX>=remaster.command[0]+4+12,
        "Remaster: the command window at the left edge with room for the hand, names beside it, the gauge under the name");
    const auto small=battleStrip(2,text(13,19));
    check(small.gaugeX>small.mpRight&&small.gaugeDrop<small.row-7,"Remaster on a small screen: the thin gauge moves beside the MP");
    auto target=text(6,12);target.commandShown=false;
    for(const int look:{0,1,2}){
        const auto s=battleStrip(look,target);
        check(s.enemy[2]==s.party[0]&&s.enemyNameX==6&&s.enemyCountRight==s.enemy[2]-6,"While a target is chosen the enemy window has the whole left side");
    }
    // Under the picture of a phone, with and without the pad, and on second
    // screens: everything inside the band, five rows each, rows for a finger
    // where there is room.
    for(const int look:{0,1,2})for(const int H:{240,287,295,345,480,740})for(const int glyph:{6,8}){
        auto t=text(glyph,12);t.commands.push_back("Change");
        const auto s=battleBandStrip(look,t,360,H);const auto what="band "+std::to_string(look)+" "+std::to_string(H);
        for(const auto& r:{s.party,s.enemy,s.command})check(r[0]>=0&&r[1]>=0&&r[0]+r[2]<=360&&r[1]+r[3]<=H,what+": the windows are inside");
        check(s.commandTop>=s.command[1]+18&&s.commandTop+s.commandRows*s.commandRow<=s.command[1]+s.command[3],what+": the commands are inside their window");
        if(H>=280)check(s.commandRows==5&&s.commandRow>=22&&s.row>=22,what+": five commands in rows for a finger");
    }
    std::cout<<"battle strip OK\n";return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
