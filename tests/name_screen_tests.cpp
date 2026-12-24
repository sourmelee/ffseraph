// The name screen's grid: pages, wrap at every edge and commands.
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
    // Two rows of commands: the letter pages, then the rest.
    k.commandRows=2;k.cursor=0;
    k.move(0,-1);check(k.command()==NameCommand::erase,"Up from the top row reaches the lower commands");
    k.move(0,-1);check(k.command()==NameCommand::upper,"Up again reaches the letter pages");
    k.move(-1,0);check(k.command()==NameCommand::symbols,"Left wraps within a row of commands");
    k.move(0,1);check(k.command()==NameCommand::done||k.command()==NameCommand::keyboard,"Down reaches the command below");
    k.move(1,0);k.move(1,0);k.move(1,0);k.move(1,0);check(k.onCommand()&&int(k.command())>=3,"Right wraps within the lower row");
    k.move(0,1);check(!k.onCommand()&&k.cursor<nameGridColumns,"Down from the last commands wraps to the top row");
    for(int from=0;from<k.cells();++from)for(auto [dx,dy]:{std::array<int,2>{1,0},{-1,0},{0,1},{0,-1}}){k.cursor=from;k.move(dx,dy);check(k.cursor>=0&&k.cursor<k.cells(),"The cursor stays on the page");}
    if(!failures)std::printf("name screen OK\n");
    return failures?1:0;
}
