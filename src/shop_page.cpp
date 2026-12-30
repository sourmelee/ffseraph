#include "page_frame.h"
#include "shop_page.h"

namespace seraph {
using namespace page_frame;
namespace {
constexpr int faceW=shopFaceWidth,faceH=shopFaceHeight,faceInset=shopFaceInset;

struct Shop:PageFrame {
    const ShopPage& page;
    Shop(const ShopPage& shop,const PartyPageStyle& style):PageFrame(style),page(shop){barFocus=shop.command>=0;}
    void info(Rect r){
        // One line where it is low, else the gil over the other two.
        window(r);
        const bool line=r[3]<2*(s.step+2)+6;
        if(line){
            const Rect at{r[0]+pad,r[1],r[2]-2*pad,r[3]};
            put(page.gil,at,4);
            const std::string kept=page.owned.empty()?"":"Owned "+page.owned,worn=page.equipped.empty()?"":"Equipped "+page.equipped;
            const int room=at[2]-wide(page.gil)-10;
            put(kept,{at[0],at[1],room,at[3]},0,detail);
            if(wide(kept)+14+wide(worn)<=room)put(worn,{at[0]+wide(kept)+14,at[1],room-wide(kept)-14,at[3]},0,detail);
            return;
        }
        const int h=(r[3]-6)/2;
        const Rect at{r[0]+pad,r[1]+3,r[2]-2*pad,h},under{at[0],at[1]+h,at[2],h};
        put("Gil",at,0,detail);put(page.gil.substr(0,page.gil.find(' ')),at,4);
        if(!page.owned.empty())put("Owned "+page.owned,under,0,detail);
        if(!page.equipped.empty())put("Equipped "+page.equipped,under,4,detail);
    }
    // What the pointed-at offer is made of: two beside each other where long names fit, else one under the other; as high for every offer.
    int takesAcross(int w)const{return(w-2*pad)/2>=wide("MMMMMMMMMMMM 99 / 99")+14?2:1;}
    int takesHeight(int w)const{return page.buys?0:(std::max(2,int(page.takes.size()))+takesAcross(w)-1)/takesAcross(w)*(s.step+2)+8;}
    void takes(Rect r){
        if(page.buys)return;
        window(r);
        const int across=takesAcross(r[2]),w=(r[2]-2*pad)/across,line=s.step+2;
        for(int i=0;i<int(page.takes.size());++i){
            const auto& t=page.takes[std::size_t(i)];
            const Rect at{r[0]+pad+i%across*w,r[1]+4+i/across*line,w-(across>1?14:0),line};
            const int count=wide(t.count);
            put(t.name,{at[0],at[1],at[2]-count-6,line},0,t.enabled?ink:dim);
            put(t.count,at,4,t.enabled?detail:dim);
        }
    }
    void rows(Rect r){ // the party one under the other
        window(r);
        const int n=std::max(1,int(page.party.size())),line=s.step+1;
        const int each=std::min((r[3]-8)/std::max(page.buys?5:4,n),tall?64:58);
        for(int i=0;i<int(page.party.size());++i){
            const auto& m=page.party[std::size_t(i)];
            const int y=r[1]+4+i*each;int x=r[0]+pad;
            if(each>=faceH-2){p.faces.push_back({shopFace,m.member,{x-faceInset,y+(each-faceH)/2}});x+=faceW+8;}
            const int w=r[0]+r[2]-pad-x,lines=each>=3*line&&!m.detail.empty()?3:2,top=y+(each-lines*line)/2;
            const int mark=wide(m.mark)+8;
            put(m.name,{x,top,w-mark,line},0);put(m.mark,{x,top,w,line},4,m.color);
            put(m.change,{x,top+line,w,line},0,m.change.empty()?detail:ink);
            if(lines==3)put(m.detail,{x,top+2*line,w,line},0,detail);
        }
    }
    int stripHeight()const{return W>=560?faceH+14:faceH+s.step+7;}
    void strip(Rect r){ // the party side by side
        window(r);
        const int each=(r[2]-8)/5,line=s.step+1;
        for(int i=0;i<int(page.party.size());++i){
            const auto& m=page.party[std::size_t(i)];const int x=r[0]+4+i*each;
            if(W>=560){
                const int y=r[1]+(r[3]-3*line)/2,left=x+faceW+3,w=each-faceW-4;
                p.faces.push_back({shopFace,m.member,{x+2-faceInset,r[1]+(r[3]-faceH)/2}});
                put(m.name,{left,y,w,line},0);put(m.mark,{left,y+line,w,line},0,m.color);
                put(wide(m.change)<=w?m.change:m.brief,{left,y+2*line,w,line},0);
            }else{
                p.faces.push_back({shopFace,m.member,{x+(each-faceW)/2-faceInset,r[1]+3}});
                put(m.brief,{x,r[1]+3+faceH,each,s.step+1},2,m.color);
            }
        }
    }
    void offers(Rect r){
        const int n=int(page.offers.size()),columns=page.columns;
        const int cell=cellRoom(r,columns);
        int name=0,count=0,price=0;bool pictures=false;
        for(const auto& o:page.offers){name=std::max(name,wide(o.name));count=std::max(count,wide(o.count));price=std::max(price,wide(o.price));pictures=pictures||o.icon>=0;}
        const int number=wide("000");
        const bool counts=page.selling&&count&&name+count+price+28<=cell,prices=price&&(!page.selling||name+price+10<=cell);
        const int tail=(prices?price+8:0)+(counts?std::max(count,number)+10:page.selling&&!prices?count+8:0);
        const bool icon_=pictures&&name+20+tail<=cell;
        const int rowH=tall?36:row+(small?0:3);
        if(page.asking)parked=page.cursor;
        list(400+int(page.selling),r,columns,n,page.cursor,page.command<0&&!page.asking,[&](int i,Rect c){
            const auto& o=page.offers[std::size_t(i)];
            p.members.push_back({i,{c[0]-s.handTip-2,c[1],c[2]+s.handTip+4,c[3]}});
            if(columns==1)c[2]=std::min(c[2],std::max(name+tail+60,small?0:360));
            const auto color=o.enabled?ink:dim;
            const int inset=icon_?20:0,right=c[0]+c[2];
            if(icon_)icon(o.icon,c[0],c[1]+(c[3]-16)/2);
            put(o.name,{c[0]+inset,c[1],c[2]-inset-tail,c[3]},0,color);
            if(prices)put(o.price,{right-price-2,c[1],price+2,c[3]},4,color);
            if(counts||(page.selling&&!prices))put(o.count,{c[0],c[1],c[2]-(prices?price+10:0),c[3]},4,color==ink?detail:color);
        },rowH);
        p.pageRows=shown;
    }
    void question(){
        const int line=std::max(row,s.step+5),w=std::min(W-12,std::max({W*(tall?82:46)/100,wide(page.item)+2*pad+16,wide("99,999,999 gil Total")+2*pad+16}));
        std::vector<std::string> help; // whole phrases on a line
        if(!s.pointer)for(const char* phrase:{"{horizontal}: 1","{vertical}: 10","{confirm}: accept","{cancel}: back"}){
            if(page.single&&phrase[1]!='c')continue;
            const auto t=keys(phrase);
            if(!help.empty()&&wide(help.back()+",  "+t)<=w-2*pad-8)help.back()+=",  "+t;else help.push_back(t);
        }
        const int button=tall?44:line+8;
        const int h=(page.single?2:3)*line+int(help.size())*s.step+2*pad+8+(s.pointer?button+4:0);
        const Rect r{(W-w)/2,(H-h)/2,w,h};window(r);
        p.overlays.push_back(int(p.windows.size())-1);p.overlayText=int(p.text.size());
        Rect at{r[0]+pad+4,r[1]+pad,w-2*pad-8,line};
        put(page.item,at,0,accent);at[1]+=line;
        if(!page.single){
            put(page.selling?"Sell":page.deed,at,0,detail);
            const int digits=wide("99"),less=wide("<"),box=digits+2*less+28;
            const Rect n{at[0]+at[2]-box,at[1],box,line};
            put("<",n,0,accent);put(">",n,4,accent);put(std::to_string(page.quantity),n,2);
            if(s.pointer){p.commands.push_back({{n[0]-6,n[1],box/2+6,line},0x10000U});p.commands.push_back({{n[0]+box/2,n[1],box/2+6,line},0x40000U});}
            at[1]+=line;
        }
        put("Total",at,0,detail);put(page.total,at,4);at[1]+=line+4;
        for(const auto& t:help){put(t,{at[0],at[1],at[2],s.step},0,detail);at[1]+=s.step;}
        if(s.pointer){
            // Ten less, ten more, then accept and back.
            struct Button {std::string text;std::uint32_t key;};
            std::vector<Button> buttons;
            if(!page.single){buttons.push_back({"-10",0x80000U});buttons.push_back({"+10",0x20000U});}
            buttons.push_back({page.selling?"Sell":page.deed,0x100000U});buttons.push_back({"Back",0x400000U});
            const int each=at[2]/int(buttons.size());
            for(std::size_t i=0;i<buttons.size();++i){
                const Rect b{at[0]+int(i)*each,at[1],each-3,button};
                window(b);p.overlays.push_back(int(p.windows.size())-1);put(buttons[i].text,b,2);p.commands.push_back({b,buttons[i].key});
            }
        }
    }
    FieldMenuPresentation draw(){
        std::vector<Entry> entries;
        const std::string names[]{page.entry,"Sell","Exit"};
        for(int i=0;i<(s.pointer?2:3);++i){
            if(i==1&&!page.buys)continue;
            const bool current=i<2&&page.selling==(i==1);
            entries.push_back({names[i],"",i==2?0x400000U:current?0U:0x200000U,true,page.command==i,current});
        }
        header(page.title,entries);
        Rect at=body;
        const bool party=page.compares&&!page.selling;
        if(tall){
            const int low=party?std::min(5*58+8,at[3]/2):0;
            const int made=takesHeight(at[2]);
            const Rect list_=cut(at,at[3]-low-(row+8)-made);
            offers(list_);info(cut(at,row+8));if(made)takes(cut(at,made));if(low)rows(at);
        }else if(W<560||!party){
            // The numbers are a line under the list, or over it in Remaster.
            const int low=party?stripHeight():0,line=s.step+(small?8:12),made=takesHeight(at[2]);
            if(plan==2)info(cut(at,line));
            const Rect list_=cut(at,at[3]-low-made-(plan==2?0:line));
            offers(list_);
            if(plan!=2)info(cut(at,line));
            if(made)takes(cut(at,made));
            if(low)strip(at);
        }else if(s.look==1){
            // Advance: the party stands under the list and the numbers.
            Rect top=cut(at,at[3]-stripHeight());
            const int made=takesHeight(top[2]);
            offers(cut(top,top[3]-s.step-12-made));info(cut(top,s.step+12));if(made)takes(top);strip(at);
        }else{
            const int side=std::max(wide("Equipped 99  Owned 99")+2*pad,std::max({236,W*40/100,std::min(W*46/100,faceW+8+2*pad+wide("ATK +123  DEF -12  MDEF -12"))}));
            Rect column=s.look==2?split(at,side):Rect{};
            if(s.look!=2){const Rect list_=split(at,at[2]-side);offers(list_);column=at;}else offers(at);
            info(cut(column,2*(s.step+3)+8));if(!page.buys)takes(cut(column,takesHeight(column[2])));rows(column);
        }
        describe(page.notice.empty()?page.hint:page.notice,page.notice.empty()?ink:accent);
        if(page.asking)question();
        return std::move(p);
    }
};
}
FieldMenuPresentation shopPage(const ShopPage& page,const PartyPageStyle& style){
    Shop shop(page,style);return shop.draw();
}
}
