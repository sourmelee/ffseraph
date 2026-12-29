#pragma once
// The parts every page of a menu look shares: the bar, the description,
// lists and questions, measured for the font. party_pages.cpp (the party
// menu and the settings pages), menu_pages.cpp (saves, command menus and the
// title) and shop_page.cpp lay their pages out with it.
#include "page_style.h"
#include <algorithm>
#include <cmath>
#include <sstream>

namespace seraph::page_frame {
using Rect=std::array<int,4>;
inline constexpr std::uint32_t ink=0xffffffff,detail=0xb6ccebff,accent=0xffe8a9ff,
    better=0x8de8bbff,worse=0xf6a49bff,danger=0xff6868ff,weak=0xf2a35eff,ailing=0xf2a3ffff;
// What every page of a look shares: the bar, the description, lists and
// questions, measured for the font.
inline constexpr double helpPageTime=3500; // milliseconds
struct PageFrame {
    const PartyPageStyle& s;
    FieldMenuPresentation p{};
    bool barFocus=false; // the cursor is on an entry of the bar, above the list
    explicit PageFrame(const PartyPageStyle& style):s(style){p.space={W,H};}
    int W=s.width,H=s.height;
    bool tall=H>W,small=!tall&&(H<300||W<430);
    int row=tall?std::max(28,s.line+14):small?s.line+4:H>=430?s.line+10:s.line+7;
    int pad=small?6:10,bar=small?s.line+8:tall?s.line+18:s.line+14;
    std::uint32_t dim=s.look==1?0xa3b2e4ff:s.look==2?0x7f8bb0ff:0x8295b2ff;
    // A narrow portrait page has no room for Remaster's left column.
    int plan=s.look==2&&tall&&W<480?0:s.look;
    std::string slash=small?"/":" / ";
    int step()const{return s.step;}
    int hand=s.handBody+s.handTip+2; // what a pointed-at label needs in front of it

    int wide(const std::string& t)const{return t.empty()?0:s.measure(t);}
    void put(std::string t,Rect r,int align=0,std::uint32_t color=ink){
        if(!t.empty()&&r[2]>0&&r[3]>0)p.text.push_back({std::move(t),r[0],r[1],r[2],r[3],align|16,color,12});
    }
    void window(Rect r){if(r[2]>8&&r[3]>8)p.windows.push_back(r);}
    void icon(int frame,int x,int y){if(frame>=0)p.icons.push_back({frame,x,y});}
    std::vector<std::string> wrap(const std::string& value,int width)const{
        std::vector<std::string> lines;std::istringstream words(value);std::string word,line;
        while(words>>word){
            if(!line.empty()&&wide(line+' '+word)>width){lines.push_back(line);line.clear();}
            if(!line.empty())line+=' ';
            line+=word;
        }
        if(!line.empty())lines.push_back(line);
        return lines;
    }
    std::string keys(std::string t)const{return s.prompts?s.prompts(std::move(t)):t;}
    // --- Page frame -------------------------------------------------------
    struct Entry {std::string label,brief;std::uint32_t key;bool enabled=true,focus=false,current=false;};
    Rect body{},help{};
    // The top bar: title, the page's commands, and a note at the right.
    void header(const std::string& title,const std::vector<Entry>& entries={},std::string note={},bool helpRow=true){
        int right=W;
        if(s.pointer){
            const int w=wide("Back")+2*pad+8;right-=w;
            const Rect r{right,0,w,bar};window(r);put("Back",r,2);p.commands.push_back({r,0x400000U});
        }
        const auto need=[&](bool brief){int n=0;for(const auto& e:entries)n+=hand+wide(brief&&!e.brief.empty()?e.brief:e.label)+pad;return n;};
        const int titleW=wide(title)+2*pad+(s.look==1?6:4);
        bool brief=false,named=true;
        int room=right-titleW-need(false);
        if(!note.empty()&&room<wide(note)+pad+6){
            if(right-titleW-need(true)>=wide(note)+pad+6)brief=true;else if(entries.empty()||room<0)note.clear();
        }
        if(right-(named?titleW:0)-need(brief)-(note.empty()?0:wide(note)+pad)<0){brief=true;
            if(right-titleW-need(true)-(note.empty()?0:wide(note)+pad)<0){
                if(!note.empty()&&right-titleW-need(true)>=0)note.clear();
                else{named=false;if(right-need(true)<wide(note)+pad+6)note.clear();}
            }
        }
        int x=0;
        if(s.look==1&&named&&(!entries.empty()||!note.empty())){window({0,0,titleW,bar});window({titleW,0,right-titleW,bar});}
        else window({0,0,right,bar});
        if(named){put(title,{pad,0,titleW,bar},0,s.look==2?accent:ink);x=titleW;}
        for(const auto& e:entries){
            const auto& label=brief&&!e.brief.empty()?e.brief:e.label;
            const int w=hand+wide(label)+pad;const Rect r{x+s.handBody,3,w-s.handBody,bar-6};
            if(e.focus)p.selections.push_back(r);
            put(label,{x+hand,0,wide(label)+4,bar},0,e.current?accent:e.enabled?ink:dim);
            if(e.enabled&&e.key)p.commands.push_back({r,e.key});
            x+=w;
        }
        if(!note.empty())put(note,{x,0,right-x-pad,bar},4,detail);
        const int lines=tall?3:2,helpH=helpRow?lines*s.step+(small?6:10):0;
        if(s.look==0){help={0,H-helpH,W,helpH};body={0,bar,W,H-bar-helpH};}
        else{help={0,bar,W,helpH};body={0,bar+helpH,W,H-bar-helpH};}
        if(helpRow)window(help);
    }
    void describe(const std::string& value,std::uint32_t color=ink){
        const int most=std::max(1,(help[3]-6)/s.step);
        auto lines=wrap(keys(value),help[2]-2*pad);
        if(int(lines.size())>most){
            // Longer than its window: a page of it at a time, by the clock.
            const int pages=(int(lines.size())+most-1)/most,at=int(s.clock/helpPageTime)%pages;
            p.helpPages=pages;
            const auto from=lines.begin()+at*most;
            lines=std::vector<std::string>(from,std::min(from+most,lines.end()));
        }
        int y=help[1]+(help[3]-int(lines.size())*s.step)/2;
        for(auto& t:lines){put(std::move(t),{help[0]+pad,y,help[2]-2*pad+4,s.step},0,color);y+=s.step;}
    }
    void heading(const std::string& t,Rect r){put(t,{r[0]+pad,r[1]+4,r[2]-2*pad,s.step+2},0,accent);}

