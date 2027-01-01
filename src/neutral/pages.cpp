#include "pages.h"
#include "../page_frame.h"
#include "../shop_page.h"
#include <algorithm>
#include <array>
#include <exception>
#include <map>

namespace seraph::neutral {
using namespace page_frame;
namespace {
struct Pages:PageFrame {
    const Menu& menu;const Rules& rules;const Game& game;const PageArt& art;
    std::map<int,std::optional<Worth>> worths_;
    std::optional<std::pair<int,int>> dressed_; // somebody who is shown in another job than theirs
    Pages(const Menu& m,const PartyPageStyle& style,const PageArt& pictures):PageFrame(style),menu(m),rules(m.rules()),game(m.game()),art(pictures){}

    // --- What there is to say ----------------------------------------------
    struct Side {std::string label,value;std::uint32_t color=ink;bool name=false;}; // name: the label is what is meant, not what it is called
    // Who has no name in the tables (the player gives it) is counted from one.
    std::string name(int who)const{auto called=game.called(std::size_t(who));if(called.empty())called=rules.name("characters",who);return called.empty()?"Character "+std::to_string(who+1):called;}
    const Worth* worth(int who){
        const auto [at,fresh]=worths_.try_emplace(who);
        if(fresh)try{at->second=rules.worth(game,who);}catch(const std::exception&){}
        return at->second?&*at->second:nullptr;
    }
    // A number whose rules are not built is not shown at all, nor the level of
    // somebody the player has not met: the game gives it when they join.
    std::string level(int who)const{return rules.levels()&&(std::size_t(who)>=game.known.size()||game.known[std::size_t(who)])?"LV "+std::to_string(game.characters[std::size_t(who)].level):std::string();}
    int jobOf(int who)const{return rules.jobs()&&who>=0?dressed_&&dressed_->first==who?dressed_->second:game.characters[std::size_t(who)].job:-1;}
    std::string jobName(int id)const{return menu.named(rules.jobs()->table(),id,"Job");}
    // How far somebody has mastered a job, and how far they may.
    std::string jobLevel(int who,int id)const{
        const auto& states=game.characters[std::size_t(who)].jobs;
        if(id<0||std::size_t(id)>=states.size()||!rules.jobs()->hasLevels(id))return {};
        return std::to_string(states[std::size_t(id)].level)+slash+std::to_string(states[std::size_t(id)].most);
    }
    // The job a character has; without rules for jobs the one the module's table of characters names, where it does.
    std::string job(int who)const{
        if(rules.jobs()){
            const int had=game.characters[std::size_t(who)].job,now=jobOf(who);
            return had<0?std::string():now==had?jobName(had):jobName(had)+" > "+jobName(now);
        }
        const auto& tables=menu.module().tables;
        const auto* characters=tables.find("characters");
        const auto* column=characters?characters->find("job"):nullptr;
        if(!column||column->kind!=ColumnKind::ref||column->target<0||std::size_t(who)>=characters->rows)return {};
        return rules.name(tables.all()[std::size_t(column->target)].name,column->number(std::size_t(who)));
    }
    Condition condition(int who){
        const auto* w=worth(who);
        const auto& values=rules.values();
        for(std::size_t i=0;w&&i<values.size();++i)if(values[i].holds==Holds::hp)
            return w->hp==0?Condition::fallen:w->hp<=w->values[i]/8?Condition::weak:Condition::well;
        return Condition::well;
    }
    std::vector<Side> life(int who){
        std::vector<Side> out;
        const auto* w=worth(who);
        const auto& values=rules.values();
        for(std::size_t i=0;w&&i<values.size();++i)if(values[i].holds!=Holds::nothing){
            const int now=values[i].holds==Holds::hp?w->hp:w->mp,most=w->values[i];
            out.push_back({Menu::word(values[i].name),std::to_string(now)+slash+std::to_string(most),
                values[i].holds!=Holds::hp?ink:now==0?danger:now<=most/8?weak:ink});
        }
        return out;
    }

    // --- Pictures ------------------------------------------------------------
    static constexpr int portraitMost=64;
    // The picture's column: as wide as the widest of the party at that height.
    std::map<int,int> pictureWidths_;
    int pictureWidth(int height){
        if(!art.picture||!s.sprites||height<24)return 0;
        const auto [at,fresh]=pictureWidths_.try_emplace(height,0);
        if(fresh)for(std::size_t who=0;who<game.characters.size();++who)
            if(std::find(game.party.begin(),game.party.end(),int(who))!=game.party.end())
                if(const auto* picture=art.picture(int(who),jobOf(int(who)),portraitMost,height,condition(int(who))))at->second=std::max(at->second,picture->width);
        return at->second;
    }
    void draw(const ImagePixels& from,int x,int y){
        if(p.sprites.rgba.empty())p.sprites={W,H,std::vector<std::uint8_t>(std::size_t(W)*std::size_t(H)*4)};
        for(int row=0;row<from.height;++row)for(int column=0;column<from.width;++column){
            const int toX=x+column,toY=y+row;
            if(toX<0||toY<0||toX>=W||toY>=H)continue;
            const auto* dot=&from.rgba[(std::size_t(row)*std::size_t(from.width)+std::size_t(column))*4];
            if(dot[3])std::copy_n(dot,4,&p.sprites.rgba[(std::size_t(toY)*std::size_t(W)+std::size_t(toX))*4]);
        }
    }
    void portrait(int who,Rect r){
        p.pictures.push_back(r);
        if(const auto* picture=art.picture(who,jobOf(who),r[2],r[3],condition(who)))draw(*picture,r[0]+(r[2]-picture->width)/2,r[1]+(r[3]-picture->height)/2);
    }

    // --- Characters ------------------------------------------------------------
    // One character in r: picture, name, job and level, and what they have of
    // HP and the like at the right, on as many lines as fit.
    void card(int who,Rect r,std::vector<Side> side={},std::uint32_t tone=ink){
        if(who<0){put("-",{r[0],r[1],r[2],r[3]},0,dim);return;}
        if(side.empty())side=life(who);
        if(const int w=pictureWidth(r[3]-2);w&&r[2]>=w+wide("MMMMMMMM")+pad){
            // Who stands in the back row stands a step back.
            const int step=menu.hasRows()?std::max(4,w/5):0,behind=step&&game.characters[std::size_t(who)].back?step:0;
            portrait(who,{r[0]+behind,r[1]+1,w,r[3]-2});r[0]+=w+6+step;r[2]-=w+6+step;
        }
        // The columns are the same for the whole party.
        int least=wide("MMMMMM"),left=0,labelW=0,valueW=0;
        const auto measure=[&](const std::vector<Side>& all){for(const auto& e:all){labelW=std::max(labelW,wide(e.label)+6);valueW=std::max(valueW,wide(e.value));}};
        measure(side);
        std::vector<int> there{who};
        for(int other:game.party)if(other>=0&&other!=who)there.push_back(other);
        for(int other:there){least=std::max(least,wide(name(other)));left=std::max({left,least,wide(job(other)),wide(state(other))});measure(life(other));}
        const int sideW=side.empty()?0:labelW+valueW;
        int lines=std::clamp(r[3]/std::clamp(s.line,12,13),1,3);
        std::vector<std::string> under;
        if(auto t=job(who);!t.empty())under.push_back(std::move(t));
        if(auto t=state(who);!t.empty())under.push_back(std::move(t));
        const auto y=[&](int i,int n){const int pitch=std::min(s.step,r[3]/n);return r[1]+(r[3]-n*pitch)/2+i*pitch;};
        if(lines>1&&(side.empty()||left+12+sideW<=r[2])){
            const int x=r[0]+std::min(r[2]-sideW,std::max(left+12,small?0:std::min(r[2]*55/100,left+150))),room=side.empty()?r[2]:x-r[0]-8;
            for(int i=0,n=std::min(lines,int(side.size()));i<n;++i){
                put(side[std::size_t(i)].label,{x,y(i,n),labelW,s.step},0,detail);
                put(side[std::size_t(i)].value,{x+labelW,y(i,n),valueW,s.step},4,side[std::size_t(i)].color);
            }
            if(lines==2&&under.size()==2){
                auto both=under[1]+"  "+under[0];
                under={wide(both)<=room?std::move(both):under[1]};
            }
            const int n=1+int(under.size());
            put(name(who),{r[0],y(0,n),room,s.step},0,tone);
            for(int i=1;i<n;++i)put(under[std::size_t(i-1)],{r[0],y(i,n),room,s.step},0,detail);
        }else if(lines>1){
            const int n=std::min(lines,1+int(side.size()));
            put(name(who),{r[0],y(0,n),r[2],s.step},0,tone);
            if(!under.empty()&&wide(name(who))+10+wide(under.back())<=r[2])put(under.back(),{r[0],y(0,n),r[2],s.step},4,detail);
            for(int i=1;i<n;++i){
                put(side[std::size_t(i-1)].label,{r[0],y(i,n),r[2],s.step},0,detail);
                put(side[std::size_t(i-1)].value,{r[0],y(i,n),r[2],s.step},4,side[std::size_t(i-1)].color);
            }
        }else{
            // One line: the name, then what there is room for.
            int x=r[0]+least+10;const int end=r[0]+r[2];
            put(name(who),{r[0],r[1],std::min(r[2],least+4),r[3]},0,tone);
            for(const auto& e:side){
                if(x+labelW+valueW>end)break;
                put(e.label,{x,r[1],labelW,r[3]},0,detail);put(e.value,{x+labelW,r[1],valueW,r[3]},4,e.color);x+=labelW+valueW+10;
            }
        }
    }
    // The page's character in a strip: high enough for the party's pictures where the screen has room for them.
    int stripHeight(){
        if(small)return 0;
        int picture=0;
        if(art.picture&&s.sprites)for(int member:game.party)if(member>=0)
            if(const auto* shown=art.picture(member,jobOf(member),portraitMost,std::min(portraitMost,H/5-8),condition(member)))picture=std::max(picture,shown->height+8);
        return std::max((tall?3:2)*s.step+14,picture);
    }
    int leftColumn()const{
        const int need=40+wide("MMMMMMMMMM")+2*pad+14;
        return std::clamp(W*32/100,std::min(need,W*42/100),tall?W*42/100:260);
    }
    // The page's character in a window of its own; a tap shows the next.
    void who(Rect r,std::vector<Side> side={}){
        window(r);card(menu.character(),{r[0]+pad,r[1]+3,r[2]-2*pad,r[3]-6},std::move(side));
        if(s.pointer&&menu.members().size()>1)p.commands.push_back({r,pageMemberKey});
    }
    std::string memberHint()const{return s.pointer||menu.members().size()<2?std::string():keys("{members}: character");}
    void pairs(Rect r,const std::vector<Side>& all,int most=0){
        const int h=std::min(most?most:row,r[3]/std::max(1,int(all.size())));int y=r[1];
        for(const auto& e:all){put(e.label,{r[0],y,r[2],h},0,e.name?ink:detail);put(e.value,{r[0],y,r[2],h},4,e.color);y+=h;}
    }
    Rect in(Rect r)const{return {r[0]+pad,r[1]+5,r[2]-2*pad,r[3]-10};}
    // Text over as many lines as its place has.
    void paragraph(const std::string& text,Rect r,std::uint32_t tone){
        int y=r[1];
        for(auto& line:wrap(keys(text),r[2])){if(y+s.step>r[1]+r[3])break;put(std::move(line),{r[0],y,r[2],s.step},0,tone);y+=s.step;}
    }
    // Those of the party a thing or a spell can be for; all of them at once where it is for everybody.
    void targets(Rect r,bool active=true){
        window(r);
        if(active)p.lists.push_back(r);
        const auto shown=active?menu.offered():menu.members();
        if(shown.empty())return;
        if(active&&Menu::guardian(shown.back())>=0){ // guardians may be many: a list
            p.windows.pop_back();p.lists.pop_back();
            lines(5,r,1,int(shown.size()),int(menu.cursor()),true,[&](int i,Rect c){
                const int one=Menu::guardian(shown[std::size_t(i)]);
                if(one>=0){labelled(c,-1,being(one),std::to_string(game.guardians[std::size_t(one)].hp)+slash+std::to_string(rules.guardians()->hpMost(game,one)),menu.everybody()?accent:ink);return;}
                const int person=game.party[std::size_t(shown[std::size_t(i)])];
                const auto side=life(person);
                labelled(c,-1,name(person),side.empty()?"":side[0].value,menu.everybody()?accent:ink);
            });
            return;
        }
        const int visible=std::min(int(shown.size()),std::max(fighting(),(r[3]-8)/(small?20:54))),h=std::min(tall?84:small?64:70,(r[3]-8)/visible);
        const std::size_t first=std::size_t(active&&!menu.everybody()?scrolled(3,int(menu.cursor()),int(shown.size()),visible):0);
        for(std::size_t i=first;i<std::min(shown.size(),first+std::size_t(visible));++i){
            const Rect at{r[0]+2+s.handBody,r[1]+4+int(i-first)*h,r[2]-8-s.handBody,h};
            if(active){p.members.push_back({int(i),at});if(menu.everybody()||i==menu.cursor())p.selections.push_back(at);}
            card(game.party[std::size_t(shown[i])],{at[0]+s.handTip+2,at[1],at[2]-s.handTip-(visible<int(shown.size())?20:8),h});
        }
        arrows(r,int(first),visible,int(shown.size()));
    }
    // That a window has more above or below.
    void arrows(Rect r,int first,int visible,int count){
        if(first>0)p.scrollArrows.push_back({{r[0]+r[2]-18,r[1]+4,14,12},false});
        if(first+visible<count)p.scrollArrows.push_back({{r[0]+r[2]-18,r[1]+r[3]-16,14,12},true});
    }
    std::string being(int guardian)const{return menu.named(rules.guardians()->table(),guardian,"Guardian");}
    // What a spell costs, or how many there are where they are held by number.
    static std::string price(const Spell& spell){return spell.held>=0?"x"+std::to_string(spell.held):"MP "+std::to_string(spell.cost);}
    // The thing or spell that is about to be used, in a window of its own.
    void about(Rect r,const std::string& name,const std::string& note){window(r);labelled({r[0]+pad,r[1]+3,r[2]-2*pad,r[3]-6},-1,name,note,ink);}
    std::string moods(int who)const{
        std::string out;
        if(rules.uses())for(const auto& mood:rules.uses()->moods(game.characters[std::size_t(who)]))out+=(out.empty()?"":", ")+mood;
        return out;
    }
    // The level, and what the character carries from battle to battle.
    std::string state(int who)const{
        const auto at=level(who),mood=moods(who);
        return at+(at.empty()||mood.empty()?"":"  ")+mood;
    }
    // The lines of a list, which a tap can choose while the list is the one in use.
    void lines(int id,Rect r,int columns,int count,int cursor,bool active,const std::function<void(int,Rect)>& cell,int rowH=0,bool smooth=true){
        list(id,r,columns,count,cursor,active,[&](int i,Rect c){
            if(active)p.members.push_back({i,{c[0]-s.handTip-2,c[1],c[2]+s.handTip+6,c[3]}});
            cell(i,c);
        },rowH,smooth);
    }

