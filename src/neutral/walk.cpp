#include "walk.h"
#include "../field_camera.h"
#include <algorithm>
#include <stdexcept>

namespace seraph::neutral {
namespace fs=std::filesystem;
namespace {
ImagePixels picture(const fs::path& folder,const char* kind,const std::string& name,int wholeWidth,int wholeHeight){
    const auto file=std::string(kind)+"/"+name+".png";
    std::error_code error;
    if(!fs::is_regular_file(folder/kind/(name+".png"),error))throw std::runtime_error("The module has no "+file+".");
    ImagePixels image;
    try{image=decodePngPortable(Bytes::load(folder/kind/(name+".png")));}
    catch(const std::exception&){throw std::runtime_error("The module's "+file+" is not a picture FFSeraph can read.");}
    if(image.width<wholeWidth||image.height<wholeHeight||image.width%wholeWidth||image.height%wholeHeight)
        throw std::runtime_error("The module's "+file+" is "+std::to_string(image.width)+" x "+std::to_string(image.height)+
            " dots; it must be made of whole cells of "+std::to_string(wholeWidth)+" x "+std::to_string(wholeHeight)+".");
    return image;
}
// One picture's rectangle onto another, dot for dot, where it is not clear.
void draw(ImagePixels& to,int toX,int toY,const ImagePixels& from,int fromX,int fromY,int width,int height){
    for(int row=0;row<height;++row){
        const int y=toY+row,sy=fromY+row;
        if(y<0||y>=to.height||sy<0||sy>=from.height)continue;
        for(int column=0;column<width;++column){
            const int x=toX+column,sx=fromX+column;
            if(x<0||x>=to.width||sx<0||sx>=from.width)continue;
            const auto* s=&from.rgba[(std::size_t(sy)*std::size_t(from.width)+std::size_t(sx))*4];
            if(s[3]==0)continue;
            auto* d=&to.rgba[(std::size_t(y)*std::size_t(to.width)+std::size_t(x))*4];
            if(s[3]==255){d[0]=s[0];d[1]=s[1];d[2]=s[2];d[3]=255;continue;}
            for(int c=0;c<3;++c)d[c]=std::uint8_t((s[c]*s[3]+d[c]*(255-s[3])+127)/255);
            d[3]=255;
        }
    }
}
}

Walker::Walker(const Module& module):Walker(module.folder,
    module.start?*module.start:throw std::runtime_error("The module \""+module.title+"\" names no map to begin on."),
    figureOfCharacter(module.tables,module.ruleset.startParty.empty()
        ?throw std::runtime_error("The module \""+module.title+"\" begins with nobody."):std::size_t(module.ruleset.startParty.front()))){}

Walker::Walker(const fs::path& folder,const ModuleMap& map,const Figure& figure):map_(map),field_(fieldMap(map)),figure_(figure){
    for(const auto& sheet:map_.sheets)sheets_.push_back(picture(folder,"tilesets",sheet,16*map_.dots,map_.dots));
    figureSheet_=picture(folder,"figures",figure_.name,figure_.cellWidth,figure_.cellHeight);
    if(figureSheet_.height!=4*figure_.cellHeight)
        throw std::runtime_error("The module's figures/"+figure_.name+".png must have four rows of cells: up, down, left, right.");
    for(const auto column:figure_.walk)
        if(column*figure_.cellWidth>=figureSheet_.width)
            throw std::runtime_error("The walk of the module's figure \""+figure_.name+"\" names a column its sheet has not.");
    x_=map_.startX;y_=map_.startY;facing_=map_.facing;
    px_=x_*map_.dots+map_.dots/2;py_=y_*map_.dots+map_.dots/2;
}

void Walker::tick(std::optional<unsigned> direction){
    if(direction&&*direction>3)throw std::runtime_error("A direction is 0 to 3.");
    if(!walking_){
        blocked_=false;
        if(direction){
            facing_=*direction; // a figure turns before it walks, also towards a wall
            if(mayStep(field_,x_,y_,facing_)){walking_=true;elapsed_=0;fromX_=x_;fromY_=y_;}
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

ImagePixels Walker::render(int width,int height) const {
    if(width<=0||height<=0||width>16384||height>16384)throw std::runtime_error("The view is outside what can be drawn.");
    ImagePixels out;out.width=width;out.height=height;out.rgba.assign(std::size_t(width)*std::size_t(height)*4,0);
    for(std::size_t i=3;i<out.rgba.size();i+=4)out.rgba[i]=255; // black where the map ends
    const int dots=map_.dots;
    // The field's own camera: follows the figure, stops at the map's edges, and holds a map smaller than the view in its middle.
    const int cameraX=fieldCameraPosition(map_.width,width,px_,0,16,true,false);
    const int cameraY=fieldCameraPosition(map_.height,height,py_,0,16,true,false);
    const auto figure=[&]{
        draw(out,px_-cameraX-figure_.footX,py_-cameraY+dots/2-figure_.footY,figureSheet_,
            figure_.column(walking_,walked_-1)*figure_.cellWidth,int(facing_)*figure_.cellHeight,figure_.cellWidth,figure_.cellHeight);
    };
    const int firstX=std::max(0,cameraX/dots-1),firstY=std::max(0,cameraY/dots-1);
    const int lastX=std::min(map_.width-1,(cameraX+width)/dots+1),lastY=std::min(map_.height-1,(cameraY+height)/dots+1);
    for(std::size_t l=0;l<map_.layers.size();++l){
        const auto& tiles=map_.layers[l];
        for(int y=firstY;y<=lastY;++y)for(int x=firstX;x<=lastX;++x){
            const auto tile=tiles[std::size_t(y)*std::size_t(map_.width)+std::size_t(x)];
            if(!tile)continue;
            const auto& sheet=sheets_[tile>>8];
            const int chip=tile&255;
            draw(out,x*dots-cameraX,y*dots-cameraY,sheet,(chip&15)*dots,(chip>>4)*dots,dots,dots);
        }
        if(l+1==map_.under)figure(); // over the last layer under the figures, under the rest
    }
    return out;
}
}
