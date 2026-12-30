#include "battle_page.h"
#include "../page_frame.h"
#include "pages.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdlib>

namespace seraph::neutral {
namespace {
using namespace page_frame;
using Open=BattleScreen::Open;
using Kind=Happening::Kind;
constexpr int figureSize=FigureSheet::cell;
constexpr std::uint32_t gaugeBack=0x0a1020ff,gaugeFills=0x7fb6f2ff,gaugeFull=0xffe8a9ff,limitFills=0xe07fb0ff,limitFull=0xff9a5eff,shadow=0x000000ff;

// A picture put together dot for dot.
struct Canvas {
    ImagePixels& to;
    std::uint8_t* dot(int x,int y){return &to.rgba[(std::size_t(y)*std::size_t(to.width)+std::size_t(x))*4];}
    // `strength` of 256; `light` is added to every colour.
    void draw(const ImagePixels& from,int x,int y,bool turned=false,int strength=256,int light=0){
        for(int row=std::max(0,-y);row<from.height&&y+row<to.height;++row)for(int column=std::max(0,-x);column<from.width&&x+column<to.width;++column){
            const auto* s=&from.rgba[(std::size_t(row)*std::size_t(from.width)+std::size_t(turned?from.width-1-column:column))*4];
            const int a=s[3]*strength/256;
            if(!a)continue;
            auto* d=dot(x+column,y+row);
            for(int k=0;k<3;++k)d[k]=std::uint8_t((std::min(255,s[k]+light)*a+d[k]*(255-a))/255);
            d[3]=255;
        }
    }
    void clear(const Rect& r){
        for(int y=std::max(0,r[1]);y<std::min(to.height,r[1]+r[3]);++y)for(int x=std::max(0,r[0]);x<std::min(to.width,r[0]+r[2]);++x)dot(x,y)[3]=0;
    }
};
// Without a picture of the place: a plain floor under a dark sky, FFSeraph's own.
void plainGround(ImagePixels& to,int height){
    const int edge=height/4;
    for(int y=0;y<height;++y){
        const bool sky=y<edge;
        const int part=sky?y*256/std::max(1,edge):(y-edge)*256/std::max(1,height-edge);
        const std::array<int,3> from=sky?std::array<int,3>{12,16,34}:std::array<int,3>{38,46,58},by=sky?std::array<int,3>{22,28,40}:std::array<int,3>{20,22,18};
        for(int x=0;x<to.width;++x){
            auto* d=&to.rgba[(std::size_t(y)*std::size_t(to.width)+std::size_t(x))*4];
            for(std::size_t k=0;k<3;++k)d[k]=std::uint8_t(from[k]+by[k]*part/256);
            d[3]=255;
        }
    }
}
void ground(ImagePixels& to,const ImagePixels& from,int height){
    const int side=(to.width-from.width)/2;
    const auto turned=[](int at,int many){const int twice=2*many;at=((at%twice)+twice)%twice;return at<many?at:twice-1-at;};
    std::vector<std::size_t> column(std::size_t(to.width));
    for(int x=0;x<to.width;++x)column[std::size_t(x)]=std::size_t(turned(x-side,from.width))*4;
    for(int y=0;y<height;++y){
        const auto* line=&from.rgba[std::size_t(turned(y,from.height))*std::size_t(from.width)*4];
        auto* d=&to.rgba[std::size_t(y)*std::size_t(to.width)*4];
        for(const auto at:column){std::copy(line+at,line+at+3,d);d[3]=255;d+=4;}
    }
}
// Somebody without a picture: a round shape with two eyes, each kind in a colour of its own.
ImagePixels stranger(int kind){
    constexpr int size=48;
    ImagePixels out;out.width=size;out.height=size;out.rgba.assign(std::size_t(size*size*4),0);
    constexpr std::array<std::array<int,3>,6> inks{{{86,104,150},{120,84,130},{84,128,112},{140,104,80},{110,110,116},{136,82,92}}};
    const auto& c=inks[std::size_t(std::abs(kind)%int(inks.size()))];
    for(int y=0;y<size;y+=2)for(int x=0;x<size;x+=2){ // dots of two, as the figures beside it are drawn
        const double dx=(x+1-size/2)/22.0,dy=(y+1-26)/(y<26?24.0:21.0),r=dx*dx+dy*dy;
        if(r>1)continue;
        const bool eye=std::abs(y-20)<=2&&(std::abs(x-28)<=2||std::abs(x-38)<=2);
        const int light=r>.8?-46:y<16?18:0;
        for(int j=0;j<2;++j)for(int i=0;i<2;++i){
            auto* d=&out.rgba[std::size_t(((y+j)*size+x+i)*4)];
            for(std::size_t k=0;k<3;++k)d[k]=std::uint8_t(eye?240:std::clamp(c[k]+light,0,255));
            d[3]=255;
        }
    }
    return out;
}
std::string grouped(long long n){
    auto t=std::to_string(n);
    for(int at=int(t.size())-3;at>0&&t[std::size_t(at-1)]!='-';at-=3)t.insert(std::size_t(at),",");
    return t;
}

struct Page {
    const BattleScreen& b;
    const BattleArt& art;
    PageFrame f;
    Rect field{},band{};
    std::vector<std::size_t> own,others; // places
    int row=0;
    bool single=false; // every picture in its own dots: the field is small
    struct Put {std::size_t place;int x=0,y=0,width=0,height=0,room=0;const ImagePixels* picture=nullptr;ImagePixels made{};bool turned=false,named=false;}; // x, y: the middle of the lower edge
    std::vector<Put> puts;

