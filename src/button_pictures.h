#pragma once
// Pictures of keys and controller buttons for the prompts, drawn here pixel
// by pixel (FFSeraph's own; no system's artwork). In a text each one is a
// character of Unicode's private range, so prompts are measured, wrapped and
// cut like any other text; the canvas draws the picture in its place, one
// picture pixel to one font pixel.
#include "desktop_controls.h"
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace seraph::buttons {
enum class Family {xbox,playstation,nintendo};
// U+E000 + 16*family + button bit, U+E030 the touch pad's buttons, U+E040 +
// lit arms (up 1, down 2, left 4, right 8) a D-pad, U+E100 + key code a key.
inline constexpr char32_t padFirst=0xe000,touchFirst=0xe030,dpadFirst=0xe040,keyFirst=0xe100;
enum Touch {touchConfirm,touchCancel,touchMenu,touchPause};
struct Picture {int width=0,height=0;std::vector<std::uint32_t> rgba;}; // 0xRRGGBBAA; width 0: none

inline std::string text(char32_t c){
    return {char(0xe0|(c>>12)),char(0x80|((c>>6)&0x3f)),char(0x80|(c&0x3f))};
}
// The picture character at text[i], or 0. PixelMplus12 has nothing there.
inline char32_t at(std::string_view t,std::size_t i){
    if(i+2>=t.size()||static_cast<unsigned char>(t[i])!=0xee)return 0;
    const char32_t c=0xe000|((static_cast<unsigned char>(t[i+1])&0x3fU)<<6)|(static_cast<unsigned char>(t[i+2])&0x3fU);
    return c<keyFirst+0x100?c:0;
}
inline bool any(std::string_view t){for(std::size_t i=0;i<t.size();++i)if(at(t,i))return true;return false;}

namespace detail {
// 5x7 capitals and digits for the faces of keys and buttons.
inline const std::uint8_t* letter(char c){
    static constexpr std::uint8_t digits[10][7]={
        {0x0e,0x11,0x13,0x15,0x19,0x11,0x0e},{0x04,0x0c,0x04,0x04,0x04,0x04,0x0e},{0x0e,0x11,0x01,0x06,0x08,0x10,0x1f},
        {0x1e,0x01,0x01,0x0e,0x01,0x01,0x1e},{0x02,0x06,0x0a,0x12,0x1f,0x02,0x02},{0x1f,0x10,0x1e,0x01,0x01,0x11,0x0e},
        {0x0e,0x10,0x10,0x1e,0x11,0x11,0x0e},{0x1f,0x01,0x02,0x04,0x04,0x04,0x04},{0x0e,0x11,0x11,0x0e,0x11,0x11,0x0e},
        {0x0e,0x11,0x11,0x0f,0x01,0x01,0x0e}};
    static constexpr std::uint8_t capitals[26][7]={
        {0x0e,0x11,0x11,0x1f,0x11,0x11,0x11},{0x1e,0x11,0x11,0x1e,0x11,0x11,0x1e},{0x0e,0x11,0x10,0x10,0x10,0x11,0x0e},
        {0x1e,0x11,0x11,0x11,0x11,0x11,0x1e},{0x1f,0x10,0x10,0x1e,0x10,0x10,0x1f},{0x1f,0x10,0x10,0x1e,0x10,0x10,0x10},
        {0x0e,0x11,0x10,0x17,0x11,0x11,0x0e},{0x11,0x11,0x11,0x1f,0x11,0x11,0x11},{0x0e,0x04,0x04,0x04,0x04,0x04,0x0e},
        {0x07,0x02,0x02,0x02,0x02,0x12,0x0c},{0x11,0x12,0x14,0x18,0x14,0x12,0x11},{0x10,0x10,0x10,0x10,0x10,0x10,0x1f},
        {0x11,0x1b,0x15,0x15,0x11,0x11,0x11},{0x11,0x11,0x19,0x15,0x13,0x11,0x11},{0x0e,0x11,0x11,0x11,0x11,0x11,0x0e},
        {0x1e,0x11,0x11,0x1e,0x10,0x10,0x10},{0x0e,0x11,0x11,0x11,0x15,0x12,0x0d},{0x1e,0x11,0x11,0x1e,0x14,0x12,0x11},
        {0x0f,0x10,0x10,0x0e,0x01,0x01,0x1e},{0x1f,0x04,0x04,0x04,0x04,0x04,0x04},{0x11,0x11,0x11,0x11,0x11,0x11,0x0e},
        {0x11,0x11,0x11,0x11,0x11,0x0a,0x04},{0x11,0x11,0x11,0x15,0x15,0x1b,0x11},{0x11,0x11,0x0a,0x04,0x0a,0x11,0x11},
        {0x11,0x11,0x0a,0x04,0x04,0x04,0x04},{0x1f,0x01,0x02,0x04,0x08,0x10,0x1f}};
    static constexpr std::uint8_t plus[7]={0,0x04,0x04,0x1f,0x04,0x04,0},minus[7]={0,0,0,0x1f,0,0,0};
    return c>='0'&&c<='9'?digits[c-'0']:c>='A'&&c<='Z'?capitals[c-'A']:c=='+'?plus:c=='-'?minus:nullptr;
}
struct Drawing {
    Picture p;
    Drawing(int w,int h){p.width=w;p.height=h;p.rgba.assign(std::size_t(w)*unsigned(h),0);}
    void dot(int x,int y,std::uint32_t c){if(x>=0&&y>=0&&x<p.width&&y<p.height)p.rgba[std::size_t(y)*unsigned(p.width)+unsigned(x)]=c;}
    void box(int x,int y,int w,int h,std::uint32_t c){for(int j=0;j<h;++j)for(int i=0;i<w;++i)dot(x+i,y+j,c);}
    // Corners cut by `top` and `bottom` pixels.
    void plate(int x,int y,int w,int h,int top,int bottom,std::uint32_t c){
        for(int j=0;j<h;++j){
            const int in=std::max({0,top-j,bottom-(h-1-j)});
            box(x+in,y+j,w-2*in,1,c);
        }
    }
    void word(std::string_view t,int x,int y,std::uint32_t c){
        for(char ch:t){
            if(const auto* rows=letter(ch))for(int j=0;j<7;++j)for(int i=0;i<5;++i)if(rows[j]&(16>>i))dot(x+i,y+j,c);
            x+=6;
        }
    }
    void mask(const char* const* rows,int count,int x,int y,std::uint32_t c){
        for(int j=0;j<count;++j)for(int i=0;rows[j][i];++i)if(rows[j][i]=='#')dot(x+i,y+j,c);
    }
};
inline int wordWidth(std::string_view t){return int(t.size())*6-1;}
inline constexpr std::uint32_t pale=0xeef1f9ff,shade=0x8f9bc2ff,dark=0x1b2242ff,slate=0x465284ff,steel=0xb9c4e0ff,gold=0xffc93cff,white=0xffffffff;
// Every picture has a clear column on each side.
inline Picture keyCap(std::string_view name){
    const int w=std::max(9,wordWidth(name)+4);Drawing d(w+2,11);
    d.plate(1,1,w,10,1,1,shade);d.plate(1,0,w,9,1,1,pale);d.word(name,1+(w-wordWidth(name))/2,1,dark);
    return std::move(d.p);
}
inline Picture arrowKey(int direction){ // 0 up, 1 down, 2 left, 3 right
    Drawing d(13,11);d.plate(1,1,11,10,1,1,shade);d.plate(1,0,11,9,1,1,pale);
    for(int i=0;i<4;++i)for(int j=-i;j<=i;++j){
        const int a=direction==0||direction==2?i:3-i;
        if(direction<2)d.dot(6+j,2+(direction==0?i:3-i)+(direction==0?0:1),dark);
        else d.dot(4+a+(direction==2?0:1),4+j,dark);
    }
    return std::move(d.p);
}
inline Drawing disc(std::uint32_t c){
    Drawing d(13,11);d.plate(1,0,11,11,3,3,c);
    for(int side:{0,1})for(int end:{0,1})d.dot(side?10:2,end?9:1,c); // rounder than cut corners
    return d;
}
inline Picture face(char name,std::uint32_t plate,std::uint32_t ink){
    auto d=disc(plate);d.word(std::string_view(&name,1),4,2,ink);return std::move(d.p);
}
inline Picture shoulder(std::string_view name,bool trigger){
    const int w=wordWidth(name)+6;Drawing d(w+2,11);
    d.plate(1,0,w,11,trigger?4:2,1,steel);d.word(name,4,trigger?3:2,dark);return std::move(d.p);
}
inline Picture pill(std::string_view name){
    const int w=wordWidth(name)+8;Drawing d(w+2,11);d.plate(1,0,w,11,3,3,slate);d.word(name,5,2,white);return std::move(d.p);
}
inline Picture dpad(unsigned lit){
    Drawing d(13,11);
    d.box(5,0,3,11,steel);d.box(1,4,11,3,steel);
    if(lit){
        d.box(5,0,3,11,0x8794c6ff);d.box(1,4,11,3,0x8794c6ff);
        if(lit&1)d.box(5,0,3,4,gold);
        if(lit&2)d.box(5,7,3,4,gold);
        if(lit&4)d.box(1,4,4,3,gold);
        if(lit&8)d.box(8,4,4,3,gold);
    }
    return std::move(d.p);
}
inline Picture shape(int which){ // cross, circle, square, triangle
    static constexpr const char* cross[]{"#.....#",".#...#.","..#.#..","...#...","..#.#..",".#...#.","#.....#"};
    static constexpr const char* circle[]{"..###..",".#...#.","#.....#","#.....#","#.....#",".#...#.","..###.."};
    static constexpr const char* square[]{"#######","#.....#","#.....#","#.....#","#.....#","#.....#","#######"};
    static constexpr const char* triangle[]{"...#...","..#.#..","..#.#..",".#...#.",".#...#.","#######"};
    auto d=disc(0x2a3157ff);
    if(which==0)d.mask(cross,7,3,2,0x9ec2ffff);
    else if(which==1)d.mask(circle,7,3,2,0xff9a92ff);
    else if(which==2)d.mask(square,7,3,2,0xf5b0e4ff);
    else d.mask(triangle,6,3,2,0x8fe8c4ff);
    return std::move(d.p);
}
// The words on a key, empty where it has no picture.
inline std::string keyWord(unsigned key){
    using namespace desktop;
    if(key>=keyF1&&key<=keyF12)return "F"+std::to_string(key-keyF1+1);
    switch(key){
    case keyReturn:return "ENTER";case keyShift:return "SHIFT";case keyBack:return "BKSP";case keyEscape:return "ESC";
    case keyTab:return "TAB";case keySpace:return "SPACE";case keyInsert:return "INS";case keyDelete:return "DEL";
    default:return (key>='A'&&key<='Z')||(key>='0'&&key<='9')?std::string(1,char(key)):std::string{};
    }
}
}

inline Picture picture(char32_t code){
    using namespace detail;
    if(code>=keyFirst&&code<keyFirst+0x100){
        const unsigned key=unsigned(code-keyFirst);
        if(key==desktop::keyUp)return arrowKey(0);
        if(key==desktop::keyDown)return arrowKey(1);
        if(key==desktop::keyLeft)return arrowKey(2);
        if(key==desktop::keyRight)return arrowKey(3);
        const auto name=keyWord(key);
        return name.empty()?Picture{}:keyCap(name);
    }
    if(code>=dpadFirst&&code<dpadFirst+16)return dpad(unsigned(code-dpadFirst));
    if(code>=touchFirst&&code<touchFirst+4)switch(int(code-touchFirst)){
        case touchConfirm:return face('A',pale,dark);case touchCancel:return face('B',pale,dark);
        case touchMenu:return pill("MENU");
        default:{Drawing d(13,11);d.plate(1,0,11,11,2,2,pale);d.box(4,3,2,5,dark);d.box(7,3,2,5,dark);return std::move(d.p);}
    }
    if(code<padFirst||code>=touchFirst)return {};
    const auto family=Family((code-padFirst)/16);const int bit=int(code-padFirst)%16;
    if(bit<4)return dpad(1U<<bit);
    const bool ps=family==Family::playstation,nintendo=family==Family::nintendo;
    switch(bit){
#if defined(__PS4__)
    case 4:return pill("OPTIONS");case 5:return pill("TOUCH");
#elif defined(__XSDK__)
    case 4:return pill("START");case 5:return pill("BACK");
#elif defined(__3DS__) || defined(__vita__)
    case 4:return pill("START");case 5:return pill("SELECT");
#else
    case 4:return nintendo?face('+',pale,dark):pill("START");case 5:return nintendo?face('-',pale,dark):pill("SELECT");
#endif
    case 6:return pill("L3");case 7:return pill("R3");
#if defined(__vita__)
    case 8:return shoulder("L",false);case 9:return shoulder("R",false);
#else
    case 8:return shoulder(ps?"L1":nintendo?"L":"LB",false);case 9:return shoulder(ps?"R1":nintendo?"R":"RB",false);
#endif
    case 10:return shoulder(ps?"L2":nintendo?"ZL":"LT",true);case 11:return shoulder(ps?"R2":nintendo?"ZR":"RT",true);
    default:break;
    }
    if(ps)return shape(bit-12);
    const char name="ABXY"[bit-12];
    if(nintendo)return face(name,pale,dark);
    constexpr std::uint32_t plates[]{0x3c8f4aff,0xc0453fff,0x3a6fc8ff,0xb98a17ff};
    return face(name,plates[bit-12],white);
}
// The pictures of a binding: a button or a combination, and a key. Empty
// where there is none, and the caller writes the name.
inline std::string pad(unsigned buttons,Family family){
    std::string t;
    if(const unsigned arms=buttons&15U){t+=text(dpadFirst+arms);buttons&=~15U;}
    for(unsigned i=4;i<16;++i)if(buttons&(1U<<i)){if(!t.empty())t+="+";t+=text(padFirst+16*char32_t(family)+i);}
    return t;
}
inline std::string key(unsigned code){return code<0x100&&picture(keyFirst+code).width?text(keyFirst+code):std::string{};}
inline std::string touch(Touch b){return text(touchFirst+char32_t(b));}
}
