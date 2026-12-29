// The providers of the Pixel Remasters (src/neutral/providers/ff4-pixel-*)
// against the reference rules of FFSentinel, tools/pr_module_vectors.py: each
// line is a rule, what goes in, "=", what must come out.
//
//   seraph_neutral_pixel_tests FIXTURE_FOLDER VECTORS          the example with made-up tables, and what is refused
//   seraph_neutral_pixel_tests --vectors MODULE_FOLDER VECTORS  any module (the owner's built one, on his machine)
#include "neutral/module.h"
#include "neutral/providers/ff4-pixel-atb/rules.h"
#include "neutral/providers/ff4-pixel-battle/rules.h"
#include "neutral/rules.h"
#include <array>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <iostream>
#include <iterator>
#include <map>
#include <sstream>
#include <stdexcept>

using namespace seraph::neutral;
namespace {
void check(bool ok,const std::string& what){if(!ok)throw std::runtime_error(what);}
std::string text(const std::string& path){
    std::ifstream in(path,std::ios::binary);
    check(bool(in),"cannot read "+path);
    return {std::istreambuf_iterator<char>(in),{}};
}
template<class F> std::string refusal(F&& f){
    try{f();}catch(const std::exception& e){return e.what();}
    return {};
}
// The rules of battle: plain functions, so what goes in is read in the order
// FFSentinel writes it (flat_... in its tool), a list as its length and its
// members. The throws of a case are A(k+1) + B + kk/3 below 10007.
struct Reader {
    const std::vector<long long>& given;
    std::size_t at=0;
    int next(){check(at<given.size(),"a vector is too short");return int(given[at++]);}
    bool flag(){return next()!=0;}
    std::vector<int> row(){std::vector<int> v;v.resize(std::size_t(next()));for(auto& x:v)x=next();return v;}
    std::vector<std::pair<int,int>> pairs(){std::vector<std::pair<int,int>> v;v.resize(std::size_t(next()));for(auto& x:v){x.first=next();x.second=next();}return v;}
};
float single(std::int32_t v){float f;std::memcpy(&f,&v,4);return f;}
std::int32_t bits(float f){std::int32_t v;std::memcpy(&v,&f,4);return v;}
std::vector<long long> battle(const std::string& rule,const std::vector<long long>& given,const ff4pixel::BattleConstants& k,const ff4pixel::TimeConstants& t){
    using namespace ff4pixel;
    Reader in{given};
    int count=0;
    const Throw draw=[&](int from,int below){
        const long long a=given.at(given.size()-2),b=given.back(),v=(a*(count+1)+b+count*count/3)%10007;
        ++count;
        return below>from?from+int(v%(below-from)):from;
    };
    std::vector<long long> got;
    const auto list=[&](const std::vector<int>& v){got.push_back((long long)v.size());got.insert(got.end(),v.begin(),v.end());};
    const auto pairs=[&](const Pairs& v){got.push_back((long long)v.size());for(const auto& x:v){got.push_back(x.first);got.push_back(x.second);}};
    const auto outcome=[&](const Outcome& o){got={o.damage,int(o.hit),o.landed};list(o.statuses);};
    if(rule=="ff4-pixel-battle strike"){
        Attacker a;Struck b;Blow w;
        a.monster=in.flag();a.attack=in.next();a.accuracy=in.next();a.critical=in.next();a.blows=in.next();a.luck=in.next();
        a.statuses=in.row();a.elements=in.row();a.races=in.row();
        for(auto& x:a.weapons)if((x.there=in.flag())){x.attack=in.next();x.elements=in.row();x.races=in.row();x.adds=in.pairs();}
        a.shield=in.next();a.twoHanded=in.flag();
        b.party=in.flag();b.immune=in.flag();b.defence=in.next();b.dodges=in.next();b.evasion=in.next();
        b.statuses=in.row();b.races=in.row();b.withstands=in.row();b.elements=in.pairs();
        w.behind=in.flag();w.theyBehind=in.flag();w.leads=in.flag();w.theyLead=in.flag();w.jumps=in.flag();w.bangles=in.flag();w.theirBangles=in.flag();w.reaches=in.flag();
        w.kind=in.next();w.chance=in.next();
        outcome(strike(a,b,w,draw));
    }else if(rule=="ff4-pixel-battle cast"||rule=="ff4-pixel-battle lays"){
        Caster a;Enchanted b;SpellRule s;
        a.monster=in.flag();a.magic=in.next();a.spirit=in.next();a.intelligence=in.next();a.statuses=in.row();a.partners=in.row();
        b.party=in.flag();b.immune=in.flag();b.magicEvasion=in.next();b.magicDefence=in.next();b.guards=in.next();b.statuses=in.row();b.elements=in.pairs();
        s.base=in.next();s.accuracy=in.next();s.element=in.next();s.kind=in.next();s.targets=in.next();s.reach=in.next();s.fixed=in.next();
        s.leads=in.flag();s.theyLead=in.flag();s.item=in.flag();s.worn=in.flag();
        if(rule=="ff4-pixel-battle cast")outcome(cast(a,b,s,draw));else got={lays(a,b,s,draw)};
    }else if(rule=="ff4-pixel-battle adds"){const int how=in.next(),defence=in.next(),damage=in.next();got={blowLays(how,defence,damage,draw)};}
    else if(rule=="ff4-pixel-battle throw"){const int level=in.next(),attack=in.next();got={thrown(level,attack,draw)};}
    else if(rule=="ff4-pixel-battle steal"){const int level=in.next(),their=in.next(),most=in.next();const auto o=steal(k,level,their,most,draw);got={o.damage,o.place,int(o.hit)};}
    else if(rule=="ff4-pixel-battle kick"){const int attack=in.next(),blows=in.next(),defence=in.next();outcome(kick(attack,blows,defence,draw));}
    else if(rule=="ff4-pixel-battle one"){const auto group=in.pairs(),withstands=in.pairs();outcome(oneOf(group,withstands,draw));}
    else if(rule=="ff4-pixel-battle together"){
        const auto statuses=in.row();
        std::vector<Partner> party;
        for(const auto& [paired,mp]:in.pairs())party.push_back({paired!=0,mp});
        Pairing m;
        m.free=in.flag();m.rows.resize(std::size_t(in.next()));
        for(auto& r:m.rows){r.ability=in.next();r.group=in.next();r.weight=in.next();}
        m.needs.resize(std::size_t(in.next()));
        for(auto& n:m.needs){n.first=in.next();n.second=in.row();}
        m.costs=in.pairs();m.otherwise=in.next();
        got={together(statuses,party,m,draw)};
    }else if(rule=="ff4-pixel-battle spoils"){
        std::vector<Fallen> all;
        all.resize(std::size_t(in.next()));
        for(auto& foe:all){foe.experience=in.next();foe.gil=in.next();foe.dropRate=in.next();for(auto& d:foe.drops){d.first=in.next();d.second=in.next();}}
        const bool noGil=in.flag();
        const int stolen=in.next();
        const auto o=spoils(k,all,noGil,stolen,draw);
        got={o.experience,o.gil,o.money};pairs(o.things);
    }else if(rule=="ff4-pixel-battle share"){const int experience=in.next(),standing=in.next();got={shareOf(experience,standing)};}
    else if(rule=="ff4-pixel-atb begins"){
        const auto ours=in.row(),theirs=in.row();
        std::array<int,6> may{};
        for(auto& x:may)x=in.next();
        got={int(beginning(t,ours,theirs,may,draw))};
    }else if(rule=="ff4-pixel-atb away"){const auto ours=in.row(),theirs=in.row();const int fear=in.next();got={getsAway(t,ours,theirs,fear,draw)};}
    else if(rule=="ff4-pixel-atb grows"){
        const int agility=in.next(),weight=in.next();
        const bool monster=in.flag();
        const auto changes=in.row();
        const float pace=single(in.next()),seconds=single(in.next());
        got={bits(grows(t,agility,weight,monster,changes,pace,seconds))};
    }else if(rule=="ff4-pixel-atb starts"){
        const auto how=Beginning(in.next());
        const auto party=std::size_t(in.next());
        std::vector<OwnStart> monsters;
        monsters.resize(std::size_t(in.next()));
        for(auto& m:monsters){m.there=in.flag();m.from=in.next();m.to=in.next();}
        for(const int v:starts(t,how,party,monsters,draw))got.push_back(v);
    }else if(rule=="ff4-pixel-atb ordered"){
        std::vector<std::pair<int,bool>> party;
        for(const auto& [gauge,can]:in.pairs())party.push_back({gauge,can!=0});
        const int able=in.next();
        std::vector<Ready> acts;
        for(const auto& [monster,spared]:in.pairs())acts.push_back({monster!=0,spared!=0});
        const auto o=ordered(t,party,able,acts,in.next());
        list(o.go);list(o.later);list(o.lost);got.push_back(o.row);
    }else check(false,"a rule these tests do not know: "+rule);
    check(in.at+2==given.size(),"a vector of "+rule+" is longer than its rule");
    got.push_back(count);
    return got;
}
std::map<std::string,int> equalToVectors(const Rules& rules,const Tables& tables,const std::string& lines){
    const auto& constants=tables.table("game_constant_int");
    const auto *key=constants.find("key_name"),*one=constants.find("value1"),*two=constants.find("value2");
    check(key&&one&&two,"the module has no constants of the game");
    const auto both=[&](const std::string& name){
        for(std::size_t row=0;row<constants.rows;++row)if(key->text(row)==name)return std::pair(int(one->number(row)),int(two->number(row)));
        throw std::runtime_error("the module does not say "+name);
    };
    const auto battleConstants=ff4pixel::BattleConstants::of([&](const std::string& name){return both(name).first;});
    const auto timeConstants=ff4pixel::TimeConstants::of(both);
    static const std::array<const char*,7> grown{"strength","vitality","agility","intelligence","spirit","hp","mp"};
    static const std::array<const char*,9> brought{"attack","blows","accuracy","defence","dodges","evasion","magic_defence","guards","magic_evasion"};
    const auto& values=rules.values();
    const auto at=[&](const char* name){const int v=values.find(name);check(v>=0,std::string("the rules bring no value ")+name);return std::size_t(v);};
    const auto *levels=rules.levels();const auto* equipment=rules.equipment();
    check(levels&&equipment,"the rules lack the door levels or equipment");
    std::map<std::string,int> equal;
    std::istringstream in(lines);
    for(std::string line;std::getline(in,line);){
        if(line.empty()||line[0]=='#')continue;
        std::istringstream words(line);
        std::string provider,rule,word;
        words>>provider>>rule;
        std::vector<long long> given,wanted,got;
        for(bool after=false;words>>word;){if(word=="=")after=true;else(after?wanted:given).push_back(std::stoll(word));}
        const auto g=[&](std::size_t i){check(i<given.size(),"a vector is too short: "+line);return int(given[i]);};
        const std::string which=provider+" "+rule;
        if(which=="ff4-pixel-levels start"){
            const auto c=rules.begin(g(0));
            got={c.level,c.experience};
            for(const char* name:grown)got.push_back(c.own[at(name)]);
            check(c.hp==c.own[at("hp")]&&c.mp==c.own[at("mp")],"a character does not join with full HP and MP: "+line);
        }else if(which=="ff4-pixel-levels experience")got={levels->experience(g(0),g(1))};
        else if(which=="ff4-pixel-levels level")got={levels->levelAt(g(0),std::uint32_t(given.at(1)))};
        else if(which=="ff4-pixel-levels after")got={levels->after(g(0),int(at(grown.at(std::size_t(g(1))))),g(2),g(3),g(4))};
        else if(which=="ff4-pixel-equipment start"){const auto c=rules.begin(g(0));got.assign(c.worn.begin(),c.worn.end());}
        else if(which=="ff4-pixel-equipment wears"){
            const auto place=std::size_t(g(1));
            for(std::size_t row=0;row<equipment->count(place);++row)if(equipment->mayWear(g(0),place,int(row)))got.push_back(int(row));
        }else if(which=="ff4-pixel-equipment worth"){
            auto c=rules.blank();
            c.row=g(0);c.level=g(1);
            for(std::size_t i=0;i<grown.size();++i)c.own[at(grown[i])]=g(2+i);
            for(std::size_t i=0;i<5;++i)c.worn.at(i)=g(9+i);
            const auto w=rules.worth(c);
            for(const char* name:grown)got.push_back(w.values[at(name)]);
            for(const char* name:brought)got.push_back(w.values[at(name)]);
        }else if(which=="ff4-pixel-magic commands"){
            const auto w=rules.worth(rules.begin(g(0)));
            for(const auto& command:w.abilities.menu)if(command)got.push_back(command->number);
        }else if(which=="ff4-pixel-magic knows"){
            auto c=rules.begin(g(0));
            c.level=g(1);
            const auto w=rules.worth(c);
            for(const auto& list:w.abilities.lists){
                got.push_back((long long)list.places.size());
                for(const auto& spell:list.places){check(bool(spell),"a hole in a list of spells");got.push_back(spell->number);got.push_back(spell->cost);}
            }
        }else got=battle(which,given,battleConstants,timeConstants);
        if(got!=wanted){
            std::string said="not what the reference rule gives: "+line+"\n  here:";
            for(const auto v:got)said+=" "+std::to_string(v);
            throw std::runtime_error(said);
        }
        ++equal[which];
    }
    return equal;
}
}