    Page(const BattleScreen& screen,const PartyPageStyle& style,const BattleArt& pictures):b(screen),art(pictures),f(style){
        const auto& all=b.standings();
        for(std::size_t i=0;i<all.size();++i){if(all[i].foe||all[i].monster>=0)others.push_back(i);else if(all[i].character>=0)own.push_back(i);}
    }
    const Standing& who(std::size_t place)const{return b.standings()[place];}
    int step()const{return f.s.step;}

    // --- The field ---------------------------------------------------------------------------
    // Where everybody stands: the party at the right, looking left; the others at the left, nearer or farther. Between two groups the party stands in the middle.
    void stand(){
        const int w=field[2],h=field[3];
        const bool between=std::any_of(others.begin(),others.end(),[&](std::size_t i){return who(i).behind;});
        single=h<170;
        const int figure=single?figureSize/2:figureSize;
        const int top=h*46/100,bottom=h-6;
        const int n=std::max<int>(1,int(own.size()));
        for(std::size_t i=0;i<own.size();++i){
            Put p;p.place=own[i];p.width=p.height=figure;
            const int y=n==1?(top+bottom*2)/3:std::max(top,figure+2)+(bottom-std::max(top,figure+2))*int(i)/(n-1);
            const int back=who(p.place).backRow?std::min(26,w/24):0;
            p.x=(between?w*55/100:w-std::max(34,w*13/100)-(n-1-int(i))*std::min(14,w/45))+back;
            p.y=y;
            puts.push_back(std::move(p));
        }
        const int near=between?w*36/100:w*58/100;
        for(const auto i:others){
            const auto& one=who(i);
            Put p;p.place=i;
            const int most=std::min(near,w*(others.size()>1?50:62)/100);
            p.picture=art.monster?art.monster(one.monster):nullptr;
            if(!p.picture||p.picture->rgba.empty()){p.made=stranger(one.monster);p.named=true;p.picture=nullptr;}
            if(single||(p.picture&&(p.picture->width>most||p.picture->height>h-8)))if(auto small=halved(p.picture?*p.picture:p.made);!small.rgba.empty()){p.made=std::move(small);p.picture=nullptr;}
            const auto& shown=p.picture?*p.picture:p.made;
            p.width=shown.width;p.height=shown.height;p.turned=one.behind;
            p.room=p.named?std::max(p.width,f.wide(one.name)+8):p.width*84/100; // what it takes from side to side: a name is read whole, a picture may stand a little before another
            const int far=near*(1000-one.away)/1000;
            p.x=one.behind?w-w*30/100+w*22/100*one.away/1000:near*18/100+far*70/100;
            p.y=(top+bottom)/2+one.across*(bottom-top)/2/1000;
            puts.push_back(std::move(p));
        }
        const auto keep=[&](Put& p){
            const bool foe=who(p.place).monster>=0,behind=who(p.place).behind;
            const int left=foe&&behind?w*66/100:0,right=foe&&!behind?near:w;
            const int half=std::max(p.width,p.room)/2+2;
            p.x=std::clamp(p.x,std::min(left+half,(left+right)/2),std::max(right-half,(left+right)/2));
            p.y=std::clamp(p.y,std::min(p.height+(p.named?step():0)+2,bottom),bottom);
        };
        // Nobody of the others hides behind another: they are moved apart until each shows most of itself.
        for(int round=0;round<60;++round){
            bool moved=false;
            for(std::size_t i=own.size();i<puts.size();++i)for(std::size_t k=i+1;k<puts.size();++k){
                auto &a=puts[i],&c=puts[k];
                if(who(a.place).behind!=who(c.place).behind)continue;
                const int across=(a.room+c.room)/2-std::abs(a.x-c.x),along=(a.named||c.named?std::min(a.height,c.height)+step():std::min(a.height,c.height)*60/100)-std::abs(a.y-c.y);
                if(across<=0||along<=0)continue;
                moved=true;
                if(across<=along*2){const int by=(across+3)/4,to=a.x<c.x||(a.x==c.x&&i%2)?-1:1;a.x+=to*by;c.x-=to*by;}
                else{const int by=(along+3)/4,to=a.y<=c.y?-1:1;a.y+=to*by;c.y-=to*by;}
                keep(a);keep(c);
            }
            if(!moved)break;
        }
        for(auto& p:puts)keep(p);
    }
    // How a member of the party stands just now.
    FigureSheet::Cell pose(std::size_t place,int& forward)const{
        const auto& one=who(place);
        const auto* show=b.show();
        forward=0;
        if(b.end()==Battle::End::won&&!show&&!one.down)return {4,4,false}; // cheers
        if(show)for(const auto& h:show->all)if(h.whom==int(place)&&h.kind==Kind::hurts&&!h.magic&&h.number>0&&b.shownFor()<18&&!one.down)return {4,0,false};
        if(one.down)return FigureSheet::lies();
        if(b.deed().who==int(place)){
            const bool blow=b.deed().name.empty();
            const auto now=b.shownFor();
            const bool begins=show&&!show->all.empty()&&show->all.front().kind==Kind::acts;
            forward=begins?std::min(18,now*2):18;
            if(blow)return {3,begins&&now<14?2:3,false};
            return begins&&now<22?FigureSheet::Cell{4,1+(now/8)%2,false}:FigureSheet::Cell{4,3,false};
        }
        if(one.hp*8<=one.hpMost)return FigureSheet::kneels();
        if(b.runs()&&b.open()!=Open::results&&!show)return {2,int(b.pictures()/8%2)+1,true};
        if(b.who()==int(place))forward=8;
        return FigureSheet::waits();
    }
    void draw(){
        auto& image=f.p.sprites;
        image.width=f.W;image.height=field[1]+field[3];
        image.rgba.assign(std::size_t(image.width)*std::size_t(image.height)*4,0);
        const int height=field[1]+field[3];
        const auto* place=art.ground?art.ground(b.battle().ground()):nullptr;
        if(place&&!place->rgba.empty())ground(image,*place,height);else plainGround(image,height);
        Canvas canvas{image};
        std::vector<const Put*> order;
        for(const auto& p:puts)order.push_back(&p);
        std::stable_sort(order.begin(),order.end(),[](const Put* a,const Put* c){return a->y<c->y;});
        const auto* show=b.show();
        for(const auto* p:order){
            const auto& one=who(p->place);
            const bool foe=one.monster>=0;
            if(!one.there)continue;
            bool met=false,falls=false;
            if(show)for(const auto& h:show->all)if(h.whom==int(p->place)){met=met||(h.kind==Kind::hurts&&h.number>0&&!h.magic);falls=falls||h.kind==Kind::falls;}
            const int now=b.shownFor();
            if(!foe){
                int forward=0;
                const auto cell=pose(p->place,forward);
                const auto* picture=art.pose?art.pose(one.character,b.game().characters[std::size_t(one.character)].job,cell):nullptr;
                ImagePixels made;
                if(!picture||picture->rgba.empty()){made=stranger(one.character);picture=&made;}
                if(single)if(auto small=halved(*picture);!small.rgba.empty()){made=std::move(small);picture=&made;}
                canvas.draw(*picture,p->x-forward-picture->width/2,p->y-picture->height,cell.mirrored,256,b.who()==int(p->place)&&b.pictures()/16%2?18:0);
                continue;
            }
            if(one.down&&!falls)continue;
            const auto& picture=p->picture?*p->picture:p->made;
            const int shakes=met&&now<18?(now/3%2?2:-2):0;
            const int acts=b.deed().who==int(p->place)&&show&&!show->all.empty()&&show->all.front().kind==Kind::acts?(now/4%2?70:0):0;
            const int fades=falls?std::max(0,256-256*std::max(0,now-10)/std::max(1,show->length-12)):256;
            canvas.draw(picture,p->x+shakes+(acts?6:0)-picture.width/2,p->y-picture.height,p->turned,fades,met&&now<18&&now/3%2?60:acts);
        }
        // Windows lie over the field: what is behind them is left out.
        for(const auto& r:f.p.windows)canvas.clear(r);
    }
    void says(const std::string& text,int x,int y,std::uint32_t color,int times=1){ // over the field, readable on any ground
        const int w=(f.wide(text)+4)*times,h=step()*times;
        x=std::clamp(x-w/2,times,std::max(times,f.W-w-times));
        const int least=(f.help[3]?f.help[1]+f.help[3]:field[1])+times;
        y=std::clamp(y,least,std::max(least,field[1]+field[3]-h-times));
        const auto put=[&](int dx,int dy,std::uint32_t c){f.put(text,{x+dx*times,y+dy*times,w,h},2,c);f.p.text.back().fontSize=float(12*times);};
        for(const auto& [dx,dy]:{std::pair{1,1},std::pair{-1,0},std::pair{1,0},std::pair{0,-1},std::pair{0,1}})put(dx,dy,shadow);
        put(0,0,color);
    }
    const Put* put(std::size_t place)const{const auto at=std::find_if(puts.begin(),puts.end(),[&](const Put& p){return p.place==place;});return at==puts.end()?nullptr:&*at;}
    void numbers(){
        for(const auto& p:puts)if(p.named&&who(p.place).there&&!who(p.place).down)says(who(p.place).name,p.x,p.y-p.height-step(),detail);
        const auto* show=b.show();
        if(!show)return;
        const int now=b.shownFor(),rise=now<8?now*2:16+std::min(4,(now-8)/4);
        for(const auto& h:show->all){
            const auto* p=h.whom>=0?put(std::size_t(h.whom)):nullptr;
            if(!p||(h.kind!=Kind::hurts&&h.kind!=Kind::heals&&h.kind!=Kind::misses))continue;
            const std::string text=h.kind==Kind::misses?"Miss":h.wholly?(h.kind==Kind::heals?"Recovery":"Death"):std::to_string(std::abs(h.number))+(h.magic?" MP":"");
            const int times=f.small?1:2;
            says(text,p->x,p->y-std::min(p->height,60)/2-rise-step()*times/2,h.kind==Kind::heals?better:h.kind==Kind::misses?detail:h.critical?accent:ink,times);
        }
    }

