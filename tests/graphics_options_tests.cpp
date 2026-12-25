// Options > Graphics (app_graphics_menu.h) and the Mobile texture overlay
// (artwork_overlay.h). Synthetic PNGs; no game data needed.
#include "app_graphics_menu.h"
#include "artwork_overlay.h"
#include <filesystem>
#include <fstream>
#include <iostream>
#include <random>
#include <stdexcept>

using namespace seraph;
namespace fs=std::filesystem;
namespace {
void check(bool condition,const std::string& reason){if(!condition)throw std::runtime_error(reason);}
// A minimal RGBA PNG, uncompressed (stored deflate blocks).
std::string png(int width,int height,std::uint8_t value) {
    const auto crc=[](const std::string& data){
        std::uint32_t c=0xffffffffU;
        for(unsigned char b:data){c^=b;for(int k=0;k<8;++k)c=(c>>1)^(0xedb88320U&(0U-(c&1U)));}
        return c^0xffffffffU;
    };
    const auto be=[](std::uint32_t v){return std::string{char(v>>24),char(v>>16),char(v>>8),char(v)};};
    const auto chunk=[&](const std::string& type,const std::string& data){return be(std::uint32_t(data.size()))+type+data+be(crc(type+data));};
    std::string raw;
    for(int y=0;y<height;++y){raw+='\0';raw+=std::string(std::size_t(width)*4,char(value));}
    std::string z="\x78\x01";
    std::uint32_t a=1,b=0;for(unsigned char c:raw){a=(a+c)%65521;b=(b+a)%65521;}
    for(std::size_t i=0;i<raw.size();i+=65535){
        const auto n=std::min<std::size_t>(65535,raw.size()-i);
        z+=char(i+n==raw.size());z+=char(n&255);z+=char(n>>8);z+=char(~n&255);z+=char((~n>>8)&255);z+=raw.substr(i,n);
    }
    z+=be((b<<16)|a);
    std::string ihdr=be(std::uint32_t(width))+be(std::uint32_t(height))+std::string{8,6,0,0,0};
    return std::string("\x89PNG\r\n\x1a\n",8)+chunk("IHDR",ihdr)+chunk("IDAT",z)+chunk("IEND","");
}
void write(const fs::path& path,const std::string& bytes){std::ofstream(path,std::ios::binary)<<bytes;}
FieldImage android(const std::string& name,int width,int height){
    FieldImage image;image.source=name;image.pixels={width,height,std::vector<std::uint8_t>(std::size_t(width)*height*4,7)};
    return image;
}
}

