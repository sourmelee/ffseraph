#pragma once
// The name screen: a grid of letters moved with the directional buttons, in
// the manner of the 16-bit Final Fantasy games. It edits the same six ASCII
// characters as the original's text field (FieldNameInput); the grid, its
// pages and its commands are presentation only.
#include <array>
#include <string>
#include <vector>

namespace seraph {
inline constexpr int nameGridColumns=10,nameGridRows=3,nameGridCells=nameGridColumns*nameGridRows;
inline constexpr int nameLength=6;
inline constexpr std::array<const char*,3> namePages{
    "ABCDEFGHIJKLMNOPQRSTUVWXYZ.,-'",
    "abcdefghijklmnopqrstuvwxyz!?& ",
    "0123456789+*/:;()#%=~_\"@$^.,-'"};
enum class NameCommand {upper,lower,symbols,erase,restore,done,keyboard};
struct NameScreen {
    int page=0,cursor=0;   // cursor: 0..29 letters, then the commands
    bool keyboard=false;   // the Keyboard command is offered (a system keyboard exists)
    int commands()const{return keyboard?7:6;}
    int cells()const{return nameGridCells+commands();}
    bool onCommand()const{return cursor>=nameGridCells;}
    NameCommand command()const{return NameCommand(cursor-nameGridCells);}
    char letter()const{return namePages[std::size_t(page)][std::size_t(cursor)];}
    void reset(bool systemKeyboard){page=0;cursor=0;keyboard=systemKeyboard;}
    void toDone(){cursor=nameGridCells+int(NameCommand::done);}
    // Every edge wraps; the command row sits under the letters.
    void move(int dx,int dy){
        const int n=commands();
        if(onCommand()){
            int at=cursor-nameGridCells;
            if(dx)at=((at+dx)%n+n)%n;
            if(dy){
                const int column=(at*nameGridColumns+nameGridColumns/2)/n;
                cursor=(dy<0?nameGridRows-1:0)*nameGridColumns+column;return;
            }
            cursor=nameGridCells+at;return;
        }
        int column=cursor%nameGridColumns,row=cursor/nameGridColumns;
        if(dx)column=((column+dx)%nameGridColumns+nameGridColumns)%nameGridColumns;
        if(dy){
            row+=dy;
            if(row<0||row>=nameGridRows){cursor=nameGridCells+column*n/nameGridColumns;return;}
        }
        cursor=row*nameGridColumns+column;
    }
    void turnPage(int delta){page=((page+delta)%3+3)%3;}
    // Design-space rectangles (640x384). The grid spans the screen so the
    // pointing hand fits between two letters down to a 400x240 screen.
    static std::array<int,4> letterRect(int cell){
        return {25+(cell%nameGridColumns)*59,126+(cell/nameGridColumns)*36,59,32};
    }
    // Command widths follow their labels, so that the gap before each
    // label has room for the hand.
    std::array<int,4> commandRect(int index)const{
        int total=0,before=0,own=0;
        for(int i=0;i<commands();++i){
            const int weight=int(std::char_traits<char>::length(commandLabel(NameCommand(i))))+4;
            if(i<index)before+=weight;
            if(i==index)own=weight;
            total+=weight;
        }
        return {20+600*before/total,252,600*own/total,32};
    }
    std::array<int,4> rect(int cell)const{return cell<nameGridCells?letterRect(cell):commandRect(cell-nameGridCells);}
    static std::array<int,4> nameBox(){return {214,72,212,40};}
    static const char* commandLabel(NameCommand c){
        switch(c){case NameCommand::upper:return "ABC";case NameCommand::lower:return "abc";case NameCommand::symbols:return "123";
        case NameCommand::erase:return "Back";case NameCommand::restore:return "Default";case NameCommand::done:return "Done";
        default:return "Keyboard";}
    }
    int cellAt(double x,double y)const{
        for(int i=0;i<cells();++i){
            const auto r=rect(i);
            if(x>=r[0]&&x<r[0]+r[2]&&y>=r[1]&&y<r[1]+r[3])return i;
        }
        return -1;
    }
};
}
