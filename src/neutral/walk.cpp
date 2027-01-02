#include "walk.h"
#include "../field_camera.h"
#include <algorithm>
#include <cstdlib>
#include <stdexcept>
#include <utility>

namespace seraph::neutral {
namespace fs=std::filesystem;
namespace {
ImagePixels picture(const fs::path& folder,const char* kind,const std::string& name){
    const auto file=std::string(kind)+"/"+name+".png";
    std::error_code error;
    if(!fs::is_regular_file(folder/kind/(name+".png"),error))throw std::runtime_error("The module has no "+file+".");
    try{return decodePngPortable(Bytes::load(folder/kind/(name+".png")));}
    catch(const std::exception&){throw std::runtime_error("The module's "+file+" is not a picture FFSeraph can read.");}
}
struct How {bool mirrored=false,light=false;};
// One picture's rectangle onto another, dot for dot, where it is not clear; turned over from left to right, or added as light.
void draw(ImagePixels& to,int toX,int toY,const ImagePixels& from,int fromX,int fromY,int width,int height,How how={}){
    for(int row=0;row<height;++row){
        const int y=toY+row,sy=fromY+row;
        if(y<0||y>=to.height||sy<0||sy>=from.height)continue;
        for(int column=0;column<width;++column){
            const int x=toX+column,sx=fromX+(how.mirrored?width-1-column:column);
            if(x<0||x>=to.width||sx<0||sx>=from.width)continue;
            const auto* s=&from.rgba[(std::size_t(sy)*std::size_t(from.width)+std::size_t(sx))*4];
            if(s[3]==0)continue;
            auto* d=&to.rgba[(std::size_t(y)*std::size_t(to.width)+std::size_t(x))*4];
            if(how.light){for(int c=0;c<3;++c)d[c]=std::uint8_t(std::min(255,d[c]+s[c]));continue;}
            if(s[3]==255){d[0]=s[0];d[1]=s[1];d[2]=s[2];d[3]=255;continue;}
            for(int c=0;c<3;++c)d[c]=std::uint8_t((s[c]*s[3]+d[c]*(255-s[3])+127)/255);
            d[3]=255;
        }
    }
}
}

ImagePixels figureSheet(const fs::path& folder,const std::string& name){
    auto image=picture(folder,"figures",name);
    if(!FigureSheet::times(image.width,image.height))
        throw std::runtime_error("The module's figures/"+name+".png is "+std::to_string(image.width)+" x "+std::to_string(image.height)+
            " dots; the sheet of a figure is "+std::to_string(FigureSheet::width)+" x "+std::to_string(FigureSheet::height)+
            " (or twice that both ways), laid out as Dimensions' own. Build the module again with this version's builder.");
    return image;
}

Walker::Walker(const Module& module):Walker(module.folder,
    module.start?*module.start:throw std::runtime_error("The module \""+module.title+"\" names no map to begin on."),
    figureOfCharacter(module.tables,module.ruleset.startParty.empty()
        ?throw std::runtime_error("The module \""+module.title+"\" begins with nobody."):std::size_t(module.ruleset.startParty.front()))){}

Walker::Walker(const fs::path& folder,const ModuleMap& map,const Figure& figure):map_(map),field_(fieldMap(map)),figure_(figure){
    for(const auto& sheet:map_.sheets){
        sheets_.push_back(picture(folder,"tilesets",sheet));
        const auto& image=sheets_.back();
        if(image.width!=16*map_.dots||image.height<map_.dots||image.height%map_.dots)
            throw std::runtime_error("The module's tilesets/"+sheet+".png is "+std::to_string(image.width)+" x "+std::to_string(image.height)+
                " dots; a sheet of tiles is sixteen squares of "+std::to_string(map_.dots)+" wide and whole squares high.");
    }
    for(const auto& one:map_.moving)
        if(((one.tile&255)+one.pictures-1)/16>=sheets_[one.tile>>8].height/map_.dots)throw std::runtime_error("A tile of the module's map moves to pictures that tilesets/"+map_.sheets[one.tile>>8]+".png does not have.");
    if(map_.behind.pictures){
        behind_=picture(folder,"backdrops",map_.behind.name);
        if(behind_.width<16||behind_.height%map_.behind.pictures||behind_.height/map_.behind.pictures<16)
            throw std::runtime_error("The module's backdrops/"+map_.behind.name+".png is "+std::to_string(behind_.width)+" x "+std::to_string(behind_.height)+
                " dots; it should hold "+std::to_string(map_.behind.pictures)+" pictures one below the other, each at least 16 x 16.");
    }
    figureSheet_=figureSheet(folder,figure_.name);
    x_=map_.startX;y_=map_.startY;facing_=animFacing_=map_.facing;
    px_=x_*map_.dots+map_.dots/2;py_=y_*map_.dots+map_.dots/2;
}

void Walker::stand(int x,int y,unsigned facing,int level){
    if(facing>3)throw std::runtime_error("A direction is 0 to 3.");
    level=map_.on(level);
    const auto closed=[&](int column,int row){return crosses_?!map_.inside(column,row)||!crosses_(column,row):map_.blocked(column,row,level);};
    if(closed(x,y)){
        // Steps across and down counted together; of equally near squares the upper, of those the left one.
        long best=-1;int freeX=x,freeY=y;
        for(int row=0;row<map_.height;++row)for(int column=0;column<map_.width;++column){
            if(closed(column,row))continue;
            const long far=std::labs(long(column)-x)+std::labs(long(row)-y);
            if(best<0||far<best){best=far;freeX=column;freeY=row;}
        }
        x=freeX;y=freeY;
        if(crosses_&&closed(x,y))throw std::runtime_error("The module's map has no square to stand on.");
    }
    place(x,y,facing,level);
}
void Walker::place(int x,int y,unsigned facing,int level){
    if(!map_.inside(x,y)||facing>3)throw std::runtime_error("The module's map has no square to stand on.");
    x_=x;y_=y;if(level>=0)level_=map_.on(level);facing_=animFacing_=facing;pose_=-1;walking_=animWalking_=blocked_=false;elapsed_=animPhase_=0;stepDuration_=walkSteps;
    px_=x_*map_.dots+map_.dots/2;py_=y_*map_.dots+map_.dots/2;
}

bool Walker::on(int x,int y,int level) const {
    return level==level_&&(walking_?(fromX_==x&&fromY_==y)||map_.next(fromX_,fromY_,facing_,level_)==ModuleMap::Square{x,y}:x_==x&&y_==y);
}
bool Walker::may(int x,int y,unsigned direction,int level) const {return mayStep(field_,x,y,direction,level);}
bool Walker::passes(unsigned direction) const {
    const auto to=map_.next(x_,y_,direction,level_);
    return through_?map_.inside(to.x,to.y):mayStep(field_,x_,y_,direction,level_)&&!(taken_&&taken_(to.x,to.y,level_));
}

void Walker::send(std::optional<unsigned> direction){
    sent_=true;
    blocked_=false;
    tick(direction);
    sent_=false;
}
void Walker::tick(std::optional<unsigned> direction,bool advanceAnimation,bool dash){
    ++clock_;
    if(direction&&*direction>3)throw std::runtime_error("A direction is 0 to 3.");
    bool switchedToWalk=false;
    if(!walking_){
        blocked_=false;
        if(direction){
            const unsigned oldFacing=facing_;
            pose_=-1;facing_=*direction; // a figure turns before it walks, also towards a wall
            const auto to=before();
            if(sent_||crosses_||allowed_?map_.inside(to.x,to.y)&&(sent_||(allowed_&&*allowed_==to)||(crosses_&&crosses_(to.x,to.y))):passes(facing_)){
                walking_=true;elapsed_=0;fromX_=x_;fromY_=y_;
                stepDuration_=(dash&&!sent_&&!crosses_)?dashSteps:walkSteps;
                // Match regular FFSeraph (field_motor.cpp): reset animation phase only when
                // entering walking from idle or changing facing; preserve phase across continuous tiles.
                if(!animWalking_||animFacing_!=facing_){animWalking_=true;animFacing_=facing_;animPhase_=0;switchedToWalk=true;}
            }else{
                blocked_=true;
                // Match regular FFSeraph (field_control.cpp): a blocked direction different from current
                // facing issues stationary face (idle); pushing into an already-faced wall retains current state.
                if(facing_!=oldFacing){animWalking_=false;animPhase_=0;animFacing_=facing_;}
            }
            allowed_.reset();
        }else{
            // Match regular FFSeraph (field_control.cpp): return to idle on the first non-walking tick (0x90).
            animWalking_=false;animPhase_=0;animFacing_=facing_;
        }
    }
    if(walking_){
        ++elapsed_;
        const auto at=fieldWalkPosition(fromX_,fromY_,facing_,elapsed_,stepDuration_);
        px_=at[0];py_=at[1];
        if(elapsed_>=stepDuration_){
            const auto to=map_.next(fromX_,fromY_,facing_,level_);
            x_=to.x;y_=to.y;level_=map_.lifted(x_,y_,level_);walking_=false;++steps_;
            const auto put=[&](int& at,int square,int& laps){ // over a seam the figure is on the other side now
                const int now=square*map_.dots+map_.dots/2;
                laps+=now<at-map_.dots?1:now>at+map_.dots?-1:0;at=now;
                if(laps>999||laps<-999)laps=0;
            };
            put(px_,x_,lapsX_);put(py_,y_,lapsY_);
        }
    }
    if(animWalking_&&(advanceAnimation||switchedToWalk)){
        ++animPhase_;
        const int cycle=int(figure_.walk.size())*figure_.ticks;
        if(cycle>0&&animPhase_>=cycle)animPhase_%=cycle;
    }
}

ImagePixels Walker::render(int width,int height,const std::vector<Shown>& others,const std::vector<Patch>& patches) const {
    if(width<=0||height<=0||width>16384||height>16384)throw std::runtime_error("The view is outside what can be drawn.");
    ImagePixels out;out.width=width;out.height=height;out.rgba.assign(std::size_t(width)*std::size_t(height)*4,0);
    const auto& far=map_.behind;
    for(std::size_t i=0;i<out.rgba.size();i+=4){out.rgba[i]=far.red;out.rgba[i+1]=far.green;out.rgba[i+2]=far.blue;out.rgba[i+3]=255;} // black where the map ends, unless it says another colour
    const int dots=map_.dots;
    // The field's own camera: follows the figure, stops at the map's edges, and holds a map smaller than the view in its middle;
    // where the map says so it does not stop. A layer with a pace of its own is seen from another place.
    // The middle of the picture is the figure, or where a scene looks.
    const int middleX=middle_?(*middle_)[0]:px_,middleY=middle_?(*middle_)[1]:py_;
    const auto camera=[&](const ModuleMap::Edge& e,bool on=false){return std::array<int,2>{fieldCameraPosition(map_.width,width,middleX+(e.paceX==16&&!on?0:lapsX_*map_.width*map_.dots),0,unsigned(e.paceX),!map_.freeView,false),
        fieldCameraPosition(map_.height,height,middleY+(e.paceY==16&&!on?0:lapsY_*map_.height*map_.dots),0,unsigned(e.paceY),!map_.freeView,false)};};
    const int cameraX=camera({})[0],cameraY=camera({})[1];
    // Where a thing of `size` dots at `at` is seen along one side: once, or on a map that goes round as often as the view holds it.
    const auto copies=[&](int at,int size,int whole,int from,int view,bool round){
        if(!round)return std::vector<int>{at};
        std::vector<int> out;
        const int first=from-size+1;
        for(int i=first+((at-first)%whole+whole)%whole;i<from+view+size;i+=whole)out.push_back(i);
        return out;
    };
    const int wholeX=map_.width*dots,wholeY=map_.height*dots;
    const bool roundX=(map_.round&1)!=0,roundY=(map_.round&2)!=0;
    // Which parts of the figure lie before the layers over the figures: standing, its own square says it;
    // on the way to the next both squares must (Final Fantasy VI, C0/4FAC and 4FE6).
    auto front=crosses_?3u:map_.front(walking_?fromX_:x_,walking_?fromY_:y_,level_);
    if(walking_&&!crosses_){const auto to=map_.next(fromX_,fromY_,facing_,level_);front&=map_.front(to.x,to.y,level_);}
    // Everybody from the back to the front: who stands lower lies over who stands higher, the party over who stands beside it.
    std::vector<Shown> all;
    const auto seen=[&](Shown one){
        const int size=2*FigureSheet::cell*FigureSheet::times(one.sheet->width,one.sheet->height);
        const int around=one.round<0?int(map_.round):one.round;
        for(const int y:copies(one.py,size,wholeY,cameraY,height,(around&2)!=0))for(const int x:copies(one.px,size,wholeX,cameraX,width,(around&1)!=0)){one.px=x;one.py=y;all.push_back(one);}
    };
    for(const auto& other:others)seen(other);
    seen({&figureSheet_,pose_<0?FigureSheet::walking(facing_,figure_.column(animWalking_,animPhase_)):FigureSheet::numbered(pose_,turned_),px_,py_,front,int(map_.levels[std::size_t(level_)].round)});
    std::stable_sort(all.begin(),all.end(),[](const Shown& a,const Shown& b){return a.py<b.py;});
    const auto figures=[&](bool before){
        for(const auto& one:all){
            const unsigned parts=before?one.front:3u&~one.front;
            const int times=FigureSheet::times(one.sheet->width,one.sheet->height),size=FigureSheet::cell*times;
            const int left=one.px-cameraX-size/2,top=one.py-cameraY+dots/2-size;
            const auto rows=[&](int from,int to){
                draw(out,left,top+from,*one.sheet,one.cell.x(times),one.cell.y(times)+from,size,to-from,{one.cell.mirrored,false});
            };
            if(parts&1)rows(0,size-FigureSheet::lowerPart);
            if(parts&2)rows(size-FigureSheet::lowerPart,size);
        }
    };
    const auto floor=[](int v,int by){return v>=0?v/by:-((-v+by-1)/by);};
    if(far.pictures){ // the picture behind everything, as often as the view holds it
        const int high=behind_.height/far.pictures,row=int(clock_/unsigned(far.ticks)%unsigned(far.pictures))*high;
        const int fromX=camera(far.edge,true)[0]-int((std::int64_t(clock_)*far.driftX)%behind_.width),fromY=camera(far.edge,true)[1]-int((std::int64_t(clock_)*far.driftY)%high);
        for(int y=floor(fromY,high)*high;y<fromY+height;y+=high)for(int x=floor(fromX,behind_.width)*behind_.width;x<fromX+width;x+=behind_.width)
            draw(out,x-fromX,y-fromY,behind_,0,row,behind_.width,high,{false,false});
    }
    std::vector<std::uint16_t> now; // which tile is seen for each, where some move
    if(!map_.moving.empty()){
        now.resize(map_.sheets.size()*256);
        for(std::size_t i=0;i<now.size();++i)now[i]=std::uint16_t(i);
        for(const auto& one:map_.moving)now[one.tile]=one.after(clock_);
    }
    for(std::size_t l=0;l<map_.layers.size();++l){
        const auto& tiles=map_.layers[l];
        const bool top=l+map_.top>=map_.layers.size();
        const auto& edge=map_.edges[l];
        const int fromX=camera(edge)[0],fromY=camera(edge)[1];
        for(int y=floor(fromY,dots);y*dots<fromY+height;++y)for(int x=floor(fromX,dots);x*dots<fromX+width;++x){
            // Beyond the edge the layer begins again, or the first shows what the map has for there.
            const int i=edge.round&1?(x%map_.width+map_.width)%map_.width:x,j=edge.round&2?(y%map_.height+map_.height)%map_.height:y;
            auto tile=map_.inside(i,j)?tiles[map_.at(i,j)]:l?std::uint16_t(0):map_.beyond;
            if(!tile)continue;
            if(!now.empty())tile=now[tile];
            const auto& sheet=sheets_[tile>>8];
            const int chip=tile&255;
            draw(out,x*dots-fromX,y*dots-fromY,sheet,(chip&15)*dots,(chip>>4)*dots,dots,dots,{false,top&&map_.light});
        }
        if(l+1==map_.under){ // over the last layer under the figures, under the rest
            for(const auto& p:patches)for(const int y:copies(p.y*dots,dots,wholeY,cameraY,height,roundY))for(const int x:copies(p.x*dots,dots,wholeX,cameraX,width,roundX))
                draw(out,x-cameraX,y-cameraY,sheets_.at(std::size_t(p.tile>>8)),(p.tile&15)*dots,(p.tile>>4&15)*dots,dots,dots,{false,false});
            figures(false);
        }
        if(l+1==map_.layers.size()-map_.top)figures(true);
    }
    return out;
}
}