    // --- Lists ------------------------------------------------------------
    int scrolled(int id,int cursor,int rows,int visible){
        int first=0;const int last=std::max(0,rows-visible);
        if(s.scroll){auto at=s.scroll->find(id);if(at!=s.scroll->end())first=at->second;}
        else first=std::max(0,cursor-visible+1);
        first=std::clamp(std::clamp(first,cursor-visible+1,std::max(0,cursor)),0,last);
        if(s.scroll)(*s.scroll)[id]=first;
        return first;
    }
    // Where a list under a finger stands: the first row, and how far that row
    // is out of view.
    void slid(int id,Rect r,int rowH,int rows,int visible,int columns,int cursor,bool active,bool smooth,int& first,int& shift){
        if(rows<=visible)return;
        if(s.slide&&s.slide->id==id){
            const int offset=int(std::lround(std::clamp(s.slide->offset,0.0,double((rows-visible)*rowH))));
            first=smooth?offset/rowH:(offset+rowH/2)/rowH;shift=smooth?offset%rowH:0;
            if(s.scroll)(*s.scroll)[id]=(offset+rowH/2)/rowH;
        }
        if(active)p.listViews.push_back({id,r,rowH,rows,visible,columns,cursor,double(first*rowH+shift),smooth});
    }
    // The row of the next list that waits for a choice made elsewhere: the
    // hand stays there and blinks. -1 for none.
    int parked=-1;
    int shown=1; // how many rows the last list shows
    // A list in window r: cells of `columns`, `cell` draws the inside of each
    // from the text's own left edge. The hand's body fits before each cell.
    void list(int id,Rect r,int columns,int count,int cursor,bool active,const std::function<void(int,Rect)>& cell,int rowH=0,bool smooth=true){
        window(r);
        if(active||barFocus)p.lists.push_back(r);
        const int rows=(count+columns-1)/columns;
        if(!rowH)rowH=row;
        if(s.finger>rowH){
            // Tall enough for a finger, but a list that fits its window goes on fitting.
            const int room=(r[3]-8)/std::max(1,rows);
            rowH=room>=rowH?std::min(s.finger,room):s.finger;
        }
        const int visible=std::max(1,(r[3]-8)/rowH);
        shown=visible;
        int first=scrolled(id,cursor/columns,rows,visible),shift=0;
        slid(id,r,rowH,rows,visible,columns,cursor,active,smooth,first,shift);
        const std::size_t text=p.text.size(),icon=p.icons.size();
        const int columnW=(r[2]-6)/columns,top=r[1]+4+(rows>visible?(r[3]-8-visible*rowH)/2:0);
        for(int i=first*columns;i<std::min(count,(first+visible+(shift?1:0))*columns);++i){
            const Rect at{r[0]+2+s.handBody+(i%columns)*columnW,top+(i/columns-first)*rowH-shift,columnW-s.handBody,rowH};
            if(active&&i==cursor&&at[1]>=top-rowH/2&&at[1]+rowH<=top+visible*rowH+rowH/2)p.selections.push_back(at);
            if(i==parked&&i!=(active?cursor:-1))p.marked.push_back(at);
            cell(i,{at[0]+s.handTip+2,at[1],at[2]-s.handTip-(columns==1&&rows>visible?18:6),rowH});
        }
        parked=-1;
        if(shift)p.clips.push_back({{r[0]+3,top,r[2]-6,visible*rowH},text,p.text.size(),icon,p.icons.size()});
        if(first||shift)p.scrollArrows.push_back({{r[0]+r[2]-18,r[1]+3,14,12},false});
        if(first+visible<rows)p.scrollArrows.push_back({{r[0]+r[2]-18,r[1]+r[3]-15,14,12},true});
    }
    // Icons are shown for a whole list or not at all: where its widest name
    // and value would not fit beside them, the names come first.
    bool icons=true;
    void fitIcons(int cellW,int widestName,int widestValue){icons=widestName+20+(widestValue?widestValue+4:0)<=cellW;}
    int cellRoom(Rect r,int columns)const{return (r[2]-6)/columns-s.handBody-s.handTip-6-(columns==1?12:0);}
    void labelled(Rect r,int frame,const std::string& name,const std::string& value,std::uint32_t color){
        const int valueW=value.empty()?0:wide(value)+6,room=r[2]-valueW,inset=frame>=0&&icons?20:0;
        if(inset)icon(frame,r[0],r[1]+(r[3]-16)/2);
        put(name,{r[0]+inset,r[1],room-inset,r[3]},0,color);
        if(!value.empty())put(value,{r[0]+r[2]-valueW,r[1],valueW,r[3]},4,color);
    }