    // Those who fight; whoever stands behind them (door `parties`) is seen where one of all is chosen.
    int fighting()const{return std::max(1,int(rules.fighting(game)));}

    // --- The first page ----------------------------------------------------
    void party(Rect r,int most){
        window(r);
        if(menu.choosing())p.lists.push_back(r);
        const int rows=fighting(),count=menu.choosing()?std::max(rows,int(menu.places())):rows,h=std::min(most,(r[3]-8)/rows);
        const int top=r[1]+4+(s.look==0||tall?0:(r[3]-8-h*rows)/2);
        const auto there=menu.members();
        const int first=count>rows?scrolled(1,there.empty()?0:there[std::min(menu.place(),there.size()-1)],count,rows):0;
        int standing=0;
        for(int place=0;place<count;++place){
            const int member=game.party[std::size_t(place)];
            if(member<0)continue;
            if(place<first||place>=first+rows){++standing;continue;}
            const Rect at{r[0]+2+s.handBody,top+(place-first)*h,r[2]-8-s.handBody,h};
            if(menu.choosing()){p.members.push_back({standing,at});if(standing==int(menu.place()))p.selections.push_back(at);}
            card(member,{at[0]+s.handTip+2-(small?3:0),at[1],at[2]-s.handTip-(count>rows?20:8),h});
            ++standing;
        }
        arrows(r,first,rows,count);
        if(!standing)put("Nobody is in the party.",in(r),0,dim);
    }
    void commands(Rect r,int columns,int rowH){
        window(r);
        if(!menu.choosing())p.lists.push_back(r);
        const auto& entries=menu.entries();
        const int count=int(entries.size()),columnW=(r[2]-6)/columns,rows=(count+columns-1)/columns,top=r[1]+(r[3]-rows*rowH)/2;
        for(int i=0;i<count;++i){
            const Rect at{r[0]+2+s.handBody+(i%columns)*columnW,top+(i/columns)*rowH,columnW-s.handBody,rowH};
            const bool here=std::size_t(i)==chosenEntry();
            if(!menu.choosing()){p.members.push_back({i,at});if(here)p.selections.push_back(at);}
            else if(here)p.marked.push_back(at);
            put(Menu::word(entries[std::size_t(i)]),{at[0]+s.handTip+2,at[1],at[2]-s.handTip-4,rowH},0,
                !menu.built(entries[std::size_t(i)])?dim:here&&menu.choosing()?accent:ink);
        }
        p.column=columns==1;
    }
    std::size_t chosenEntry()const{return menu.entry();}
    void first(){
        int label=0;
        for(const auto& entry:menu.entries())label=std::max(label,wide(Menu::word(entry)));
        const int count=int(menu.entries().size());
        const std::string tip=!menu.said().empty()?menu.said():menu.choosing()?"Whose page? Choose a character.":"";
        const std::string rest=tip.empty()?"Choose a page.":tip;
        const auto info=[&](Rect r){
            window(r);
            auto place=wrap(s.location,r[2]-2*pad);
            const int fit=std::max(1,(r[3]-6)/std::max(1,s.step)-(s.time.empty()?0:1));
            const bool purse=rules.shops()&&fit>1; // what the party owns, where there is a line for it beside the place's name
            const int most=fit-(purse?1:0);
            if(int(place.size())>most)place.resize(std::size_t(most));
            const int lines=int(place.size())+(purse?1:0)+(s.time.empty()?0:1),h=std::min(row,(r[3]-6)/std::max(1,lines));
            int y=r[1]+(r[3]-lines*h)/2;
            for(auto& line:place){put(std::move(line),{r[0]+pad,y,r[2]-2*pad,h},0,accent);y+=h;}
            if(purse){put("Gil",{r[0]+pad,y,r[2]-2*pad,h},0,detail);put(grouped(game.gil),{r[0]+pad,y,r[2]-2*pad,h},4);y+=h;}
            if(!s.time.empty()){put("Time",{r[0]+pad,y,r[2]-2*pad,h},0,detail);put(s.time,{r[0]+pad,y,r[2]-2*pad,h},4);}
        };
        const auto strip=[&](Rect r){
            window(r);
            if(!tip.empty()){help=r;describe(tip);return;}
            const Rect at{r[0]+pad,r[1],r[2]-2*pad,r[3]};
            const auto clock=s.time.empty()?std::string():"Time "+s.time;
            put(clock,at,4,detail);
            if(wide(s.location)+24+wide(clock)<=at[2])put(s.location,at,0,accent);
        };
        // A notice opens over the foot of the party's window.
        const auto notice=[&](int x,int w){
            if(tip.empty())return;
            const int n=int(wrap(tip,w-2*pad).size());const Rect r{x,H-n*s.step-14,w,n*s.step+14};
            window(r);p.overlays.push_back(int(p.windows.size())-1);help=r;p.overlayText=int(p.text.size());describe(tip);
        };
        const int one=label+hand+pad+6;
        if(s.look==0){
            const int rows=(count+1)/2,stripH=small?s.line+10:tall?s.line+26:s.line+16;
            const Rect foot{0,H-stripH,W,stripH};
            if(small){
                const int rowH=s.line+5,h=rows*rowH+8;
                commands({0,0,W,h},2,rowH);party({0,h,W,H-h-stripH},76);strip(foot);
            }else if(tall){
                const int rowH=std::max(44,row),h=rows*rowH+10,infoH=2*std::max(24,s.step+8)+10;
                commands({0,H-stripH-h,W,h},2,rowH);info({0,H-stripH-h-infoH,W,infoH});party({0,0,W,H-stripH-h-infoH},104);
                window(foot);help=foot;describe(rest);
            }else{
                const int right=std::max(2*one,W*36/100),infoH=3*row+10,h=H-stripH;
                party({0,0,W-right,h},78);commands({W-right,0,right,h-infoH},2,std::min(44,(h-infoH-10)/std::max(1,rows)));
                info({W-right,h-infoH,right,infoH});
                window(foot);help=foot;describe(rest);
            }
        }else if(s.look==1){
            if(tall){
                const int partyH=std::max<int>(1,int(game.party.size()))*std::clamp(H*44/500,64,110)+8,right=std::max(one+20,W*48/100);
                party({0,0,W,partyH},110);
                commands({W-right,partyH,right,H-partyH},1,std::min(60,(H-partyH-10)/std::max(1,count)));
                const int infoH=3*std::max(30,row)+12;
                info({0,H-infoH,W-right,infoH});
                const Rect r{0,partyH,W-right,H-partyH-infoH};window(r); // the space above holds the notices
                paragraph(rest,{r[0]+pad,r[1]+pad,r[2]-2*pad,r[3]-2*pad},ink);
            }else{
                const int right=std::max(one,small?0:W*28/100),infoH=small?2*s.step+8:3*row+12;
                party({0,0,W-right,H},small?70:84);
                commands({W-right,0,right,H-infoH},1,std::min(30,(H-infoH-8)/std::max(1,count)));info({W-right,H-infoH,right,infoH});
                notice(0,W-right);
            }
        }else{
            const int stripH=small?s.line+10:tall?s.line+26:s.line+16;
            if(tall){
                const int partyH=std::max<int>(1,int(game.party.size()))*std::clamp(H*48/500,64,118)+8;
                party({0,0,W,partyH},118);commands({0,partyH,W,H-partyH-stripH},1,std::min(56,(H-partyH-stripH-10)/std::max(1,count)));
            }else{
                const int left=std::max(one,small?0:W*26/100);
                if(small){
                    const int infoH=2*s.step+8;
                    commands({0,0,left,H-infoH},1,(H-infoH-8)/std::max(1,count));info({0,H-infoH,left,infoH});party({left,0,W-left,H},70);
                    notice(left,W-left);return;
                }
                commands({0,0,left,H-stripH},1,std::min(32,(H-stripH-8)/std::max(1,count)));party({left,0,W-left,H-stripH},84);
            }
            strip({0,H-stripH,W,stripH});
        }
    }

    // --- Items ----------------------------------------------------------------
    void items(){
        std::vector<BagPlace> all;
        for(const auto& place:game.bag)if(place.number>=0)all.push_back(place);
        const auto called=[&](const BagPlace& place){const auto* kind=rules.bag()->kindOf(place.number);return menu.named(kind->table,place.number-kind->first,Menu::word(kind->table));};
        const int cursor=int(menu.line());
        const auto* chosen=cursor<int(all.size())?&all[std::size_t(cursor)]:nullptr;
        const auto* kind=chosen?rules.bag()->kindOf(chosen->number):nullptr;
        const auto words=kind?menu.help(kind->table,chosen->number-kind->first):std::string();
        const bool open=menu.listOpen(),beside=s.look==2&&!small&&!tall;
        header("Items",{},open?"":std::to_string(all.size())+(all.size()==1?" kind":" kinds"));
        Rect at=body;
        const auto grid=[&](Rect r){
            int widest=0;
            for(const auto& place:all)widest=std::max(widest,wide(called(place)));
            if(open)parked=cursor;
            lines(3,r,2,int(all.size()),cursor,!open,[&](int i,Rect c){
                c[2]=std::min(c[2],std::max(200,widest+wide("999")+16));
                const auto& place=all[std::size_t(i)];
                labelled(c,-1,called(place),std::to_string(place.count),open||(rules.uses()&&!menu.usable(place))?dim:ink);
            });
            if(all.empty())put("No items.",{r[0]+pad+hand,r[1]+row,r[2]-2*pad-hand,row},0,dim);
        };
        if(open&&chosen){
            const auto many="x"+std::to_string(chosen->count);
            if(beside){targets(split(at,leftColumn()+40));grid(at);}
            else if(small||tall||s.look==0){about(cut(at,small?s.line+9:bar),called(*chosen),many);targets(at);}
            else{targets(split(at,W*60/100));about(cut(at,bar),called(*chosen),many);window(at);}
            describe(!menu.said().empty()?menu.said():menu.everybody()?"Use on everybody?":!words.empty()?words:"Use on whom?");
            return;
        }
        if(beside)targets(split(at,leftColumn()+40),false);
        grid(at);
        describe(!menu.said().empty()?menu.said():words);
    }

    // --- Magic ------------------------------------------------------------------
    void magic(){
        const int person=menu.character();
        const auto all=menu.spells();
        const auto* w=worth(person);
        const auto called=[&](const Menu::Known& known){return menu.named(known.table,known.row,"Spell");};
        const int cursor=int(menu.line());
        const auto* chosen=cursor<int(all.size())&&all[std::size_t(cursor)].row>=0&&!menu.onCommands()?&all[std::size_t(cursor)]:nullptr;
        auto words=chosen?menu.help(chosen->table,chosen->row):std::string();
        const bool open=menu.listOpen(),held=rules.stocks()!=nullptr;
        if(menu.asks()!=Menu::Asks::nothing&&chosen){exchange(called(*chosen),price(chosen->spell),words);return;}
        // Where a spell stands, with a door `junction`.
        const auto& stands=game.characters[std::size_t(person)].junctions;
        const auto place=[&](const Menu::Known& known){const auto at=std::find(stands.begin(),stands.end(),known.spell.number);return at==stands.end()?-1:int(at-stands.begin());};
        if(const int at=chosen&&rules.junction()?place(*chosen):-1;at>=0)words+=(words.empty()?"":"  ")+std::string("Junctioned: ")+Menu::word(rules.junction()->places()[std::size_t(at)].name)+".";
        const auto hint=memberHint();
        header("Magic",s.pointer&&held&&!open?std::vector<Entry>{{"Exchange","Swap",pageOrderKey}}:std::vector<Entry>{},
            small?name(person):open?"":held&&!s.pointer?keys("{order}: exchange")+(hint.empty()?"":"   "+hint):hint);
        Rect at=body;
        if(open&&chosen){
            const auto cost=price(chosen->spell);
            if(small||tall){about(cut(at,small?s.line+9:bar),called(*chosen),cost);targets(at);}
            else if(plan==0){who(cut(at,stripHeight()));about(cut(at,bar),called(*chosen),cost);targets(at);}
            else if(plan==1){targets(split(at,W*60/100));about(cut(at,bar),called(*chosen),cost);who(cut(at,stripHeight()+s.step));window(at);}
            else{Rect left=split(at,leftColumn()+20);who(cut(left,std::max(stripHeight(),3*s.step+18)));about(cut(left,bar),called(*chosen),cost);window(left);targets(at);}
            const auto aim=menu.spreads()?std::string(menu.everybody()?"Everybody.":"One character.")+(s.pointer?"":" {order}: one or everybody"):std::string();
            describe(!menu.said().empty()?menu.said():!aim.empty()?aim:!words.empty()?words:"Cast on whom?");
            return;
        }
        if(menu.byCommand()){spellsByCommand(at,all,w,words);return;}
        if(!small){
            if(plan==2&&!tall){Rect left=split(at,leftColumn()+20);who(cut(left,std::max(stripHeight(),3*s.step+18)));window(left);}
            else who(cut(at,stripHeight()));
        }
        int widest=0;
        for(const auto& known:all)widest=std::max(widest,wide(called(known)));
        lines(43,at,2,int(all.size()),cursor,true,[&](int i,Rect c){
            const auto& known=all[std::size_t(i)];
            c[2]=std::min(c[2],std::max(200,widest+wide("999")+16));
            const bool here=rules.uses()&&rules.uses()->casts(known.row)&&(!w||w->mp>=known.spell.cost);
            labelled(c,-1,called(known),known.spell.held<0?std::to_string(known.spell.cost):(rules.junction()&&place(known)>=0?"J ":"")+std::to_string(known.spell.held),here?ink:dim);
        });
        if(all.empty())put("No spell is known.",{at[0]+pad+(small?0:hand),at[1]+row,at[2]-2*pad-(small?0:hand),row},0,dim);
        describe(!menu.said().empty()?menu.said():words);
    }

