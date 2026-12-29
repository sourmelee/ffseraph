#pragma once
// The values of a character and how they are reckoned (docs/MODULES.md, rule 5).
//
// A provider brings values by name; none is built into the core. A value is
// reckoned from three things the stages of a ruleset put together: what it
// starts from, hundredths of that added to it, and a plain sum on top. Then
// the final of another value may be added (attack: strength), and it is kept
// between its least and its most. All division is toward zero.
#include <climits>
#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

namespace seraph::neutral {
constexpr int share(int value,int hundredths){return value*hundredths/100;}

enum class Holds {nothing,hp,mp}; // the value is the most a character's HP or MP can be
struct ValueRule {
    std::string name;
    int least=INT_MIN,most=INT_MAX; // when it is reckoned
    int plus=-1;                    // the value whose final is added, -1 none; it stands before this one
    int atRest=INT_MIN;             // the least it is in the end, after every stage had its say
    Holds holds=Holds::nothing;
    std::string provider;           // who brought it
};
class ValueList {
public:
    // Throws when the name is there already.
    int add(ValueRule);
    int find(std::string_view name) const; // -1 none
    // Throws with a sentence that names the value and who asks for it.
    int need(std::string_view name,std::string_view provider) const;
    std::size_t size() const {return rules_.size();}
    const ValueRule& operator[](std::size_t i) const {return rules_[i];}
private:
    std::vector<ValueRule> rules_;
};
}