int main(int argc,char** argv){
    try{
        const bool any=argc==4&&std::string(argv[1])=="--vectors";
        check(any||argc==3,"usage: seraph_neutral_pixel_tests FIXTURE_FOLDER VECTORS   or   --vectors MODULE_FOLDER VECTORS");
        const auto module=loadModule(argv[any?2:1]);
        const Rules rules(module.ruleset,module.tables);
        const auto equal=equalToVectors(rules,module.tables,text(argv[any?3:2]));
        for(const auto& [rule,cases]:equal)std::cout<<rule<<": "<<cases<<" cases equal\n";
        if(any)return 0;
        for(const char* rule:{"ff4-pixel-levels start","ff4-pixel-levels experience","ff4-pixel-levels level","ff4-pixel-levels after","ff4-pixel-equipment start",
                              "ff4-pixel-equipment wears","ff4-pixel-equipment worth","ff4-pixel-magic commands","ff4-pixel-magic knows",
                              "ff4-pixel-battle strike","ff4-pixel-battle cast","ff4-pixel-battle lays","ff4-pixel-battle adds","ff4-pixel-battle throw","ff4-pixel-battle steal",
                              "ff4-pixel-battle kick","ff4-pixel-battle one","ff4-pixel-battle together","ff4-pixel-battle spoils","ff4-pixel-battle share",
                              "ff4-pixel-atb begins","ff4-pixel-atb away","ff4-pixel-atb grows","ff4-pixel-atb starts","ff4-pixel-atb ordered"})
            check(equal.count(rule)==1,std::string("no vectors for ")+rule);
        // A new game: the party of the card, everybody as recorded, and the cheats' everything can be worn and taken off again.
        auto game=rules.newGame();
        check(game.characters.size()==4&&game.party.size()==3&&game.party[2]==2,"the party of the example is not the card's");
        rules.everything(game);
        int worn=0;
        for(int who=0;who<4;++who)for(std::size_t place=0;place<rules.equipment()->places().size();++place)
            for(std::size_t row=0;row<rules.equipment()->count(place);++row)if(rules.equipment()->mayWear(who,place,int(row))){
                check(rules.wear(game,who,place,int(row)).empty(),"something that may be worn was refused");
                check(rules.wear(game,who,place,-1).empty(),"it could not be taken off");
                ++worn;
            }
        check(worn>20,"too little to wear in the example");
        check(!rules.equipment()->mayWear(0,0,0)&&!rules.equipment()->mayWear(0,0,1)&&!rules.equipment()->mayWear(9,0,2),"nothing, an empty hand or somebody who is not there may be worn");
        // A row that is not there is refused in words.
        auto broken=module.tables;
        for(const auto& table:broken.all())if(table.name=="characters")const_cast<Column*>(table.find("status"))->numbers[0]=200;
        check(refusal([&]{Rules r(module.ruleset,broken);}).find("character_status")!=std::string::npos,"a character without a record was not refused by name");
        std::cout<<"the providers of the Pixel Remasters are what their reference rules say\n";
        return 0;
    }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}