    // The commands of magic, and beside them the spells of the one the cursor is on; as Dimensions' own page is.
    void spellsByCommand(Rect at,const std::vector<Menu::Known>& all,const Worth* w,const std::string& words){
        const auto lists=menu.spellLists();
        const bool choosing=menu.onCommands();
        const int command=int(menu.spellList()),cost=wide("99");
        const auto named=[&](int i){return menu.named(w?w->abilities.commands:"",lists[std::size_t(i)].command,Menu::word(lists[std::size_t(i)].name));};
        const auto commandList=[&](Rect r){
            if(!choosing)parked=command;
            lines(41,r,1,int(lists.size()),command,choosing,[&](int i,Rect c){put(named(i),c,0,!lists[std::size_t(i)].on?dim:!choosing&&i==command?accent:ink);});
            if(lists.empty())put("No commands.",{r[0]+pad,r[1]+4,r[2]-2*pad,row},0,dim);
        };
        const auto spellList=[&](Rect r){
            int name=0;
            for(const auto& known:all)if(known.row>=0)name=std::max(name,wide(menu.named(known.table,known.row,"Spell")));
            // The cursor steps through the list's own columns; a list that is only looked at may show fewer.
            const int own=std::size_t(command)<lists.size()?std::max(1,lists[std::size_t(command)].columns):1,fit=std::max(1,(r[2]-6)/std::max(1,hand+name+4+cost+8));
            const int columns=choosing?std::clamp(fit,1,own):own;
            lines(420+columns,r,columns,int(all.size()),choosing?0:int(menu.line()),!choosing,[&](int i,Rect c){
                const auto& known=all[std::size_t(i)];
                if(known.row<0)return;
                c[2]=std::min(c[2],std::max(180,name+28+cost));
                labelled(c,-1,menu.named(known.table,known.row,"Spell"),std::to_string(known.spell.cost),rules.uses()&&rules.stops(game,menu.character(),known.spell,known.row).empty()?ink:dim);
            });
            if(all.empty())put("No spells.",{r[0]+pad,r[1]+4,r[2]-2*pad,row},0,dim);
        };
        int widest=wide("MMMMMMMM");
        for(int i=0;i<int(lists.size());++i)widest=std::max(widest,wide(named(i)));
        const int commandW=widest+hand+pad+20;
        if(small){
            if(choosing)commandList(split(at,std::min(commandW,W/2)));
            spellList(at);
        }else if(plan==0){
            who(cut(at,stripHeight()));
            if(tall)commandList(cut(at,std::clamp(int(lists.size()),2,4)*row+8));else commandList(split(at,std::max(commandW,W*26/100)));
            spellList(at);
        }else if(plan==1){
            Rect top=cut(at,tall?4*row+8:std::max(stripHeight(),3*row+8));
            who(split(top,W-std::max(commandW,W*36/100)));commandList(top);spellList(at);
        }else{
            Rect left=split(at,std::max(leftColumn(),commandW));
            who(cut(left,std::max(stripHeight(),3*s.step+18)));commandList(left);spellList(at);
        }
        describe(!menu.said().empty()?menu.said():!choosing?words:lists.empty()?"":menu.help(w?w->abilities.commands:"",lists[std::size_t(command)].command));
    }

    // Spells that are held by number change hands: with whom, then for what of theirs.
    void exchange(const std::string& spell,const std::string& many,const std::string& words){
        const int person=menu.character();
        const bool whom=menu.asks()==Menu::Asks::whom;
        header("Exchange",{},small?name(person):"");
        Rect at=body;
        if(!small){who(cut(at,stripHeight()));}
        about(cut(at,small?s.line+9:bar),spell,many);
        const auto& offered=menu.offered();
        const auto* theirs=menu.partner()>=0?&game.characters[std::size_t(menu.partner())]:nullptr;
        lines(whom?44:45,at,whom||small?1:2,int(offered.size()),int(menu.cursor()),true,[&](int i,Rect c){
            const int one=offered[std::size_t(i)];
            if(whom){labelled(c,-1,name(one),level(one),ink);return;}
            if(one<0){put("Give all spells",c);return;}
            const auto& h=theirs->heldSpells[std::size_t(one)];
            if(h.spell<0)put("Nothing",c,0,detail);
            else labelled(c,-1,menu.named(rules.stocks()->table(),h.spell,"Spell"),std::to_string(h.count),ink);
        });
        describe(!menu.said().empty()?menu.said():whom?"Exchange with whom?":"For what of "+name(menu.partner())+"?");
        (void)words;
    }

    // --- Guardians, and where spells stand -------------------------------------------
    std::vector<Entry> leafEntry()const{return s.pointer?std::vector<Entry>{{"Page","",pageLeafKey}}:std::vector<Entry>{};}
    std::string leafHint()const{return s.pointer?std::string():keys("{horizontal}: page")+(menu.members().size()>1?"   "+keys("{members}: character"):"");}
    void junctions(){
        const int person=menu.character(),leaf=menu.leaf(),part=int(menu.line());
        const auto& c=game.characters[std::size_t(person)];
        const auto& door=*rules.junction();
        const auto* guardians=rules.guardians();
        const auto& stocks=*rules.stocks();
        const bool open=menu.listOpen();
        header(leaf==0?"Guardians":leaf==1?"Abilities":"Junction",guardians?leafEntry():std::vector<Entry>{},
               small?name(person):open?"":guardians?leafHint():memberHint());
        const auto beings=menu.guardians();
        const auto places=menu.stands();
        const auto slots=door.opened(game,person);
        const int count=leaf==0?int(beings.size()):leaf==1?int(slots.commands+slots.abilities):int(places.size());
        const auto set=[&](int i){return std::size_t(i)<slots.commands?c.setCommands[std::size_t(i)]:c.setAbilities[std::size_t(i)-slots.commands];};
        const auto label=[&](int i){
            if(leaf==1)return std::size_t(i)<slots.commands?"Command "+std::to_string(i+1):"Ability "+std::to_string(i+1-int(slots.commands));
            const int place=places[std::size_t(i)];
            return place<0?"Auto: "+door.wishes()[std::size_t(Menu::wish(place))]:Menu::word(door.places()[std::size_t(place)].name);
        };
        int labelW=0;
        for(int i=0;leaf&&i<count;++i)if(leaf==1||places[std::size_t(i)]>=0)labelW=std::max(labelW,wide(label(i))+10);
        const auto page=[&](Rect r){
            if(open)parked=part;
            lines(81+leaf,r,1,count,part,!open,[&](int i,Rect cell){
                const auto tone=open&&i==part?accent:ink;
                if(leaf==0){
                    const int one=beings[std::size_t(i)],with=guardians->with(game,one);
                    labelled(cell,-1,being(one),with<0?"":name(with),with==person?accent:with<0?ink:dim);
                    return;
                }
                const int place=leaf==2?places[std::size_t(i)]:0;
                if(place<0){put(label(i),cell,0,tone);return;}
                put(label(i),cell,0,detail);cell[0]+=labelW;cell[2]-=labelW;
                const int one=leaf==1?set(i):c.junctions[std::size_t(place)];
                if(one<0)put("-",cell,0,dim);
                else labelled(cell,-1,menu.named(leaf==1?door.abilities():stocks.table(),one,"-"),leaf==2?std::to_string(stocks.held(c,one)):"",tone);
            });
            if(!count)put(leaf==0?"There is no guardian yet.":"No guardian opens a place.",{r[0]+pad+(small?0:hand),r[1]+4,r[2]-2*pad-(small?0:hand),row},0,dim);
        };
        const auto& offered=menu.offered();
        const std::string table(leaf==1?door.abilities():stocks.table());
        const auto choices=[&](Rect r){
            lines(84+leaf,r,1,int(offered.size()),int(menu.cursor()),true,[&](int i,Rect cell){
                const int one=offered[std::size_t(i)];
                if(one<0){put("Take out",cell);return;}
                labelled(cell,-1,menu.named(table,one,"-"),leaf==2?std::to_string(stocks.held(c,one)):"",ink);
            });
        };
        std::optional<Worth> after;
        if(const auto tried=menu.tried())try{after=rules.worth(*tried);}catch(const std::exception&){}
        const auto numbers=[&](Rect r){stats(r,worth(person),after?&*after:nullptr);};
        Rect at=body;
        const int statsW=std::min(std::max(statsWidth()+4,small?0:W*32/100),W/2),statRows=int(rules.values().size());
        if(small&&!open)page(at);
        else if(tall){
            who(cut(at,stripHeight()));
            const int h=std::min(statRows*row+8,at[3]*40/100);
            numbers({at[0],at[1]+at[3]-h,at[2],h});at[3]-=h;
            if(open)choices(at);else page(at);
        }else if(plan==2&&!small){
            Rect left=split(at,statsW);
            who(cut(left,std::max(stripHeight(),3*s.step+14)));numbers(left);
            if(open)choices(at);else page(at);
        }else{
            if(!small)who(cut(at,stripHeight()));
            Rect left=split(at,W-statsW);
            numbers(at);
            if(open)choices(left);else page(left);
        }
        const auto words=[&]()->std::string{
            if(open)return menu.cursor()<offered.size()&&offered[menu.cursor()]>=0?menu.help(table,offered[menu.cursor()]):"Take it out.";
            if(part>=count)return {};
            if(leaf==0){
                const int with=guardians->with(game,beings[std::size_t(part)]);
                return with<0?"Goes with nobody. It opens places and brings abilities.":with==person?"Goes with "+name(with)+". Choose it again to part them.":"Goes with "+name(with)+".";
            }
            if(leaf==1)return set(part)<0?(std::size_t(part)<slots.commands?"A command of battle.":"An ability."):menu.help(table,set(part));
            const int place=places[std::size_t(part)];
            if(place<0)return "Every spell that helps is put somewhere, the most for this first.";
            return c.junctions[std::size_t(place)]<0?"No spell stands here.":menu.help(table,c.junctions[std::size_t(place)]);
        }();
        describe(!menu.said().empty()?menu.said():words);
    }
    void beings(){
        const auto& door=*rules.guardians();
        const auto all=menu.guardians();
        const bool open=menu.listOpen();
        const int part=int(menu.line());
        const int one=part<int(all.size())?all[std::size_t(part)]:-1;
        header("GF",{},small&&open&&one>=0?being(one):"");
        const auto life=[&](int g){return std::to_string(game.guardians[std::size_t(g)].hp)+slash+std::to_string(door.hpMost(game,g));};
        const auto list_=[&](Rect r){
            if(open)parked=part;
            lines(91,r,1,int(all.size()),part,!open,[&](int i,Rect cell){
                const int g=all[std::size_t(i)];
                labelled(cell,-1,being(g),life(g),open&&i==part?accent:game.guardians[std::size_t(g)].hp?ink:danger);
            });
            if(all.empty())put("There is no guardian yet.",{r[0]+pad+(small?0:hand),r[1]+4,r[2]-2*pad-(small?0:hand),row},0,dim);
        };
        const auto known=one<0?std::vector<Learnable>{}:door.list(game,one);
        const int learns=one<0?-1:game.guardians[std::size_t(one)].learning;
        const auto called=[&](int ability){return menu.named(door.abilities(),ability,"Ability");};
        const auto points=[&](int ability){return std::to_string(door.gathered(game,one,ability))+slash+std::to_string(door.price(ability));};
        const auto abilities=[&](Rect r){
            lines(open?92:93,r,!small&&!tall&&r[2]>=2*(wide("MMMMMMMMMMMMMM")+hand+wide("255/255")+pad)?2:1,int(known.size()),open?int(menu.cursor()):0,open,[&](int i,Rect cell){
                const auto& a=known[std::size_t(i)];
                labelled(cell,-1,called(a.ability),a.known?"":points(a.ability),a.known?ink:a.ability==learns?accent:dim);
            });
            if(known.empty())put("It knows nothing yet.",{r[0]+pad+(small?0:hand),r[1]+4,r[2]-2*pad-(small?0:hand),row},0,dim);
        };
        std::vector<Side> facts;
        if(one>=0){
            const auto& g=game.guardians[std::size_t(one)];
            const int level=door.level(one,g.experience),with=door.with(game,one);
            facts={{"Level",std::to_string(level)},{"HP",life(one),g.hp?ink:danger},{"Experience",std::to_string(g.experience)}};
            if(level<door.topLevel())facts.push_back({"Next level",std::to_string(door.experience(one,level)-g.experience)});
            facts.push_back({"With",with<0?"nobody":name(with),with<0?dim:ink});
        }
        const auto about=[&](Rect r){window(r);pairs(in(r),facts);};
        Rect at=body;
        const int factsH=int(std::max<std::size_t>(4,facts.size()))*std::min(row,24)+10;
        if(small){if(open)abilities(at);else list_(at);}
        else if(tall){list_(cut(at,at[3]*38/100));about(cut(at,factsH));abilities(at);}
        else{list_(split(at,W*42/100));about(cut(at,factsH));abilities(at);}
        const int pointed=open&&menu.cursor()<known.size()?known[menu.cursor()].ability:-1;
        const auto words=pointed>=0?menu.help(door.abilities(),pointed):std::string();
        describe(!menu.said().empty()?menu.said():pointed>=0?(words.empty()?called(pointed):words):one<0?std::string():
            learns>=0&&!game.guardians[std::size_t(one)].knows[std::size_t(learns)]?"It learns "+called(learns)+", "+points(learns)+".":"Choose it to say what it learns.");
    }

