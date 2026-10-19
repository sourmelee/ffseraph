#pragma once
#include "seraph.h"
#include <functional>
namespace seraph {
struct FieldHelpColumn {std::string title;std::vector<std::string> lines;};
struct FieldHelpCatalog {
    std::vector<FieldHelpColumn> columns;
    int pageCount(int column) const;
};
// LoadMessageData section 3, the section-14 ranges, then LoadHelp trimming.
FieldHelpCatalog fieldHelpCatalog(const Bytes& systemMessages,int language);
struct FieldHelpKeys {std::uint32_t trigger=0,repeat=0;int widget=0,hover=0;};
struct FieldHelpInput {
    // MenuClass +888..8a0 and MenuFunc +4/+8/+18, separately owned from field.
    int current=0,next=0,column=0,page=0,returnMode=-1,topStart=1,top=0;
    int stage=0,elapsed=0,frames=0,scroll=0,columnScroll=0;
    bool prepared=false,active=false;
    unsigned widgetResets=0;
    std::array<int,2> soft{};
    void set(int column,int page,bool fromTop,const FieldHelpCatalog&);
    void open();
    bool action(const FieldHelpKeys&,const FieldHelpCatalog&,const std::function<void(int)>& sound);
    bool tick(const FieldHelpKeys&,const FieldHelpCatalog&,const std::function<void(int)>& sound);
    // PC adapter for the original touch scroll owner; never changes column/page.
    void scrollBy(int pixels,const FieldHelpCatalog&);
private:
    void resetWidget();
};
}
