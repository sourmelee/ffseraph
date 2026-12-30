#include "book.h"
#include <stdexcept>

namespace seraph::neutral::ff9 {
namespace {
constexpr std::string_view me="ff9-battle";
std::runtime_error broken(const std::string& what){return std::runtime_error("The module's table "+what+".");}
}

Book::Book(const Tables& t){
    const auto column=[&](std::string_view table,std::string_view name)->const Column& {return reads(t,me,table,name);};
    const auto rows=[&](std::string_view table){return t.table(table).rows;};
    const auto whole=[&](std::string_view table,std::vector<Action>& out,bool helps){
        const Column &aim=column(table,"aim"),&rule=column(table,"rule"),&power=column(table,"power"),&element=column(table,"element"),&rate=column(table,"rate"),&how=column(table,"how"),
            &statuses=column(table,"statuses"),&mp=column(table,"mp"),&use=column(table,"use"),&name=column(table,"name");
        const Column *help=helps?&column(table,"help"):nullptr,*stands=helps?nullptr:&column(table,"stands");
        for(std::size_t i=0;i<rows(table);++i)
            out.push_back({std::uint32_t(aim.number(i)),int(rule.number(i)),int(power.number(i)),int(element.number(i)),int(rate.number(i)),int(how.number(i)),int(statuses.number(i)),int(mp.number(i)),int(use.number(i)),stands?int(stands->number(i)):-1,
                           name.text(i),help?help->text(i):std::string{}});
    };
    whole("actions",actions,true);
    whole("monster_attacks",attacks,false);
    if(actions.size()<192)throw broken("\"actions\" has fewer than 192 rows");
    {
        const Column &aim=column("effects","aim"),&rule=column("effects","rule"),&power=column("effects","power"),&element=column("effects","element"),&rate=column("effects","rate"),&statuses=column("effects","statuses");
        for(std::size_t i=0;i<rows("effects");++i)effects.push_back({std::uint32_t(aim.number(i)),std::uint32_t(statuses.number(i)),int(rule.number(i)),int(power.number(i)),int(element.number(i)),int(rate.number(i))});
        if(effects.size()<32)throw broken("\"effects\" has fewer than 32 rows");
    }
    {
        const Column &marks=column("weapons","marks"),&statuses=column("weapons","statuses"),&rule=column("weapons","rule"),&power=column("weapons","power"),&element=column("weapons","element"),&rate=column("weapons","rate");
        for(std::size_t i=0;i<rows("weapons");++i)weapons.push_back({int(marks.number(i)),int(statuses.number(i)),int(rule.number(i)),int(power.number(i)),int(element.number(i)),int(rate.number(i))});
    }
    {
        const Column &every=column("statuses","every"),&lasts=column("statuses","lasts"),&ends=column("statuses","ends"),&prevents=column("statuses","prevents");
        for(std::size_t i=0;i<rows("statuses");++i)states.push_back({int(every.number(i)),int(lasts.number(i)),std::uint32_t(ends.number(i)),std::uint32_t(prevents.number(i))});
        if(states.size()<32)throw broken("\"statuses\" has fewer than 32 rows");
        const Column& bits=column("status_sets","statuses");
        for(std::size_t i=0;i<rows("status_sets");++i)sets.push_back(std::uint32_t(bits.number(i)));
    }
    {
        const auto n=[&](std::string_view name)->const Column& {return column("monsters",name);};
        const Column &name=n("name"),&never=n("never"),&always=n("always"),&first=n("at_first"),&leaves=n("leaves"),&stolen=n("stolen");
        struct Part {const Column* from;int Beast::*to;};
        const std::array<Part,22> parts{{{&n("hp"),&Beast::hp},{&n("mp"),&Beast::mp},{&n("gil"),&Beast::gil},{&n("experience"),&Beast::experience},{&n("marks"),&Beast::marks},{&n("speed"),&Beast::speed},
            {&n("strength"),&Beast::strength},{&n("magic"),&Beast::magic},{&n("spirit"),&Beast::spirit},{&n("cancels"),&Beast::cancels},{&n("absorbs"),&Beast::absorbs},{&n("half"),&Beast::half},{&n("weak"),&Beast::weak},
            {&n("level"),&Beast::level},{&n("family"),&Beast::family},{&n("defence"),&Beast::defence},{&n("evade"),&Beast::evade},{&n("magic_defence"),&Beast::magicDefence},{&n("magic_evade"),&Beast::magicEvade},
            {&n("blue_magic"),&Beast::blueMagic},{&n("card"),&Beast::card},{&n("confused"),&Beast::confused}}};
        for(std::size_t i=0;i<rows("monsters");++i){
            Beast b;
            b.name=name.text(i);b.never=std::uint32_t(never.number(i));b.always=std::uint32_t(always.number(i));b.atFirst=std::uint32_t(first.number(i));
            for(const auto& p:parts)b.*p.to=int(p.from->number(i));
            if(leaves.listSize(i)!=4||stolen.listSize(i)!=4)throw broken("\"monsters\" has a row whose \"leaves\" or \"stolen\" is not 4 long");
            for(std::size_t k=0;k<4;++k){b.leaves[k]=int(leaves.listValue(i,k));b.stolen[k]=int(stolen.listValue(i,k));}
            beasts.push_back(std::move(b));
        }
    }
    {
        const auto b=[&](std::string_view name)->const Column& {return column("battles",name);};
        const Column &ground=b("ground"),&marks=b("marks"),&kinds=b("kinds"),&first=b("first_attack"),&many=b("attacks"),&weights=b("weights"),&there=b("many"),&points=b("points"),&placeKinds=b("place_kinds"),&placeMarks=b("place_marks"),
            &x=b("x"),&y=b("y"),&z=b("z");
        for(std::size_t i=0;i<rows("battles");++i){
            Meeting m;
            const auto groups=weights.listSize(i);
            const std::string which="\"battles\" (row "+std::to_string(i)+")";
            if(there.listSize(i)!=groups||points.listSize(i)!=groups)throw broken(which+" does not say for each group how many there are");
            for(const Column* c:{&placeKinds,&placeMarks,&x,&y,&z})if(c->listSize(i)!=4*groups)throw broken(which+" does not have four places for each group");
            m.ground=kinds.listSize(i)?int(ground.number(i)):-1;m.marks=int(marks.number(i));m.firstAttack=std::size_t(first.number(i));m.attacks=std::size_t(many.number(i));
            for(std::size_t k=0;k<kinds.listSize(i);++k){
                m.kinds.push_back(int(kinds.listValue(i,k)));
                if(std::size_t(m.kinds.back())>=beasts.size())throw broken(which+" names a monster that is not there");
            }
            if(m.firstAttack+m.attacks>attacks.size())throw broken(which+" names attacks that are not there");
            for(std::size_t g=0;g<groups;++g){
                Group group;
                group.weight=int(weights.listValue(i,g));group.many=int(there.listValue(i,g));group.points=int(points.listValue(i,g));
                if(group.many>4)throw broken(which+" has a group of more than four");
                for(std::size_t k=0;k<4;++k)group.places[k]={int(placeKinds.listValue(i,4*g+k)),int(placeMarks.listValue(i,4*g+k)),int(x.listValue(i,4*g+k)),int(y.listValue(i,4*g+k)),int(z.listValue(i,4*g+k))};
                for(int k=0;k<group.many;++k)if(std::size_t(group.places[std::size_t(k)].kind)>=m.kinds.size())throw broken(which+" has a place for a monster it does not name");
                m.groups.push_back(group);
            }
            meetings.push_back(std::move(m));
        }
    }
    {
        const Column &name=column("commands","name"),&help=column("commands","help"),&kind=column("commands","kind"),&many=column("commands","many"),&first=column("commands","first"),&action=column("command_lists","action");
        for(std::size_t i=0;i<rows("commands");++i)commands.push_back({name.text(i),help.text(i),int(kind.number(i)),int(many.number(i)),int(first.number(i))});
        if(commands.size()<48)throw broken("\"commands\" has fewer than 48 rows");
        for(std::size_t i=0;i<rows("command_lists");++i)lists.push_back(int(action.number(i)));
        for(const auto& c:commands)if(c.kind==1&&std::size_t(c.first+c.many)>lists.size())throw broken("\"commands\" names a list that ends behind \"command_lists\"");
        const auto pairs=[&](std::string_view table,std::vector<Set>& out,const Column* changes){
            const Column& two=column(table,"commands");
            for(std::size_t i=0;i<rows(table);++i){
                if(two.listSize(i)!=2)throw broken("\""+std::string(table)+"\" has a row whose \"commands\" is not 2 long");
                out.push_back({{int(two.listValue(i,0)),int(two.listValue(i,1))},changes?int(changes->number(i)):255});
            }
        };
        pairs("command_sets",own,nullptr);pairs("trance_sets",inTrance,&column("trance_sets","changes"));
        const Column &set=column("starting_characters","set"),&person=column("starting_characters","kind");
        for(std::size_t i=0;i<rows("starting_characters");++i){
            setOf.push_back(int(set.number(i)));kindOf.push_back(int(person.number(i)));
            if(std::size_t(setOf.back())>=own.size()||std::size_t(setOf.back())>=inTrance.size())throw broken("\"starting_characters\" names a set of commands that is not there");
        }
    }
    const Column &thing=column("items","name"),&thingHelp=column("items","help"),&look=column("items","look");
    for(std::size_t i=0;i<rows("items");++i){things.push_back(thing.text(i));thingHelps.push_back(thingHelp.text(i));looks.push_back(int(look.number(i)));}
    const Column &battle=column("battle_lines","battle"),&number=column("battle_lines","number"),&text=column("battle_lines","text");
    for(std::size_t i=0;i<rows("battle_lines");++i)lines[{int(battle.number(i)),int(number.number(i))}]=text.text(i);
    if(rows("new_game"))dearEidolons=column("new_game","eidolons_cost_more").number(0)!=0;
}
}