    // --- Windows -----------------------------------------------------------------------------------
    void bar(Rect r,int part,std::uint32_t color){ // `part` of 1,000
        f.p.fills.push_back({r,gaugeBack});
        const int w=(r[2]-2)*std::clamp(part,0,1000)/1000;
        if(w>0)f.p.fills.push_back({{r[0]+1,r[1]+1,w,std::max(1,r[3]-2)},color});
    }
    struct Columns {int name=0,hp=0,most=0,mp=0,gauge=0,all=0;};
    Columns measured(bool most,int gauge)const{
        Columns c;
        for(const auto i:own){
            const auto& one=who(i);
            c.name=std::max(c.name,f.wide(one.name.empty()?named(i):one.name));
            c.hp=std::max(c.hp,f.wide(std::to_string(one.hpMost)));c.mp=std::max(c.mp,f.wide(std::to_string(one.mpMost)));
        }
        c.hp=std::max(c.hp,f.wide("0000"));c.mp=std::max(c.mp,f.wide("000"));
        c.most=most?f.wide("/")+c.hp:0;c.gauge=gauge;
        c.all=2*f.pad+c.name+c.hp+c.most+c.mp+c.gauge+(c.gauge?4:3)*gap()+6;
        return c;
    }
    int gap()const{return f.small?5:9;}
    std::string named(std::size_t place)const{const int c=who(place).character;return c<0?std::string():b.rules().name("characters",c);}
    void party(Rect r,const Columns& c){
        f.window(r);
        const int inner=std::max(1,int(own.size()))*row,top=r[1]+std::max(4,(r[3]-inner)/2);
        const int spare=std::max(0,r[2]-c.all)/3; // a wide window spreads its columns
        for(std::size_t k=0;k<own.size();++k){
            const auto& one=who(own[k]);
            const int y=top+int(k)*row;
            int x=r[0]+f.pad+3;
            const bool asked=b.who()==int(own[k]);
            const auto color=one.down?danger:one.hp*4<=one.hpMost?weak:ink;
            f.put(named(own[k]),{x,y,c.name+4,row},0,one.down?danger:asked?accent:one.ready?ink:detail);
            x+=c.name+gap()+spare;
            f.put(std::to_string(one.hp),{x,y,c.hp+2,row},4,color);x+=c.hp+2;
            if(c.most){f.put("/"+std::to_string(one.hpMost),{x,y,c.most+2,row},0,detail);x+=c.most;}
            x+=gap()+spare;
            f.put(std::to_string(one.mp),{x,y,c.mp+2,row},4,one.mp*4<=one.mpMost?weak:detail);
            x+=c.mp+gap()+spare;
            if(!c.gauge){bar({r[0]+f.pad,y+row-4,r[2]-2*f.pad,3},one.down?0:one.gauge,one.gauge>=1000?gaugeFull:gaugeFills);continue;} // no room beside: a line under the row
            const int wide=r[0]+r[2]-f.pad-3-x,thick=row>=20?6:5;
            const bool limit=b.rules().limit()||b.rules().trance();
            const int time=y+row/2+(limit?1:-thick/2);
            if(limit)bar({x,y+row/2-thick-1,wide,thick},one.limit,one.limit>=1000&&b.pictures()/8%2?limitFull:limitFills);
            bar({x,time,wide,thick},one.down?0:one.gauge,one.gauge>=1000?gaugeFull:gaugeFills);
        }
    }
    void enemies(Rect r){
        f.window(r);
        std::vector<std::pair<std::string,int>> names;
        for(const auto i:others)if(who(i).there&&!who(i).down){
            auto name=b.rules().name("monsters",who(i).monster);
            if(name.empty())name=who(i).name;
            const auto at=std::find_if(names.begin(),names.end(),[&](const auto& n){return n.first==name;});
            if(at==names.end())names.push_back({name,1});else ++at->second;
        }
        const int most=std::max(1,(r[3]-8)/row);
        for(int k=0;k<std::min(most,int(names.size()));++k){
            const auto& [name,many]=names[std::size_t(k)];
            const bool more=k==most-1&&int(names.size())>most;
            const int y=r[1]+4+k*row,count=many>1&&!more?f.wide(std::to_string(many))+8:0;
            f.put(more?"...":name,{r[0]+f.pad+2,y,r[2]-2*f.pad-4-count,row});
            if(count)f.put(std::to_string(many),{r[0]+r[2]-f.pad-count,y,count,row},4,detail);
        }
    }
    std::string commandName(const Command& c)const{Order o;o.who=b.who();o.command=c.number;return b.battle().called(std::size_t(b.who()),o);}
    int commandsWide(const std::vector<Command>& all)const{int w=f.wide("MMMMMM");for(const auto& c:all)w=std::max(w,f.wide(commandName(c)));return w;}
    void commands(Rect r){
        const auto all=b.commands();
        const auto place=std::size_t(b.who());
        f.window(r);f.p.lists.push_back(r);
        if(b.beside()>=0){
            const auto besides=b.battle().besides(place);
            const Rect at{r[0]+f.s.handBody+2,r[1]+(r[3]-row)/2,r[2]-f.s.handBody-8,row};
            f.p.selections.push_back(at);
            f.put(commandName(besides[std::size_t(b.beside())]),{at[0]+f.s.handTip+2,at[1],at[2]-f.s.handTip-2,row},0,b.battle().can(place,besides[std::size_t(b.beside())])?ink:f.dim);
            return;
        }
        const int rows=BattleScreen::commandRows,columns=std::max(1,(int(all.size())+rows-1)/rows);
        const int each=commandsWide(all)+f.hand+6;
        const int shown=std::clamp((r[2]-6)/each,1,columns),first=std::clamp(int(b.cursor())/rows-shown+1,0,columns-shown);
        const int wide=(r[2]-6)/shown,top=r[1]+4+(r[3]-8-rows*row)/2;
        for(int i=first*rows;i<std::min(int(all.size()),(first+shown)*rows);++i){
            const Rect at{r[0]+2+(i/rows-first)*wide+f.s.handBody,top+i%rows*row,wide-f.s.handBody,row};
            const bool chosen=std::size_t(i)==b.cursor();
            if(chosen)f.p.selections.push_back(at);
            f.p.members.push_back({i,at});
            f.put(commandName(all[std::size_t(i)]),{at[0]+f.s.handTip+2,at[1],at[2]-f.s.handTip-4,row},0,b.battle().can(place,all[std::size_t(i)])?ink:f.dim);
        }
        if(shown<columns){ // that there is more at a side
            if(first>0)f.p.fills.push_back({{r[0]+3,r[1]+r[3]/2-3,2,6},accent});
            if(first+shown<columns)f.p.fills.push_back({{r[0]+r[2]-5,r[1]+r[3]/2-3,2,6},accent});
        }
    }
    void list(Rect r){
        const auto& all=b.choices();
        const auto value=[&](const Choice& c){return c.held>=0?std::to_string(c.held):c.cost>0?std::to_string(c.cost)+" MP":std::string();};
        f.list(40+b.order().command,r,2,int(all.size()),int(b.cursor()),true,[&](int i,Rect at){
            const auto& c=all[std::size_t(i)];
            f.p.members.push_back({i,at});
            f.labelled(at,-1,c.name,value(c),c.can?ink:f.dim);
        },row,false);
    }
    int listWide()const{ // two columns whose names can be read
        int name=0,value=0;
        for(const auto& c:b.choices()){name=std::max(name,f.wide(c.name));value=std::max(value,f.wide(c.held>=0?std::to_string(c.held):c.cost?std::to_string(c.cost)+" MP":""));}
        return 2*(name+value+f.hand+14)+18;
    }
    void middle(int w,int rows,const std::function<void(int,Rect)>& line,int chosen){ // a small window over the field
        w=std::min(w,f.W-8);
        const int top=f.help[1]+f.help[3],each=std::clamp((field[1]+field[3]-top-14)/std::max(1,rows),f.s.line+1,row);
        const int h=rows*each+10;
        const Rect r{(f.W-w)/2,std::max(top+2,top+(field[1]+field[3]-top-h)/2),w,h};
        f.window(r);
        for(int i=0;i<rows;++i){
            const Rect at{r[0]+4+f.s.handBody,r[1]+5+i*each,r[2]-f.s.handBody-10,each};
            if(i==chosen)f.p.selections.push_back(at);
            line(i,{at[0]+f.s.handTip+2,at[1],at[2]-f.s.handTip-4,each});
        }
    }
    void wheels(){
        const auto& all=b.wheels();
        int name=0,face=f.wide("MM");
        for(const auto& w:all){name=std::max(name,f.wide(w.name));for(const auto& t:w.faces)face=std::max(face,f.wide(t));}
        middle(f.hand+name+face+40,int(all.size()),[&](int i,Rect at){
            const auto& w=all[std::size_t(i)];
            const auto text=w.faces.empty()?std::string():w.faces[std::size_t(b.face(std::size_t(i)))];
            f.labelled(at,-1,w.name.empty()?std::to_string(i+1):w.name,text,std::size_t(i)<b.stopped()?accent:ink);
        },int(b.stopped()));
    }