int main() {
    try {
        check(mobileCategoryOf("fldchr12_3")==MobileCategory::characters&&mobileCategoryOf("mon5_0.png")==MobileCategory::monsters&&
              mobileCategoryOf("mc3_1")==MobileCategory::tilesets&&mobileCategoryOf("btlbg2_0")==MobileCategory::battleBackgrounds&&
              mobileCategoryOf("efcimg9_0")==MobileCategory::battleEffects&&mobileCategoryOf("feimg1_0")==MobileCategory::fieldEffects&&
              mobileCategoryOf("sysimg0_0")==MobileCategory::menus&&mobileCategoryOf("chr0")==MobileCategory::count,"categories by name");

        GraphicsPreferences p;
        check(!p.mobile&&!p.categories&&!p.active(),"a fresh install shows Android");
        toggleMobileAssets(p);
        check(p.mobile&&p.categories==allMobileCategories,"the quick switch with nothing chosen turns every category on");
        toggleMobileAssets(p);
        check(!p.mobile&&p.categories==allMobileCategories&&!p.active(),"the quick switch keeps the choices");
        p={};
        check(adjustGraphicsMenu(p,int(GraphicsMenuRow::first)+int(MobileCategory::monsters),1)&&p.mobile&&
              p.active()==mobileCategoryBit(MobileCategory::monsters),"choosing a category turns Mobile assets on");
        check(adjustGraphicsMenu(p,int(GraphicsMenuRow::all),1)&&p.categories==allMobileCategories,"all on");
        check(adjustGraphicsMenu(p,int(GraphicsMenuRow::all),1)&&!p.categories&&!p.mobile,"all off");
        check(!adjustGraphicsMenu(p,int(GraphicsMenuRow::back),1),"Back closes the page");
        // The menu look and font: both step either way and wrap; the font
        // row only offers the fonts an install has.
        check(p.look==0&&p.font==0&&adjustGraphicsMenu(p,int(GraphicsMenuRow::look),1)&&p.look==1&&
              adjustGraphicsMenu(p,int(GraphicsMenuRow::look),-1)&&adjustGraphicsMenu(p,int(GraphicsMenuRow::look),-1)&&p.look==menuLookCount-1,"the look cycles both ways");
        check(adjustGraphicsMenu(p,int(GraphicsMenuRow::font),1,1)&&p.font==0&&adjustGraphicsMenu(p,int(GraphicsMenuRow::font),1,3)&&p.font==1&&
              adjustGraphicsMenu(p,int(GraphicsMenuRow::font),1,3)&&adjustGraphicsMenu(p,int(GraphicsMenuRow::font),1,3)&&p.font==0,"the font cycles through the installed fonts");
        p.look=2;p.font=1;
        check(parseGraphicsPreferences(serializeGraphicsPreferences(p))==p,"look and font round trip");
        check(graphicsMenuLabels(p,true,false,{"PixelMplus12","Press Start 2P"})[std::size_t(GraphicsMenuRow::font)].find("Press Start 2P")!=std::string::npos&&
              graphicsMenuLabels(p,true)[std::size_t(GraphicsMenuRow::font)].find("PixelMplus12")!=std::string::npos&&
              graphicsMenuLabels(p,true)[std::size_t(GraphicsMenuRow::look)].find("Pixel Remaster style")!=std::string::npos,"look and font labels");
        check(parseGraphicsPreferences("FFSeraph graphics 1\nlook=7\nfont=x\n")==GraphicsPreferences{},"bad look and font values fall back");
        check(parseGraphicsPreferences("FFSeraph graphics 1\nfont=1\n").font==1&&parseGraphicsPreferences("FFSeraph graphics 1\nfont=2\n").font==3&&
              parseGraphicsPreferences("FFSeraph graphics 1\ntypeface=2\n").font==2,"the player's own font of an older file stays chosen");
        p.look=0;p.font=0;
        check(graphicsMenuLabels(p,true).size()==std::size_t(GraphicsMenuRow::count)&&
              graphicsMenuLabels(p,false)[std::size_t(GraphicsMenuRow::mobile)].find("Not found")!=std::string::npos,"labels");
        check(adjustGraphicsMenu(p,int(GraphicsMenuRow::overlay),1)&&p.overlay==1&&adjustGraphicsMenu(p,int(GraphicsMenuRow::overlay),-1)&&
              adjustGraphicsMenu(p,int(GraphicsMenuRow::overlay),-1)&&p.overlay==2,"the frame-rate overlay cycles both ways");
        check(p.statusScreen&&!p.swapScreens&&adjustGraphicsMenu(p,int(GraphicsMenuRow::swapScreens),1)&&p.swapScreens&&
              adjustGraphicsMenu(p,int(GraphicsMenuRow::statusScreen),1)&&!p.statusScreen&&p.secondSleep&&
              adjustGraphicsMenu(p,int(GraphicsMenuRow::secondSleep),1)&&!p.secondSleep,"screen rows toggle");
        check(graphicsMenuLabels(p,true,false)[std::size_t(GraphicsMenuRow::swapScreens)].find("Two-screen devices")!=std::string::npos&&
              graphicsMenuLabels(p,true,true)[std::size_t(GraphicsMenuRow::swapScreens)].find("On")!=std::string::npos,
              "screen rows name the device that has them");
        p.mobile=true;p.categories=mobileCategoryBit(MobileCategory::tilesets)|mobileCategoryBit(MobileCategory::menus);
        check(parseGraphicsPreferences(serializeGraphicsPreferences(p))==p,"preferences round trip");
        check(parseGraphicsPreferences("FFSeraph graphics 1\nmobile=1\nmobile-characters=2\n")==GraphicsPreferences{},
              "a switch with no valid category stays off");
        check(parseGraphicsPreferences("junk")==GraphicsPreferences{},"unknown files fall back to Android");

        const auto work=fs::temp_directory_path()/("ffseraph-graphics-"+std::to_string(std::random_device{}()));
        fs::create_directories(work);
        write(work/"fldchr1_0.png",png(4,2,200));
        write(work/"mon2_0.png",png(3,3,90));
        write(work/"mc3_0.png","broken");
        write(work/"readme.txt","ignored");
        const ArtworkOverlay overlay(work);
        check(overlay.size()==3&&overlay.categories()==(mobileCategoryBit(MobileCategory::characters)|
              mobileCategoryBit(MobileCategory::monsters)|mobileCategoryBit(MobileCategory::tilesets)),"the overlay lists textures by category");
        check(overlay.decodedBytes()==0,"nothing is decoded before it is drawn");
        const auto hero=android("fldchr1_0.png",4,2),monster=android("mon2_0.png",3,3),wrongSize=android("mon2_0.png",2,2),
                   tiles=android("mc3_0.png",1,1),plain=android("chr0.png",1,1);
        {
            ArtworkFrame frame(&overlay,mobileCategoryBit(MobileCategory::characters));
            check(artworkActive()&&artworkPixels(hero).rgba[0]==200,"a chosen category is replaced");
            check(&artworkPixels(monster)==&monster.pixels,"an unchosen category stays Android");
        }
        check(!artworkActive()&&&artworkPixels(hero)==&hero.pixels,"outside a frame everything is Android");
        {
            ArtworkFrame frame(&overlay);
            check(artworkPixels(monster).rgba[0]==90,"all categories");
            check(&artworkPixels(wrongSize)==&wrongSize.pixels,"a texture of another size stays Android");
            check(&artworkPixels(tiles)==&tiles.pixels,"a texture that does not decode stays Android");
            check(&artworkPixels(plain)==&plain.pixels,"other textures stay Android");
        }
        {
            ArtworkFrame none(&overlay,0);
            check(!artworkActive(),"no categories means no overlay");
        }
        check(overlay.decodedBytes()==4*2*4+3*3*4,"decoded textures are kept");
        overlay.trim(0);overlay.trim(0);
        check(overlay.decodedBytes()==0,"trimming drops textures not drawn since");
        fs::remove_all(work);
        std::cout<<"graphics options OK\n";
        return 0;
    }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}
