// The name screen's grid: pages, wrap at every edge, commands and hit testing.
#include "../src/app_name_screen.h"
#include <cstdio>
#include <cstring>
using namespace seraph;
namespace {
int failures=0;
void check(bool ok,const char* what){if(!ok){std::printf("FAIL %s\n",what);++failures;}}
}
int main(){
    for(const char* page:namePages)check(std::strlen(page)==std::size_t(nameGridCells),"each page fills the grid");
    for(const char* page:namePages)for(const char* c=page;*c;++c)check(*c>=32&&*c<127&&*c!='<'&&*c!='>',"letters are plain ASCII the name field accepts");
    NameScreen n;n.reset(false);
    check(n.cells()==36&&n.cursor==0&&n.letter()=='A',"starts on A with six commands");
    n.move(-1,0);check(n.cursor==9&&n.letter()=='J',"Left from the first column wraps to the last");
    n.move(1,0);check(n.cursor==0,"Right from the last column wraps to the first");
    n.move(0,-1);check(n.onCommand()&&n.command()==NameCommand::upper,"Up from the top row reaches the commands");
    n.move(-1,0);check(n.command()==NameCommand::done,"Left on the first command wraps to Done");
    n.move(0,1);check(!n.onCommand()&&n.cursor/nameGridColumns==0,"Down from the commands wraps to the top row");
    n.cursor=25;n.move(0,1);check(n.onCommand(),"Down from the last row reaches the commands");
    n.move(0,-1);check(n.cursor/nameGridColumns==nameGridRows-1,"Up from the commands returns to the last row");
    n.turnPage(1);check(n.page==1&&namePages[1][0]=='a',"Next page shows small letters");
    n.turnPage(-2);check(n.page==2,"Pages wrap");
    n.toDone();check(n.command()==NameCommand::done,"toDone lands on Done");
    NameScreen k;k.reset(true);
    check(k.cells()==37&&std::strcmp(NameScreen::commandLabel(NameCommand(6)),"Keyboard")==0,"a system keyboard adds the Keyboard command");
    for(int i=0;i<k.cells();++i){
        const auto r=k.rect(i);
        check(k.cellAt(r[0]+r[2]/2.0,r[1]+r[3]/2.0)==i,"every cell is found by its centre");
        check(r[0]>=16&&r[0]+r[2]<=624,"cells stay inside the window");
    }
    check(k.cellAt(10,10)<0,"a tap outside finds nothing");
    if(!failures)std::printf("name screen OK\n");
    return failures?1:0;
}
