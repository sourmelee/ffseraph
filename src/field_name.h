#pragma once
#include "seraph.h"
#include <functional>
namespace seraph {
std::vector<std::string> fieldMemberNames(const Bytes& systemMessages,int language);
struct FieldNames {
    std::vector<std::string> defaults,members;
    std::function<void(int,const std::string&)> memberChanged;
};
using FieldTemporaryText=std::function<std::int32_t(int)>;
using FieldItemNameText=std::function<std::string(int)>;
// Story strings can look up item names after expanding live field work values.
std::string fieldNameText(const std::string&,const FieldNames&,const FieldTemporaryText& temporary={},
    const FieldItemNameText& item={});
inline bool fieldTemporaryTextLegacyBoundary(const std::string& reason) {
    return reason.rfind("Text needs original regular-name provider: tmp",0)==0;
}
inline bool fieldItemTextLegacyBoundary(const std::string& reason) {
    return reason.rfind("Text needs original regular-name provider: ite",0)==0;
}
struct FieldSystemTextReferences {
    FieldTemporaryText temporary;
    FieldItemNameText item;
};
std::string fieldSystemText(const std::string&,const FieldNames&,const FieldSystemTextReferences&);
using BattleVariableText=std::function<std::int32_t(int)>;
struct BattleResultTextReferences {
    BattleVariableText scriptValue;
    std::function<std::string(int)> item;
};
std::string fieldBattleText(const std::string&,const FieldNames&,const BattleVariableText&,
    const BattleResultTextReferences& result={});
enum class FieldNameAction {none,restore,accept};
struct FieldNameInput {
    std::string text,backup,caption;
    int member=-1,option=0,inputMode=0,stage=0,elapsed=0,frames=0;
    bool prepared=false,active=false;
    // Parse title/name, reset the member to its localized default, parse backup.
    void set(int title,int name,int target,int option,FieldNames&,
        const std::function<std::string(int,const FieldNames&)>& parse);
    void open();
    // NameInputFunc: platform text entry is a separate seam. ASCII text is six chars.
    bool action(FieldNameAction,FieldNames&,const std::function<void(int)>& sound);
    void edit(const std::string&);
    // MenuFunc's original five-frame open/close delay, without field ticks.
    bool tick(FieldNameAction,FieldNames&,const std::function<void(int)>& sound);
};
}
