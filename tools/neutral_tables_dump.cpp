// Reads packed tables (FFMD) and packed maps (FFMP) of game modules with the
// neutral core's readers and writes what was read in one line a file, or NO
// for a file that is refused.
// FFSentinel tools/module_agree.py compares these lines with its own reader's
// over thousands of damaged files: the two readers must agree on every one.
//
//   seraph_neutral_dump LIST     LIST names one file a line
#include "neutral/core/map.h"
#include "neutral/core/tables.h"
#include <fstream>
#include <iostream>
#include <iterator>
using namespace seraph::neutral;
int main(int argc,char** argv){
    if(argc!=2){std::cerr<<"usage: seraph_neutral_dump LIST\n";return 2;}
    std::ifstream list(argv[1]);std::string path;
    while(std::getline(list,path)){
        std::ifstream in(path,std::ios::binary);
        std::vector<std::uint8_t> b((std::istreambuf_iterator<char>(in)),std::istreambuf_iterator<char>());
        if(b.size()>=4&&b[0]=='F'&&b[1]=='F'&&b[2]=='M'&&b[3]=='P'){
            try{
                const auto m=ModuleMap::read(b);
                std::cout<<"OK M:"<<m.width<<":"<<m.height<<":"<<m.dots<<":"<<m.under<<":"<<m.facing<<":"<<m.startX<<":"<<m.startY;
                for(const auto& s:m.sheets)std::cout<<" S:"<<s;
                for(const auto& l:m.layers){std::cout<<" L:";for(const auto v:l)std::cout<<v<<",";}
                const auto marks=[](const char* name,const std::vector<std::uint8_t>& all){if(!all.empty()){std::cout<<name;for(const auto v:all)std::cout<<int(v)<<",";}};
                marks(" W:",m.levels[0].walls);
                std::cout<<" O:"<<m.top<<":"<<int(m.light);
                marks(" F:",m.levels[0].fronts);
                std::cout<<" E:"<<m.beyond<<":"<<m.round<<":"<<int(m.freeView);
                for(const auto& e:m.edges)std::cout<<":"<<e.round<<","<<e.paceX<<","<<e.paceY;
                marks(" U:",m.levels[0].lifts);
                for(std::size_t n=1;n<m.levels.size();++n){std::cout<<" R:"<<m.levels[n].round;marks(" W:",m.levels[n].walls);marks(" F:",m.levels[n].fronts);marks(" U:",m.levels[n].lifts);}
                const auto& far=m.behind;
                std::cout<<" B:"<<int(far.red)<<","<<int(far.green)<<","<<int(far.blue)<<":"<<far.pictures<<":"<<far.ticks<<":"<<far.driftX<<","<<far.driftY<<":"<<far.edge.paceX<<","<<far.edge.paceY<<":"<<far.name;
                for(const auto& one:m.moving)std::cout<<" A:"<<one.tile<<":"<<one.pictures<<":"<<one.ticks<<":"<<int(one.back);
                std::cout<<"\n";
            }catch(const std::exception&){std::cout<<"NO\n";}
            continue;
        }
        try{
            const auto t=Tables::read(b);
            std::cout<<"OK";
            for(const auto& table:t.all()){
                std::cout<<" T:"<<table.name<<":"<<table.rows;
                for(const auto& c:table.columns){
                    std::cout<<" C:"<<c.name<<":"<<columnKindName(c.kind);
                    if(c.kind==ColumnKind::list)std::cout<<":"<<columnKindName(c.element);
                    if(c.target>=0)std::cout<<">"<<t.all()[c.target].name;
                    for(std::size_t r=0;r<table.rows;++r){
                        if(c.kind==ColumnKind::text)std::cout<<"|"<<c.text(r);
                        else if(c.kind==ColumnKind::list){std::cout<<"|[";for(std::size_t i=0;i<c.listSize(r);++i)std::cout<<c.listValue(r,i)<<",";std::cout<<"]";}
                        else std::cout<<"|"<<c.number(r);
                    }
                }
            }
            std::cout<<"\n";
        }catch(const std::exception&){std::cout<<"NO\n";}
    }
}
