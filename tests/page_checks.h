#pragma once
// Texts that do not fit their place on a page of the menu looks. In a list
// they end in an ellipsis and scroll once their row is chosen; anywhere else
// nothing may be cut, except names a page only shows (`names`), which scroll
// by themselves.
#include "field_menu.h"
#include <algorithm>
#include <functional>
#include <string>

namespace seraph {
template<class Report> int cutTexts(const FieldMenuPresentation& p,const std::function<int(const std::string&)>& width,
    const std::vector<std::string>& names,const Report& report){
    int rows=0;
    for(const auto& t:p.text){
        if(t.width<=0||(width(t.text)-1)*(t.fontSize>14?2:1)<=t.width)continue; // the last column of a letter is its spacing
        const int x=t.x+t.width/2,y=t.y+t.height/2;
        const auto in=[&](const std::array<int,4>& r){return x>=r[0]&&x<r[0]+r[2]&&y>=r[1]&&y<r[1]+r[3];};
        if(std::any_of(p.lists.begin(),p.lists.end(),in)||std::any_of(p.members.begin(),p.members.end(),[&](const auto& m){return in(m.rect);})){++rows;continue;}
        if(std::none_of(names.begin(),names.end(),[&](const std::string& n){return t.text.find(n)!=std::string::npos;}))
            report("\""+t.text+"\" needs "+std::to_string(width(t.text)-1)+" and has "+std::to_string(t.width));
    }
    return rows;
}
}
