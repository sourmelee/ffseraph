#include "party_pages.h"
#include "artwork_overlay.h"
#include "battle_hud.h"
#include "battle_render.h"
#include <algorithm>
#include <cmath>
#include <sstream>

namespace seraph {
namespace {
using Rect=std::array<int,4>;
constexpr std::uint32_t ink=0xffffffff,detail=0xb6ccebff,accent=0xffe8a9ff,
    better=0x8de8bbff,worse=0xf6a49bff,danger=0xff6868ff,weak=0xf2a35eff,ailing=0xf2a3ffff;
constexpr int activeRows=int(fieldFormationPartySize);

// What every page of a look shares: the bar, the description, lists and
// questions, measured for the font.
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
        if(int(lines.size())>most)lines.resize(std::size_t(most));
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
    // A list in window r: cells of `columns`, `cell` draws the inside of each
    // from the text's own left edge. The hand's body fits before each cell.
    void list(int id,Rect r,int columns,int count,int cursor,bool active,const std::function<void(int,Rect)>& cell,int rowH=0){
        window(r);
        if(active||barFocus)p.lists.push_back(r);
        if(!rowH)rowH=row;
        const int visible=std::max(1,(r[3]-8)/rowH),rows=(count+columns-1)/columns;
        const int first=scrolled(id,cursor/columns,rows,visible);
        const int columnW=(r[2]-6)/columns,top=r[1]+4+(rows>visible?(r[3]-8-visible*rowH)/2:0);
        for(int i=first*columns;i<std::min(count,(first+visible)*columns);++i){
            const Rect at{r[0]+2+s.handBody+(i%columns)*columnW,top+(i/columns-first)*rowH,columnW-s.handBody,rowH};
            if(active&&i==cursor)p.selections.push_back(at);
            cell(i,{at[0]+s.handTip+2,at[1],at[2]-s.handTip-(columns==1&&rows>visible?18:6),rowH});
        }
        if(first>0)p.scrollArrows.push_back({{r[0]+r[2]-18,r[1]+3,14,12},false});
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
struct Pages:PageFrame {
    const FieldMenu& menu;const std::array<int,8>& ids;const BattlePersistentState& game;const BattleMemberTables& tables;
    int money;const std::function<std::string(int)>& message;const FieldItemInventory* bag;
    ConstBattleImageView v;
    Pages(const FieldMenu& m,const std::array<int,8>& party,const BattlePersistentState& g,const BattleMemberTables& t,int gil,
        const std::function<std::string(int)>& text,const FieldItemInventory* items,const PartyPageStyle& style):
        PageFrame(style),menu(m),ids(party),game(g),tables(t),money(gil),message(text),bag(items),v(menu.state.view()){
        barFocus=menu.commandFocus>=0||menu.itemSortFocus;
    }
    std::string member(int slot,int kind)const{return fieldMenuMemberText(game.members.at(std::size_t(ids.at(std::size_t(slot)))).view(),tables,kind,menu.jobs,message);}
    ConstBattleImageView data(int slot)const{return game.members.at(std::size_t(ids.at(std::size_t(slot)))).view();}
    static std::string named(const std::vector<std::vector<std::string>>& all,int id,std::size_t field=0){
        if(id<0||std::size_t(id)>=all.size()||all[std::size_t(id)].size()<=field)return {};
        return all[std::size_t(id)][field];
    }

    // --- Pictures ---------------------------------------------------------
    void drawModel(const BattlePlayerModel& model,const FieldImage& image,int x,int y){
        if(!s.sprites||!model.data)return;
        if(p.sprites.rgba.empty())p.sprites={W,H,std::vector<std::uint8_t>(std::size_t(W)*H*4)};
        const auto& pixels=artworkPixels(image);
        for(const auto& cmd:battleModelDraw(model,{float(x),float(y)},0))drawBattleRectangle(p.sprites,pixels,cmd);
    }
    // The battle pictures' own extents around their anchor, over every job:
    // 22 above and 24 below, 16 left and 17 right standing, 23 and 25 down.
    // A picture is drawn only where all of that fits.
    static constexpr int pictureH=46,pictureW=48,standingW=34;
    // The anchor of a picture centred in r; r is reserved for it.
    std::array<int,2> anchor(Rect r){
        p.pictures.push_back(r);
        return {r[0]+r[2]/2-(r[2]<pictureW?0:1),r[1]+(r[3]-pictureH)/2+22};
    }
    // Job preview: the member already wears the new job's outfit.
    bool preview=false;
    void sprite(int slot,Rect r){
        const auto [x,y]=anchor(r);
        if(preview){if(menu.jobPreviewModel.data)drawModel(menu.jobPreviewModel,menu.jobPreviewImage,x,y);return;}
        if(!s.sprites)return;
        const auto physical=menu.formationEnabled?v.u32(0x54+4*unsigned(slot)):unsigned(slot);
        auto model=menu.models.at(physical);const auto m=data(slot);
        model.clock.sequence=(m.i32(0x118)==0||m.i8(0x120)<0)?9:m.i32(0x118)<=m.i32(0x1f0)/8?3:0;
        drawModel(model,menu.images.at(physical),x,y);
    }

    // --- Members ----------------------------------------------------------
    // The job under a name; while choosing a new one, both.
    std::string jobLine(int slot)const{
        return preview&&slot==v.i32(0x38)?member(slot,1)+" > "+named(menu.jobs,fieldJobChoice(v)):member(slot,1);
    }
    struct Side {std::string label,value;std::uint32_t color=ink;};
    std::string ailment(int slot)const{
        const auto st=data(slot).u32(0x120);
        return st&0x80?"KO":st&0x40?"Stone":st&0x20?"Toad":st&0x10?"Mini":st&8?"Silence":st&4?"Zombie":st&2?"Blind":st&1?"Poison":"";
    }
    std::uint32_t health(int slot)const{
        const auto m=data(slot);return m.u32(0x120)&0x80||!m.i32(0x118)?danger:m.i32(0x118)<=m.i32(0x1f0)/8?weak:ink;
    }
    // One member in r: picture, name, job and level, and the numbers at the
    // right, on as many lines as fit. `side` replaces HP and MP.
    void card(int slot,Rect r,std::vector<Side> side={},int spriteShift=0){
        if(side.empty())side={{"HP",member(slot,4)+slash+member(slot,5),health(slot)},{"MP",member(slot,6)+slash+member(slot,7)}};
        int lines=std::clamp(r[3]/std::clamp(s.line,12,13),1,3);
        const bool picture=r[3]>=pictureH&&r[2]>=pictureW+wide("MMMMMMMM")+pad;
        if(picture){sprite(slot,{r[0]+spriteShift,r[1],pictureW,r[3]});r[0]+=pictureW+2;r[2]-=pictureW+2;}
        r[0]+=spriteShift;r[2]-=spriteShift;
        const auto name=member(slot,0),job=jobLine(slot),level="LV "+member(slot,2),ill=ailment(slot);
        const auto illColor=ill=="KO"||ill=="Stone"?danger:ailing;
        int labelW=0,valueW=wide("999"+slash+"999");
        for(const auto& e:side){labelW=std::max(labelW,wide(e.label)+4);valueW=std::max(valueW,wide(e.value));}
        // The numbers stand in one column for the whole party.
        const int sideW=labelW+valueW;int least=wide("MMMMMM"),left=0;
        for(int other=0;other<8;++other)if(ids[std::size_t(other)]!=-1){
            const auto sick=ailment(other);const int lv=wide("LV "+member(other,2));
            least=std::max({least,wide(member(other,0)),lv});
            left=std::max({left,least,wide(jobLine(other)),lv+(sick.empty()?0:10+wide(sick))});
        }
        const bool jobs=left+12+sideW<=r[2];if(!jobs)left=least;
        if(lines==3&&!jobs&&left+12+sideW<=r[2])lines=2;
        const auto y=[&](int i,int n){const int pitch=std::min(s.step,r[3]/n);return r[1]+(r[3]-n*pitch)/2+i*pitch;};
        const auto number=[&](const Side& e,int x,int at){put(e.label,{x,at,labelW,s.step},0,detail);put(e.value,{x+labelW,at,valueW,s.step},4,e.color);};
        if(lines>1&&left+12+sideW<=r[2]){
            // Names at the left, numbers at the right.
            const int x=r[0]+std::min(r[2]-sideW,std::max(left+12,small?0:std::min(r[2]*55/100,left+150))),room=x-r[0]-8;
            for(int i=0;i<int(side.size())&&i<lines;++i)number(side[std::size_t(i)],x,y(i,std::min(lines,int(side.size()))));
            put(name,{r[0],y(0,lines),room,s.step});
            const bool both=wide(level)+10+wide(job)<=room;
            if(lines==2){
                const bool beside=wide(level)+10+wide(ill)<=room;
                if(ill.empty())put(both?level+"  "+job:level,{r[0],y(1,2),room,s.step},0,detail);
                else{if(beside)put(level,{r[0],y(1,2),room,s.step},0,detail);put(ill,{r[0]+(beside?wide(level)+10:0),y(1,2),room,s.step},0,illColor);}
            }else{if(wide(job)<=room)put(job,{r[0],y(1,3),room,s.step},0,detail);put(level,{r[0],y(2,3),room,s.step},0,detail);
                if(!ill.empty())put(ill,{r[0]+wide(level)+10,y(2,3),room-wide(level)-10,s.step},0,illColor);}
        }else if(lines==3){
            put(name,{r[0],y(0,3),r[2],s.step});
            put(ill.empty()?level:ill,{r[0],y(0,3),r[2],s.step},4,ill.empty()?detail:illColor);
            for(int i=0;i<2&&i<int(side.size());++i){
                put(side[std::size_t(i)].label,{r[0],y(1+i,3),r[2],s.step},0,detail);
                put(side[std::size_t(i)].value,{r[0],y(1+i,3),r[2],s.step},4,side[std::size_t(i)].color);
            }
        }else if(lines==2){
            put(name,{r[0],y(0,2),r[2],s.step});put(ill.empty()?level:ill,{r[0],y(0,2),r[2],s.step},4,ill.empty()?detail:illColor);
            const auto& a=side.front();put(a.label,{r[0],y(1,2),r[2],s.step},0,detail);
            if(side.size()>1&&wide(a.label+a.value+side[1].label+side[1].value)+22<=r[2]){
                put(a.value,{r[0]+wide(a.label)+4,y(1,2),r[2],s.step},0,a.color);
                put(side[1].value,{r[0],y(1,2),r[2],s.step},4,side[1].color);
                put(side[1].label,{r[0],y(1,2),r[2]-wide(side[1].value)-4,s.step},4,detail);
            }else put(a.value,{r[0],y(1,2),r[2],s.step},4,a.color);
        }else{
            // One line: name, level, HP and MP while there is room.
            int x=r[0]+wide("MMMMMM")+10;const int end=r[0]+r[2];
            put(name,{r[0],r[1],x-r[0]-4,r[3]});
            const auto field=[&](const std::string& label,const std::string& value,const std::string& widest,std::uint32_t color){
                const int w=wide(label)+3+wide(widest);if(x+w>end)return false;
                put(label,{x,r[1],w,r[3]},0,detail);put(value,{x,r[1],w,r[3]},4,color);x+=w+8;return true;
            };
            int numbers=0;for(const auto& e:side)numbers+=wide(e.label)+11+wide(e.label=="HP"?"9999/9999":"999/999");
            if(x+wide("LV 99")+8+numbers<=end)field("LV",member(slot,2),"99",detail);
            for(const auto& e:side)if(!field(e.label,e.value,e.label=="HP"?"9999/9999":"999/999",e.color)&&e.label=="HP")field("HP",member(slot,4),"9999",e.color);
            if(!ill.empty()&&x+wide(ill)<=end)put(ill,{x,r[1],end-x,r[3]},4,illColor);
        }
    }
    // The members to choose from, in slot order (Up and Down step through them).
    void targets(Rect r,int cursor,bool all,bool active=true){
        window(r);
        std::vector<int> shown;for(int slot=0;slot<8;++slot)if(ids[std::size_t(slot)]!=-1)shown.push_back(slot);
        if(shown.empty())return;
        const int cap=tall?76:small?pictureH:54,h=std::min(cap,(r[3]-8)/int(shown.size()));
        for(std::size_t i=0;i<shown.size();++i){
            const Rect at{r[0]+2+s.handBody,r[1]+4+int(i)*h,r[2]-8-s.handBody,h};
            if(active){p.members.push_back({shown[i],at});if(all||shown[i]==cursor)p.selections.push_back(at);}
            card(shown[i],{at[0]+s.handTip+2,at[1],at[2]-s.handTip-8,h});
        }
    }
    // The page's member: a strip, or a window of a left column.
    void memberWindow(int slot,Rect r,std::vector<Side> side={}){
        window(r);card(slot,{r[0]+pad,r[1]+3,r[2]-2*pad,r[3]-6},std::move(side));
        if(s.pointer)p.commands.push_back({r,fieldMenuMemberKey}); // a tap shows the next member
    }
    int stripHeight()const{return small?0:std::max(pictureH+8,(tall?3:2)*s.step+14);}
    int leftColumn()const{
        const int need=40+wide("MMMMMMMMMM")+2*pad+14;
        return std::clamp(W*32/100,std::min(need,W*42/100),tall?W*42/100:260);
    }

    // --- Main page --------------------------------------------------------
    bool commandEnabled(unsigned i)const{
        return ((i==0&&menu.jobEnabled)||i==5||(i==1&&menu.abilityEnabled)||(i==2&&menu.itemsEnabled)||(i==3&&menu.magicEnabled)||(i==4&&menu.equipmentEnabled)||
            (i==6&&menu.formationEnabled)||(menu.systemEnabled&&(i==7||i==8||(i==9&&menu.saveAllowed))))&&(v.u32(0x1c)&(1U<<(i+1)));
    }
    int rosterCount()const{for(int slot=7;slot>=activeRows;--slot)if(ids[std::size_t(slot)]>=0)return slot+1;return activeRows;}
    void party(Rect r,int most){
        const bool choosing=v.i32(0x40)==1;const int selected=v.i32(0x38);
        const bool limited=!menu.reserveNavigation&&((menu.jobEnabled&&v.u32(0x20)==0)||(menu.abilityEnabled&&v.u32(0x20)==1));
        window(r);p.lists.push_back(r);
        const int count=choosing&&!limited?rosterCount():activeRows,h=std::min(most,(r[3]-8)/activeRows);
        const int first=choosing?scrolled(1,selected,count,activeRows):0;
        const int top=r[1]+4+(s.look==0||tall?0:(r[3]-8-h*activeRows)/2);
        for(int slot=first;slot<std::min(count,first+activeRows);++slot)if(ids[std::size_t(slot)]!=-1){
            const Rect at{r[0]+2+s.handBody,top+(slot-first)*h,r[2]-8-s.handBody,h};
            if(choosing&&selected==slot)p.selections.push_back(at);
            card(slot,{at[0]+s.handTip+2-(small?3:0),at[1],at[2]-s.handTip-(first||count>activeRows?20:8),h});
        }
        if(first>0)p.scrollArrows.push_back({{r[0]+r[2]-18,r[1]+4,14,12},false});
        if(first+activeRows<count)p.scrollArrows.push_back({{r[0]+r[2]-18,r[1]+r[3]-16,14,12},true});
    }
    void commands(Rect r,int columns,int rowH){
        window(r);p.lists.push_back(r);
        const int columnW=(r[2]-6)/columns,rows=10/columns,top=r[1]+(r[3]-rows*rowH)/2;
        for(int i=0;i<10;++i){
            const Rect at{r[0]+2+s.handBody+(i%columns)*columnW,top+(i/columns)*rowH,columnW-s.handBody,rowH};
            if(v.u32(0x20)==unsigned(i)&&v.i32(0x40)==0)p.selections.push_back(at);
            put(message(23+i),{at[0]+s.handTip+2,at[1],at[2]-s.handTip-4,rowH},0,commandEnabled(unsigned(i))?ink:dim);
        }
        p.column=columns==1;
    }
    void mainPage(){
        int label=0;for(int i=0;i<10;++i)label=std::max(label,wide(message(23+i)));
        const auto gil=std::to_string(money)+" "+message(0x74);
        const bool choosing=v.i32(0x40)==1;
        const std::string tip=menu.notice.empty()?choosing?"Choose a member.":"":menu.notice;
        const auto info=[&](Rect r,bool place){
            window(r);const int lines=(place&&!s.location.empty()?1:0)+2,h=std::min(row,(r[3]-6)/lines);int y=r[1]+(r[3]-lines*h)/2;
            const Rect at{r[0]+pad,0,r[2]-2*pad,h};
            if(lines==3){put(s.location,{at[0],y,at[2],h},0,accent);y+=h;}
            put("Time",{at[0],y,at[2],h},0,detail);put(s.time,{at[0],y,at[2],h},4);y+=h;
            put(message(0x74),{at[0],y,at[2],h},0,detail);put(std::to_string(money),{at[0],y,at[2],h},4);
        };
        const auto strip=[&](Rect r){
            window(r);
            if(!tip.empty()){help=r;describe(tip);return;}
            const Rect at{r[0]+pad,r[1],r[2]-2*pad,r[3]};
            put(gil,at,4);const int right=wide(gil)+24;
            const auto clock="Time "+s.time;
            if(wide(s.location)+24+wide(clock)+right<=at[2]){put(clock,{at[0],at[1],at[2]-right,at[3]},4,detail);put(s.location,at,0,accent);}
            else put(wide(s.location)+right<=at[2]?s.location:clock,at,0,accent);
        };
        // A notice opens over the foot of the party window.
        const auto notice=[&](int x,int w){
            if(menu.notice.empty())return;
            const int lines=int(wrap(tip,w-2*pad).size());const Rect r{x,H-lines*s.step-14,w,lines*s.step+14};
            window(r);p.overlays.push_back(int(p.windows.size())-1);help=r;p.overlayText=int(p.text.size());describe(tip);
        };
        const int one=label+hand+pad+6;
        if(s.look==0){
            const int stripH=small?s.line+10:tall?s.line+26:s.line+16;
            const Rect foot{0,H-stripH,W,stripH};
            if(small){
                const int rowH=s.line+5,h=5*rowH+8;
                commands({0,0,W,h},2,rowH);party({0,h,W,H-h-stripH},s.step+8);strip(foot);
            }else if(tall){
                const int rowH=std::max(44,row),h=5*rowH+10,infoH=3*std::max(24,s.step+8)+10;
                commands({0,H-stripH-h,W,h},2,rowH);info({0,H-stripH-h-infoH,W,infoH},true);
                party({0,0,W,H-stripH-h-infoH},104);
                window(foot);help=foot;describe(tip.empty()?"Choose a command.":tip);
            }else{
                const int right=std::max(2*one,W*36/100),infoH=3*row+10,h=H-stripH;
                party({0,0,W-right,h},72);commands({W-right,0,right,h-infoH},2,std::min(44,(h-infoH-10)/5));
                info({W-right,h-infoH,right,infoH},true);
                window(foot);help=foot;describe(tip.empty()?"Choose a command.":tip);
            }
        }else if(s.look==1){
            if(tall){
                const int partyH=5*std::clamp(H*44/500,64,110)+8,right=std::max(one+20,W*48/100);
                party({0,0,W,partyH},110);
                commands({W-right,partyH,right,H-partyH},1,std::min(60,(H-partyH-10)/10));
                const int infoH=3*std::max(30,row)+12;
                info({0,H-infoH,W-right,infoH},true);
                // The space above the numbers holds the notices.
                const Rect r{0,partyH,W-right,H-partyH-infoH};window(r);
                int y=r[1]+pad;for(const auto& t:wrap(keys(tip.empty()?"Choose a command.":tip),r[2]-2*pad)){put(t,{r[0]+pad,y,r[2]-2*pad,s.step});y+=s.step+2;}
            }else{
                const int right=std::max(one,small?0:W*28/100),infoH=(small?2:3)*(small?s.step:row)+(small?8:12);
                party({0,0,W-right,H},small?64:78);
                commands({W-right,0,right,H-infoH},1,std::min(30,(H-infoH-8)/10));info({W-right,H-infoH,right,infoH},!small);
                notice(0,W-right);
            }
        }else{
            const int stripH=small?s.line+10:tall?s.line+26:s.line+16;
            if(tall){
                const int partyH=5*std::clamp(H*48/500,64,118)+8;
                party({0,0,W,partyH},118);commands({0,partyH,W,H-partyH-stripH},1,std::min(56,(H-partyH-stripH-10)/10));
            }else{
                // The commands first, at the left; the party beside them.
                const int left=std::max(one,small?0:W*26/100);
                if(small){
                    // The pictures need the whole height; the numbers go under the commands.
                    const int infoH=2*s.step+8;
                    commands({0,0,left,H-infoH},1,(H-infoH-8)/10);info({0,H-infoH,left,infoH},false);party({left,0,W-left,H},64);
                    notice(left,W-left);return;
                }
                commands({0,0,left,H-stripH},1,std::min(32,(H-stripH-8)/10));party({left,0,W-left,H-stripH},78);
            }
            strip({0,H-stripH,W,stripH});
        }
    }

    // --- Items ------------------------------------------------------------
    void itemsPage(){
        const auto& slots=bag->slots.at(bag->activeBag);const auto& counts=bag->counts.at(bag->activeBag);
        const int cursor=v.i32(0x28),id=slots.at(std::size_t(cursor)),phase=v.i32(0x40);
        const bool choosing=phase==5||phase==10,all=v.u8(0x2c4)!=0;
        const int order=phase==12?v.i32(0x2cc):bag->sortMode;
        const std::string sorted=order==1?"Weapons first":order==2?"Armor first":"Items first";
        header(message(25),choosing||phase==4?std::vector<Entry>{}:std::vector<Entry>{{"Sort: "+sorted,"Sort",0x200000U,true,menu.itemSortFocus&&phase==0}});
        const bool beside=s.look==2&&!small&&!tall;
        Rect at=body;
        const auto itemIcon=[&](int item,bool on=true){return item>0?battleItemListIcon(game.items.at(item).view().u8(0x10),on):-1;};
        const auto grid=[&](Rect r,bool active){
            const int total=v.i32(0x2c8);int widest=0;
            for(int k=0;k<total&&k<int(slots.size());++k)if(slots[std::size_t(k)])widest=std::max(widest,wide(named(menu.items,slots[std::size_t(k)])));
            fitIcons(cellRoom(r,2),widest,wide("99"));
            list(3,r,2,total,cursor,active&&!menu.itemSortFocus,[&](int k,Rect c){
                const int item=slots.at(std::size_t(k));if(!item)return;
                const bool rest=menu.restItemsEnabled&&game.items.count(item)&&(game.items.at(item).view().u16(0x20)&0x29U)==0x28U;
                const bool on=rest?menu.saveAllowed&&!menu.saveBoost:fieldItemUnavailable(game,item).empty();
                const int cap=std::max(200,wide("MMMMMMMMMMMMMMMM")+20+wide("999")+8);c[2]=std::min(c[2],cap);
                labelled(c,itemIcon(item,on),named(menu.items,item),std::to_string(counts.at(std::size_t(item))),on?ink:dim);
            });
            if(std::none_of(slots.begin(),slots.begin()+std::max(0,std::min<int>(total,int(slots.size()))),[](int n){return n!=0;}))
                put("No items.",{r[0]+pad+hand,r[1]+row,r[2]-2*pad,row},0,dim);
        };
        if(choosing){
            const int used=phase==10?v.i32(0x50):id;
            describe(menu.notice.empty()?all?"Use on the whole party?":named(menu.items,used,1).empty()?"Choose a member.":named(menu.items,used,1):menu.notice);
            const auto item=[&](Rect r){window(r);icons=true;labelled({r[0]+pad,r[1]+3,r[2]-2*pad,r[3]-6},itemIcon(used),named(menu.items,used),
                "x"+std::to_string(counts.at(std::size_t(used))),ink);};
            if(beside){targets(split(at,leftColumn()+30),v.i32(0x30),all);grid(at,false);}
            else if(small||tall||s.look==0){item(cut(at,small?s.line+9:bar));targets(at,v.i32(0x30),all);}
            else{auto party=split(at,W*60/100);targets(party,v.i32(0x30),all);item(cut(at,bar));window(at);}
            return;
        }
        if(phase==4&&id){
            const auto item=game.items.at(id).view();
            describe(named(menu.items,id,1));window(at);
            labelled({at[0]+pad,at[1]+6,at[2]-2*pad,row},itemIcon(id),named(menu.items,id),"",accent);
            for(int i=0;i<5;++i){
                const int y=at[1]+10+row*(i+1),n=item.i16(0x40+2*unsigned(i));
                put(message(0x5c+i),{at[0]+pad+20,y,120,row},0,detail);
                put((n>0?"+":"")+std::to_string(n),{at[0]+pad+20,y,wide("STR")+wide("+999")+24,row},4,n>0?better:n<0?worse:ink);
            }
            return;
        }
        if(beside)targets(split(at,leftColumn()+30),-1,false,false);
        grid(at,phase!=4);
        describe(!menu.notice.empty()?menu.notice:menu.itemSortFocus?"Change the order of the items.":id?named(menu.items,id,1):"");
    }

    // --- Magic ------------------------------------------------------------
    void magicPage(){
        const auto& magic=menu.magic;
        const int caster=v.i32(0x38),phase=v.i32(0x40),command=v.i32(0x28);
        const bool inside=phase>=1;
        const std::string mp="MP "+member(caster,6)+" / "+member(caster,7);
        const std::string chosen=magic.commands.empty()?"":named(menu.commands,magic.commands.at(std::size_t(std::clamp(command,0,int(magic.commands.size())-1))));
        header(small&&inside&&!chosen.empty()?chosen:message(26),{},small?member(caster,0)+"  "+mp:!s.pointer&&!inside?keys("{members}: member"):"");
        Rect at=body;
        const int cost=wide("99");
        if(phase>=2){
            const int spell=magic.spells.at(std::size_t(magic.cursor));const auto definition=game.magic.at(spell).view();const bool all=v.i32(0x2b4)!=0;
            describe(!menu.notice.empty()?menu.notice:definition.u8(0x44)&2?std::string(all?"The whole party.":"One member.")+" {horizontal}: one or all.":named(menu.spells,spell,1));
            const auto shown=[&](Rect r){window(r);icons=true;labelled({r[0]+pad,r[1]+3,r[2]-2*pad,r[3]-6},magic.icons.at(std::size_t(magic.cursor))?magic.icons.at(std::size_t(magic.cursor)):-1,
                named(menu.spells,spell),"MP "+std::to_string(fieldMagicCost(game,definition)),ink);};
            if(small||tall){shown(cut(at,small?s.line+9:bar));targets(at,v.i32(0x30),all);}
            else if(plan==0){memberWindow(caster,cut(at,stripHeight()));shown(cut(at,bar));targets(at,v.i32(0x30),all);}
            else if(plan==1){auto party=split(at,W*60/100);targets(party,v.i32(0x30),all);shown(cut(at,bar));memberWindow(caster,cut(at,stripHeight()+s.step));window(at);}
            else{auto left=split(at,leftColumn());memberWindow(caster,cut(left,std::max(pictureH+8,3*s.step+18)));shown(cut(left,bar));window(left);targets(at,v.i32(0x30),all);}
            return;
        }
        const auto commandList=[&](Rect r){
            list(41,r,1,int(magic.commands.size()),command,!phase,[&](int i,Rect c){
                const int id=magic.commands[std::size_t(i)];const bool on=magic.commandEnabled.at(std::size_t(id));
                put(named(menu.commands,id),c,0,!on?dim:phase&&i==command?accent:ink);
            });
            if(magic.commands.empty())put("No commands.",{r[0]+pad,r[1]+4,r[2]-2*pad,row},0,dim);
        };
        const auto spellList=[&](Rect r){
            // The model steps through its own columns; a preview may show fewer.
            int name=0;for(int id:magic.spells)if(id)name=std::max(name,wide(named(menu.spells,id)));
            const int need=hand+name+4+cost+8,fit=std::max(1,(r[2]-6)/std::max(1,need));
            const int columns=phase==1?magic.columns:std::clamp(fit,1,magic.columns);
            fitIcons(cellRoom(r,columns),name,cost);
            list(42+10*columns,r,columns,int(magic.spells.size()),phase==1?magic.cursor:0,phase==1,[&](int i,Rect c){
                const int id=magic.spells[std::size_t(i)];if(!id)return;
                const bool on=magic.selectable[std::size_t(i)]&&fieldMagicUnavailable(game,id,true).empty();
                const int frame=magic.icons.at(std::size_t(i));c[2]=std::min(c[2],std::max(180,name+28+cost));
                labelled(c,frame?frame+(on?0:1):-1,named(menu.spells,id),std::to_string(fieldMagicCost(game,game.magic.at(id).view())),on?ink:dim);
            });
            if(magic.spells.empty())put("No spells.",{r[0]+pad,r[1]+4,r[2]-2*pad,row},0,dim);
        };
        int widest=wide("MMMMMMMM");for(int id:magic.commands)widest=std::max(widest,wide(named(menu.commands,id)));
        const int commandW=widest+hand+pad+20;
        if(small){
            if(phase!=1){auto left=split(at,std::min(commandW,W/2));commandList(left);}
            spellList(at);
        }else if(plan==0){
            memberWindow(caster,cut(at,stripHeight()));
            if(tall)commandList(cut(at,std::clamp(int(magic.commands.size()),2,4)*row+8));else commandList(split(at,std::max(commandW,W*26/100)));
            spellList(at);
        }else if(plan==1){
            auto top=cut(at,tall?4*row+8:std::max(std::max(pictureH+8,3*s.step+18),3*row+8));
            memberWindow(caster,split(top,W-std::max(commandW,W*36/100)));commandList(top);spellList(at);
        }else{
            auto left=split(at,std::max(leftColumn(),commandW));
            memberWindow(caster,cut(left,std::max(pictureH+8,3*s.step+18)));commandList(left);spellList(at);
        }
        const int spell=phase==1&&!magic.spells.empty()?magic.spells.at(std::size_t(magic.cursor)):0;
        const std::string about=magic.commands.empty()?"":named(menu.commands,magic.commands.at(std::size_t(std::clamp(command,0,int(magic.commands.size())-1))),1);
        describe(!menu.notice.empty()?menu.notice:spell?named(menu.spells,spell,1):!phase?about:"");
    }

    // --- Equipment --------------------------------------------------------
    // The thirteen numbers in the menu's own order, named as the game does.
    std::string statName(int i)const{
        static constexpr int text[]{-1,-1,0x5c,0x5d,0x5e,0x5f,0x60,0x61,0x62,0x64,0x63,0x65,-1};
        return i==0?"Max HP":i==1?"Max MP":i==12?"MEV":message(text[i]);
    }
    int statsWidth()const{return std::max(wide("Max HP"),wide("MEV"))+2*wide("9999")+wide(">")+3*8+2*pad;}
    void stats(Rect r,const std::vector<int>& now,const std::vector<int>* after,int count){
        window(r);
        const int two=r[2]>=2*statsWidth()+12&&(r[3]-8)/count<s.step?2:1,rows=(count+two-1)/two;
        const int h=std::min(row,(r[3]-8)/rows),columnW=(r[2]-2*pad)/two,number=wide("9999"),arrow=wide(">")+12;
        const int top=r[1]+4;
        for(int i=0;i<count;++i){
            const int x=r[0]+pad+(i/rows)*columnW,y=top+(i%rows)*h,end=x+std::min(columnW-(two>1?12:0),std::max(statsWidth()-2*pad,190));
            const int was=now[std::size_t(i)],is=after?(*after)[std::size_t(i)]:was;
            put(statName(i),{x,y,end-x,h},0,detail);
            put(std::to_string(was),{x,y,end-x-number-arrow,h},4);
            if(!after)continue;
            const auto color=is==was?ink:is>was?better:worse;
            put(">",{end-number-arrow,y,arrow,h},2,is==was?dim:color);put(std::to_string(is),{end-number-8,y,number+8,h},4,color);
        }
    }
    void equipmentPage(){
        const int slot=v.i32(0x38),part=v.i32(0x2c),phase=v.i32(0x40),sort=v.i32(0x2d4);
        const bool choosing=phase==2||phase==11;const auto m=data(slot);const auto& equipment=menu.equipment;
        const std::string order=sort==2?"Type":part<2?(sort==0?"Attack":"Shields first"):(sort==0?"Defense":"Magic defense");
        std::vector<Entry> entries;
        if(menu.equipmentAutoEnabled){entries.push_back({"Optimize","",0x400U,!choosing,menu.commandFocus==0});entries.push_back({"Remove all","",0x800U,!choosing,menu.commandFocus==1});}
        entries.push_back({"Sort: "+order,"Sort",0x200000U,true,menu.commandFocus==2});
        header(message(27),entries,small?member(slot,0):"");
        const bool onCommand=menu.commandFocus>=0;
        const auto itemIcon=[&](int id,bool on){return id>0?battleItemListIcon(game.items.at(id).view().u8(0x10),on):-1;};
        int partW=0;for(int i=0;i<5;++i)partW=std::max(partW,wide(message(0x4a+i))+10);
        const auto slots=[&](Rect r,int rowH){
            const bool labels=r[2]-hand-10-partW>=wide("MMMMMMMMMMMMMMMM")+20;
            int widest=0;for(unsigned i=0;i<5;++i)if(const int id=m.u16(0x4e +2*i))widest=std::max(widest,wide(named(menu.items,id)));
            fitIcons(cellRoom(r,1)-(labels?partW:0),widest,0);
            list(51,r,1,5,part,!choosing&&!onCommand,[&](int i,Rect c){
                const int id=m.u16(0x4e +2*unsigned(i));const bool on=equipmentPartSelectable(game,m,i);
                const auto color=!on?dim:choosing&&i==part?accent:ink;
                if(labels||!id){put(message(0x4a+i),c,0,on?detail:dim);const int w=labels?partW:wide(message(0x4a+i))+10;c[0]+=w;c[2]-=w;}
                labelled(c,itemIcon(id,on),id?named(menu.items,id):message(12),"",color);
            },rowH);
        };
        const auto choices=[&](Rect r){
            const auto fit=[&](const std::vector<int>& all){int widest=0;for(int id:all)if(id>0)widest=std::max(widest,wide(named(menu.items,id)));
                fitIcons(cellRoom(r,1),widest,wide("99"));};
            if(!choosing){
                // The list for the pointed-at slot, before it is opened.
                FieldEquipmentList preview;
                fieldEquipmentList(preview,game,m,tables.jobs.at(m.u8(0x34)).equipClass,*bag,part,false,fieldEquipmentSortFlags(part,sort));
                fit(preview.ids);
                list(53,r,1,int(preview.ids.size()),0,false,[&](int i,Rect c){
                    const int id=preview.ids[std::size_t(i)];if(id<=0)return;
                    labelled(c,itemIcon(id,false),named(menu.items,id),std::to_string(bag->counts.at(bag->activeBag).at(std::size_t(id))),dim);
                });
                return;
            }
            fit(equipment.ids);
            list(52,r,1,int(equipment.ids.size()),equipment.cursor,!onCommand,[&](int i,Rect c){
                const int id=equipment.ids[std::size_t(i)],count=id?bag->counts.at(bag->activeBag).at(std::size_t(id)):0;
                const bool on=id?count>0:m.i16(0x4e +2*unsigned(part))!=0;
                labelled(c,itemIcon(id,on),id?named(menu.items,id):"Remove",id?std::to_string(count):"",on?ink:dim);
            });
        };
        const auto current=fieldEquipmentStats(m);std::vector<int> now,after;
        for(unsigned i=0;i<13;++i){now.push_back(current[i]);after.push_back(v.i32(0x33c+4*i));}
        const auto numbers=[&](Rect r){stats(r,now,choosing?&after:nullptr,13);};
        Rect at=body;const int statsW=std::min(std::max(statsWidth()+4,small?0:W*32/100),W/2);
        const int five=5*row+8;
        if(plan==0){
            if(!small)memberWindow(slot,cut(at,stripHeight()));
            if(tall){numbers({at[0],at[1]+at[3]-7*row-8,at[2],7*row+8});at[3]-=7*row+8;}
            Rect left=tall?at:split(at,W-statsW);if(!tall)numbers(at);
            if(choosing)choices(left);else slots(left,std::min(tall?52:38,(left[3]-8)/5));
        }else if(plan==1){
            // The five slots stay in view above the list.
            if(tall){memberWindow(slot,cut(at,stripHeight()));slots(cut(at,five),0);numbers(cut(at,7*row+8));choices(at);}
            else{Rect left=split(at,W-statsW);if(!small)memberWindow(slot,cut(at,stripHeight()));numbers(at);slots(cut(left,five),0);choices(left);}
        }else{
            if(tall){Rect left=split(at,std::max(leftColumn(),statsW));memberWindow(slot,cut(left,std::max(pictureH+8,3*s.step+18)));numbers(left);slots(cut(at,five),0);choices(at);}
            else{Rect left=split(at,statsW);if(!small)memberWindow(slot,cut(left,std::max(pictureH+8,3*s.step+14)));numbers(left);slots(cut(at,five),0);choices(at);}
        }
        const int selected=choosing?equipment.ids.at(std::size_t(equipment.cursor)):m.u16(0x4e +2*unsigned(part));
        const char* about[]{"Equip the strongest equipment in the bag.","Remove all equipment.","Change the order of the list."};
        describe(!menu.notice.empty()?menu.notice:onCommand?about[std::clamp(menu.commandFocus,0,2)]:selected?named(menu.items,selected,1):
            choosing?"Remove this equipment.":"Nothing equipped.");
    }

    // --- Abilities --------------------------------------------------------
    void abilityPage(){
        const int slot=v.i32(0x38);const auto m=data(slot);const int innate=m.i16(0x2f4);const auto slots=readAbilitySlots(m);
        const bool picking=v.i32(0x40)==1||v.i32(0x40)==0x15,onCommand=menu.commandFocus>=0&&picking;
        const char* orders[]{"Job","Type","Cost"};
        header(message(24),picking?std::vector<Entry>{{std::string("Sort: ")+orders[std::clamp(v.i32(0x2d0),0,2)],"Sort",0x200000U,true,onCommand}}:std::vector<Entry>{},
            small?member(slot,0):"");
        const auto name=[&](int id){auto n=named(menu.abilities,id);return n.empty()?"Ability #"+std::to_string(id):n;};
        const int cells=innate+int(slots.capacity);
        const auto cellId=[&](int i){return i<innate?int(m.i16(0x2f6+2*unsigned(i))):int(slots.cells.at(std::size_t(i-innate)));};
        const auto owned=[&](Rect r){
            list(21,r,1,cells,std::max(0,v.i32(0x28)),!picking,[&](int i,Rect c){
                const int id=cellId(i);
                const auto label=id>0?name(id):id<0?std::string("  |"):std::string("Empty");
                const auto tag=i<innate&&wide(label)+wide("Innate")+12<=c[2]?std::string("Innate"):std::string();
                put(label,c,0,i<innate?accent:id>0?picking&&i==v.i32(0x28)?accent:ink:dim);put(tag,c,4,detail);
            },std::min(row,std::max(s.line+2,(r[3]-8)/std::max(1,cells))));
            if(!cells)put("No abilities or cells.",{r[0]+pad,r[1]+4,r[2]-2*pad,row},0,dim);
        };
        const auto choices=[&](Rect r){
            // Before a cell is opened the list shows what there is to set.
            list(picking?22:23,r,1,game.selectAbilityCount+1,picking?v.i32(0x2c):0,picking&&!onCommand,[&](int i,Rect c){
                const int id=i?int(game.selectAbilities.at(std::size_t(i-1))):0;if(!id&&!picking)return;
                c[2]=std::min(c[2],std::max(260,wide("MMMMMMMMMMMMMMMMMMMMMMMM")));
                const int cost=id?tables.initial.passives.at(std::size_t(id)).body[0]:0;
                const auto full=std::to_string(cost)+(cost==1?" cell":" cells");
                labelled(c,-1,id?name(id):"Remove",!id?"":wide(name(id))+wide(full)+10<=c[2]?full:std::to_string(cost),!picking||(id&&menu.ability.covered(id))?dim:ink);
            });
        };
        Rect at=body;const int need=hand+wide("MMMMMMMMMMMMMMMMMM")+pad+16;
        if(small){
            if(2*need<=W){Rect left=split(at,W/2);if(plan==1){choices(left);owned(at);}else{owned(left);choices(at);}}
            else if(picking)choices(at);else owned(at);
        }else if(plan==0){
            memberWindow(slot,cut(at,stripHeight()));
            if(tall){owned(cut(at,std::max(5,cells)*row+8));choices(at);}else{owned(split(at,W*46/100));choices(at);}
        }else if(plan==1){
            if(tall){memberWindow(slot,cut(at,stripHeight()));owned(cut(at,std::max(5,cells)*row+8));choices(at);}
            else{choices(split(at,W*54/100));memberWindow(slot,cut(at,stripHeight()));owned(at);}
        }else{
            Rect left=split(at,std::max(leftColumn(),std::min(need+20,W/2)));memberWindow(slot,cut(left,std::max(pictureH+8,3*s.step+18)));owned(left);choices(at);
        }
        const int line=picking?v.i32(0x2c):v.i32(0x28);
        const int about=picking?line>0&&line<=game.selectAbilityCount?int(game.selectAbilities.at(std::size_t(line-1))):0:line>=0&&line<cells?cellId(line):0;
        const std::string words=about>0?named(menu.abilities,about,1):"";
        describe(!menu.notice.empty()?menu.jobFollow&&!picking?"Job changed. Set abilities, then press {cancel} to equip.":menu.notice:onCommand?"Change the order of the list.":
            !words.empty()?words:picking?"Leave this cell empty.":"Choose a cell to set or remove an ability.");
    }

    // --- Jobs -------------------------------------------------------------
    void jobPage(){
        const int slot=v.i32(0x38),phase=v.i32(0x40),job=fieldJobChoice(v);const auto m=data(slot);
        const auto jobName=[&](int id){auto n=named(menu.jobs,id);return n.empty()?"Job #"+std::to_string(id):n;};
        const auto level=[&](int id){return int(m.i8(0xc4+unsigned(id)));};const auto cap=[&](int id){return int(m.i8(0xd8+unsigned(id)));};
        const std::string jp="JP "+std::to_string(m.i32(0xc0));
        header(message(23),{{"Change Job","Change",0,true,phase==0&&v.i32(0x24)==0,phase!=0&&v.i32(0x24)==0},
            {"Raise Job Level Cap","Raise cap",0,true,phase==0&&v.i32(0x24)==1,phase!=0&&v.i32(0x24)==1}},small?member(slot,0)+"  "+jp:"");
        Rect at=body;
        const std::vector<Side> side{{"JLV",member(slot,3)+(m.u8(0x34)>=2?" / "+std::to_string(cap(m.u8(0x34))):"")},{"JP",std::to_string(m.i32(0xc0))}};
        const auto who=[&]{
            if(small)return;
            if(s.look==2&&!tall){Rect left=split(at,std::min(leftColumn(),W-4*(s.handBody+standingW+10+wide("White Mage"))-10));memberWindow(slot,cut(left,std::max(pictureH+8,3*s.step+18)),side);window(left);}
            else memberWindow(slot,cut(at,stripHeight()),side);
        };
        preview=phase==2;
        if(phase==2){
            who();
            const bool learned=v.i32(0x2c)!=0;
            window(at);
            Rect top{at[0]+pad,at[1]+3,at[2]-2*pad,s.step+(small?4:10)};
            put(jobName(job),top,0,accent);
            if(job>=2)put("JLV "+std::to_string(level(job))+" / "+std::to_string(cap(job)),top,4);
            at[1]+=top[3]+3;at[3]-=top[3]+3;
            // Side by side where there is room; else Left and Right turn the page.
            const bool below=tall&&at[3]>=7*row+12*s.step,both=below||(!small&&!tall&&at[2]>=statsWidth()+wide("MMMMMMMMMMMMMMMMMMMM")+60);
            if(both||!learned){
                std::vector<int> now,after;for(unsigned i=0;i<7;++i){now.push_back(v.i32(0x308+4*i));after.push_back(v.i32(0x33c+4*i));}
                Rect r=below?cut(at,7*row+14):both?split(at,std::max(statsWidth()+12,at[2]*34/100)):at;
                const auto keep=p.windows.size();stats(r,now,&after,7);p.windows.resize(keep);
            }
            if(both||learned){
                const auto& learn=tables.jobs.at(std::size_t(job)).learn;
                int name=0;const auto reward=[&](int i){const auto& e=learn[std::size_t(i)];
                    return e.kind==1?named(menu.abilities,e.id):e.kind==2?named(menu.spells,e.id):e.kind==3&&e.id==1?std::string("Ability cell"):
                        e.kind==3&&e.id==2?std::string("Job mastered"):std::string();};
                std::vector<int> grants;
                for(int i=0;i<20;++i)if(const auto what=reward(i);!what.empty()){grants.push_back(i);name=std::max(name,wide(what));}
                const int count=std::max(1,int(grants.size())),number=wide("99");
                const int columns=(at[3]-6)/count<s.line+2&&count>1?2:1,rows=(count+columns-1)/columns;
                const int h=std::min(row,(at[3]-6)/rows),columnW=(at[2]-2*pad)/columns;
                for(int k=0;k<int(grants.size());++k){
                    const int i=grants[std::size_t(k)];const auto what=reward(i);
                    const Rect c{at[0]+pad+(k/rows)*columnW,at[1]+4+(k%rows)*h,columnW-6,h};const auto color=i<level(job)?ink:dim;
                    put(std::to_string(i+1),{c[0],c[1],number,h},4,color);put(what,{c[0]+number+8,c[1],c[2]-number-8,h},0,color);
                }
            }
            describe(!menu.notice.empty()?menu.notice:!named(menu.jobs,job,1).empty()?named(menu.jobs,job,1):"{horizontal}: turn the page");
            return;
        }
        who();
        const int count=v.i32(0x3c0),rows=std::max(1,(count+3)/4),fit=(at[3]-8)/std::max(rows,small?1:5);
        const int cellW=(at[2]-6)/4-s.handBody+s.handTip; // names beside the pictures, below them, or neither
        const bool above=tall,beside=!above&&cellW>=standingW+4+wide("White Mage")&&(!small||fit>=pictureH);
        const bool bare=!above&&!beside&&wide("White Mage")>cellW-s.handTip-1;
        const int least=above?pictureH+2*s.step+6:beside||bare?pictureH:2*s.step+2,cellH=std::max(least,std::min(fit,tall?84:54));
        const auto physical=v.u32(0x54+4*unsigned(slot));const auto& person=game.members.at(std::size_t(ids.at(std::size_t(slot))));
        auto model=menu.models.at(physical);model.clock.sequence=0;
        list(11,at,4,count,v.i32(0x28),phase==1,[&](int i,Rect c){
            const int id=v.i32(0x370+4*unsigned(i));
            c[0]-=s.handTip;c[2]+=s.handTip+4; // the picture stands under the hand
            if((beside||above||bare)&&s.sprites&&model.data){
                auto costume=person;costume.view().put8(0x34,std::uint8_t(id));
                const auto look=battlePlayerAppearance(costume,tables,0,true,true);
                auto [art,fresh]=menu.jobGridImages.try_emplace({look.image,look.palette});
                if(fresh){
                    const auto path=menu.images.at(physical).source.parent_path()/("fldchr"+std::to_string(look.image)+"_"+std::to_string(look.palette)+"_1.png");
                    if(std::filesystem::is_regular_file(path)){art->second=decodeFieldImage(Bytes::load(path));art->second.source=path;}
                }
                if(!art->second.pixels.rgba.empty()){const auto [x,y]=anchor({c[0],c[1]+(above?1:0),standingW,above?pictureH:c[3]});drawModel(model,art->second,x,y);}
            }
            const int x=c[0]+(beside||bare?standingW+4:s.handTip+2),room=c[0]+c[2]-x+(beside?0:s.handBody-2),y=above?c[1]+c[3]-2*s.step-4:c[1]+(c[3]-2*s.step)/2;
            const bool current=m.u8(0x34)==id;
            if(bare){if(id>=2)put(std::to_string(level(id)),{x,c[1],room,c[3]},0,current?accent:ink);return;}
            put(jobName(id),{x,y,room,s.step},0,current?accent:ink);
            if(id>=2)put("LV "+std::to_string(level(id))+"/"+std::to_string(cap(id)),{x,y+s.step,room,s.step},0,detail);
        },cellH);
        if(!count)put("No jobs available for this member.",{at[0]+pad,at[1]+6,at[2]-2*pad,row},0,dim);
        const int about=phase==1&&v.i32(0x28)<count?v.i32(0x370+4*unsigned(v.i32(0x28))):-1;
        describe(!menu.notice.empty()?menu.notice:about>=0&&!named(menu.jobs,about,1).empty()?(small&&about>1?jobName(about)+": ":"")+named(menu.jobs,about,1):
            v.i32(0x24)?"Spend JP to raise how far a job can be mastered.":"Change this member's job.");
        if(phase==10)confirm("Spend 1 JP to raise "+jobName(job)+"'s cap?",{"Yes","No"},v.i32(0x34),true);
    }

    // --- Status -----------------------------------------------------------
    void pairs(Rect r,const std::vector<Side>& all,int most=0){
        const int h=std::min(most?most:row,r[3]/std::max(1,int(all.size())));int y=r[1];
        for(const auto& e:all){put(e.label,{r[0],y,r[2],h},0,detail);put(e.value,{r[0],y,r[2],h},4,e.color);y+=h;}
    }
    void statusPage(){
        const int slot=v.i32(0x38);const auto m=data(slot);const bool second=v.i32(0x3ec)!=0;
        const auto hint=keys("{horizontal}: page   {members}: member");
        header(message(second?0x98:0x97),s.pointer?std::vector<Entry>{{"Page","",0x40000U}}:std::vector<Entry>{},s.pointer?"":hint,false);
        Rect at=body;
        if(!second){
            const auto T=[&](int kind){return member(slot,kind);};
            const auto changed=[&](unsigned index){
                const auto d=std::int32_t(m.u32(0x1f0+4*index)-m.u32(0x1d4+4*index));return d>0?better:d<0?worse:ink;};
            const std::vector<Side> life{{message(0x53),T(4)+slash+T(5),health(slot)},{message(0x54),T(6)+slash+T(7)}};
            const std::vector<Side> growth{{message(0x58),T(0xf)},{message(0x59),T(0x10)},{message(0x51),T(0x20)},
                {message(0x52),T(3)+(tables.jobs.at(m.u8(0x34)).flags&1?" / "+T(0x21):"")},{message(0x67),T(8)=="----"?"----":T(8)+" / "+T(9)}};
            std::vector<Side> body5,fight;
            for(int i=0;i<5;++i)body5.push_back({message(0x5c+i),T(0x15+i),changed(unsigned(2+i))});
            fight={{message(0x61),T(0x1a)},{message(0x62),T(0x1b)},{message(0x63),T(0x1d)},{message(0x64),T(0x1c)},{message(0x65),T(0x1e)}};
            // What the job can equip, along the bottom.
            const auto mask=tables.jobs.at(m.u8(0x34)).base.flags;const auto marks=fieldMenuEquipmentIcons(mask,0,0);
            const auto foot=[&](Rect r){
                window(r);const auto label=message(0x55);const int n=std::max(1,int(marks.size()));
                const bool named=r[2]-2*pad-wide(label)-10>=14*n;const int x=r[0]+pad+(named?wide(label)+10:0);
                if(named)put(label,{r[0]+pad,r[1],r[2],r[3]},0,detail);
                const int pitch=std::min(18,(r[0]+r[2]-pad-x)/n);
                if(!s.sprites)return;
                if(p.sprites.rgba.empty())p.sprites={W,H,std::vector<std::uint8_t>(std::size_t(W)*H*4)};
                int at=x;for(const auto& mark:marks){
                    const auto& f=menu.systemAnimation.frames.at(std::size_t(mark[0]));const int texture=menu.systemAnimation.imageReferences.at(f.texture)[1];
                    if(texture<0||texture>=4)throw Unsupported("Status equipment icon requires its original system texture");
                    BattleDrawCommand cmd;cmd.source={int(f.x),int(f.y),int(f.width),int(f.height)};
                    cmd.destination={float(at),float(r[1]+(r[3]-int(f.height))/2),float(f.width),float(f.height)};
                    drawBattleRectangle(p.sprites,artworkPixels(menu.systemImages[std::size_t(texture)]),cmd);at+=pitch;
                }
            };
            const int footH=small?s.line+12:bar+4,most=tall?40:small?row+2:28;
            Rect low{at[0],at[1]+at[3]-footH,at[2],footH};at[3]-=footH;
            const auto in=[&](Rect r){return Rect{r[0]+pad,r[1]+5,r[2]-2*pad,r[3]-10};};
            const auto columns=[&](Rect r,const std::vector<std::vector<Side>>& groups){
                const int gap=small?14:28,w=(r[2]-gap*(int(groups.size())-1))/int(groups.size());
                for(std::size_t i=0;i<groups.size();++i)pairs({r[0]+int(i)*(w+gap),r[1],std::min(w,std::max(small?0:220,wide("MMMMMMMMMMMMMMMM"))),r[3]},groups[i],most);
            };
            if(tall){
                memberWindow(slot,cut(at,3*s.step+34),life);
                Rect mid=cut(at,int(growth.size())*most+10);window(mid);pairs(in(mid),growth,most);
                window(at);columns(in(at),{body5,fight});
            }else if(s.look==1){
                memberWindow(slot,cut(at,(small?2:3)*s.step+14),life);
                Rect left=split(at,W*44/100);window(left);pairs(in(left),growth,most);window(at);columns(in(at),{body5,fight});
            }else if(s.look==0){
                Rect left=split(at,W/2);const int top=small?2*s.step+10:std::max(pictureH+8,3*s.step+18);
                Rect face=cut(left,top),blood=cut(at,top);
                window(face);window(blood);
                Rect f=in(face);const bool picture=f[3]>=pictureH;if(picture){sprite(slot,{f[0],f[1],pictureW,f[3]});f[0]+=pictureW+4;f[2]-=pictureW+4;}
                const int n=picture?3:2,y=f[1]+(f[3]-n*s.step)/2;
                put(T(0),{f[0],y,f[2],s.step});put(ailment(slot),{f[0],y,f[2],s.step},4,ailing);
                if(n==3){put(T(1),{f[0],y+s.step,f[2],s.step},0,detail);put(message(0x50)+" "+T(2),{f[0],y+2*s.step,f[2],s.step},0,detail);}
                else{put(T(1),{f[0],y+s.step,f[2],s.step},0,detail);put(message(0x50)+" "+T(2),{f[0],y+s.step,f[2],s.step},4,detail);}
                Rect b=in(blood);pairs({b[0],b[1]+std::max(0,(b[3]-2*std::min(row,b[3]/2))/2),std::min(b[2],std::max(220,wide("MMMMMMMMMMMMMMMM"))),b[3]},life);
                window(left);Rect g=in(left);g[2]=std::min(g[2],std::max(240,wide("MMMMMMMMMMMMMMMM")));pairs(g,growth,most);
                window(at);columns(in(at),{body5,fight});
            }else{
                window(at);Rect r=in(at);Rect left{r[0],r[1],r[2]*40/100,r[3]};
                card(slot,cut(left,(small?2:3)*s.step+8),life);
                const auto& all=growth;left[1]+=4;left[3]-=4;left[2]=std::min(left[2],std::max(240,wide("MMMMMMMMMMMMMMMM")));pairs(left,all,most);
                columns({r[0]+r[2]*40/100+(small?14:36),r[1]+(small?0:8),r[2]*60/100-(small?14:36),r[3]},{body5,fight});
            }
            foot(low);
            return;
        }
        const auto worn=[&](Rect r){
            window(r);int partW=0;for(int i=0;i<5;++i)partW=std::max(partW,wide(message(0x4a+i))+12);
            const int h=std::min(row,(r[3]-10)/5);
            int widest=0;for(unsigned i=0;i<5;++i)if(const int id=m.u16(0x4e +2*i))widest=std::max(widest,wide(named(menu.items,id)));
            fitIcons(r[2]-2*pad-partW,widest,0);
            for(int i=0;i<5;++i){
                const int item=m.u16(0x4e +2*unsigned(i)),y=r[1]+5+i*h;put(message(0x4a+i),{r[0]+pad,y,partW,h},0,detail);
                labelled({r[0]+pad+partW,y,r[2]-2*pad-partW,h},item>0?battleItemListIcon(game.items.at(item).view().u8(0x10),true):-1,item?named(menu.items,item):message(12),"",item?ink:dim);
            }
        };
        const auto known=[&](Rect r){
            window(r);heading(message(0x5a),r);const int n=std::clamp<int>(m.i16(0x412),0,10),h=std::min(row,(r[3]-s.step-12)/std::max(1,small?n:std::max(n,5)));
            for(int i=0;i<n;++i)put(named(menu.commands,m.u16(0x414+2*unsigned(i))),{r[0]+pad+8,r[1]+s.step+8+i*h,r[2]-2*pad-8,h});
        };
        const int innate=m.i16(0x2f4),capacity=m.i16(0x302);
        if(innate<0||innate>6||capacity<0||capacity>6)throw Unsupported("Status ability slots outside original owner");
        const auto set=[&](Rect r,bool stacked){
            window(r);const int blocks=(innate>0)+(capacity>0);if(!blocks)return;
            const int rows=stacked?innate+capacity:std::max(innate,capacity),head=s.step+4;
            const int h=std::min(row,(r[3]-10-(stacked?blocks:1)*head)/std::max(1,rows));int y=r[1]+5,x=r[0]+pad;
            const int w=stacked||blocks<2?r[2]-2*pad:(r[2]-3*pad)/2;
            for(int part=0;part<2;++part){
                const int count=part?capacity:innate;if(!count)continue;
                put(part?message(24):"Innate",{x,y,w,s.step+2},0,accent);
                for(int i=0;i<count;){
                    const int id=m.i16((part?0x304:0x2f6)+2*unsigned(i)),span=part&&id>0?tables.initial.passives.at(std::size_t(id)).body[0]:1;
                    if(span<1||i+span>count)throw Unsupported("Status ability span outside original slot owner");
                    put(id>0?named(menu.abilities,id):message(12),{x+8,y+head+i*h,w-8,h},0,id>0?ink:dim);i+=span;
                }
                if(stacked)y+=head+count*h;else x+=w+pad;
            }
        };
        const int five=5*row+10;
        if(tall){
            memberWindow(slot,cut(at,3*s.step+34));worn(cut(at,five));known(cut(at,std::max(5,int(m.i16(0x412)))*row+s.step+14));set(at,false);
        }else if(small){Rect left=split(at,W/2);worn(cut(left,five));known(left);set(at,true);
        }else if(s.look==0){memberWindow(slot,cut(at,stripHeight()));Rect left=split(at,W*34/100);known(left);worn(cut(at,five));set(at,false);
        }else if(s.look==1){Rect top=cut(at,five);worn(split(top,W*56/100));memberWindow(slot,top);known(split(at,W*34/100));set(at,false);
        }else{Rect left=split(at,leftColumn());memberWindow(slot,cut(left,std::max(pictureH+8,3*s.step+18)));known(left);worn(cut(at,five));set(at,false);}
    }

    // --- Row, Config, Quick Save ------------------------------------------
    void formationPage(){
        header(message(29));Rect at=body;
        const int count=menu.reserveNavigation?rosterCount():activeRows,visible=std::min(count,std::max(5,std::min(8,(at[3]-8)/36)));
        const int cursor=v.i32(0x24),rowH=std::min(tall?84:small?pictureH:54,(at[3]-8)/std::min(5,visible));
        const int tag=std::max(wide("Reserve"),wide("Front"))+10;
        list(71,at,1,count,cursor,true,[&](int slot,Rect c){
            const bool picked=v.i32(0x40)==1&&v.i32(0x28)==slot;
            if(ids[std::size_t(slot)]==-1){put("Empty",{c[0]+40,c[1],c[2],c[3]},0,dim);return;}
            const bool back=data(slot).i32(0x134)!=0;
            card(slot,{c[0],c[1],c[2]-tag,c[3]},{},back?14:0);
            put(slot>=activeRows?"Reserve":back?"Back":"Front",c,4,slot>=activeRows?dim:picked?accent:back?detail:ink);
            if(picked)p.marked.push_back({c[0]-s.handTip-2,c[1],c[2]+s.handTip+4,c[3]});
        },rowH);
        describe(!menu.notice.empty()?menu.notice:v.i32(0x40)==1?"Choose who to change places with, or the same member again to change rows.":
            "{confirm}: pick a member   {horizontal}: front or back row");
    }
    void configPage(){
        header(message(30),{{"Game","",0,true,false,true},{"FFSeraph","",fieldMenuTabKey},{"Boosts","",fieldMenuBoostTabKey}},s.pointer||small?"":keys("{members}: switch"));
        p.tabs=true;
        Rect at=body;
        static constexpr int labels[]{0x1a7,0x1a8,0x1ab,0x1ac,0x1ad,0x1ae,0x1b0};
        const std::array<std::string,7> values{std::to_string(game.configBgmVolume)+"%",std::to_string(game.configSeVolume)+"%",
            message(169+game.configActive),message(173+game.configCommandMemory),std::to_string(game.configBattleSpeed+1),std::to_string(game.configMessageSpeed+1),
            (game.configSoundtrack<0?menu.configSoundtrackDisplay:game.configSoundtrack)?"Chiptune":"Original"};
        static constexpr const char* about[]{"Volume of the music.","Volume of the sound effects.","Wait stops time while you choose magic, items or a target.",
            "Whether the battle cursor returns to the first command or remembers the last one.","1 is the fastest.","How fast dialogue is typed, and how long battle notices stay. 1 shows whole pages at once.","Which version of the soundtrack plays."};
        int widest=0;for(int id:labels)widest=std::max(widest,wide(message(fieldMenuLayout(menu.layout,unsigned(id)).value)));
        list(81,at,1,7,menu.configRow,true,[&](int i,Rect c){
            c[2]=std::min(c[2],std::max(widest+160,small?0:380));
            put(i==5?"Message speed":message(fieldMenuLayout(menu.layout,unsigned(labels[i])).value),c);
            const int w=std::max(wide("Remember"),wide("Chiptune"))+2*wide("<")+20;const Rect r{c[0]+c[2]-w,c[1],w,c[3]};
            if(i==menu.configRow){put("<",r,0,accent);put(">",r,4,accent);}
            put(values[std::size_t(i)],r,2);
        },std::min(tall?52:small?row+6:34,(at[3]-8)/7));
        describe(menu.notice.empty()?about[std::clamp(menu.configRow,0,6)]:menu.notice);
    }
    void quickSavePage(){
        header(message(31),{},{},false);window(body);
        confirm("Create a Quick Save and return to the title? Your numbered save slots will be kept.",{"Yes","No"},menu.confirmSelection,false);
    }
    bool draw(){
        switch(v.i32(0x10)){
        case 0:mainPage();return true;
        case 1:if(!menu.jobEnabled)return false;jobPage();return true;
        case 2:if(!menu.abilityEnabled)return false;abilityPage();return true;
        case 3:if(!bag)return false;itemsPage();return true;
        case 4:magicPage();return true;
        case 5:if(!bag)return false;equipmentPage();return true;
        case 6:statusPage();return true;
        case 7:if(!menu.formationEnabled)return false;formationPage();return true;
        case 8:if(!menu.systemEnabled)return false;configPage();return true;
        case 9:if(!menu.systemEnabled)return false;quickSavePage();return true;
        default:return false;
        }
    }
};
}
FieldMenuPresentation settingsPage(const SettingsPage& page,const PartyPageStyle& style){
    PageFrame f(style);
    std::vector<PageFrame::Entry> tabs;
    for(std::size_t i=0;i<page.tabs.size();++i)tabs.push_back({page.tabs[i],"",int(i)==page.tab?0U:settingsTabKey+std::uint32_t(i),true,false,int(i)==page.tab});
    const bool small=f.small;
    std::string note;
    if(!page.note.empty()&&!style.pointer)note=page.note;
    f.header(page.title,tabs,note);
    const int count=int(page.rows.size());
    int label=0,value=f.wide("Remember");
    for(const auto& row:page.rows){label=std::max(label,f.wide(row.label));if(row.adjust)value=std::max(value,f.wide(row.value));}
    const int valueW=value+2*f.wide("<")+16,rowH=f.tall?40:small?f.row+3:f.row+3;
    // Values stand near their labels on a wide page.
    const auto question=!page.question.empty()||page.slider.shown;
    f.list(90+page.id,f.body,1,count,page.cursor,!question,[&](int i,Rect c){
        const auto& row=page.rows[std::size_t(i)];
        f.p.members.push_back({i,{c[0]-style.handTip-2,c[1],c[2]+style.handTip+8,c[3]}});
        c[2]=std::min(c[2],std::max(label+valueW+40,small?0:420));
        const auto tone=row.enabled?ink:f.dim;
        // One column of values, or on a narrow page each value at the edge.
        const int valueRoom=label+valueW<=c[2]?valueW:f.wide(row.value)+2*f.wide("<")+8;
        const int room=c[2]-(row.value.empty()?0:std::min(valueRoom,c[2]));
        f.put(row.label,{c[0],c[1],room,c[3]},0,tone);
        if(row.value.empty())return;
        const Rect at{c[0]+room,c[1],c[2]-room,c[3]};
        if(row.adjust&&i==page.cursor){f.put("<",at,0,accent);f.put(">",at,4,accent);
            f.p.commands.push_back({{at[0]-6,at[1],at[2]/2,at[3]},settingsLessKey});}
        f.put(row.value,at,2,row.changed?accent:tone);
    },rowH);
    f.describe(page.notice.empty()?page.hint:page.notice,page.notice.empty()?ink:accent);
    if(!page.question.empty())f.confirm(page.question,{"Yes","No"},page.answer,true);
    if(page.slider.shown){
        const auto& s=page.slider;
        const int w=std::min(f.W-16,std::max(300,f.W*56/100)),grooveH=std::max(10,f.row/2);
        const auto help=f.wrap(f.keys(style.pointer?"Drag or tap the bar, then tap the value to accept.":"{horizontal}: 1x, {vertical}: 10x, {confirm}: accept"),w-2*f.pad-8);
        const int h=f.row+grooveH+int(1+help.size())*f.step()+4*f.pad+8;
        const Rect r{(f.W-w)/2,(f.H-h)/2,w,h};f.window(r);
        f.p.overlays.push_back(int(f.p.windows.size())-1);f.p.overlayText=int(f.p.text.size());
        const Rect in{r[0]+f.pad+4,r[1]+f.pad,w-2*f.pad-8,h-2*f.pad};
        f.put(s.title,{in[0],in[1],in[2],f.row},0);f.put(std::to_string(s.value)+"x",{in[0],in[1],in[2],f.row},4,accent);
        // The groove and the part of it that is filled; a tap lands on both.
        const Rect groove{in[0],in[1]+f.row+f.pad,in[2],grooveH};
        f.p.slider=groove;
        const int span=std::max(1,s.most-s.least),fill=std::clamp((groove[2]-4)*(s.value-s.least)/span,2,groove[2]-4);
        f.p.fills.push_back({groove,0x0b1434ff});f.p.fills.push_back({{groove[0]+2,groove[1]+2,fill,groove[3]-4},0xffd970ff});
        f.put(std::to_string(s.least)+"x",{groove[0],groove[1]+groove[3]+2,groove[2],f.step()},0,detail);
        f.put(std::to_string(s.most)+"x",{groove[0],groove[1]+groove[3]+2,groove[2],f.step()},4,detail);
        int y=groove[1]+groove[3]+f.step()+f.pad;
        for(const auto& t:help){f.put(t,{in[0],y,in[2],f.step()},0,detail);y+=f.step();}
        f.p.sliderValue={in[0],in[1],in[2],f.row+f.pad};
    }
    return std::move(f.p);
}
FieldMenuPresentation partyPages(const FieldMenu& menu,const std::array<int,8>& ids,const BattlePersistentState& game,
    const BattleMemberTables& tables,int money,const std::function<std::string(int)>& message,const FieldItemInventory* bag,
    const PartyPageStyle& style){
    Pages pages(menu,ids,game,tables,money,message,bag,style);
    pages.draw();
    return std::move(pages.p);
}
int partyPageScale(int w,int h,int percent){
    // A portrait phone holds about 360 UI pixels across, so that text and
    // rows have a phone's size.
    const double fit=(h>w?w/360.0:std::min(w/640.0,h/360.0))*percent/100.0;
    return std::clamp(int(std::lround(fit)),1,std::max(1,std::min(w/320,h/240)));
}
}