    void confirm(const std::string& question,const std::vector<std::string>& answers,int selected,bool across){
        const int w=std::min(W-20,std::max(wide("MMMMMMMMMMMMMMMMMMMMMMMMMMMM"),W*50/100)+2*pad);
        // Answers side by side only where the longest one fits.
        if(across)for(const auto& t:answers)if(wide(t)+hand+8>(w-2*pad)/int(answers.size()))across=false;
        const auto lines=wrap(question,w-2*pad-8);const int rowH=std::max(row,tall?44:0);
        const int h=int(lines.size())*s.step+(across?1:int(answers.size()))*rowH+3*pad+4;
        const Rect r{(W-w)/2,(H-h)/2,w,h};window(r);
        p.overlays.push_back(int(p.windows.size())-1);p.overlayText=int(p.text.size());
        int y=r[1]+pad+2;for(const auto& t:lines){put(t,{r[0]+pad+4,y,w-2*pad,s.step});y+=s.step;}
        y+=pad;const int each=(w-2*pad)/int(answers.size());
        for(int i=0;i<int(answers.size());++i){
            const Rect at=across?Rect{r[0]+pad+i*each+s.handBody,y,each-s.handBody-4,rowH}:Rect{r[0]+pad+s.handBody,y+i*rowH,w-2*pad-s.handBody,rowH};
            if(i==selected)p.selections.push_back(at);
            p.answers.push_back(at);
            put(answers[std::size_t(i)],{at[0]+s.handTip+2,at[1],at[2]-s.handTip,rowH});
        }
    }
    Rect split(Rect& r,int w){const Rect left{r[0],r[1],w,r[3]};r[0]+=w;r[2]-=w;return left;}
    Rect cut(Rect& r,int h){const Rect top{r[0],r[1],r[2],h};r[1]+=h;r[3]-=h;return top;}
};
}