    // --- What is said at the top ---------------------------------------------------------------------
    std::string told()const{
        if(const auto* show=b.show()){
            if(!show->text.empty())return show->text;
            return b.deed().name;
        }
        switch(b.open()){
        case Open::commands:{
            const auto place=std::size_t(b.who());
            const auto besides=b.battle().besides(place);
            const auto all=b.commands();
            const Command* c=b.beside()>=0?&besides[std::size_t(b.beside())]:b.cursor()<all.size()?&all[b.cursor()]:nullptr;
            return c?b.battle().help(place,*c):std::string();
        }
        case Open::list:return b.cursor()<b.choices().size()?b.choices()[b.cursor()].help:std::string();
        case Open::sum:return "How much? Up and Down by a hundred, Left and Right by one.";
        case Open::wheels:return "{confirm} stops the next one.";
        case Open::targets:{
            std::vector<std::size_t> at;
            for(std::size_t i=0;i<b.standings().size();++i)if(b.aimed()>>i&1)at.push_back(i);
            if(at.size()!=1)return who(at.empty()?0:at[0]).monster>=0?"All enemies":"The whole party";
            const auto& one=who(at[0]);
            std::string text=one.monster>=0?one.name:named(at[0]);
            for(std::size_t k=0;k<one.ailments.size();++k)text+=(k?", ":" - ")+one.ailments[k];
            return text;
        }
        default:return b.runs()&&b.end()==Battle::End::no?"Running ...":std::string();
        }
    }
    void top(){
        const auto text=told();
        const bool lists=b.open()==Open::list||b.open()==Open::targets||b.open()==Open::wheels||b.open()==Open::sum;
        int right=f.W;
        if(f.s.pointer&&lists){
            const auto button=[&](const std::string& name,std::uint32_t key){
                const int w=f.wide(name)+2*f.pad+8;right-=w;
                const Rect r{right,0,w,step()+10};f.window(r);f.put(name,r,2);f.p.commands.push_back({r,key});
            };
            button("Back",pageBackKey);
            if(b.open()==Open::targets&&b.aims().either)button("One / All",pageOrderKey);
        }
        if(text.empty()){f.help={0,0,0,0};return;}
        const int lines=f.tall||f.small||f.wide(text)>right-2*f.pad?2:1;
        f.help={0,0,right,(f.wide(f.keys(text))>right-2*f.pad?lines:1)*step()+10};
        f.window(f.help);
        f.describe(text);
    }
    void aims(){
        if(b.open()!=Open::targets||b.show())return;
        for(const auto& p:puts){
            if(!(b.aims().at>>p.place&1))continue;
            Rect r{p.x-p.width/2,p.y-p.height,p.width,p.height};
            const int left=std::max(0,r[0]),top=std::max(0,r[1]);
            r={left,top,std::min(f.W,r[0]+r[2])-left,std::min(field[1]+field[3],r[1]+r[3])-top};
            f.p.members.push_back({int(p.place),r});
            if(b.aimed()>>p.place&1)f.p.selections.push_back(who(p.place).monster>=0?Rect{std::max(f.hand,r[0]+r[2]/5),r[1]+r[3]/3,std::max(8,r[2]*3/5),std::max(8,r[3]/3)}:Rect{r[0]+4,r[1]+r[3]/3,r[2]-8,r[3]/2});
        }
    }

