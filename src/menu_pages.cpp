#include "page_frame.h"
#include "menu_pages.h"

namespace seraph {
using namespace page_frame;
namespace {
constexpr int faceW=34,faceH=48,faceInset=11; // the member inside the 56x48 picture

struct Files:PageFrame {
    using PageFrame::PageFrame;
    void faces(const FileEntry& entry,int file,int x,int y,int pitch){
        int at=0;
        for(int i=0;i<5;++i)if(entry.party[std::size_t(i)].present)p.faces.push_back({file,i,{x+pitch*at++-faceInset,y}});
    }
    static int count(const FileEntry& e){int n=0;for(const auto& m:e.party)n+=m.present;return n;}
    static const FileMember* leader(const FileEntry& e){for(const auto& m:e.party)if(m.present)return &m;return nullptr;}
    std::string who(const FileMember& m)const{return m.name+"  LV "+m.level+"  "+m.job;}
    std::string life(const FileMember& m)const{return "HP "+m.hp+"/"+m.maxHp+"  MP "+m.mp+"/"+m.maxMp;}
    // --- FFD and Advance: a window for each save --------------------------
    // Cards whose first line needs the whole width: small screens with a wide font too.
    bool narrow()const{return W<360||(W<560&&wide("HP 9999/9999 99,999,999 gil")>W-5*faceW-hand-2*pad-16);}
    int cardHeight()const{
        const int line=s.step+1;
        if(tall)return 4*line+faceH+2*pad+6;
        if(narrow())return line+faceH+10;           // the pictures under the first line
        return std::max(faceH+8,3*line+(small?8:12));
    }
    void card(const FileEntry& e,int file,Rect r,bool chosen,bool listed){
        window(r);
        const int line=s.step+1;
        const int left=r[0]+(listed?hand:pad)+2,right=r[0]+r[2]-pad-(listed&&!tall?8:0);
        if(chosen)p.selections.push_back({r[0]+4+s.handBody-2,r[1]+3,r[2]-10-s.handBody,r[3]-7});
        const auto tone=chosen?accent:ink;
        if(!e.save){
            put(e.label,{left,r[1],right-left,r[3]},0,tone);
            const int from=left+wide(e.label)+16;
            put(e.notice,{from,r[1],right-from,r[3]},0,dim);
            return;
        }
        const auto* first=leader(e);
        if(tall){
            int y=r[1]+pad;
            put(e.label,{left,y,right-left,line},0,tone);put(e.time,{left,y,right-left,line},4,detail);y+=line;
            put(e.location,{left,y,right-left,line},0);if(e.assisted)put("Assisted",{left,y,right-left,line},4,detail);y+=line+3;
            if(first)put(who(*first),{left,y,right-left,line},0,detail);
            y+=line;if(first)put(life(*first),{left,y,right-left,line},0,detail);put(e.gil,{left,y,right-left,line},4,detail);y+=line+3;
            faces(e,file,left,y,std::min(faceW+8,(right-left)/5));
            return;
        }
        if(narrow()){
            const int y=r[1]+std::max(3,(r[3]-line-faceH)/2),name=wide(e.label)+10,clock=wide(e.time)+6;
            put(e.label,{left,y,name,line},0,tone);put(e.location,{left+name,y,right-left-name-clock,line},0);put(e.time,{left,y,right-left,line},4,detail);
            const int n=count(e),pitch=std::min(faceW,(right-left)*55/100/std::max(1,n));
            faces(e,file,left,y+line,pitch);
            const int x=left+pitch*n+8;
            if(first){put(first->name,{x,y+line+2,right-x,line},0);put("LV "+first->level,{x,y+line+2,right-x,line},4,detail);
                put(first->job,{x,y+2*line+2,right-x,line},0,detail);}
            put(e.assisted?"Assisted":e.gil,{x,y+3*line+2,right-x,line},4,detail);
            return;
        }
        const int pitch=faceW+(W>=560?6:0),band=5*pitch+4,top=r[1]+(r[3]-3*line)/2,faceY=r[1]+(r[3]-faceH)/2;
        if(s.look==1&&W>=560){
            // Advance: file, time and gil; the party; then where and who.
            const int col=std::max({wide("File 30"),wide("99,999,999 gil"),wide("Assisted")})+6;
            put(e.label,{left,top,col,line},0,tone);put(e.time,{left,top+line,col,line},0,detail);put(e.gil,{left,top+2*line,col,line},0,detail);
            const int x=left+col+8;faces(e,file,x,faceY,pitch);
            const int text=x+band+8,room=right-text;
            put(e.location,{text,top,room-(e.assisted?wide("Assisted")+10:0),line},0);if(e.assisted)put("Assisted",{text,top,room,line},4,detail);
            if(first){put(who(*first),{text,top+line,room,line},0,detail);put(life(*first),{text,top+2*line,room,line},0,detail);}
            return;
        }
        const int room=right-left-band-8;
        const int name=std::max(wide("File 30"),wide(e.label))+(W>=560?12:6),clock=W>=560?wide(e.time)+8:0;
        put(e.label,{left,top,room,line},0,tone);
        put(e.location,{left+name,top,room-name-clock,line},0);if(clock)put(e.time,{left,top,room,line},4,detail);
        // Narrow cards have the time beside the leader, and say Assisted in place of the gil.
        const std::string tail=!clock?e.time:e.assisted?"Assisted":"",last=!clock&&e.assisted?"Assisted":e.gil;
        if(first){
            put(who(*first),{left,top+line,room-(tail.empty()?0:wide(tail)+8),line},0,detail);
            const int gil=wide(last)+10;const auto full=life(*first);
            const bool fits=wide(full)+gil<=room;
            put(fits?full:"HP "+first->hp+"/"+first->maxHp,{left,top+2*line,room-gil,line},0,detail);
        }
        put(tail,{left,top+line,room,line},4,detail);put(last,{left,top+2*line,room,line},4,detail);
        faces(e,file,right-band+4,faceY,pitch);
    }
    // --- Remaster: the list beside the chosen save ------------------------
    void details(const FileEntry& e,int file,Rect r){
        window(r);
        const int line=s.step+(small?1:3);
        if(!e.save){
            const auto words=wrap(e.notice,r[2]-2*pad);int at=r[1]+(r[3]-int(words.size())*line)/2;
            for(const auto& t:words){put(t,{r[0]+pad,at,r[2]-2*pad,line},2,dim);at+=line;}
            return;
        }
        int x=r[0]+pad,y=r[1]+(small?5:pad);const int w=r[2]-2*pad;
        put(e.location,{x,y,w,line},0,accent);
        if(small&&W<360){y+=line;put(e.time,{x,y,w,line},0,detail);put(e.gil,{x,y,w,line},4,detail);y+=line;}
        else{put(e.time,{x,y,w,line},4,detail);y+=line;put(e.assisted?"Assisted":"",{x,y,w,line},0,detail);put(e.gil,{x,y,w,line},4,detail);y+=line+2;}
        const int left=r[1]+r[3]-y-(small?4:pad),n=std::max(1,count(e));
        if(left/std::max(n,5)>=faceH-1){
            // A row for each member, with the picture.
            const int rowH=std::min(faceH+14,left/5);
            int at=0;
            for(int i=0;i<5;++i){
                const auto& m=e.party[std::size_t(i)];if(!m.present)continue;
                const int top=y+rowH*at++;
                p.faces.push_back({file,i,{x-faceInset+2,top+(rowH-faceH)/2}});
                const Rect text{x+faceW+10,top+(rowH-2*line)/2,w-faceW-10,line};
                put(m.name,text,0);put("LV "+m.level,text,4,detail);
                const Rect under{text[0],text[1]+line,text[2],line};
                const std::string hp="HP "+m.hp+"/"+m.maxHp;
                put(m.job,{under[0],under[1],under[2]-wide(hp)-8,line},0,detail);put(hp,under,4,detail);
            }
            return;
        }
        const int pitch=std::min(faceW+6,w/5);
        faces(e,file,x+2,y,pitch);y+=faceH+3;
        for(const auto& m:e.party){
            if(!m.present)continue;
            if(y+line>r[1]+r[3]-2)break;
            const std::string end="LV "+m.level;
            const std::string hp="HP "+m.hp+"/"+m.maxHp;
            const int lv=wide("LV 99")+8,hpW=wide("HP 9999/9999")+8;
            const bool room=wide("MMMMMM")+lv+hpW<=w;
            put(m.name,{x,y,w-lv-(room?hpW:0),line},0);
            if(room){put(end,{x+w-hpW-lv,y,lv,line},0,detail);put(hp,{x,y,w,line},4,detail);}
            else put(end,{x,y,w,line},4,detail);
            y+=line;
        }
    }
    FieldMenuPresentation draw(const FilePage& page){
        header(page.title,{},s.pointer?"":page.note);
        const int n=int(page.files.size());
        const bool asking=!page.question.empty();
        Rect at=body;
        if(page.pinned){
            const int h=cardHeight();
            card(*page.pinned,-1,cut(at,h),false,false);
        }
        if(plan==2){
            const int cell=std::max(wide("File 30"),wide("Quick Save"))+hand+pad+14;
            const int list_=W>=560?std::min(W*48/100,cell+wide("MMMMMMMMMMMMMMMMMMMMMMMMM")):W>=360?cell+wide("99:59")+4:cell;
            const Rect rows=split(at,list_);
            const int rowH=row+(small?0:3);
            if(asking)parked=page.cursor;
            list(200+page.id,rows,1,n,page.cursor,!asking,[&](int i,Rect c){
                const auto& e=page.files[std::size_t(i)];
                p.members.push_back({i,{c[0]-s.handTip-2,c[1],c[2]+s.handTip+8,c[3]}});
                const int name=std::max(wide("File 30"),wide(e.label))+12;
                put(e.label,{c[0],c[1],name,c[3]},0,e.save?i==page.cursor?accent:ink:dim);
                if(c[2]-name>=wide("Empty"))put(e.save?W>=560?e.location:e.time:"Empty",{c[0]+name,c[1],c[2]-name,c[3]},W>=560?0:4,e.save?detail:dim);
            },rowH);
            p.pageRows=shown;
            if(n)details(page.files[std::size_t(std::clamp(page.cursor,0,n-1))],std::clamp(page.cursor,0,n-1),at);else window(at);
        }else{
            const int h=std::min(cardHeight(),at[3]),visible=std::max(1,at[3]/h);
            // The cards share the height that is left.
            const int each=n>=visible?at[3]/visible:h;
            int first=scrolled(200+page.id,page.cursor,n,visible),shift=0;
            slid(200+page.id,at,each,n,visible,1,page.cursor,!asking,false,first,shift);
            for(int i=first;i<std::min(n,first+visible);++i){
                const Rect r{0,at[1]+(i-first)*each,W,i==first+visible-1&&n>=visible?at[1]+at[3]-(at[1]+(i-first)*each):each};
                card(page.files[std::size_t(i)],i,r,i==page.cursor&&!asking,true);
                if(i==page.cursor&&asking)p.marked.push_back({r[0]+4+s.handBody-2,r[1]+3,r[2]-10-s.handBody,r[3]-7});
                p.members.push_back({i,r});
            }
            if(n<visible)window({0,at[1]+n*each,W,at[3]-n*each});
            // Arrows only where more saves are out of sight.
            if(first>0)p.scrollArrows.push_back({{W-18,at[1]+3,14,12},false});
            if(first+visible<n)p.scrollArrows.push_back({{W-18,at[1]+at[3]-15,14,12},true});
            p.pageRows=visible;
        }
        describe(page.notice.empty()?page.hint:page.notice,page.notice.empty()?ink:accent);
        if(asking)confirm(page.question,page.answers,page.answer,true);
        return std::move(p);
    }
};
}
FieldMenuPresentation filePage(const FilePage& page,const PartyPageStyle& style){
    Files f(style);return f.draw(page);
}
FieldMenuPresentation commandPage(const CommandPage& page,const PartyPageStyle& style){
    Files f(style);
    const int n=int(page.rows.size()),rowH=f.tall?40:f.row+(f.small?2:5);
    int label=f.wide("Return to Title");for(const auto& t:page.rows)label=std::max(label,f.wide(t));
    const int w=std::min(f.W-8,label+f.hand+2*f.pad+24);
    if(page.over){
        // Its name is the first line of the window.
        const int h=n*rowH+f.row+f.pad+8;
        const int x=f.s.look==1&&!f.tall?f.W-w-8:(f.W-w)/2,y=f.s.look==1&&!f.tall?8:(f.H-h)/2;
        f.window({x,y,w,h});f.put(page.title,{x+f.pad,y+4,w-2*f.pad,f.row},0,accent);
        f.p.lists.push_back({x,y,w,h});
        for(int i=0;i<n;++i){
            const Rect at{x+2+f.s.handBody,y+4+f.row+i*rowH,w-6-f.s.handBody,rowH};
            if(i==page.cursor)f.p.selections.push_back(at);
            f.p.members.push_back({i,at});
            f.put(page.rows[std::size_t(i)],{at[0]+f.s.handTip+2,at[1],at[2]-f.s.handTip-6,rowH});
        }
        f.p.pageRows=n;
        return std::move(f.p);
    }
    f.header(page.title,{},style.pointer?"":page.note);
    f.window(f.body);
    Rect at=f.body;
    if(!page.code.empty()){f.cut(at,f.pad);const Rect r=f.cut(at,28);f.p.text.push_back({page.code,r[0],r[1],r[2],r[3],18,accent,24});}
    if(page.file){
        const int h=f.cardHeight();at[3]-=h;
        f.card(*page.file,-1,{0,at[1]+at[3],f.W,h},false,false);
    }
    const int visible=std::max(1,std::min(n,(at[3]-16)/rowH)),h=visible*rowH+8;
    f.list(300+page.id,{(f.W-w)/2,at[1]+(at[3]-h)/2,w,h},1,n,page.cursor,true,[&](int i,Rect c){
        f.p.members.push_back({i,{c[0]-style.handTip-2,c[1],c[2]+style.handTip+8,c[3]}});
        f.put(page.rows[std::size_t(i)],c);
    },rowH);
    f.p.pageRows=visible;
    f.describe(page.notice.empty()?page.hint:page.notice,page.notice.empty()?ink:accent);
    return std::move(f.p);
}
namespace {
int titleWidth(const PageFrame& f){return f.wide("Continue Quick Save")+f.hand+2*f.pad+8;}
}
bool titleMenuBelow(const PartyPageStyle& style,const std::array<int,4>& logo){
    const PageFrame f(style);
    return f.s.look!=0||f.tall||f.W-(logo[0]+logo[2])<titleWidth(f)+8;
}
FieldMenuPresentation titlePage(const TitlePage& page,const PartyPageStyle& style){
    PageFrame f(style);
    const bool below=titleMenuBelow(style,page.logo);
    const int n=int(page.rows.size());
    // Wider for a longer row ("Resume Field Recovery") where there is room.
    int w=titleWidth(f);
    for(const auto& row:page.rows)
        w=std::max(w,std::min(f.wide(row)+f.s.handBody+f.s.handTip+12,f.W-(below?0:page.logo[0]+page.logo[2])-8));
    int rowH=f.tall?40:f.row+(f.small?0:6);
    const int foot=page.version.empty()?0:f.s.step+4;
    Rect r;
    if(below){
        const int top=page.logo[1]+page.logo[3]+2,room=f.H-top-foot;
        rowH=std::max(f.s.step+1,std::min(rowH,(room-8)/std::max(n,5)));
        const int h=n*rowH+8;
        // Centred in the room under the logo, which has five commands at most.
        r={(f.W-w)/2,top+std::max(0,(std::min(room,5*rowH+40)-h)/2),w,h};
    }else{
        const int h=n*rowH+8,left=page.logo[0]+page.logo[2];
        r={left+(f.W-left-w)/2,page.logo[1]+(page.logo[3]-h)/2,w,h};
    }
    const bool plain=f.s.look==2;
    if(!plain)f.window(r);
    f.p.lists.push_back(r);
    for(int i=0;i<n;++i){
        const Rect at{r[0]+2+f.s.handBody,r[1]+4+i*rowH,r[2]-6-f.s.handBody,rowH};
        if(i==page.cursor)f.p.selections.push_back(at);
        f.p.members.push_back({i,at});
        f.put(page.rows[std::size_t(i)],{at[0]+f.s.handTip+2,at[1],at[2]-f.s.handTip-6,rowH},0,plain?(i==page.cursor?style.pointer?ink:0x0a3d8cffU:0x202430ffU):ink);
    }
    f.p.pageRows=n;
    if(foot)f.put(page.version,{f.pad,f.H-foot,f.W-2*f.pad,foot},4,0x8a90a0ff);
    if(!page.notice.empty()){
        const auto lines=f.wrap(page.notice,f.W-2*f.pad-16);const int h=int(lines.size())*f.s.step+12;
        const Rect box{4,4,f.W-8,h};
        f.window(box);f.p.overlays.push_back(int(f.p.windows.size())-1);f.p.overlayText=int(f.p.text.size());
        int y=box[1]+6;for(const auto& t:lines){f.put(t,{box[0]+f.pad,y,box[2]-2*f.pad,f.s.step},2,accent);y+=f.s.step;}
    }
    return std::move(f.p);
}
}