    // --- Equipment --------------------------------------------------------------
    std::string valueName(std::size_t i)const{const auto& v=rules.values()[i];return (v.holds!=Holds::nothing?"Max ":"")+Menu::word(v.name);}
    int statsWidth()const{
        int label=0;
        for(std::size_t i=0;i<rules.values().size();++i)label=std::max(label,wide(valueName(i)));
        return label+2*wide("9999")+wide(">")+3*8+2*pad;
    }
    // Every value the rules bring, and what a change would make of them. With
    // no room for all, those that change come first.
    void stats(Rect r,const Worth* now,const Worth* after,int socketsNow=-1,int socketsAfter=-1){
        window(r);
        if(!now)return;
        struct Row {std::string label;int was,is;};
        std::vector<Row> rows;
        for(std::size_t i=0;i<rules.values().size();++i)rows.push_back({valueName(i),now->values[i],after?after->values[i]:now->values[i]});
        if(socketsNow>=0)rows.push_back({"Sockets",socketsNow,after?socketsAfter:socketsNow});
        const auto w=statsWidth();
        const int two=r[2]>=2*w+12&&(r[3]-8)/std::max(1,int(rows.size()))<s.step?2:1,fit=std::max(1,(r[3]-8)/std::max(1,s.line))*two;
        if(int(rows.size())>fit){
            std::stable_partition(rows.begin(),rows.end(),[](const Row& e){return e.was!=e.is;});
            rows.resize(std::size_t(fit));
        }
        const int count=int(rows.size()),down=(count+two-1)/two;
        const int h=std::min(row,(r[3]-8)/std::max(1,down)),columnW=(r[2]-2*pad)/two,number=wide("9999"),arrow=wide(">")+12;
        for(int i=0;i<count;++i){
            const auto& e=rows[std::size_t(i)];
            const int x=r[0]+pad+(i/down)*columnW,y=r[1]+4+(i%down)*h,end=x+std::min(columnW-(two>1?12:0),std::max(w-2*pad,190));
            put(e.label,{x,y,end-x,h},0,detail);
            put(std::to_string(e.was),{x,y,end-x-number-arrow,h},4);
            if(!after)continue;
            const auto color=e.is==e.was?ink:e.is>e.was?better:worse;
            put(">",{end-number-arrow,y,arrow,h},2,e.is==e.was?dim:color);put(std::to_string(e.is),{end-number-8,y,number+8,h},4,color);
        }
    }
    void equipment(){
        const int person=menu.character();
        const auto& places=rules.equipment()->places();
        const auto& c=game.characters[std::size_t(person)];
        const bool open=menu.listOpen();
        // The place whose list is open; the model keeps it while the cursor is in the list.
        const int part=int(menu.line());
        const auto& door=*rules.equipment();
        const bool inBar=menu.inBar()&&menu.arranges();
        std::vector<Entry> entries;
        if(menu.arranges()){
            using Act=Menu::WearAct;
            const auto focus=[&](Act act){return inBar&&menu.wearAct()==act;};
            entries.push_back({"Optimize","",pageStrongestKey,!open,focus(Act::strongest)});
            entries.push_back({"Remove all","",pageNothingKey,!open,focus(Act::nothing)});
            entries.push_back({"Sort: "+menu.wearOrder(),"Sort",pageOrderKey,true,focus(Act::order)});
        }
        header("Equipment",entries,small?name(person):memberHint());
        int partW=0;
        for(const auto& place:places)partW=std::max(partW,wide(Menu::word(place.name))+10);
        const auto slots=[&](Rect r,int rowH){
            const bool labels=r[2]-hand-10-partW>=wide("MMMMMMMMMMMM");
            if(open)parked=part;
            list(51,r,1,int(places.size()),part,!open&&!inBar,[&](int i,Rect cell){
                if(!open)p.members.push_back({i,{cell[0]-s.handTip-2,cell[1],cell[2]+s.handTip+6,cell[3]}});
                const int worn=c.worn[std::size_t(i)];
                const bool closed=!door.closed(c,std::size_t(i)).empty();
                if(labels||worn<0){put(Menu::word(places[std::size_t(i)].name),cell,0,closed?dim:detail);const int w=labels?partW:wide(Menu::word(places[std::size_t(i)].name))+10;cell[0]+=w;cell[2]-=w;}
                labelled(cell,-1,menu.named(places[std::size_t(i)].table,worn,wide("(nothing)")<=cell[2]?"(nothing)":"-"),"",worn<0||closed?dim:open&&i==part?accent:ink);
            },rowH);
        };
        const auto offered=open?menu.offered():menu.offers();
        const auto& table=places[std::size_t(part)].table;
        const auto choices=[&](Rect r){
            int widest=0;
            for(int row:offered)widest=std::max(widest,wide(menu.named(table,row,"Remove")));
            lines(open?52:53,r,1,int(offered.size()),open?int(menu.cursor()):0,open,[&](int i,Rect cell){
                const int row=offered[std::size_t(i)],held=row>=0&&rules.bag()?rules.bag()->count(game,rules.bag()->number(table,row)):0;
                cell[2]=std::min(cell[2],std::max(260,widest+wide("999")+16));
                labelled(cell,-1,menu.named(table,row,"Remove"),held?std::to_string(held):"",open?ink:dim);
            });
            if(offered.empty())put("Nothing fits here.",{r[0]+pad+(small?0:hand),r[1]+4,r[2]-2*pad-(small?0:hand),row},0,dim);
        };
        // What the pointed-at one would do, reckoned by the rules on a copy.
        const int chosen=open&&menu.cursor()<offered.size()?offered[menu.cursor()]:-1;
        std::optional<Worth> after;
        std::string refused;
        const auto socketsOf=[&](const Character& of){return rules.sockets()?int(rules.sockets()->sockets(of).size()):-1;};
        const int socketsNow=socketsOf(c);
        int socketsAfter=socketsNow;
        if(open&&!offered.empty()){
            Game tried=game;
            refused=rules.wear(tried,person,std::size_t(part),chosen);
            if(refused.empty())try{after=rules.worth(tried,person);socketsAfter=socketsOf(tried.characters[std::size_t(person)]);}
                catch(const std::exception& error){refused=error.what();}
        }
        const auto numbers=[&](Rect r){stats(r,worth(person),after?&*after:nullptr,socketsNow,socketsAfter);};
        Rect at=body;
        const int statsW=std::min(std::max(statsWidth()+4,small?0:W*32/100),W/2),kept=int(places.size())*row+8;
        const int statRows=int(rules.values().size())+(socketsNow>=0?1:0);
        if(plan==0){
            if(!small)who(cut(at,stripHeight()));
            if(tall){const int h=std::min(statRows*row+8,at[3]*45/100);numbers({at[0],at[1]+at[3]-h,at[2],h});at[3]-=h;}
            Rect left=tall?at:split(at,W-statsW);
            if(!tall)numbers(at);
            if(open)choices(left);else slots(left,std::min(tall?52:38,(left[3]-8)/std::max(1,int(places.size()))));
        }else if(plan==1){
            // The places stay in view above the list.
            if(tall){who(cut(at,stripHeight()));slots(cut(at,kept),0);numbers(cut(at,std::min(statRows*row+8,at[3]*45/100)));choices(at);}
            else{Rect left=split(at,W-statsW);if(!small)who(cut(at,stripHeight()));numbers(at);slots(cut(left,kept),0);choices(left);}
        }else{
            Rect left=split(at,tall?std::max(leftColumn(),statsW):statsW);
            if(tall||!small)who(cut(left,std::max(stripHeight(),3*s.step+14)));
            numbers(left);slots(cut(at,kept),0);choices(at);
        }
        const int about=open?chosen:c.worn[std::size_t(part)];
        const auto words=menu.help(table,about);
        constexpr std::array<const char*,3> acts{"Equip the strongest equipment in the bag.","Remove all equipment.","Change the order of the list."};
        describe(!menu.said().empty()?menu.said():inBar?acts[std::size_t(menu.wearAct())]:!refused.empty()?refused:!words.empty()?words:open&&chosen<0?"Take this off.":about<0?"Nothing is worn here.":"");
    }

    // --- Stones in sockets --------------------------------------------------------
    std::string levelOf(const Stone& stone)const{
        const int at=rules.stones()->level(stone.kind,stone.points),most=rules.stones()->levels(stone.kind);
        return at>=most?"Master":std::to_string(at)+"/"+std::to_string(most);
    }
    void stones(){
        const int person=menu.character();
        const auto& c=game.characters[std::size_t(person)];
        const auto all=menu.sockets();
        const bool open=menu.listOpen();
        const int part=int(menu.line());
        const std::string table(rules.stones()->table());
        header(Menu::word(menu.page()),{},small?name(person):memberHint());
        const auto places=rules.equipment()?rules.equipment()->places():std::vector<Place>{};
        std::vector<std::string> labels;
        std::vector<int> counted(places.size(),0);
        int labelW=0;
        for(const auto& [_,socket]:all){
            labels.push_back(Menu::word(places[std::size_t(socket.place)].name)+" "+std::to_string(++counted[std::size_t(socket.place)]));
            labelW=std::max(labelW,wide(labels.back())+18);
        }
        const auto called=[&](const Stone& stone){return menu.named(table,stone.kind,Menu::word(table));};
        const auto worn=[&](Rect r){
            const bool named=r[2]-hand-labelW>=wide("MMMMMMMMMMMMMM");
            if(open)parked=part;
            lines(61,r,1,int(all.size()),part,!open,[&](int i,Rect cell){
                const auto& socket=all[std::size_t(i)].second;
                const auto& stone=c.stones[std::size_t(all[std::size_t(i)].first)];
                // Two joined sockets: a line from one to the other.
                if(socket.partner>=0){
                    const int middle=cell[1]+cell[3]/2;
                    const bool upper=socket.partner>i;
                    p.fills.push_back({{cell[0]+1,upper?middle:cell[1],2,upper?cell[1]+cell[3]-middle:middle-cell[1]+2},detail});
                    p.fills.push_back({{cell[0]+1,middle,5,2},detail});
                }
                cell[0]+=9;cell[2]-=9;
                if(named){put(labels[std::size_t(i)],cell,0,detail);cell[0]+=labelW-9;cell[2]-=labelW-9;}
                if(stone.kind<0)put("-",cell,0,dim);
                else labelled(cell,-1,called(stone),levelOf(stone),open&&i==part?accent:ink);
            });
            if(all.empty())put("Nothing worn has a socket.",{r[0]+pad+(small?0:hand),r[1]+4,r[2]-2*pad-(small?0:hand),row},0,dim);
        };
        const auto offered=open?menu.offered():all.empty()?std::vector<int>{}:menu.offers();
        const auto stock=[&](Rect r){
            lines(open?62:63,r,1,int(offered.size()),open?int(menu.cursor()):0,open,[&](int i,Rect cell){
                const int place=offered[std::size_t(i)];
                if(place<0){put("Take out",cell,0,open?ink:dim);return;}
                const auto& stone=game.stock[std::size_t(place)];
                labelled(cell,-1,called(stone),levelOf(stone),open?ink:dim);
            });
        };
        Rect at=body;
        if(small){if(open)stock(at);else worn(at);}
        else if(tall){who(cut(at,stripHeight()));worn(cut(at,std::min(at[3]*55/100,std::max(3,int(all.size()))*std::max(row,s.finger)+8)));stock(at);}
        else if(plan==2){Rect left=split(at,W*54/100);who(cut(left,stripHeight()));worn(left);stock(at);}
        else{who(cut(at,stripHeight()));worn(split(at,W*56/100));stock(at);}
        const auto kind=[&]{
            if(open)return menu.cursor()<offered.size()&&offered[menu.cursor()]>=0?game.stock[std::size_t(offered[menu.cursor()])].kind:-1;
            return part<int(all.size())?c.stones[std::size_t(all[std::size_t(part)].first)].kind:-1;
        }();
        const auto words=menu.help(table,kind);
        const bool byHand=!open&&kind>=0&&menu.cheat("everything")&&!s.pointer;
        describe(!menu.said().empty()?menu.said():words+(byHand?(words.empty()?"":"  ")+std::string("{level}: level"):""));
    }

