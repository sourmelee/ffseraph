#pragma once
// How far the story of a module has come, and what depends on it (docs/MODULES.md, "Scenes"): a number, marks, and a countdown. Rows of
// `people`, `exits`, `scenes` and `map_changes` say in four columns when they are there; a table without the columns is always there.
#include "tables.h"
#include <algorithm>
#include <cstdint>
#include <vector>

namespace seraph::neutral {
struct Story {
    int number=0;            // 0 in a new game
    std::vector<int> marks;  // 0 to 65535, in their order
    int clock=-1;            // steps of the game left, 30 a second; -1: no countdown
    bool marked(int mark) const {return std::binary_search(marks.begin(),marks.end(),mark);}
    void mark(int which,bool on=true){
        const auto at=std::lower_bound(marks.begin(),marks.end(),which);
        const bool there=at!=marks.end()&&*at==which;
        if(on&&!there)marks.insert(at,which);
        else if(!on&&there)marks.erase(at);
    }
    bool begun() const {return number||!marks.empty()||clock>=0;}
};
inline bool operator==(const Story& a,const Story& b){return a.number==b.number&&a.marks==b.marks&&a.clock==b.clock;}

struct When {
    std::int64_t from=0,before=-1,needs=-1,without=-1; // the number is at least, and below; the mark is set, and is not. -1: not asked
    bool holds(const Story& s) const {
        return s.number>=from&&(before<0||s.number<before)&&(needs<0||s.marked(int(needs)))&&(without<0||!s.marked(int(without)));
    }
};
// The four columns of a table, as far as it has them.
class WhenColumns {
public:
    explicit WhenColumns(const Table& t):from_(of(t,"from")),before_(of(t,"before")),needs_(of(t,"needs")),without_(of(t,"without")){}
    When row(std::size_t i) const {return {from_?from_->number(i):0,before_?before_->number(i):-1,needs_?needs_->number(i):-1,without_?without_->number(i):-1};}
private:
    static const Column* of(const Table& t,const char* name){
        const auto* c=t.find(name);
        return c&&c->kind!=ColumnKind::text&&c->kind!=ColumnKind::list?c:nullptr;
    }
    const Column *from_,*before_,*needs_,*without_;
};
}