    void results(){
        const auto& leaf=b.leaves()[b.leaf()];
        f.header(leaf.title,{},b.leaves().size()>1?std::to_string(b.leaf()+1)+f.slash+std::to_string(b.leaves().size()):std::string());
        f.window(f.body);
        std::vector<std::string> lines;
        for(const auto& l:leaf.lines)for(auto& t:f.wrap(l.text,f.body[2]-2*f.pad-8))lines.push_back(std::move(t));
        const int most=std::max(1,(f.body[3]-10)/f.row),columns=int(lines.size())>most?2:1,wide=(f.body[2]-2*f.pad)/columns;
        for(int i=0;i<std::min(int(lines.size()),most*columns);++i)f.put(lines[std::size_t(i)],{f.body[0]+f.pad+2+i/most*wide,f.body[1]+5+i%most*f.row,wide-4,f.row});
        f.describe("{confirm}: go on");
        f.p.commands.push_back({f.body,pageAcceptKey});
    }
    FieldMenuPresentation page(){
        if(b.open()==Open::results){results();return std::move(f.p);}
        const int n=std::max<int>(1,int(own.size())),rows=std::max(n,BattleScreen::commandRows);
        row=std::clamp(f.row,f.s.line+2,std::max(f.s.line+2,(f.H*(f.tall?22:40)/100-8)/rows));
        if(f.s.finger)row=std::max(row,std::min(f.s.finger,(f.H*(f.tall?26:44)/100-8)/rows));
        // The party's window as wide as its columns; on a small screen without the most HP, then with short gauges.
        auto c=measured(true,70);
        const int least=f.tall?0:std::max(f.wide("MMMMMMMM")+2*f.pad,commandsLeast());
        if(c.all>f.W-least)c=measured(true,40);
        if(c.all>f.W-least)c=measured(false,40);
        if(c.all>f.W-least)c=measured(false,24);
        if(c.all>f.W-least)c=measured(false,0);
        const bool asks=b.who()>=0&&(b.open()==Open::commands||b.open()==Open::sum||b.open()==Open::wheels||b.open()==Open::targets)&&!b.show();
        const bool lists=b.open()==Open::list&&!b.show();
        const int bandH=rows*row+8;
        if(f.tall){
            const int partyH=n*row+8,room=std::max(bandH,f.H*30/100); // as large while a list is open as when none is: the field stays where it is
            field={0,0,f.W,f.H-partyH-room};
            top();
            const Rect upper{0,field[3],f.W,room};
            party(f.plan==0?Rect{0,field[3],f.W,partyH}:Rect{0,f.H-partyH,f.W,partyH},c);
            left(f.plan==0?Rect{0,field[3]+partyH,f.W,room}:upper,asks,lists);
        }else{
            const int wide=std::min(c.all,f.W-least);
            if(c.all>wide){c.name=std::max(16,c.name-(c.all-wide));c.all=wide;} // the names scroll
            field={0,0,f.W,f.H-bandH};
            Rect rest{0,field[3],f.W-wide,bandH};
            top();
            if(lists&&listWide()>rest[2])left({0,field[3],f.W,bandH},asks,true);
            else{party({f.W-wide,field[3],wide,bandH},c);left(rest,asks,lists);}
        }
        stand();
        if(b.open()==Open::wheels&&!b.show())wheels();
        if(b.open()==Open::sum&&!b.show()){
            const auto most=b.battle().sum(std::size_t(b.who()),b.order());
            middle(f.hand+f.wide(grouped(most)+" / "+grouped(most))+30,1,[&](int,Rect at){f.put(grouped(b.order().what)+" / "+grouped(most),at,4);},0);
        }
        aims();
        draw();
        numbers();
        return std::move(f.p);
    }
    int commandsLeast()const{return b.who()<0?f.wide("MMMMMM")+f.hand+12:commandsWide(b.commands())+f.hand+12;}
    // What stands beside the party's window: the names of the others, and the menu when somebody is asked.
    void left(Rect r,bool asks,bool lists){
        if(lists){list(r);return;}
        if(!asks||b.open()==Open::targets){enemies(r);return;}
        const auto all=b.commands();
        const int columns=std::max(1,(int(all.size())+BattleScreen::commandRows-1)/BattleScreen::commandRows),each=commandsWide(all)+f.hand+6;
        const int names=f.wide("MMMMMMMM")+2*f.pad+8;
        int wide=each+6;
        for(int k=2;k<=columns&&k*each+6+names<=r[2];++k)wide=k*each+6;
        if(wide+names>r[2])wide=r[2]; // no room for both: the menu alone
        const Rect menu=f.plan==2?f.split(r,wide):Rect{r[0]+r[2]-wide,r[1],wide,r[3]};
        if(f.plan!=2)r[2]-=wide;
        commands(menu);
        if(r[2]>20)enemies(r);
    }
};
}
ImagePixels halved(const ImagePixels& from){ // empty unless every dot is there four times
    ImagePixels out;
    if(from.width<2||from.height<2||from.width%2||from.height%2)return out;
    const auto at=[&](int x,int y){return &from.rgba[(std::size_t(y)*std::size_t(from.width)+std::size_t(x))*4];};
    out.width=from.width/2;out.height=from.height/2;
    out.rgba.reserve(std::size_t(out.width)*std::size_t(out.height)*4);
    for(int y=0;y<from.height;y+=2)for(int x=0;x<from.width;x+=2){
        const auto* dot=at(x,y);
        for(const auto* other:{at(x+1,y),at(x,y+1),at(x+1,y+1)})if(!std::equal(dot,dot+4,other))return {};
        out.rgba.insert(out.rgba.end(),dot,dot+4);
    }
    return out;
}
FieldMenuPresentation battlePage(const BattleScreen& screen,const PartyPageStyle& style,const BattleArt& art){return Page(screen,style,art).page();}
}