    // --- Jobs --------------------------------------------------------------------
    // As Dimensions' own page: what to do in the bar, the jobs four beside each other with the character dressed for each,
    // then what the job would make of them and what its levels teach.
    void jobs(){
        const int person=menu.character();
        const auto& door=*rules.jobs();
        const auto& c=game.characters[std::size_t(person)];
        const auto all=menu.jobs();
        const bool open=menu.listOpen(),raising=menu.jobAct()==Menu::JobAct::raise,looking=open&&!raising,bar_=menu.inBar();
        const int wanted=menu.job();
        const std::string jp=door.raises().empty()?std::string():std::string(door.raises())+" "+std::to_string(c.jobPoints);
        std::vector<Entry> entries;
        if(looking&&s.pointer)entries.push_back({"Take this job","Take",pageAcceptKey,true,false,true});
        else{
            entries.push_back({"Change Job","Change",pageChangeKey,true,bar_&&!raising,!bar_&&!raising});
            if(!door.raises().empty())entries.push_back({"Raise Job Level Cap","Raise cap",pageRaiseKey,true,bar_&&raising,!bar_&&raising});
        }
        if(looking)dressed_=std::pair(person,wanted);
        header(tall&&W<430?std::string():std::string("Jobs"),entries,small?name(person)+(jp.empty()?"":"  "+jp):memberHint());
        Rect at=body;
        const int most=std::min(portraitMost,tall?64:H/5-8);
        // The cell's picture: as large as the largest of all the jobs, so that the columns stand in line.
        int pictureW=0,pictureH=0;
        if(art.picture&&s.sprites)for(const int id:all)if(const auto* shown=art.picture(person,id,portraitMost,most,Condition::well)){pictureW=std::max(pictureW,shown->width);pictureH=std::max(pictureH,shown->height);}
        int called=0;
        for(const int id:all)called=std::max(called,wide(jobName(id)));
        std::vector<Side> side;
        if(auto t=jobLevel(person,c.job);!t.empty())side.push_back({"Job level",std::move(t)});
        if(!jp.empty())side.push_back({std::string(door.raises()),std::to_string(c.jobPoints)});
        const auto who_=[&]{
            if(small)return;
            const int column=std::min(leftColumn(),W-4*(s.handBody+pictureW+10+called)-10);
            if(plan==2&&!tall&&column>=wide("MMMMMMMMMMMMMM")){Rect left=split(at,column);who(cut(left,std::max(stripHeight(),3*s.step+18)),side);window(left);}
            else who(cut(at,stripHeight()),side);
        };
        who_();
        const auto words=wanted>=0?menu.help(door.table(),wanted):std::string();
        if(looking){look(at,person,wanted);describe(!menu.said().empty()?menu.said():!words.empty()?words:"{horizontal}: turn the page");return;}
        const int count=int(all.size()),rows=std::max(1,(count+3)/4),fit=(at[3]-8)/std::max(rows,small?1:5);
        const int cellW=(at[2]-6)/4-s.handBody+s.handTip; // names beside the pictures, below them, or neither
        const bool above=tall&&pictureW,beside=!above&&pictureW&&cellW>=pictureW+4+called&&(!small||fit>=pictureH);
        const bool bare=!above&&!beside&&pictureW&&called>cellW-s.handTip-1;
        const int least=above?pictureH+2*s.step+6:beside||bare?std::max(pictureH,2*s.step+2):2*s.step+2,cellH=std::max(least,std::min(fit,tall?84:54));
        if(bar_||open)parked=int(menu.line());
        list(81,at,4,count,int(menu.line()),!bar_&&!open,[&](int i,Rect cell){
            const int id=all[std::size_t(i)];
            cell[0]-=s.handTip;cell[2]+=s.handTip+4; // the picture stands under the hand
            if(!open)p.members.push_back({i,{cell[0]-2,cell[1],cell[2],cell[3]}});
            if(above||beside||bare)if(const auto* shown=art.picture(person,id,portraitMost,most,Condition::well)){
                const Rect r{cell[0],cell[1]+(above?1:0),pictureW,above?pictureH:cell[3]};
                draw(*shown,r[0]+(r[2]-shown->width)/2,above?r[1]+r[3]-shown->height:r[1]+(r[3]-shown->height)/2);
            }
            const int x=cell[0]+(beside||bare?pictureW+4:above?2:s.handTip+2),room=std::min(cell[0]+cell[2]+(beside?0:s.handBody-2),at[0]+at[2]-2)-x,y=above?cell[1]+cell[3]-2*s.step-4:cell[1]+(cell[3]-2*s.step)/2;
            const auto level=jobLevel(person,id);
            const bool current=id==c.job;
            if(bare){put(level.substr(0,level.find_first_of(" /")),{x,cell[1],room,cell[3]},0,current?accent:ink);return;}
            put(jobName(id),{x,y,room,s.step},0,current?accent:ink);
            if(!level.empty()){const auto& state=c.jobs[std::size_t(id)];put("LV "+std::to_string(state.level)+"/"+std::to_string(state.most),{x,y+s.step,room,s.step},0,detail);}
        },cellH,false);
        if(open)p.lists.push_back(at); // it is still a list behind the question: its names stand still
        if(!count)put("No jobs for this character.",{at[0]+pad,at[1]+6,at[2]-2*pad,row},0,dim);
        describe(!menu.said().empty()?menu.said():!bar_&&!words.empty()?(small||bare?jobName(wanted)+": ":"")+words:
            raising?"Spend "+std::string(door.raises())+" to raise how far a job can be mastered.":"Change this character's job.");
        if(open){
            confirm("Spend 1 "+std::string(door.raises())+" to raise "+jobName(wanted)+"'s cap?",{"Yes","No"},int(menu.cursor()),true);
            for(std::size_t i=0;i<p.answers.size();++i)p.members.push_back({int(i),p.answers[i]});
        }
    }
    // --- Abilities in cells ----------------------------------------------------------
    // As Dimensions' own page: what the job brings and the cells, and beside them what can be set, with what each costs.
    void cells(){
        const int person=menu.character();
        const auto& door=*rules.cells();
        const auto& c=game.characters[std::size_t(person)];
        const auto all=menu.cells();
        const bool open=menu.listOpen();
        const int line=int(menu.line());
        using Kind=CellsDoor::Place::Kind;
        const auto called=[&](int ability){return menu.named(door.table(),ability,"Ability");};
        const auto order="Sort: "+std::string(door.orders()[std::size_t(menu.cellOrder())]);
        const auto hint=s.pointer?std::string():keys("{order}: "+order);
        header("Abilities",s.pointer?std::vector<Entry>{{order,"Sort",pageOrderKey}}:std::vector<Entry>{},small?name(person):hint+(menu.members().size()>1&&!open?"   "+memberHint():""));
        const auto offered=open?menu.offered():door.offers(c,menu.cellOrder());
        const auto set=[&](Rect r){
            if(open)parked=line;
            const int count=int(all.size());
            list(91,r,1,count,line,!open,[&](int i,Rect cell){
                const auto& place=all[std::size_t(i)];
                if(!open&&place.kind!=Kind::covered)p.members.push_back({i,{cell[0]-s.handTip-2,cell[1],cell[2]+s.handTip+6,cell[3]}});
                const bool fixed=place.kind==Kind::fixed;
                const auto label=place.kind==Kind::covered?std::string("  |"):place.ability<0?std::string("Empty"):called(place.ability);
                put(label,cell,0,fixed?accent:place.ability<0?dim:open&&i==line?accent:ink);
                if(fixed&&wide(label)+wide("Innate")+12<=cell[2])put("Innate",cell,4,detail);
            },std::min(row,std::max(s.line+2,(r[3]-8)/std::max(1,count))));
            if(all.empty())put("No abilities or cells.",{r[0]+pad+(small?0:hand),r[1]+4,r[2]-2*pad-(small?0:hand),row},0,dim);
        };
        const auto choices=[&](Rect r){ // before a cell is opened the list shows what there is to set
            int widest=0;
            for(const int ability:offered)widest=std::max(widest,wide(ability<0?"Remove":called(ability)));
            lines(open?92:93,r,1,int(offered.size()),open?int(menu.cursor()):0,open,[&](int i,Rect cell){
                const int ability=offered[std::size_t(i)],cost=ability<0?0:door.cost(ability);
                cell[2]=std::min(cell[2],std::max(260,widest+wide("9 cells")+16));
                const auto words=std::to_string(cost)+(cost==1?" cell":" cells");
                labelled(cell,-1,ability<0?"Remove":called(ability),ability<0?"":wide(called(ability))+wide(words)+10<=cell[2]?words:std::to_string(cost),!open||(ability>=0&&door.active(c,ability))?dim:ink);
            });
            if(offered.empty())put("Nothing to set yet.",{r[0]+pad+(small?0:hand),r[1]+4,r[2]-2*pad-(small?0:hand),row},0,dim);
        };
        Rect at=body;
        const int need=hand+wide("MMMMMMMMMMMMMMMMMM")+pad+16,height=std::max(5,int(all.size()))*row+8;
        if(small){
            if(2*need<=W){Rect left=split(at,W/2);if(plan==1){choices(left);set(at);}else{set(left);choices(at);}}
            else if(open)choices(at);else set(at);
        }else if(plan==0){
            who(cut(at,stripHeight()));
            if(tall)set(cut(at,height));else set(split(at,W*46/100));
            choices(at);
        }else if(plan==1){
            if(tall){who(cut(at,stripHeight()));set(cut(at,height));choices(at);}
            else{choices(split(at,W*54/100));who(cut(at,stripHeight()));set(at);}
        }else{
            Rect left=split(at,std::max(leftColumn(),std::min(need+20,W/2)));
            who(cut(left,std::max(stripHeight(),3*s.step+18)));set(left);choices(at);
        }
        const int about=open?menu.cursor()<offered.size()?offered[menu.cursor()]:-1:line<int(all.size())?all[std::size_t(line)].ability:-1;
        const auto words=about>=0?menu.help(door.table(),about):std::string();
        describe(!menu.said().empty()?menu.said():!words.empty()?words:open?"Leave this cell empty.":"Choose a cell to set or remove an ability.");
    }
    // What a job would make of somebody, reckoned by the rules on a copy, beside what its levels teach; where there is no room for both a leaf each.
    void look(Rect at,int person,int wanted){
        const auto& door=*rules.jobs();
        const auto& c=game.characters[std::size_t(person)];
        const bool second=menu.leaf()==1;
        window(at);
        const Rect top{at[0]+pad,at[1]+3,at[2]-2*pad,s.step+(small?4:10)};
        put(jobName(wanted),top,0,accent);
        if(auto t=jobLevel(person,wanted);!t.empty())put("Job level "+t,top,4,detail);
        at[1]+=top[3]+3;at[3]-=top[3]+3;
        const int values=int(rules.values().size());
        const bool below=tall&&at[3]>=values*row+12*s.step,both=below||(!small&&!tall&&at[2]>=statsWidth()+wide("MMMMMMMMMMMMMMMMMMMM")+60);
        if(both||!second){
            Game tried=game;
            std::optional<Worth> after;
            // Both as the job by itself makes them: what is worn and set goes with the old one.
            std::optional<Worth> now;
            if(rules.change(tried,person,wanted).empty())try{
                now=rules.worth(rules.bare(c));after=rules.worth(rules.bare(tried.characters[std::size_t(person)]));
            }catch(const std::exception&){}
            Rect r=below?cut(at,values*row+14):both?split(at,std::max(statsWidth()+12,at[2]*34/100)):at;
            const auto keep=p.windows.size();
            stats(r,now?&*now:worth(person),after?&*after:nullptr);
            p.windows.resize(keep); // it stands in the page's own window
        }
        if(!both&&!second)return;
        std::vector<std::pair<int,std::string>> taught;
        for(const auto& lesson:door.lessons(wanted))if(auto what=menu.taught(lesson);!what.empty())taught.push_back({lesson.level,std::move(what)});
        if(taught.empty()){put("This job has no levels.",{at[0]+pad,at[1]+4,at[2]-2*pad,row},0,dim);return;}
        const int count=int(taught.size()),number=wide("99"),reached=std::size_t(wanted)<c.jobs.size()?c.jobs[std::size_t(wanted)].level:0;
        const int columns=(at[3]-6)/count<s.line+2&&count>1?2:1,rows=(count+columns-1)/columns,h=std::min(row,(at[3]-6)/rows),columnW=(at[2]-2*pad)/columns;
        for(int k=0;k<count;++k){
            const auto& [level,what]=taught[std::size_t(k)];
            const Rect cell{at[0]+pad+(k/rows)*columnW,at[1]+4+(k%rows)*h,columnW-6,h};
            const auto color=level<=reached?ink:dim;
            put(std::to_string(level),{cell[0],cell[1],number,h},4,color);put(what,{cell[0]+number+8,cell[1],cell[2]-number-8,h},0,color);
        }
    }

    // --- Abilities ---------------------------------------------------------------
    // What the character can learn, in the game's order: a full mark is set, an empty one can be; at the right what setting takes,
    // or how far the learning is. What is left to set with stands beside the character.
    void abilities(){
        const int person=menu.character();
        const auto& door=*rules.abilities();
        const auto all=menu.learnables();
        const auto* w=worth(person);
        const auto currency=Menu::word(std::string(door.currency()));
        const int most=w?w->values[std::size_t(rules.values().find(door.currency()))]:0,left=menu.freeCurrency();
        const auto stock=std::to_string(left)+slash+std::to_string(most);
        header("Abilities",{},small?name(person)+"  "+currency+" "+stock:memberHint());
        Rect at=body;
        std::vector<Side> side{{currency,stock,left?ink:weak}};
        for(auto& e:life(person))side.push_back(std::move(e));
        if(!small){
            if(plan==2&&!tall){Rect column=split(at,leftColumn()+20);who(cut(column,std::max(stripHeight(),3*s.step+18)),side);window(column);}
            else who(cut(at,stripHeight()),side);
        }
        const int cursor=int(menu.line());
        const auto called=[&](const OwnAbility& a){return menu.named(a.table,a.row,"Ability");};
        const auto points=[&](const OwnAbility& a){return std::to_string(a.points)+slash+std::to_string(a.need);};
        int widest=0;
        for(const auto& [_,a]:all)widest=std::max(widest,wide(called(a)));
        lines(91,at,2,int(all.size()),cursor,true,[&](int i,Rect c){
            const auto& a=all[std::size_t(i)].second;
            c[2]=std::min(c[2],std::max(220,widest+wide("999/999")+30));
            if(a.settable){
                const int y=c[1]+(c[3]-7)/2;
                const auto color=a.set?accent:a.here()?detail:dim;
                if(a.set)p.fills.push_back({{c[0]+1,y,7,7},color});
                else for(const Rect edge:{Rect{c[0]+1,y,7,1},Rect{c[0]+1,y+6,7,1},Rect{c[0]+1,y+1,1,5},Rect{c[0]+7,y+1,1,5}})p.fills.push_back({edge,color});
            }
            c[0]+=13;c[2]-=13;
            labelled(c,-1,called(a),a.learnt?a.settable?std::to_string(a.cost):std::string():points(a),a.set?accent:a.here()?ink:dim);
        });
        if(all.empty())put("There is nothing to learn.",{at[0]+pad+(small?0:hand),at[1]+row,at[2]-2*pad-(small?0:hand),row},0,dim);
        std::string words;
        if(cursor<int(all.size())){
            const auto& a=all[std::size_t(cursor)].second;
            const auto& worn=game.characters[std::size_t(person)].worn;
            words=menu.help(a.table,a.row);
            std::string more=a.settable?currency+" "+std::to_string(a.cost):std::string();
            if(!a.learnt){
                more+=(more.empty()?"":", ")+std::string(door.gathers())+" "+points(a);
                for(const auto place:a.given)more+=(place==a.given.front()?" from ":" and ")+menu.named(rules.equipment()->places()[place].table,worn[place],"something worn");
            }
            if(a.need>0&&menu.cheat("everything")&&!s.pointer)more+=(more.empty()?"":", ")+std::string("{level}: forget, learn");
            if(!more.empty())words+=words.empty()?more:"  ("+more+")";
        }
        describe(!menu.said().empty()?menu.said():words);
    }

