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
    figureSheet_=figureSheet(folder,figure_.name);
    x_=map_.startX;y_=map_.startY;facing_=map_.facing;
    px_=x_*map_.dots+map_.dots/2;py_=y_*map_.dots+map_.dots/2;
}

void Walker::stand(int x,int y,unsigned facing){
    if(facing>3)throw std::runtime_error("A direction is 0 to 3.");
    if(map_.blocked(x,y)){
        // Steps across and down counted together; of equally near squares the upper, of those the left one.
        long best=-1;int freeX=x,freeY=y;
        for(int row=0;row<map_.height;++row)for(int column=0;column<map_.width;++column){
            if(map_.blocked(column,row))continue;
            const long far=std::labs(long(column)-x)+std::labs(long(row)-y);
            if(best<0||far<best){best=far;freeX=column;freeY=row;}
        }
        x=freeX;y=freeY;
    }
    place(x,y,facing);
}
void Walker::place(int x,int y,unsigned facing){
    if(!map_.inside(x,y)||facing>3)throw std::runtime_error("The module's map has no square to stand on.");
    x_=x;y_=y;facing_=facing;walking_=blocked_=false;elapsed_=walked_=0;
    px_=x_*map_.dots+map_.dots/2;py_=y_*map_.dots+map_.dots/2;
}

bool Walker::on(int x,int y) const {
    constexpr int stepX[]{0,0,-1,1},stepY[]{-1,1,0,0};
    return walking_?(fromX_==x&&fromY_==y)||(fromX_+stepX[facing_]==x&&fromY_+stepY[facing_]==y):x_==x&&y_==y;
}
bool Walker::may(int x,int y,unsigned direction) const {return mayStep(field_,x,y,direction);}

void Walker::send(std::optional<unsigned> direction){
    const bool through=std::exchange(through_,true);
    blocked_=false;
    tick(direction);
    through_=through;
}
void Walker::tick(std::optional<unsigned> direction){
    if(direction&&*direction>3)throw std::runtime_error("A direction is 0 to 3.");
    if(!walking_){
        blocked_=false;
        if(direction){
            facing_=*direction; // a figure turns before it walks, also towards a wall
            constexpr int stepX[]{0,0,-1,1},stepY[]{-1,1,0,0};
            if(through_?map_.inside(x_+stepX[facing_],y_+stepY[facing_]):mayStep(field_,x_,y_,facing_)&&!(taken_&&taken_(x_+stepX[facing_],y_+stepY[facing_]))){walking_=true;elapsed_=0;fromX_=x_;fromY_=y_;}
            else blocked_=true;
        }
        if(!walking_)walked_=0;
    }
    if(walking_){
        ++elapsed_;++walked_;
        const auto at=fieldWalkPosition(fromX_,fromY_,facing_,elapsed_,walkSteps);
        px_=at[0];py_=at[1];
        if(elapsed_>=walkSteps){
            x_=px_/map_.dots;y_=py_/map_.dots;walking_=false;++steps_;
        }
    }
}

ImagePixels Walker::render(int width,int height,const std::vector<Shown>& others,const std::vector<Patch>& patches) const {
    if(width<=0||height<=0||width>16384||height>16384)throw std::runtime_error("The view is outside what can be drawn.");
    ImagePixels out;out.width=width;out.height=height;out.rgba.assign(std::size_t(width)*std::size_t(height)*4,0);
    for(std::size_t i=3;i<out.rgba.size();i+=4)out.rgba[i]=255; // black where the map ends
    const int dots=map_.dots;
    // The field's own camera: follows the figure, stops at the map's edges, and holds a map smaller than the view in its middle.
    const int cameraX=fieldCameraPosition(map_.width,width,middle_?(*middle_)[0]:px_,0,16,true,false);
    const int cameraY=fieldCameraPosition(map_.height,height,middle_?(*middle_)[1]:py_,0,16,true,false);
    // Which parts of the figure lie before the layers over the figures: standing, its own square says it;
    // on the way to the next both squares must (Final Fantasy VI, C0/4FAC and 4FE6).
    auto before=map_.front(walking_?fromX_:x_,walking_?fromY_:y_);
    if(walking_){
        constexpr int stepX[]{0,0,-1,1},stepY[]{-1,1,0,0};
        before&=map_.front(fromX_+stepX[facing_],fromY_+stepY[facing_]);
    }
    // Everybody from the back to the front: who stands lower lies over who stands higher, the party over who stands beside it.
    std::vector<Shown> all;
    for(const auto& other:others)if(other.py<=py_)all.push_back(other);
    all.push_back({&figureSheet_,FigureSheet::walking(facing_,figure_.column(walking_,walked_-1)),px_,py_,before});
    for(const auto& other:others)if(other.py>py_)all.push_back(other);
    std::stable_sort(all.begin(),all.end(),[](const Shown& a,const Shown& b){return a.py<b.py;});
    const auto figures=[&](bool front){
        for(const auto& one:all){
            const unsigned parts=front?one.front:3u&~one.front;
            const int times=FigureSheet::times(one.sheet->width,one.sheet->height),size=FigureSheet::cell*times;
            const int left=one.px-cameraX-size/2,top=one.py-cameraY+dots/2-size;
            const auto rows=[&](int from,int to){
                draw(out,left,top+from,*one.sheet,one.cell.x(times),one.cell.y(times)+from,size,to-from,{one.cell.mirrored,false});
            };
            if(parts&1)rows(0,size-FigureSheet::lowerPart);
            if(parts&2)rows(size-FigureSheet::lowerPart,size);
        }
    };
    const int firstX=std::max(0,cameraX/dots-1),firstY=std::max(0,cameraY/dots-1);
    const int lastX=std::min(map_.width-1,(cameraX+width)/dots+1),lastY=std::min(map_.height-1,(cameraY+height)/dots+1);
    for(std::size_t l=0;l<map_.layers.size();++l){
        const auto& tiles=map_.layers[l];
        const bool top=l+map_.top>=map_.layers.size();
        for(int y=firstY;y<=lastY;++y)for(int x=firstX;x<=lastX;++x){
            const auto tile=tiles[std::size_t(y)*std::size_t(map_.width)+std::size_t(x)];
            if(!tile)continue;
            const auto& sheet=sheets_[tile>>8];
            const int chip=tile&255;
            draw(out,x*dots-cameraX,y*dots-cameraY,sheet,(chip&15)*dots,(chip>>4)*dots,dots,dots,{false,top&&map_.light});
        }
        if(l+1==map_.under){ // over the last layer under the figures, under the rest
            for(const auto& p:patches)draw(out,p.x*dots-cameraX,p.y*dots-cameraY,sheets_.at(std::size_t(p.tile>>8)),(p.tile&15)*dots,(p.tile>>4&15)*dots,dots,dots,{false,false});
            figures(false);
        }
        if(l+1==map_.layers.size()-map_.top)figures(true);
    }
    return out;
}
}
