#include "page_frame.h"
#include "menu_pages.h"
#include "scene_pages.h"

namespace seraph {
using namespace page_frame;
namespace {
constexpr int faceW=34,faceH=48,faceInset=11; // the member inside the 56x48 picture
// Text at twice the size, for names and letters.
void large(PageFrame& f,const std::string& t,Rect r,int align,std::uint32_t color){
    if(!t.empty()&&r[2]>0&&r[3]>0)f.p.text.push_back({t,r[0],r[1],r[2],r[3],align|16,color,24});
}
}
FieldMenuPresentation namePage(const NamePage& page,const PartyPageStyle& style){
    auto plain=style;plain.pointer=false;        // a name has to be given: no Back in the bar
    PageFrame f(plain);
    f.header("Name",{},page.hint);
    f.describe(page.caption);
    Rect at=f.body;
    const int rows=std::max(1,(int(page.letters.size())+page.columns-1)/page.columns),pad=f.pad;
    // The commands in one row, or the pages over the rest of them.
    const auto rowWidth=[&](std::size_t from,std::size_t to){int n=0;for(auto i=from;i<to;++i)n+=f.hand+f.wide(page.commands[i])+4;return n;};
    const std::size_t all=page.commands.size(),pages=std::min<std::size_t>(3,all);
    const bool beside=f.plan==2&&!f.small&&!f.tall&&f.W>=560;
    // The name, with the picture of whoever gets it.
    const auto who=[&](Rect r){
        f.window(r);
        const bool big=!f.small;
        const int slot=big?std::max(26,2*f.wide("M")+6):f.wide("M")+7,name=page.length*slot,total=faceW+12+name;
        const bool above=r[3]>=faceH+90;        // a column: the picture over the name
        int x=r[0]+(r[2]-(above?name:total))/2,y=r[1]+(r[3]-faceH)/2;
        if(above){
            if(page.member>=0)f.p.faces.push_back({shopFace,page.member,{r[0]+(r[2]-faceW)/2-faceInset,r[1]+r[3]/2-faceH-8}});
            y=r[1]+r[3]/2-4;
        }else{if(page.member>=0)f.p.faces.push_back({shopFace,page.member,{x-faceInset,y}});x+=faceW+12;}
        const int h=big?28:f.s.line+4,top=y+(faceH-h)/2;
        for(int i=0;i<page.length;++i){
            const Rect letter{x+i*slot,top,slot-4,h};
            if(i<int(page.name.size())){
                const std::string t(1,page.name[std::size_t(i)]);
                if(big)large(f,t,letter,2,ink);else f.put(t,letter,2);
            }
            f.p.fills.push_back({{letter[0],top+h+1,letter[2],2},i==int(page.name.size())?accent:f.dim});
        }
        f.p.view={x-6,top-6,name+8,h+14};
    };
    const auto cell=[&](int index,Rect whole,int labelX,int labelW){
        // The hand points at the label; a finger or the mouse takes the cell.
        if(index==page.cursor)f.p.selections.push_back(style.pointer?whole:Rect{labelX-f.s.handTip-2,whole[1],labelW+f.s.handTip+4,whole[3]});
        f.p.members.push_back({index,whole});
    };
    const auto letters=[&](Rect r,int most){
        f.window(r);f.p.lists.push_back(r);
        const int h=std::min(most,(r[3]-8)/rows),top=r[1]+(r[3]-rows*h)/2;
        const bool big=!f.small&&h>=28&&(style.pointer||(r[2]-24)/page.columns>=f.hand+2*f.wide("M")-2);
        const int letter=f.wide("M")*(big?2:1),least=f.hand+3-(r[2]/page.columns-letter)/2; // room for the hand before the first column
        const int gx=r[0]+std::max(3,least),cw=(r[0]+r[2]-3-gx)/page.columns;
        for(int i=0;i<int(page.letters.size());++i){
            const auto& t=page.letters[std::size_t(i)];const bool two=big&&t.size()==1;
            const int w=f.wide(t)*(two?2:1),x=gx+(i%page.columns)*cw,y=top+(i/page.columns)*h,lx=x+(cw-w)/2;
            cell(i,{x,y,cw,h},lx,w);
            const auto tone=i==page.cursor?accent:ink;
            if(two)large(f,t,{lx,y,w+2,h},0,tone);else f.put(t,{lx,y,w+2,h},0,tone);
        }
    };
    const auto commands=[&](Rect r,int count){
        f.window(r);f.p.lists.push_back(r);
        const int h=std::min(f.tall?44:34,(r[3]-6)/count);int y=r[1]+(r[3]-count*h)/2;
        for(int line=0;line<count;++line){
            const std::size_t from=line?pages:0,to=line||count==1?all:pages;
            const int gap=std::max(0,(r[2]-8-rowWidth(from,to))/int(to-from));int x=r[0]+4;
            for(auto i=from;i<to;++i){
                const int w=f.hand+f.wide(page.commands[i])+4+gap,index=int(page.letters.size()+i),lx=x+f.hand+gap/2;
                cell(index,{x,y,w,h},lx,f.wide(page.commands[i]));
                f.put(page.commands[i],{lx,y,f.wide(page.commands[i])+2,h},0,index==page.cursor||int(i)==page.current?accent:ink);
                x+=w;
            }
            y+=h;
        }
        f.p.pageRows=count;
    };
    if(beside){who(f.split(at,std::max(f.W*34/100,page.length*(2*f.wide("M")+6)+2*pad+12)));}
    const int count=!f.tall&&rowWidth(0,all)<=at[2]-8?1:2;
    const int commandH=count*(f.tall?44:f.small?f.s.line+5:34)+8;
    if(!beside)who(f.cut(at,f.tall?faceH+76:faceH+(f.small?6:16)));
    const Rect grid=f.cut(at,f.tall?std::min(at[3]-commandH,rows*84+16):at[3]-commandH);
    letters(grid,f.tall?84:50);
    commands(f.tall?f.cut(at,commandH):at,count);
    if(f.tall&&at[3]>8)f.window(at);
    return std::move(f.p);
}
FieldMenuPresentation mapPage(const MapPage& page,const PartyPageStyle& style){
    PageFrame f(style);
    f.header("World Map",{{"Town","",page.tab?0x10000U:0U,true,false,!page.tab},{"Dungeon","",page.tab?0U:0x40000U,true,false,page.tab==1}},page.hint,false);
    Rect at=f.body;
    int widest=f.wide("No dungeons yet.");for(const auto& t:page.places)widest=std::max(widest,f.wide(t));
    const int need=std::min(widest+f.hand+f.pad+20,at[2]*48/100); // the list's share of a small screen
    const int side=f.tall?std::min(at[2]-8,at[3]*60/100):std::min(at[3]-8,at[2]-need-8);
    Rect frame,rows;
    if(f.tall){frame=f.cut(at,side+8);rows=at;}
    else if(f.plan==2){rows=f.split(at,at[2]-side-8);frame=at;}
    else{frame=f.split(at,side+8);rows=at;}
    f.window(frame);
    f.p.view={frame[0]+(frame[2]-side)/2,frame[1]+(frame[3]-side)/2,side,side};
    const int n=int(page.places.size());
    f.list(600,rows,1,n,page.cursor,page.cursor>=0,[&](int i,Rect c){
        f.p.members.push_back({i,{c[0]-f.s.handTip-2,c[1],c[2]+f.s.handTip+8,c[3]}});
        f.put(page.places[std::size_t(i)],c,0,i==page.cursor?accent:ink);
    });
    if(!n)f.put(page.tab?"No dungeons yet.":"No towns yet.",{rows[0]+f.pad+4,rows[1]+6,rows[2]-2*f.pad-4,f.row},0,f.dim);
    return std::move(f.p);
}
FieldMenuPresentation helpPage(const HelpPage& page,const PartyPageStyle& style){
    PageFrame f(style);
    if(!page.reading){
        f.header("Help",{},page.hint);f.describe("Choose a topic.");
        f.list(610,f.body,1,int(page.topics.size()),page.cursor,true,[&](int i,Rect c){
            f.p.members.push_back({i,{c[0]-f.s.handTip-2,c[1],c[2]+f.s.handTip+8,c[3]}});
            f.put(page.topics[std::size_t(i)],c,0,i==page.cursor?accent:ink);
        });
        return std::move(f.p);
    }
    f.header(page.title,{},page.hint,false);
    const Rect r=f.body;f.window(r);
    // A measure that is easy to read on a wide page.
    const int room=std::min(r[2]-2*f.pad-12,f.wide(std::string(96,'M'))),x=r[0]+std::max(f.pad+2,(r[2]-room)/2),pitch=f.s.step+(f.small?0:3);
    // Lines the text breaks inside a sentence are joined again, then wrapped.
    std::vector<std::string> lines;std::string part;
    const auto flush=[&]{if(!part.empty())for(auto& t:f.wrap(part,room))lines.push_back(std::move(t));part.clear();};
    int widest=1;for(const auto& t:page.lines)widest=std::max(widest,int(t.size()));
    for(const auto& t:page.lines){
        if(t.empty()){flush();lines.emplace_back();continue;}
        part+=(part.empty()?"":" ")+t;
        if(int(t.size())<widest*7/10)flush();
    }
    flush();
    while(!lines.empty()&&lines.back().empty())lines.pop_back();
    const int visible=std::max(1,(r[3]-14)/pitch),n=int(lines.size()),top=std::clamp(page.top,0,std::max(0,n-visible));
    for(int i=0;i<visible&&top+i<n;++i)f.put(lines[std::size_t(top+i)],{x,r[1]+7+i*pitch,room+2,pitch});
    f.p.listViews.push_back({611,r,pitch,n,visible,1,top,double(top*pitch),false});
    if(top>0)f.p.scrollArrows.push_back({{r[0]+r[2]-18,r[1]+3,14,12},false});
    if(top+visible<n)f.p.scrollArrows.push_back({{r[0]+r[2]-18,r[1]+r[3]-15,14,12},true});
    f.p.pageRows=visible;
    return std::move(f.p);
}
FieldMenuPresentation victoryPage(const VictoryPage& page,const PartyPageStyle& style){
    PageFrame f(style);
    const int rows=int(page.rows.size())+1;
    int name=f.wide(page.titles[0]),exp=f.wide(page.titles[1]),ap=f.wide(page.titles[2]),total=0;
    for(const auto& r:page.rows){name=std::max(name,f.wide(r.name));exp=std::max(exp,f.wide(r.exp));ap=std::max(ap,f.wide(r.ap));}
    for(const auto& t:page.totals)total=std::max(total,f.wide(t[0])+24+f.wide(t[1]));
    const int gap=f.small?12:20;
    const bool band=f.W<=430&&f.H>=200;          // under the picture of a portrait phone
    const int w=std::min(f.W,std::max({name+exp+ap+2*gap+2*f.pad+4,total+2*f.pad,band?f.W:f.small?0:f.W*42/100}));
    // Advance has the totals in one line across the screen, and so does any
    // look where the windows would not fit one under the other.
    const bool line=(f.s.look==1&&f.W>430)||(rows+int(page.totals.size()))*f.s.line+24>f.H;
    const int totals=line?1:int(page.totals.size()),apart=f.s.look==2||line?0:f.small?3:8;
    const bool joined=f.s.look==2&&!line;       // Remaster: one window
    const int h=std::clamp((f.H-24-apart)/(rows+totals),f.s.line,f.s.step+(f.small?1:5));
    const int upper=totals*h+10,lower=rows*h+10,x=page.right?f.W-w:0;
    int y=band?0:std::clamp((f.H-upper-lower-apart)/(line?6:3),0,28);
    const auto pair=[&](const std::array<std::string,2>& t,Rect r){f.put(t[0],r,0,detail);f.put(t[1],r,4);};
    if(line){
        f.window({0,y,f.W,upper});
        const int n=std::max(1,int(page.totals.size())),each=(f.W-2*f.pad)/n;
        for(int i=0;i<n&&i<int(page.totals.size());++i)pair(page.totals[std::size_t(i)],{f.pad+i*each,y+5,each-(i+1<n?3*f.pad:0),h});
        y+=upper;
    }else{
        f.window({x,y,w,joined?upper+lower:upper});
        for(int i=0;i<totals;++i)pair(page.totals[std::size_t(i)],{x+f.pad,y+5+i*h,w-2*f.pad,h});
        y+=upper+apart;
        if(joined)f.p.fills.push_back({{x+f.pad,y,w-2*f.pad,1},f.dim});
    }
    if(!joined)f.window({x,y,w,lower});
    const int apX=x+w-f.pad-ap,expX=apX-gap-exp;
    const auto row=[&](int i,const std::string& a,const std::string& b,const std::string& c,std::uint32_t ca,std::uint32_t cb,std::uint32_t cc){
        const int at=y+5+i*h;
        f.put(a,{x+f.pad,at,expX-x-f.pad-4,h},0,ca);f.put(b,{expX,at,exp,h},4,cb);f.put(c,{apX,at,ap,h},4,cc);
    };
    row(0,page.titles[0],page.titles[1],page.titles[2],detail,detail,detail);
    for(int i=0;i+1<rows;++i){const auto& r=page.rows[std::size_t(i)];row(i+1,r.name,r.exp,r.ap,r.color,r.expColor,r.apColor);}
    return std::move(f.p);
}
FieldMenuPresentation spoilsPage(const std::string& title,const std::vector<SpoilsItem>& items,const PartyPageStyle& style){
    PageFrame f(style);
    const int bar=f.s.line+(f.small?8:14),n=int(items.size());
    f.window({0,0,f.W,bar});f.put(title,{f.pad,0,f.W-2*f.pad,bar},2,f.s.look==2?accent:ink);
    if(!n)return std::move(f.p);
    int name=0,count=0;for(const auto& i:items){name=std::max(name,f.wide(i.name));count=std::max(count,f.wide(std::to_string(i.count)));}
    int cell=20+name+14+count,between=f.small?16:32;
    int columns=n>1&&2*cell+between+2*f.pad+8<=f.W?2:1;
    if(columns==1&&n*f.s.line+bar+12>f.H){ // too many for one column: two, and the longest names scroll
        columns=2;between=8;cell=std::min(cell,(f.W-2*f.pad-8-between)/2);name=cell-20-8-count;
    }
    const int rows=(n+columns-1)/columns;
    const int h=std::clamp((f.H-bar-16)/rows,f.s.line,std::max(18,f.s.step+(f.small?2:8)));
    const int w=std::min(f.W,columns*cell+(columns-1)*between+2*f.pad+8),height=rows*h+12;
    const Rect r{(f.W-w)/2,f.s.look==1?bar:bar+std::clamp((f.H-bar-height)/3,0,24),w,height};
    f.window(r);
    for(int i=0;i<n;++i){
        const auto& item=items[std::size_t(i)];
        const Rect at{r[0]+f.pad+4+(i%columns)*(cell+between),r[1]+6+(i/columns)*h,cell,h};
        if(item.icon>=0)f.icon(item.icon,at[0],at[1]+(h-16)/2);
        f.put(item.name,{at[0]+20,at[1],name+2,h});f.put(std::to_string(item.count),at,4,detail);
    }
    return std::move(f.p);
}
}