    // --- Status ---------------------------------------------------------------
    void status(){
        const int person=menu.character();
        const auto& c=game.characters[std::size_t(person)];
        const auto* w=worth(person);
        if(menu.leaf()==2){shares();return;}
        const bool second=menu.leaf()==1;
        const auto hint=keys("{horizontal}: page")+(menu.members().size()>1?"   "+keys("{members}: character"):"");
        header("Status",s.pointer?std::vector<Entry>{{"Page","",pageLeafKey}}:std::vector<Entry>{},s.pointer?"":hint,false);
        Rect at=body;
        const int most=tall?40:small?row+2:28;
        const auto& values=rules.values();
        if(!second){
            std::vector<Side> growth,other;
            if(const auto* levels=rules.levels()){
                growth.push_back({"Level",std::to_string(c.level)});
                growth.push_back({"Experience",std::to_string(c.experience)});
                if(c.level<levels->topLevel()){
                    const auto all=levels->experience(c.row,c.level);
                    growth.push_back({"Next level",std::to_string(all>c.experience?all-c.experience:0)});
                }
            }
            if(auto t=job(person);!t.empty())growth.insert(growth.begin(),{"Job",std::move(t)});
            if(const auto* door=rules.jobs()){
                if(auto t=jobLevel(person,c.job);!t.empty()){
                    const auto& state=c.jobs[std::size_t(c.job)];
                    growth.push_back({"Job level",std::move(t)});
                    growth.push_back({std::string(door->gathers()),state.level<state.most?std::to_string(state.points)+slash+std::to_string(door->cost(c.job,state.level)):"-"});
                }
                if(!door->raises().empty())growth.push_back({std::string(door->raises()),std::to_string(c.jobPoints)});
                if(const int cells=door->slots(c))growth.push_back({"Ability cells",std::to_string(cells)});
            }
            if(const auto* limit=rules.limit()){
                growth.push_back({"Limit level",std::to_string(c.limits.level)});
                growth.push_back({"Limit gauge",gauge(c)});
            }
            if(const int orders=rules.choices().magicOrder;orders>1)
                growth.push_back({s.pointer?"Spell order":keys("Spell order {order}"),std::to_string(game.magicOrder+1)+slash+std::to_string(orders)});
            for(std::size_t i=0;w&&i<values.size();++i)if(values[i].holds==Holds::nothing)other.push_back({valueName(i),std::to_string(w->values[i])});
            who(cut(at,small?2*s.step+14:std::max(stripHeight(),3*s.step+14)));
            const auto columns=[&](Rect r,const std::vector<Side>& all){
                // As many columns as it takes for the lines to fit.
                int side=1;
                while(side<3&&int(all.size()+std::size_t(side)-1)/side*(s.line+1)>r[3])++side;
                const int gap=small?14:28,columnW=(r[2]-gap*(side-1))/side,down=(int(all.size())+side-1)/side;
                for(int i=0;i<side;++i){
                    const auto from=std::min(all.size(),std::size_t(i*down)),to=std::min(all.size(),std::size_t((i+1)*down));
                    // One height for all columns.
                    std::vector<Side> part(all.begin()+std::ptrdiff_t(from),all.begin()+std::ptrdiff_t(to));
                    pairs({r[0]+i*(columnW+gap),r[1],std::min(columnW,std::max(small?0:220,wide("MMMMMMMMMMMMMMMMMMMM"))),r[3]},part,std::min(most,r[3]/std::max(1,down)));
                }
            };
            if(!rules.levels()&&other.empty()){
                window(at);Rect r=in(at);
                if(!growth.empty())columns(cut(r,int(growth.size())*most+6),growth);
                paragraph("The rules of this game's levels and values are not built yet.",r,dim);
                return;
            }
            if(growth.empty()||other.empty()){window(at);columns(in(at),growth.empty()?other:growth);return;}
            // Beside each other each part gets its share of the width; where that would cut the names of the values, all of them share the whole page.
            if(small){
                const Rect right=in({0,at[1],W-W*42/100,at[3]});
                int side=1,need=0;
                while(side<3&&int(other.size()+std::size_t(side)-1)/side*(s.line+1)>right[3])++side;
                for(const auto& e:other)need=std::max(need,wide(e.label)+wide(e.value)+4);
                if(need>(right[2]-14*(side-1))/side){
                    auto all=growth;
                    all.insert(all.end(),other.begin(),other.end());
                    window(at);columns(in(at),all);
                    return;
                }
            }
            if(tall){Rect mid=cut(at,int(growth.size())*most+10);window(mid);columns(in(mid),growth);}
            else{Rect left=split(at,W*42/100);window(left);columns(in(left),growth);}
            window(at);columns(in(at),other);
            return;
        }
        // The second leaf: what is worn, the commands, the spells.
        const auto places=rules.equipment()?rules.equipment()->places():std::vector<Place>{};
        std::vector<Side> worn,able;
        for(std::size_t i=0;i<places.size();++i)worn.push_back({Menu::word(places[i].name),menu.named(places[i].table,c.worn[i],"-"),c.worn[i]<0?dim:ink});
        struct Known {std::string name,note;bool heading;};
        std::vector<Known> spells;
        if(w){
            for(const auto& command:w->abilities.menu)if(command)able.push_back({menu.named(w->abilities.commands,command->number,"Command"),marks(command->all,0,command->beside,0),detail,true});
            for(const auto& list:w->abilities.lists){
                bool any=false;
                if(list.on)for(const auto& spell:list.places)if(spell&&!spell->closed){
                    if(!any)spells.push_back({Menu::word(list.name),"",true});
                    any=true;
                    spells.push_back({menu.named(list.table,list.first+spell->number,Menu::word(list.name)),
                        (w->abilities.listsByCommand?std::string():marks(spell->all,spell->fourfold,spell->beside,spell->turbo))+(spell->held>=0?" "+std::to_string(spell->held):spell->cost?" "+std::to_string(spell->cost):""),false});
                }
            }
            if(!w->abilities.reactions.empty())able.push_back({"Reactions",std::to_string(w->abilities.reactions.size())});
        }
        const auto known=[&](Rect r){
            window(r);
            if(spells.empty()){put("No spells.",{r[0]+pad,r[1]+4,r[2]-2*pad,row},0,dim);return;}
            const Rect inside=in(r);
            const int columnsMost=std::max(1,inside[2]/std::max(small?96:130,wide("MMMMMMMMMMMMM")+(rules.stocks()?wide("100"):0))),h=std::clamp(inside[3]/std::max(1,(int(spells.size())+columnsMost-1)/columnsMost),s.line+1,row);
            const int down=std::max(1,inside[3]/h),columnW=inside[2]/columnsMost,room=down*columnsMost;
            const bool cutShort=int(spells.size())>room;
            for(int i=0;i<std::min(room,int(spells.size()));++i){
                const Rect cell{inside[0]+(i/down)*columnW,inside[1]+(i%down)*h,columnW-10,h};
                if(cutShort&&i==room-1){put("and "+std::to_string(int(spells.size())-i)+" more",cell,0,dim);break;}
                const auto& spell=spells[std::size_t(i)];
                if(spell.heading)put(spell.name,cell,0,accent);
                else{
                    const int noteW=spell.note.empty()?0:wide(spell.note)+4;
                    put(spell.name,{cell[0],cell[1],cell[2]-noteW,cell[3]});put(spell.note,cell,4,detail);
                }
            }
        };
        const auto block=[&](Rect r,const std::string& title,const std::vector<Side>& all,const std::string& none){
            window(r);heading(title,r);
            Rect inside{r[0]+pad,r[1]+s.step+8,r[2]-2*pad,r[3]-s.step-12};
            if(all.empty()){put(none,{inside[0],inside[1],inside[2],row},0,dim);return;}
            const int fit=std::max(1,inside[3]/(s.line+1));
            pairs(inside,{all.begin(),all.begin()+std::min<std::ptrdiff_t>(fit,std::ptrdiff_t(all.size()))});
        };
        if(!small)who(cut(at,stripHeight()));
        const int wornH=std::min(at[3]/2,std::max(1,int(worn.size()))*row+s.step+16);
        if(tall){block(cut(at,wornH),"Equipment",worn,"Nothing to wear.");block(cut(at,std::min(at[3]/2,std::max(1,int(able.size()))*row+s.step+16)),"Commands",able,"No commands.");known(at);}
        else{Rect left=split(at,W*(small?50:42)/100);block(cut(left,wornH),"Equipment",worn,"Nothing to wear.");block(left,"Commands",able,"No commands.");known(at);}
    }
    // The third leaf: elements and statuses in hundredths, where the rules reckon them so.
    void shares(){
        const int person=menu.character();
        const auto* w=worth(person);
        const auto* door=rules.junction();
        header("Status",leafEntry(),leafHint(),false);
        Rect at=body;
        if(!small)who(cut(at,stripHeight()));
        const auto block=[&](Rect r,const std::string& title,const std::vector<std::string>& names,const std::vector<int>& all,std::uint32_t with,int share){
            window(r);heading(title,r);
            // Two numbers a line: what a blow brings along, and what is kept off.
            const int number=wide("Kept off")+8;
            const Rect inside{r[0]+pad,r[1]+s.step+8,r[2]-2*pad,r[3]-s.step-12};
            const int count=int(names.size()),columns=inside[3]/std::max(1,count)<s.line+1?2:1,down=(count+columns-1)/columns,h=std::min(row,inside[3]/std::max(1,down)),gap=16,columnW=(inside[2]-gap*(columns-1))/columns;
            for(int i=0;i<count;++i){
                const Rect cell{inside[0]+(i/down)*(columnW+gap),inside[1]+(i%down)*h,columnW,h};
                const int off=i<int(all.size())?all[std::size_t(i)]:0;
                put(names[std::size_t(i)],cell,0,with>>i&1?accent:detail);
                put(std::to_string(off)+"%",cell,4,off?ink:dim);
                if(with>>i&1)put(std::to_string(share)+"%",{cell[0],cell[1],cell[2]-number,cell[3]},4,accent);
            }
            if(columns==1&&wide(title)+number+wide("Attack")+10<=inside[2]){
                const Rect top{inside[0],r[1]+4,inside[2],s.step};
                put("Kept off",top,4,detail);put("Attack",{top[0],top[1],top[2]-number,top[3]},4,detail);
            }
        };
        if(!w||!door){window(at);return;}
        const Rect left=tall?cut(at,at[3]*42/100):split(at,W/2);
        block(left,"Elements",door->elements(),w->elements,w->hitsWith,w->hitsShare);
        block(at,"Statuses",door->statuses(),w->statuses,w->gives,w->givesChance);
    }
    static std::string marks(int all,int fourfold,int beside,int turbo){
        std::string t;
        if(all)t+=" All"+(all==255?std::string():" x"+std::to_string(all));
        if(fourfold)t+=" x4";
        if(turbo)t+=" Turbo";
        if(beside)t+=" +";
        return t.empty()?t:t.substr(1);
    }

    static std::string grouped(long long v){
        auto t=std::to_string(v);
        for(int at=int(t.size())-3;at>0;at-=3)t.insert(std::size_t(at),",");
        return t;
    }

    // --- Limit breaks ---------------------------------------------------------
    std::string gauge(const Character& c)const{return std::to_string(c.limits.gauge*100/std::max(1,rules.limit()->full()))+"%";}
    void limits(){
        const int person=menu.character(),cursor=int(menu.line());
        const auto& c=game.characters[std::size_t(person)];
        const auto* door=rules.limit();
        const bool open=menu.listOpen();
        header("Limit",{},small?name(person)+"  "+gauge(c):memberHint());
        Rect at=body;
        if(!small){
            auto side=life(person);
            side.push_back({"Gauge",gauge(c),c.limits.gauge>=door->full()?better:ink});
            who(cut(at,std::max(stripHeight(),3*s.step+14)),std::move(side));
        }
        const auto levels=[&](Rect r,int rowH){
            if(open)parked=cursor;
            lines(81,r,1,door->tiers(),cursor,!open,[&](int i,Rect cell){
                const bool here=c.limits.level==i+1,any=!menu.breaks(i+1).empty();
                const auto label="Level "+std::to_string(i+1);
                labelled(cell,-1,label,here&&wide(label)+16+wide("in use")<=cell[2]?"in use":"",here?accent:any?ink:dim);
            },rowH);
        };
        const auto known=menu.breaks(cursor+1);
        const auto breaks=[&](Rect r){
            window(r);
            Rect inside=in(r);
            if(known.empty()){put("Nothing is known yet.",{inside[0],inside[1],inside[2],row},0,dim);return;}
            // Each with what it does, as far as there is room; the names come first.
            const int each=inside[3]/int(known.size()),lineH=std::min(row,each);
            for(const int n:known){
                const Rect cell=cut(inside,each);
                put(menu.named(door->table(),n,"Limit"),{cell[0],cell[1],cell[2],lineH},0,ink);
                const auto words=wrap(menu.help(door->table(),n),cell[2]-8);
                int y=cell[1]+lineH;
                if(!words.empty()&&y+int(words.size())*s.step<=cell[1]+cell[3])for(const auto& t:words){put(t,{cell[0]+8,y,cell[2]-8,s.step},0,detail);y+=s.step;}
            }
        };
        const int levelsH=door->tiers()*(tall?36:row)+8;
        if(tall){levels(cut(at,levelsH),36);breaks(at);}
        else{levels(split(at,small?W*38/100:W*36/100),0);breaks(at);}
        describe(!menu.said().empty()?menu.said():known.empty()?"The first break of a level is learned by beating enemies, the others by using it.":"Setting a level empties the gauge.");
        if(open){
            confirm("Set limit level "+std::to_string(cursor+1)+"? The gauge will be empty.",{"Set it","Leave it"},int(menu.cursor()),true);
            for(std::size_t i=0;i<p.answers.size();++i)p.members.push_back({int(i),p.answers[i]});
        }
    }

