// Final Fantasy VIII: one weapon a character, of their own kind; it gives
// strength and says how well they hit (80021C10, 800231E0 of the main
// program; FFSentinel tools/ff8_junction.py, value_of and work_out). Weapons
// lie in no bag: a shop makes a better one of the one there is.
#include "weapons.h"
#include <stdexcept>

namespace seraph::neutral {
namespace {
constexpr std::string_view me="ff8-weapons";

class Ff8Weapons final:public Provider,public EquipmentDoor {
public:
    explicit Ff8Weapons(const Tables& tables):rows_(tables.table("weapons").rows),characters_(tables.table("characters").rows),
        character_(reads(tables,me,"weapons","character")),hit_(reads(tables,me,"weapons","hit")),strength_(reads(tables,me,"weapons","strength")),
        first_(reads(tables,me,"starting_characters","weapon")){}
    void bring(ValueList& values) const override {
        ValueRule rule;rule.name="hit";rule.provider=me;rule.least=0;rule.most=255;values.add(std::move(rule));
    }
    void bind(const ValueList& values) override {hitAt_=std::size_t(values.need("hit",me));strengthAt_=std::size_t(values.need("strength",me));}
    void begin(Character& c) const override {
        if(c.row<0||std::size_t(c.row)>=characters_)throw std::logic_error("ff8-weapons: no such character");
        const int weapon=int(first_.number(std::size_t(c.row)));
        if(std::size_t(weapon)>=rows_)throw std::runtime_error("The module's table \"starting_characters\" names a weapon that is not there.");
        c.worn[0]=weapon;
    }
    void stage(const Character& c,Stage& s) const override {
        if(c.worn[0]<0||std::size_t(c.worn[0])>=rows_)throw std::runtime_error("A character of these rules has no weapon.");
        s.base[strengthAt_]+=int(strength_.number(std::size_t(c.worn[0])));
        s.base[hitAt_]+=int(hit_.number(std::size_t(c.worn[0])));
    }
    const EquipmentDoor* equipment() const override {return this;}

    const std::vector<Place>& places() const override {return places_;}
    std::size_t count(std::size_t) const override {return rows_;}
    bool mayWear(int characterRow,std::size_t place,int row) const override {
        return place==0&&row>=0&&std::size_t(row)<rows_&&int(character_.number(std::size_t(row)))==characterRow;
    }
    bool fromBag() const override {return false;}
private:
    std::size_t rows_,characters_;
    const Column &character_,&hit_,&strength_,&first_;
    std::vector<Place> places_{{"weapon","weapons",false}};
    std::size_t hitAt_=0,strengthAt_=0;
};
}
std::unique_ptr<Provider> makeFf8Weapons(const Tables& tables){return std::make_unique<Ff8Weapons>(tables);}
}
