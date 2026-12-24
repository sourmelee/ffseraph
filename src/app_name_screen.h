#pragma once
// The name screen: a grid of letters moved with the directional buttons, in
// the manner of the 16-bit Final Fantasy games. It edits the same six ASCII
// characters as the original's text field (FieldNameInput); the grid, its
// pages and its commands are presentation only, laid out by scene_pages.h.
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
    int commandRows=1;     // 2 where the page splits them: the letter pages, then the rest
    // Every edge wraps; the commands sit under the letters.
    void move(int dx,int dy){
        const int n=commands();
        const auto range=[&](int row){return commandRows<2?std::array<int,2>{0,n}:row?std::array<int,2>{3,n}:std::array<int,2>{0,3};};
        const auto enter=[&](int row,int column){ // from a letter column
            const auto [from,to]=range(row);cursor=nameGridCells+from+column*(to-from)/nameGridColumns;
        };
        if(onCommand()){
            const int at=cursor-nameGridCells,row=commandRows>1&&at>=3;const auto [from,to]=range(row);const int count=to-from;
            if(dy){
                const int column=((at-from)*nameGridColumns+nameGridColumns/2)/count,next=row+dy;
                if(next>=0&&next<commandRows)enter(next,column);
                else cursor=(dy<0?nameGridRows-1:0)*nameGridColumns+column;
                return;
            }
            cursor=nameGridCells+from+((at-from+dx)%count+count)%count;return;
        }
        int column=cursor%nameGridColumns,row=cursor/nameGridColumns;
        if(dx)column=((column+dx)%nameGridColumns+nameGridColumns)%nameGridColumns;
        if(dy){
            row+=dy;
            if(row<0||row>=nameGridRows){enter(row<0?commandRows-1:0,column);return;}
        }
        cursor=row*nameGridColumns+column;
    }
    void turnPage(int delta){page=((page+delta)%3+3)%3;}
    static const char* commandLabel(NameCommand c){
        switch(c){case NameCommand::upper:return "ABC";case NameCommand::lower:return "abc";case NameCommand::symbols:return "123";
        case NameCommand::erase:return "Back";case NameCommand::restore:return "Default";case NameCommand::done:return "Done";
        default:return "Keyboard";}
    }
};
}