    // --- Shops ----------------------------------------------------------------
    void shops(){
        const auto& all=*rules.shops();
        const int cursor=int(menu.line());
        const auto open=menu.shops();
        header("Shops",{},small?"":std::to_string(open.size())+(open.size()==1?" shop":" shops"));
        Rect at=body;
        const auto goods=cursor<int(open.size())?all.goods(game,open[std::size_t(cursor)]):std::vector<Good>{};
        if(!small){ // what the pointed-at one sells
            const Rect r=tall?cut(at,at[3]*42/100):Rect{};
            Rect side=tall?r:split(at,W*56/100);
            if(!tall)std::swap(side,at);
            window(side);
            Rect inside=in(side);
            const int fit=std::max(1,inside[3]/s.step),many=int(goods.size()),shown=many<=fit?many:fit-1; // where they do not all fit the last line says how many more there are
            const int h=std::min(row,inside[3]/std::max(1,std::min(many,fit)));
            for(int i=0;i<shown;++i){const auto& good=goods[std::size_t(i)];labelled({inside[0],inside[1],inside[2],h},-1,menu.wareName({good}),grouped(all.price(game,good)),ink);inside[1]+=h;}
            if(shown<many)put("and "+std::to_string(many-shown)+" more",{inside[0],inside[1],inside[2],h},0,dim);
        }
        bool placed=false; // where no shop has a place of its own the name says it all
        for(std::size_t i=0;i<all.count();++i)placed=placed||!all.place(i).empty();
        lines(82,at,1,int(open.size()),cursor,true,[&](int i,Rect cell){
            const auto place=all.place(open[std::size_t(i)]),kind=all.name(open[std::size_t(i)]);
            const bool both=!place.empty()&&wide(kind)+wide(place)+20<=cell[2];
            put(place.empty()?kind:place,cell,0,place.empty()&&placed?dim:ink);
            if(both)put(kind,cell,4,detail);
        });
        describe(!menu.said().empty()?menu.said():menu.calling()?"Which shop is called?":"Which shop? In the game a person behind a counter opens it.");
    }
    void battles(){
        const auto& all=menu.battles();
        header("Battles",{},small?"":std::to_string(all.size())+(all.size()==1?" battle":" battles"));
        const int number=wide("0000")+8;
        lines(97,body,1,int(all.size()),int(menu.line()),true,[&](int i,Rect cell){
            const auto battle=all[std::size_t(i)];
            put(std::to_string(battle),{cell[0],cell[1],number,cell[3]},0,detail);
            put(rules.actions()->about(battle),{cell[0]+number,cell[1],cell[2]-number,cell[3]});
        });
        describe(!menu.said().empty()?menu.said():s.pointer?"Which battle? What it costs and brings is real; a lost one changes nothing.":"What it costs and brings is real; a lost one changes nothing. {horizontal}: ten on. {members}: a hundred on.");
    }
    void songs(){
        const auto all=menu.jukebox?menu.jukebox->songs():std::vector<Menu::Jukebox::Entry>{};
        header("Songs",{},small?"":std::to_string(all.size())+(all.size()==1?" song":" songs"));
        lines(96,body,1,int(all.size()),int(menu.line()),true,[&](int i,Rect cell){
            const auto& song=all[std::size_t(i)];
            labelled(cell,-1,song.name,song.plays?"plays":song.maps?std::to_string(song.maps)+(song.maps==1?" map":" maps"):"",song.plays?accent:ink);
        });
        const auto wrong=menu.jukebox?menu.jukebox->said():std::string();
        describe(!wrong.empty()?wrong:all.empty()?"No song of this module can be heard.":s.pointer?"Tap a song to hear it. Back: the song of the map again.":keys("{confirm}: play.   {cancel}: the song of the map again."));
    }
    void vehicles(){
        const auto all=menu.harbour?menu.harbour->vehicles():std::vector<Menu::Harbour::Entry>{};
        header("Vehicles",{},small?"":std::to_string(all.size())+(all.size()==1?" vehicle":" vehicles"));
        lines(98,body,1,int(all.size()),int(menu.line()),true,[&](int i,Rect cell){
            const auto& one=all[std::size_t(i)];
            const bool both=wide(one.name)+wide(one.where)+20<=cell[2];
            if(both)labelled(cell,-1,one.name,one.where,one.here?ink:dim);
            else put(one.name,cell,0,one.here?ink:dim);
        });
        describe(!menu.said().empty()?menu.said():s.pointer?"Which one is called? It comes to where the party can board it on this map.":keys("{confirm}: it comes to where the party can board it on this map.   {cancel}: back."));
    }
    // The change that a thing of the shop makes to somebody, by the rules themselves.
    ShopMember fitting(int who,const Good& good){
        ShopMember out;
        out.member=who;out.name=name(who);
        const auto* kind=rules.bag()->kindOf(good.number);
        const auto& places=rules.equipment()->places();
        const int thing=good.number-kind->first;
        out.mark="Can't wear";out.brief="--";out.color=dim;
        const auto* now=worth(who);
        if(!now)return out;
        for(std::size_t place=0;place<places.size();++place)if(places[place].table==kind->table){
            const auto& c=game.characters[std::size_t(who)];
            if(c.worn[place]==thing){out.mark="Worn";out.brief="E";out.color=accent;return out;}
            if(!rules.equipment()->mayWearNow(c,place,thing))continue;
            Character then=c;
            then.worn[place]=thing;
            if(rules.sockets()){
                std::vector<bool> there(then.stones.size(),false);
                for(const auto& socket:rules.sockets()->sockets(then))there[std::size_t(socket.first)]=true;
                for(std::size_t k=0;k<there.size();++k)if(!there[k])then.stones[k]=Stone{};
            }
            // The value that changes most stands for them all, but where the game's own shops go by one.
            const int only=rules.shops()->compares(good);
            int most=0;
            std::string what;
            try{
                const auto after=rules.worth(then,{game.magicOrder});
                for(std::size_t i=0;i<rules.values().size();++i)if(const int by=after.values[i]-now->values[i];only>=0?int(i)==only:rules.values()[i].holds==Holds::nothing&&std::abs(by)>std::abs(most)){most=by;what=valueName(i);}
            }catch(const std::exception&){return out;}
            const auto by=(most>0?"+":"")+std::to_string(most);
            out.mark=most>0?"Better":most<0?"Worse":"Equal";out.brief=most?by:"=";out.color=most>0?better:most<0?worse:ink;
            if(most)out.change=what+" "+by;
            if(c.worn[place]>=0)out.detail="For "+menu.named(places[place].table,c.worn[place],"what is worn");
            return out;
        }
        return out;
    }
    void shop(){
        const auto& now=menu.shopping();
        const auto all=menu.wares();
        const int cursor=int(menu.line());
        ShopPage page;
        page.title=rules.shops()->name(now.shop);page.gil=grouped(game.gil)+" gil";page.notice=menu.said();
        page.selling=now.selling;page.command=now.bar;page.cursor=cursor;page.columns=menu.columns();
        const bool makes=menu.makes();
        if(makes){page.deed="Make";page.entry="Synthesize";page.buys=false;}
        const auto held=[&](const Menu::Ware& ware)->int{
            return ware.good.stone?int(std::count_if(game.stock.begin(),game.stock.end(),[&](const Stone& stone){return stone.kind==ware.good.number;})):ware.good.spell?int(std::size_t(ware.good.number)<game.together.spells.size()&&game.together.spells[std::size_t(ware.good.number)]):rules.bag()->count(game,ware.good.number);
        };
        const auto wearable=[&](const Good& good){
            const auto* kind=good.stone||good.spell||!rules.equipment()?nullptr:rules.bag()->kindOf(good.number);
            const auto& places=rules.equipment()?rules.equipment()->places():std::vector<Place>{};
            // Where all things lie in one table it is not enough that the place takes from it: somebody has to be able to wear it.
            for(std::size_t place=0;kind&&place<places.size();++place)if(places[place].table==kind->table)
                for(const auto& c:game.characters)if(rules.equipment()->mayWear(c.row,place,good.number-kind->first))return true;
            return false;
        };
        for(const auto& ware:all){
            const auto price=menu.warePrice(ware);
            page.offers.push_back({menu.wareName(ware),std::to_string(ware.good.stone||ware.good.spell?1:ware.count),price<0?"--":grouped(price),-1,price>=0&&(now.selling||rules.shops()->ready(game,ware.good))});
            page.compares=page.compares||wearable(ware.good);
        }
        const auto* chosen=cursor<int(all.size())?&all[std::size_t(cursor)]:nullptr;
        page.hint=now.bar==0?makes?"A new thing is made out of others.":"Buy from the shop.":now.bar==1?"Sell what is in the bag.":now.bar==2?"Leave the shop.":chosen?menu.wareHelp(*chosen):"";
        if(chosen){
            page.owned=std::to_string(held(*chosen));page.item=menu.wareName(*chosen);
            page.total=grouped(std::max(0LL,menu.warePrice(*chosen))*now.quantity)+" gil";
            page.single=chosen->good.stone||chosen->good.spell;
            if(wearable(chosen->good)){ // what the characters the player knows wear of it
                int worn=0;
                const auto* kind=rules.bag()->kindOf(chosen->good.number);
                const auto& places=rules.equipment()->places();
                for(std::size_t who=0;who<game.characters.size();++who)if(who<game.known.size()&&game.known[who])
                    for(std::size_t place=0;place<places.size();++place)worn+=places[place].table==kind->table&&game.characters[who].worn[place]==chosen->good.number-kind->first;
                page.equipped=std::to_string(worn);
            }
            for(const auto& part:rules.shops()->takes(chosen->good)){
                const int there=rules.bag()->count(game,part.number),need=part.count*(now.asking?now.quantity:1);
                page.takes.push_back({menu.wareName({{false,part.number}}),std::to_string(there)+" / "+std::to_string(need),"",-1,there>=need});
            }
            if(!now.selling&&wearable(chosen->good))for(const int member:game.party)if(member>=0)page.party.push_back(fitting(member,chosen->good));
        }
        page.asking=now.asking;page.quantity=now.quantity;
        p=shopPage(page,s);
        if(now.asking)p.members.clear(); // a tap beside the question chooses nothing
        // The party's pictures: the module's own, where Dimensions' page has its faces.
        const auto faces=std::move(p.faces);
        p.faces.clear();
        for(const auto& face:faces)if(art.picture)if(const auto* picture=art.picture(face.member,jobOf(face.member),shopFaceWidth+10,shopFaceHeight,condition(face.member))) // five dots more at each side are free there
            draw(*picture,face.at[0]+shopFaceInset+(shopFaceWidth-picture->width)/2,face.at[1]+(shopFaceHeight-picture->height)/2);
    }

    // --- What the party can do; refining ------------------------------------------
    void services(){
        const auto& door=*rules.refining();
        const auto all=menu.services();
        const int cursor=int(menu.line());
        header("Ability");
        lines(93,body,2,int(all.size()),cursor,true,[&](int i,Rect c){
            put(menu.named(door.abilities(),all[std::size_t(i)].ability,"Ability"),c,0,all[std::size_t(i)].kind==Service::Kind::itself?detail:ink);
        });
        if(all.empty())put("Nothing yet.",{body[0]+pad+(small?0:hand),body[1]+4,body[2]-2*pad-(small?0:hand),row},0,dim);
        describe(!menu.said().empty()?menu.said():cursor<int(all.size())?menu.help(door.abilities(),all[std::size_t(cursor)].ability):"What the guardians learn for the whole party can be done from here.");
    }
    // Whom a page beside the party's is about, among everybody the player knows; a tap shows the next.
    void taker(Rect r){
        window(r);card(menu.character(),{r[0]+pad,r[1]+3,r[2]-2*pad,r[3]-6});
        if(s.pointer&&menu.takers().size()>1)p.commands.push_back({r,pageMemberKey});
    }
    std::string takerHint()const{return menu.takers().size()<2?std::string():small?name(menu.character()):s.pointer?std::string():keys("{members}: character");}
    void refine(){
        const auto& door=*rules.refining();
        const auto& now=menu.refining();
        const auto& all=door.recipes(now.ability);
        const auto open=menu.recipes();
        const auto* chosen=menu.recipe();
        const bool spells=menu.aboutSpells();
        const int person=menu.character(),cursor=int(menu.line()),level=door.level(game,now.ability);
        header(menu.named(door.abilities(),now.ability,"Refining"),{},spells?takerHint():"");
        Rect at=body;
        if(!small){
            if(spells)taker(cut(at,stripHeight()));
            Rect side=tall?cut(at,at[3]*46/100):split(at,W*48/100);
            if(!tall)std::swap(side,at);
            window(side);
            if(chosen){
                heading(menu.stuffName(chosen->to),side);
                Rect inside{side[0]+pad,side[1]+s.step+10,side[2]-2*pad,side[3]-s.step-15};
                std::vector<Side> what{{"Takes",std::to_string(chosen->need)+" x "+menu.stuffName(chosen->from),ink},{"Makes",std::to_string(chosen->gives)+" x "+menu.stuffName(chosen->to),ink}};
                if(chosen->level>1)what.push_back({"Guardian's level",std::to_string(level)+slash+std::to_string(chosen->level),level<chosen->level?weak:ink});
                if(chosen->to.kind==Stuff::Kind::spell)for(const int who:menu.takers())
                    what.push_back({name(who),door.room(game,chosen->to,who)?std::to_string(door.held(game,chosen->to,who)):"no place",who==person?accent:detail,true});
                else what.push_back({"Held",std::to_string(door.held(game,chosen->to,person)),ink});
                pairs(inside,what);
            }
        }
        if(now.asking)parked=cursor;
        lines(94,at,1,int(open.size()),cursor,!now.asking,[&](int i,Rect c){
            const auto& one=all[open[std::size_t(i)]];
            const int held=door.held(game,one.from,person);
            labelled(c,-1,menu.stuffName(one.from),"x"+std::to_string(held),held<one.need||level<one.level?dim:ink);
        });
        if(open.empty())put("Nothing for it.",{at[0]+pad+(small?0:hand),at[1]+4,at[2]-2*pad-(small?0:hand),row},0,dim);
        describe(!menu.said().empty()?menu.said():!chosen?"There is nothing here that it makes something of.":
            std::to_string(chosen->need)+" x "+menu.stuffName(chosen->from)+" makes "+std::to_string(chosen->gives)+" x "+menu.stuffName(chosen->to)+". "+menu.stuffHelp(chosen->to));
        if(now.asking&&chosen)amount(*chosen,now.quantity,person);
    }
    // How often: with the entries a shop's question has.
    void amount(const Recipe& recipe,int times,int person){
        const auto& door=*rules.refining();
        const int most=recipe.to.kind==Stuff::Kind::spell?rules.stocks()->most():rules.bag()->kindOf(recipe.to.number)->most;
        const int from=door.held(game,recipe.from,person),to=door.held(game,recipe.to,person);
        const auto change=[&](int a,int b){return std::to_string(a)+" > "+std::to_string(b);};
        const auto takes=menu.stuffName(recipe.from),makes=menu.stuffName(recipe.to);
        const int line=std::max(row,s.step+5),numbers=wide("100 > 100")+12;
        const int w=std::min(W-12,std::max({W*(tall?82:46)/100,std::max(wide(takes),wide(makes))+numbers+2*pad+16,wide("How often")+wide("< 100 >")+2*pad+36,s.pointer?4*(wide("Refine")+14)+2*pad+8:0}));
        std::vector<std::string> help;
        if(!s.pointer)for(const char* phrase:{"{horizontal}: 1","{vertical}: 10","{confirm}: accept","{cancel}: back"}){
            const auto t=keys(phrase);
            if(!help.empty()&&wide(help.back()+",  "+t)<=w-2*pad-8)help.back()+=",  "+t;else help.push_back(t);
        }
        const int button=tall?44:line+8,h=3*line+int(help.size())*s.step+2*pad+8+(s.pointer?button+4:0);
        const Rect r{(W-w)/2,(H-h)/2,w,h};window(r);
        p.overlays.push_back(int(p.windows.size())-1);p.overlayText=int(p.text.size());
        Rect at{r[0]+pad+4,r[1]+pad,w-2*pad-8,line};
        put(takes,{at[0],at[1],at[2]-numbers,line});put(change(from,from-times*recipe.need),at,4,detail);at[1]+=line;
        put("How often",at,0,detail);
        const int box=wide("99")+2*wide("<")+28;
        const Rect n{at[0]+at[2]-box,at[1],box,line};
        put("<",n,0,accent);put(">",n,4,accent);put(std::to_string(times),n,2);
        if(s.pointer){p.commands.push_back({{n[0]-6,n[1],box/2+6,line},0x10000U});p.commands.push_back({{n[0]+box/2,n[1],box/2+6,line},0x40000U});}
        at[1]+=line;
        put(makes,{at[0],at[1],at[2]-numbers,line},0,accent);put(change(to,std::min(most,to+times*recipe.gives)),at,4);at[1]+=line+4;
        for(const auto& t:help){put(t,{at[0],at[1],at[2],s.step},0,detail);at[1]+=s.step;}
        if(!s.pointer)return;
        struct Button {const char* text;std::uint32_t key;};
        const Button buttons[]{{"-10",0x80000U},{"+10",0x20000U},{"Refine",0x100000U},{"Back",pageBackKey}};
        const int each=at[2]/4;
        for(int i=0;i<4;++i){
            const Rect b{at[0]+i*each,at[1],each-3,button};
            window(b);p.overlays.push_back(int(p.windows.size())-1);put(buttons[i].text,b,2);p.commands.push_back({b,buttons[i].key});
        }
    }

