// The module's tables as a battle of Final Fantasy VII reads them.
#include "book.h"
#include <array>
#include <stdexcept>

namespace seraph::neutral::ff7 {
namespace {
constexpr std::string_view me="ff7-battle";
std::string trimmed(std::string s){while(!s.empty()&&s.back()==' ')s.pop_back();return s;}
// The records of spells, breaks of limits and monsters' attacks are one kind, those of things nearly so.
std::vector<Deal> deals(const Tables& t,std::string_view table){
    const auto of=[&](std::string_view column)->const Column&{return reads(t,me,table,column);};
    const bool things=table=="items";
    const auto &name=of("name"),&targets=of("targets"),&show=of("show"),&rule=of("damage_rule"),&power=of("power"),&change=of("status_change"),&extra=of("extra"),&value=of("extra_value"),
        &statuses=of("statuses"),&elements=of("elements"),&special=of("special");
    const Column *help=table=="monster_attacks"?nullptr:&of("help");
    const Column *hit=things?nullptr:&of("hit"),*mp=things?nullptr:&of("mp");
    std::vector<Deal> out(t.table(table).rows);
    for(std::size_t i=0;i<out.size();++i){
        auto& d=out[i];
        d.name=trimmed(name.text(i));
        if(help)d.help=help->text(i);
        if(hit)d.hit=int(hit->number(i));
        if(mp)d.mp=int(mp->number(i));
        d.targets=int(targets.number(i));d.show=int(show.number(i));d.rule=int(rule.number(i));d.power=int(power.number(i));
        d.change=int(change.number(i));d.extra=int(extra.number(i));d.extraValue=int(value.number(i));
        d.statuses=std::uint32_t(statuses.number(i));d.special=std::uint32_t(special.number(i));
        d.hasElements=elements.number(i)!=none16;d.elements=d.hasElements?std::uint32_t(elements.number(i)):0;
    }
    return out;
}
template<std::size_t many> std::array<int,many> listOf(const Column& c,std::size_t row){
    if(c.listSize(row)!=many)throw std::runtime_error("The module's table \"monsters\" has a list \""+c.name+"\" that is not "+std::to_string(many)+" long.");
    std::array<int,many> out{};
    for(std::size_t k=0;k<many;++k)out[k]=int(c.listValue(row,k));
    return out;
}
}
Book::Book(const Tables& t){
    const auto of=[&](std::string_view table,std::string_view column)->const Column&{return reads(t,me,table,column);};
    const auto wrong=[](const std::string& what){throw std::runtime_error("The module's tables of battle do not fit this game's rules: "+what+".");};
    attacks=deals(t,"attacks");things=deals(t,"items");breaks=deals(t,"limits");
    if(attacks.size()<0x70)wrong("there are fewer attacks than its rules name");
    {
        auto all=deals(t,"monster_attacks");
        const auto& number=of("monster_attacks","number");
        for(std::size_t i=0;i<all.size();++i)own.emplace(int(number.number(i)),std::move(all[i]));
    }
    {
        const auto &name=of("weapons","name"),&help=of("weapons","help"),&targets=of("weapons","targets"),&rule=of("weapons","damage_rule"),&attack=of("weapons","attack"),&critical=of("weapons","critical"),&hit=of("weapons","hit"),&elements=of("weapons","elements"),&special=of("weapons","special");
        for(std::size_t i=0;i<t.table("weapons").rows;++i)
            weapons.push_back({trimmed(name.text(i)),help.text(i),int(targets.number(i)),int(rule.number(i)),int(attack.number(i)),int(critical.number(i)),int(hit.number(i)),int(elements.number(i)),std::uint32_t(special.number(i))});
        const auto &evade=of("armour","evade"),&magic=of("armour","magic_evade");
        for(std::size_t i=0;i<t.table("armour").rows;++i)armour.push_back({int(evade.number(i)),int(magic.number(i))});
        const auto& besides=of("accessories","special_effect");
        for(std::size_t i=0;i<t.table("accessories").rows;++i)accessories.push_back(int(besides.number(i)));
    }
    {
        const auto number=[&](std::string_view column)->const Column&{return of("monsters",column);};
        const auto &name=number("name"),&level=number("level"),&dexterity=number("dexterity"),&luck=number("luck"),&evade=number("evade"),&strength=number("strength"),&defence=number("defence"),
            &magic=number("magic"),&magicDefence=number("magic_defence"),&elements=number("elements"),&answers=number("answers"),&chances_=number("chances"),&items=number("items"),
            &manipulated=number("manipulated"),&silence=number("silence"),&mp=number("mp"),&ap=number("ap"),&morphs=number("morphs_into"),&back=number("back_damage"),&hp=number("hp"),&exp=number("exp"),
            &gil=number("gil"),&allowed=number("statuses_allowed");
        for(std::size_t i=0;i<t.table("monsters").rows;++i){
            Beast b;
            b.name=trimmed(name.text(i));
            b.level=int(level.number(i));b.dexterity=int(dexterity.number(i));b.luck=int(luck.number(i));b.evade=int(evade.number(i));b.strength=int(strength.number(i));b.defence=int(defence.number(i));
            b.magic=int(magic.number(i));b.magicDefence=int(magicDefence.number(i));b.mp=int(mp.number(i));b.points=int(ap.number(i));b.morphs=int(morphs.number(i));b.backDamage=int(back.number(i));
            b.elements=listOf<8>(elements,i);b.answers=listOf<8>(answers,i);b.chances=listOf<4>(chances_,i);b.items=listOf<4>(items,i);b.manipulated=listOf<3>(manipulated,i);
            b.silence=int(silence.number(i));
            b.hp=std::uint32_t(hp.number(i));b.experience=std::uint32_t(exp.number(i));b.gil=std::uint32_t(gil.number(i));b.allowed=std::uint32_t(allowed.number(i));
            beasts.push_back(std::move(b));
        }
    }
    {
        const auto &next=of("battles","next_battle"),&escapes=of("battles","escape_counter"),&flags=of("battles","flags"),&kind=of("battles","kind"),&stage=of("battles","stage"),&monsters=of("battles","monsters"),
            &x=of("battles","x"),&y=of("battles","y"),&z=of("battles","z"),&rows=of("battles","rows"),&cover=of("battles","cover"),&placeFlags=of("battles","place_flags");
        for(std::size_t i=0;i<t.table("battles").rows;++i){
            Meeting m;
            m.next=int(next.number(i));m.escapes=int(escapes.number(i));m.flags=int(flags.number(i));m.kind=int(kind.number(i));m.stage=int(stage.number(i));
            const auto many=monsters.listSize(i);
            for(const Column* c:{&x,&y,&z,&rows,&cover,&placeFlags})if(c->listSize(i)!=many)wrong("battle "+std::to_string(i)+" does not say of every monster where it stands");
            if(many>6)wrong("battle "+std::to_string(i)+" has more than six monsters");
            for(std::size_t k=0;k<many;++k){
                const auto who=monsters.listValue(i,k);
                if(who<0||std::size_t(who)>=beasts.size())wrong("battle "+std::to_string(i)+" has a monster there is not");
                m.places.push_back({int(who),int(x.listValue(i,k)),int(y.listValue(i,k)),int(z.listValue(i,k)),int(rows.listValue(i,k)),int(cover.listValue(i,k)),std::uint32_t(placeFlags.listValue(i,k))});
            }
            meetings.push_back(std::move(m));
        }
    }
    const auto &aim=of("commands","targets"),&command=of("commands","name"),&told=of("commands","help");
    for(std::size_t i=0;i<t.table("commands").rows;++i){aims.push_back(int(aim.number(i)));commands.push_back(trimmed(command.text(i)));commandHelp.push_back(told.text(i));}
    if(aims.size()<32)wrong("there are fewer than 32 commands");
    const auto& number=of("random_table","number");
    for(std::size_t i=0;i<t.table("random_table").rows;++i)chances.push_back(std::uint8_t(number.number(i)));
    if(chances.size()!=256)wrong("the row of chances is not 256 long");
    const auto &kind=of("materia","kind"),&ap=of("materia","ap");
    for(std::size_t i=0;i<t.table("materia").rows;++i){
        stoneKinds.push_back(int(kind.number(i))&15);
        stoneSteps.emplace_back();
        for(std::size_t k=0;k<ap.listSize(i);++k)stoneSteps.back().push_back(int(ap.listValue(i,k)));
    }
    for(const std::string_view table:{std::string_view("items"),std::string_view("weapons"),std::string_view("armour"),std::string_view("accessories")}){
        const auto& not_=of(table,"not_allowed");
        auto& to=forbidden[std::string(table)];
        for(std::size_t i=0;i<t.table(table).rows;++i)to.push_back(int(not_.number(i)));
    }
}
}
