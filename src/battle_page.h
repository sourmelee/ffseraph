#pragma once
// The battle's list pages (items, magic and skills, equipment) and the
// target list of a second screen, for each menu look (ui_look.h). Measured
// for the font in use like the windows of battle_strip.h; FFSeraph's own
// arrangement over the game's own lists. Rows keep the list's own column
// count, because Left and Right move by it.
//
//   FFD       a full page: title, list, description at the bottom
//   Advance   the list over the bottom windows, the description across the
//             top of the screen, the battlefield between them
//   Remaster  the list in place of the command and enemy windows with the
//             description on top of it; the party window stays
//
// A band (portrait phone, second screen) has its own order for each look.
#include <algorithm>
#include <array>
#include <functional>
#include <vector>

namespace seraph {
struct BattlePageText {
    int line=12,step=14;               // text height and line pitch
    int handTip=9,handBody=14;         // see BattleStripText
    int columns=2,name=96,count=0;     // the list's columns, widest name, quantity width (0: none)
    int entries=0;                     // how many entries the list has
    bool icons=true,hands=false;       // item icons; the equipment page's two hand boxes
    bool pointer=false;int back=60;    // show the Back button, and its label's width
    std::function<int(int)> helpLines; // lines the longest description needs at a width
    int cost=0;                        // width of the MP cost, 0 for none
};
struct BattlePage {
    using Rect=std::array<int,4>;
    Rect title{},back{},help{},list{},status{};
    std::array<Rect,2> hands{};
    std::vector<Rect> buttons;         // target pages: Back, then the side and One/All switches
    int gridX=0,gridY=0,rowHeight=24,visible=1,columns=1,columnWidth=0,cellWidth=0;
    int inset=11,icon=18,count=0;      // inside a cell: hand room, icon room, quantity width
    bool party=false;                  // the party window stays beside the page
    bool down=false;                   // rows fill columns downward (target pages)
    int rowOf(int index)const{return down?index%std::max(1,visible):index/std::max(1,columns);}
    int columnOf(int index)const{return down?index/std::max(1,visible):index%std::max(1,columns);}
    Rect cell(int index,int first)const{
        return {gridX+columnOf(index)*columnWidth,gridY+(rowOf(index)-first)*rowHeight,cellWidth,rowHeight};
    }
    // The first row shown so that `cursor` is, moving as little as possible.
    int scroll(int first,int cursor,int count)const{
        if(down)return 0;
        const int rows=(count+columns-1)/std::max(1,columns),row=rowOf(std::max(0,cursor));
        first=std::clamp(first,row-visible+1,row);
        return std::clamp(first,0,std::max(0,rows-visible));
    }
};
namespace detail {
inline int battlePageColumn(const BattlePageText& t,int icon){
    return t.handBody+t.handTip+2+icon+t.name+(t.count?6+t.count:0)+4;
}
inline void battlePageGrid(BattlePage& p,const BattlePageText& t,int rowHeight){
    p.columns=std::max(1,t.columns);p.rowHeight=rowHeight;
    p.gridX=p.list[0]+2+t.handBody;p.columnWidth=(p.list[2]-6)/p.columns;p.cellWidth=p.columnWidth-t.handBody;
    p.inset=t.handTip+2;p.count=t.count;
    // Names come first: the icon goes where a column is too narrow.
    p.icon=t.icons&&battlePageColumn(t,18)<=p.columnWidth?18:0;
    p.visible=std::max(1,(p.list[3]-8)/rowHeight);
    p.gridY=p.list[1]+(p.list[3]-p.visible*rowHeight)/2;
    // Quantities stay near their names in a wide column.
    p.cellWidth=std::min(p.cellWidth,std::max(120,battlePageColumn(t,p.icon)-t.handBody+60));
}
}
// The page in a landscape screen of W x H units. leftRoom: the width left of
// the party window, for the look that keeps it (0: none).
inline BattlePage battlePage(int look,const BattlePageText& t,int W,int H,int leftRoom=0){
    BattlePage p;
    const int bar=std::max(26,t.line+10),row=std::max(24,t.line+7),back=t.pointer?t.back+20:0;
    const auto helpHeight=[&](int width){
        const int lines=t.helpLines?t.helpLines(width-24-(look!=0&&t.cost?t.cost+12:0)):1;
        return std::clamp(lines,1,3)*t.step+12;
    };
    if(look==0){
        p.title={0,0,W-back,bar};if(back)p.back={W-back,0,back,bar};
        int y=bar;
        if(t.hands){p.hands={BattlePage::Rect{0,y,W/2,bar},BattlePage::Rect{W/2,y,W-W/2,bar}};y+=bar;}
        const int help=helpHeight(W);
        p.help={0,H-help,W,help};p.list={0,y,W,H-help-y};
    }else{
        // Five rows, fewer where the page would leave no battlefield.
        const int need=6+std::max(1,t.columns)*detail::battlePageColumn(t,t.icons?18:0);
        const int width=look==2&&leftRoom>=need?leftRoom:W;
        const int help=helpHeight(width),above=(t.hands?bar:0)+help+(back&&!t.hands?bar:0);
        int rows=5;while(rows>2&&rows*row+10+above+40>H)--rows;
        const int height=rows*row+10,y=H-height;
        p.list={0,y,width,height};p.party=width<W;
        int top=y;
        if(t.hands){
            const int each=(width-back)/2;
            p.hands={BattlePage::Rect{0,y-bar,each,bar},BattlePage::Rect{each,y-bar,each,bar}};
            if(back)p.back={2*each,y-bar,width-2*each,bar};
            top-=bar;
        }
        if(look==1){
            p.help={0,0,W,help};
            if(back&&!t.hands)p.back={W-back,y-bar,back,bar};
        }else{
            p.help={0,top-help,width,help+3}; // no seam to the window under it
            if(back&&!t.hands)p.back={width-back,top-help-bar,back,bar};
        }
    }
    detail::battlePageGrid(p,t,row);
    return p;
}
// The page in a band of W x H units; the Back button always shows there.
inline BattlePage battleBandPage(int look,const BattlePageText& t,int W,int H){
    BattlePage p;
    const bool tall=H>=400;
    const int m=look==1?0:4,gap=look==1?0:4,w=W-2*m;
    const int bar=std::max(tall?34:26,t.line+10),row=std::max(tall?36:24,t.line+7),back=t.back+20;
    const int lines=t.helpLines?std::clamp(t.helpLines(w-24-(look!=0&&t.cost?t.cost+12:0)),1,tall?4:3):1;
    const int help=lines*t.step+12;
    int y=m,bottom=H-m;
    // A tall band ends the page under the rows the list has, so that its
    // parts stay near the picture.
    if(tall){
        const int rows=std::max(6,(t.entries+t.columns-1)/std::max(1,t.columns));
        bottom=std::min(bottom,2*m+bar+gap+(t.hands?bar+gap:0)+help+gap+rows*row+12);
    }
    const auto handBoxes=[&]{
        if(!t.hands)return;
        const int each=(w-gap)/2;
        p.hands={BattlePage::Rect{m,y,each,bar},BattlePage::Rect{m+each+gap,y,w-each-gap,bar}};y+=bar+gap;
    };
    if(look==0){
        p.title={m,y,w-back-gap,bar};p.back={m+w-back,y,back,bar};y+=bar+gap;
        handBoxes();
        p.help={m,bottom-help,w,help};bottom-=help+gap;
    }else if(look==1){
        // Controls at the bottom, near the thumbs.
        p.title={m,bottom-bar,w-back,bar};p.back={m+w-back,bottom-bar,back,bar};bottom-=bar;
        p.help={m,bottom-help,w,help};bottom-=help;
        handBoxes();
    }else{
        p.status={m,y,w-back-gap,bar};p.back={m+w-back,y,back,bar};y+=bar+gap;
        p.help={m,y,w,help};y+=help+gap;
        handBoxes();
    }
    p.list={m,y,w,std::max(row+8,bottom-y)};
    detail::battlePageGrid(p,t,row);
    return p;
}
// A target list inside `area` with its buttons (Back first) in a column on
// the right, or under it where the area is too narrow for that. names: rows; widest: the widest name; labels: button widths.
inline BattlePage battleTargetPage(const BattlePageText& t,BattlePage::Rect area,int names,const std::vector<int>& labels){
    BattlePage p;p.down=true;
    int button=0;for(const int w:labels)button=std::max(button,w+20);
    const int gap=4,buttons=int(labels.size());
    const int room=t.handBody+t.handTip+2+t.name+10;
    if(buttons&&area[2]-button-gap<room){
        const int each=std::max(22,t.line+8);
        p.list={area[0],area[1],area[2],area[3]-buttons*(each+gap)};
        for(int i=0;i<buttons;++i)p.buttons.push_back({area[0],p.list[1]+p.list[3]+gap+i*(each+gap),area[2],each});
    }else{
        const int each=buttons?std::min(40,(area[3]-gap*(buttons-1))/buttons):0;
        for(int i=0;i<buttons;++i)p.buttons.push_back({area[0]+area[2]-button,area[1]+i*(each+gap),button,each});
        p.list={area[0],area[1],area[2]-(buttons?button+gap:0),area[3]};
    }
    // As many columns as the names need, with rows as tall as that allows.
    const int least=std::max(18,t.line+3);
    const int fit=std::max(1,(p.list[3]-8)/least);
    p.columns=std::max(1,(names+fit-1)/fit);
    const int perColumn=std::max(1,(names+p.columns-1)/p.columns);
    p.rowHeight=std::clamp((p.list[3]-8)/perColumn,least,34);
    p.visible=perColumn;
    p.gridX=p.list[0]+2+t.handBody;p.gridY=p.list[1]+4;
    p.columnWidth=(p.list[2]-6)/p.columns;p.cellWidth=p.columnWidth-t.handBody;
    p.inset=t.handTip+2;p.icon=0;p.count=0;
    return p;
}
}