    // --- What is worn, made into another --------------------------------------------
    void remodel(){
        const auto& door=*rules.remodel();
        const auto& place=rules.equipment()->places()[door.place()];
        const int person=menu.character(),cursor=int(menu.line());
        const auto& c=game.characters[std::size_t(person)];
        const int worn=c.worn[door.place()];
        const auto all=menu.remodels();
        const auto* chosen=cursor<int(all.size())?&all[std::size_t(cursor)]:nullptr;
        const auto called=[&](int thing){return menu.named(place.table,thing,"Nothing");};
        const auto purse=grouped(game.gil)+" gil";
        const auto part=[&](const Part& one){return menu.wareName({{false,one.number}});};
        header("Remodel",{},small?takerHint():purse+(takerHint().empty()?"":"   "+takerHint()));
        Rect at=body;
        if(!small){
            taker(cut(at,stripHeight()));
            Rect side=tall?cut(at,at[3]*50/100):split(at,W*48/100);
            if(!tall)std::swap(side,at);
            window(side);
            if(chosen){
                heading(called(chosen->row),side);
                std::vector<Side> what;
                for(const auto& one:door.parts(chosen->row)){
                    const int held=rules.bag()->count(game,one.number);
                    what.push_back({part(one),std::to_string(held)+slash+std::to_string(one.count),held<one.count?weak:ink,true});
                }
                const auto cost=door.cost(game,chosen->row);
                what.push_back({"Gil",grouped(cost),game.gil<door.gil(chosen->row)?weak:ink});
                Character then=c;
                then.worn[door.place()]=chosen->row;
                try{
                    const auto after=rules.worth(then,{game.magicOrder});
                    if(const auto* w=worth(person);w&&chosen->row!=worn)for(std::size_t v=0;v<rules.values().size();++v)if(const int was=w->values[v],is=after.values[v];was!=is)
                        what.push_back({valueName(v),std::to_string(was)+" > "+std::to_string(is),is>was?better:worse});
                }catch(const std::exception&){}
                pairs({side[0]+pad,side[1]+s.step+10,side[2]-2*pad,side[3]-s.step-15},what);
            }
        }
        if(menu.listOpen())parked=cursor;
        lines(95,at,1,int(all.size()),cursor,!menu.listOpen(),[&](int i,Rect cell){
            const auto& one=all[std::size_t(i)];
            labelled(cell,-1,called(one.row),one.row==worn?"worn":grouped(door.cost(game,one.row)),one.row==worn?accent:one.now?ink:dim);
        });
        if(all.empty())put("Nothing is known.",{at[0]+pad+(small?0:hand),at[1]+4,at[2]-2*pad-(small?0:hand),row},0,dim);
        std::string words=all.empty()?"A magazine shows how a thing is made; so does having everything for it.":"What is worn now is used up."+(chosen&&door.cost(game,chosen->row)<door.gil(chosen->row)?" The whole "+grouped(door.gil(chosen->row))+" gil must be there, though less is paid.":std::string());
        if(small&&chosen){
            words=purse+". ";
            for(const auto& one:door.parts(chosen->row))words+=std::to_string(one.count)+" x "+part(one)+" ("+std::to_string(rules.bag()->count(game,one.number))+")"+(&one==&door.parts(chosen->row).back()?"":", ");
        }
        describe(!menu.said().empty()?menu.said():words);
        if(menu.listOpen()&&chosen){
            confirm("Make "+name(person)+"'s "+called(worn)+" into "+called(chosen->row)+" for "+grouped(door.cost(game,chosen->row))+" gil?",{"Yes","No"},int(menu.cursor()),true);
            for(std::size_t i=0;i<p.answers.size();++i)p.members.push_back({int(i),p.answers[i]});
        }
    }

    // --- Who stands in the party --------------------------------------------------
    // As Dimensions' own page Row: a place is picked, then another, and who stands there changes places.
    void arrange(){
        header("Order",{},small?std::string():menu.named(rules.parties()->table(),game.led,"Party"));
        const Rect at=body;
        const int count=int(menu.places()),five=fighting(),visible=std::min(count,std::max(five,std::min(8,(at[3]-8)/36)));
        const int cursor=int(menu.cursor()),h=std::min(tall?84:small?(at[3]-8)/five:54,(at[3]-8)/std::min(five,visible));
        const int tag=std::max(wide("Reserve"),wide("Front"))+10;
        lines(71,at,1,count,cursor,true,[&](int i,Rect c){
            const int who=game.party[std::size_t(i)];
            const bool picked=menu.listOpen()&&int(menu.line())==i,behind=i>=five;
            if(who<0)put("Empty",{c[0]+(small?0:40),c[1],c[2]-tag,c[3]},0,picked?accent:dim);
            else card(who,{c[0],c[1],c[2]-tag,c[3]},{},picked?accent:ink);
            if(who>=0||behind)put(behind?"Reserve":game.characters[std::size_t(who)].back?"Back":"Front",c,4,behind?dim:picked?accent:game.characters[std::size_t(who)].back?detail:ink);
        },h);
        describe(!menu.said().empty()?menu.said():menu.listOpen()?"Choose who to change places with, or the same place again to change the row.":
            keys("{confirm}: pick a place   {horizontal}: front or back row"));
    }
    void order(){
        if(menu.arrangesPlaces()){arrange();return;}
        const bool open=menu.listOpen();
        const int part=int(menu.line());
        const bool rows=menu.hasRows()&&!open;
        header("Order",s.pointer&&rows?std::vector<Entry>{{"Front / Back","Row",pageOrderKey}}:std::vector<Entry>{},small?"":rows&&!s.pointer?keys("{order}: front or back row"):menu.cheat("party")?"Cheat: anybody":"");
        Rect at=body;
        const int count=std::max<int>(1,int(game.party.size()));
        const auto offered=open?menu.offered():menu.offers();
        const auto stands=[&](Rect r){
            window(r);
            if(!open)p.lists.push_back(r);
            const int h=std::min(tall?84:small?64:70,(r[3]-8)/count);
            for(int i=0;i<int(game.party.size());++i){
                const Rect cell{r[0]+2+s.handBody,r[1]+4+i*h,r[2]-8-s.handBody,h};
                if(!open){p.members.push_back({i,cell});if(i==part)p.selections.push_back(cell);}
                else if(i==part)p.marked.push_back(cell);
                card(game.party[std::size_t(i)],{cell[0]+s.handTip+2,cell[1],cell[2]-s.handTip-8,h},{},open&&i==part?accent:ink);
            }
        };
        const auto others=[&](Rect r){
            lines(open?71:72,r,1,int(offered.size()),open?int(menu.cursor()):0,open,[&](int i,Rect cell){
                const int person=offered[std::size_t(i)];
                if(person<0){put("Nobody",cell,0,open?ink:dim);return;}
                const bool stands=std::find(game.party.begin(),game.party.end(),person)!=game.party.end();
                put(name(person),cell,0,!open?dim:ink);
                const auto note=stands?std::string("in the party"):level(person);
                if(wide(name(person))+10+wide(note)<=cell[2])put(note,cell,4,detail);
            });
            if(offered.empty())put("There is nobody else.",{r[0]+pad+(small?0:hand),r[1]+4,r[2]-2*pad-(small?0:hand),row},0,dim);
        };
        if(small){if(open)others(at);else stands(at);}
        else if(tall){stands(cut(at,at[3]*58/100));others(at);}
        else if(plan==1){others(split(at,W*40/100));stands(at);}
        else{stands(split(at,W*60/100));others(at);}
        describe(!menu.said().empty()?menu.said():open?"Who takes this place?":menu.hasRows()?"Choose a place of the party to change, or the row of who stands there.":"Choose a place of the party to change.");
    }

    // --- Saved games --------------------------------------------------------------
    // A place in a line of two rows: its number, who leads the party and their
    // level, the party's pictures where there is room, the time played and when.
    void saves(){
        const auto& slots=menu.slots();
        const bool open=menu.listOpen();
        const int cursor=int(menu.line());
        const auto* chosen=cursor<int(slots.size())?&slots[std::size_t(cursor)]:nullptr;
        const auto leader=[&](const SaveCard& card){return !card.leader.empty()?card.leader:!card.party.empty()&&std::size_t(card.party[0])<game.characters.size()?name(card.party[0]):std::string("Nobody");};
        const auto picture=[&](const SaveCard& card,std::size_t place)->const ImagePixels*{
            const int who=card.party[place];
            return art.picture&&s.sprites&&who>=0&&std::size_t(who)<game.characters.size()?art.picture(who,place<card.jobs.size()?card.jobs[place]:-1,portraitMost,56,Condition::well):nullptr;
        };
        // At the right: the place, and below it the time played and when it was saved; without a name for the place, or the room, these two.
        bool places=true;
        const auto when=[&](const SaveCard& card){
            const auto played=Menu::clock(card.seconds),at=Menu::date(card.savedAt);
            return card.place.empty()||!places?std::pair{played,at}:std::pair{card.place,played+"   "+at};
        };
        int high=0,most=0,wideName=0,wideTime=0;
        for(const auto& slot:slots)if(slot.card){
            int across=0;
            for(std::size_t k=0;k<slot.card->party.size();++k)if(const auto* shown=picture(*slot.card,k)){high=std::max(high,shown->height);across+=shown->width+4;}
            most=std::max(most,across);
            wideName=std::max({wideName,wide(leader(*slot.card)),wide("LV 99")});
        }
        const auto measure=[&]{
            wideTime=0;
            for(const auto& slot:slots)if(slot.card){const auto [above,below]=when(*slot.card);wideTime=std::max({wideTime,wide(above),wide(below)});}
        };
        header(menu.loads()?"Load":"Save",{},"");
        Rect at=body;
        const int numberW=wide("00")+10;
        measure();
        if(numberW+wideName+14+wideTime>cellRoom(at,1)){places=false;measure();}
        const bool pictures=most&&numberW+wideName+14+most+10+wideTime<=cellRoom(at,1)-6;
        if(open)parked=cursor;
        lines(8,at,1,int(slots.size()),cursor,!open,[&](int i,Rect c){
            const auto& slot=slots[std::size_t(i)];
            put(std::to_string(i+1),{c[0],c[1],numberW-10,c[3]},4,detail);
            c[0]+=numberW;c[2]-=numberW;
            if(!slot.card){put(slot.there?"Cannot be loaded":"Empty",c,0,slot.there?danger:dim);return;}
            const auto& card=*slot.card;
            const int top=c[1]+(c[3]-2*s.step)/2,leftW=c[2]-wideTime-10;
            const std::string sub=(card.level?"LV "+std::to_string(card.level):"")+(card.assisted?(card.level?"  Assisted":"Assisted"):"");
            put(leader(card),{c[0],sub.empty()?c[1]:top,pictures?wideName+4:leftW,sub.empty()?c[3]:s.step},0,ink);
            if(!sub.empty())put(sub,{c[0],top+s.step,leftW,s.step},0,card.assisted?accent:detail);
            const auto [above,below]=when(card);
            put(above,{c[0]+leftW+10,top,wideTime,s.step},4,ink);
            put(below,{c[0]+leftW+10,top+s.step,wideTime,s.step},4,detail);
            if(!pictures)return;
            int x=c[0]+wideName+14;
            for(std::size_t k=0;k<card.party.size();++k)if(const auto* shown=picture(card,k)){
                const Rect there{x,c[1]+(c[3]-shown->height)/2,shown->width,shown->height};
                p.pictures.push_back(there);draw(*shown,there[0],there[1]);
                x+=shown->width+4;
            }
        },std::max(2*s.step+8,pictures?high+8:0),false);
        describe(!menu.said().empty()?menu.said():!chosen?"":!chosen->problem.empty()?chosen->problem:menu.loads()?chosen->there?"Go on from here.":"Nothing is saved here.":chosen->there?"Save over it, load it or delete it.":"Nothing is saved here. Choose it to save.");
        if(!open||!chosen)return;
        std::vector<std::string> answers;
        for(const int offered:menu.offered())answers.push_back(menu.deed(offered));
        const auto number="Slot "+std::to_string(cursor+1);
        const auto before=p.answers.size();
        confirm(!chosen->card?number:number+": "+leader(*chosen->card)+", "+(chosen->card->place.empty()?"":chosen->card->place+", ")+Menu::clock(chosen->card->seconds)+", "+Menu::date(chosen->card->savedAt),answers,int(menu.cursor()),false);
        for(std::size_t i=before;i<p.answers.size();++i)p.members.push_back({int(i-before),p.answers[i]});
        p.answers.resize(before); // they are lines of the menu like all others
    }

    void draw(){
        const auto& page=menu.page();
        if(page.empty())first();
        else if(page=="items")items();
        else if(page=="magic")magic();
        else if(page=="equipment")equipment();
        else if(page=="materia")stones();
        else if(page=="status")status();
        else if(page=="order")order();
        else if(page=="save")saves();
        else if(page=="jobs")jobs();
        else if(menu.onCells())cells();
        else if(page=="junction")junctions();
        else if(page=="gf")beings();
        else if(page=="limit")limits();
        else if(page=="shops")shops();
        else if(page=="battles")battles();
        else if(page=="songs")songs();
        else if(page=="vehicles")vehicles();
        else if(page=="shop")shop();
        else if(page=="abilities")abilities();
        else if(page=="ability")services();
        else if(page=="refine")refine();
        else if(page=="remodel")remodel();
    }
};
// Config and Cheats are pages of settings, which the platform has.
FieldMenuPresentation settings(const Menu& menu,const PartyPageStyle& style){
    SettingsPage page;
    page.cursor=int(menu.cursor());
    page.notice=menu.said();
    if(menu.page()=="config"){
        page.id=1;page.title="Config";page.note=style.prompts?style.prompts("{horizontal}: change"):"";
        for(const auto& option:menu.options)page.rows.push_back({option.name,option.at<option.values.size()?option.values[option.at]:"",option.values.size()>1});
        if(menu.cursor()<menu.options.size())page.hint=menu.options[menu.cursor()].help;
    }else{
        page.id=2;page.title="Cheats";
        const auto all=menu.cheats();
        for(const auto cheat:all){
            std::string value;
            if(cheat==Menu::Cheat::peace)value=menu.game().peace?"Off":"On";
            else if(cheat==Menu::Cheat::throughWalls)value=(menu.throughWalls&&menu.throughWalls())?"On":"Off";
            page.rows.push_back({std::string(Menu::cheatName(cheat)),std::move(value)});
        }
        page.hint=menu.cursor()>=all.size()?"This module switches no cheat on.":menu.cheatHelp(all[menu.cursor()]);
    }
    return settingsPage(page,style);
}
}
int menuEntryColumns(int look){return look==0?2:1;}
FieldMenuPresentation menuPage(const Menu& menu,const PartyPageStyle& style,const PageArt& art){
    if(menu.page()=="config"||menu.page()=="cheats")return settings(menu,style);
    Pages pages(menu,style,art);
    pages.draw();
    return std::move(pages.p);
}
std::optional<std::size_t> lineAt(const FieldMenuPresentation& page,double x,double y){
    for(const auto& line:page.members)if(x>=line.rect[0]&&x<line.rect[0]+line.rect[2]&&y>=line.rect[1]&&y<line.rect[1]+line.rect[3])return std::size_t(line.slot);
    return std::nullopt;
}
std::uint32_t entryAt(const FieldMenuPresentation& page,double x,double y){
    for(const auto& entry:page.commands)if(x>=entry.rect[0]&&x<entry.rect[0]+entry.rect[2]&&y>=entry.rect[1]&&y<entry.rect[1]+entry.rect[3])return entry.key;
    return 0;
}
}
