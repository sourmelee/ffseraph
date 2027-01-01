#include "save.h"
#include "../file_replace.h"
#include "core/battle.h"
#include "core/parties.h"
#include <algorithm>
#include <array>
#include <chrono>
#include <cstring>
#include <fstream>
#include <iterator>
#include <map>
#include <set>
#include <stdexcept>

namespace seraph::neutral {
namespace {
constexpr std::size_t headerSize=16,textMost=200;
constexpr std::uint32_t required=1;
constexpr int valueMost=9999999; // no game's; the rules reckon with these numbers and must not run over
constexpr std::array<const char*,7> known{"GAME","META","CARD","SPOT","RULE","CHAR","GAMS"};
[[noreturn]] void refuse(const std::string& why){throw std::runtime_error(why);}
void require(bool ok,const char* why){if(!ok)refuse(why);}

std::uint32_t crc32(const std::uint8_t* bytes,std::size_t count){
    static const auto table=[]{
        std::array<std::uint32_t,256> t{};
        for(std::uint32_t i=0;i<256;++i){std::uint32_t c=i;for(int k=0;k<8;++k)c=c&1?0xEDB88320u^(c>>1):c>>1;t[i]=c;}
        return t;
    }();
    std::uint32_t c=0xFFFFFFFFu;
    for(std::size_t i=0;i<count;++i)c=table[(c^bytes[i])&0xFF]^(c>>8);
    return ~c;
}
struct Out {
    std::vector<std::uint8_t> b;
    void u8(unsigned v){b.push_back(std::uint8_t(v));}
    void u16(unsigned v){u8(v&0xFF);u8(v>>8&0xFF);}
    void u32(std::uint32_t v){u16(v&0xFFFF);u16(v>>16);}
    void u64(std::uint64_t v){u32(std::uint32_t(v));u32(std::uint32_t(v>>32));}
    void i32(int v){u32(std::uint32_t(v));}
    void text(std::string v){
        if(v.size()>textMost){ // cut before a letter, not within one
            std::size_t n=textMost;
            while(n&&(std::uint8_t(v[n])&0xC0)==0x80)--n;
            v.resize(n);
        }
        u16(unsigned(v.size()));b.insert(b.end(),v.begin(),v.end());
    }
    void row(const std::vector<int>& v){u32(std::uint32_t(v.size()));for(const int x:v)i32(x);}
};
struct In {
    const std::uint8_t* at=nullptr;
    std::size_t left=0;
    const std::uint8_t* take(std::size_t n){require(n<=left,"The saved game is damaged: a part of it ends too early.");const auto* p=at;at+=n;left-=n;return p;}
    unsigned u8(){return *take(1);}
    unsigned u16(){const auto* p=take(2);return p[0]|unsigned(p[1])<<8;}
    std::uint32_t u32(){const auto* p=take(4);return p[0]|std::uint32_t(p[1])<<8|std::uint32_t(p[2])<<16|std::uint32_t(p[3])<<24;}
    std::uint64_t u64(){const std::uint64_t low=u32();return low|std::uint64_t(u32())<<32;}
    int i32(){return int(std::int32_t(u32()));}
    bool flag(){const auto v=u8();require(v<=1,"The saved game is damaged: a yes or no is neither.");return v!=0;}
    std::string text(){const auto n=u16();require(n<=textMost,"The saved game is damaged: a text is too long.");const auto* p=take(n);return {p,p+n};}
    // How many follow, each at least so many bytes: no more than the part can hold.
    std::size_t many(std::size_t each){const auto n=std::size_t(u32());require(n<=left/each,"The saved game is damaged: a list is longer than its part.");return n;}
    std::vector<int> row(){std::vector<int> v;v.resize(many(4));for(int& x:v)x=i32();return v;}
    void end()const{require(left==0,"The saved game is damaged: a part of it has more than belongs there.");}
};

// What only some rules keep has a chunk of its own, with a version, written
// only where there is any of it: so a new one leaves every other module's
// saves as they are. This is how a member that a provider adds to
// core/character.h or core/game.h is saved: a line here.
struct Extra {
    const char* id;
    unsigned version;
    bool (*has)(const Game&);
    void (*write)(Out&,const Game&);
    void (*read)(In&,unsigned version,Game&,const Rules&,const Tables&); // of a file with this version or an older one
    void (*writeBy)(Out&,const Game&,const Rules&)=nullptr;              // in the place of `write`, for what needs the rules to be written
};
extern const std::array<Extra,16> extras;

struct Parts {std::map<std::string,In> of;};
Parts parts(const std::vector<std::uint8_t>& file){
    require(file.size()>=4&&(std::memcmp(file.data(),"FFMS",4)==0||std::memcmp(file.data(),"FFSV",4)==0),"This is no saved game of a module.");
    require(std::memcmp(file.data(),"FFMS",4)==0,"This is a saved game of Final Fantasy Dimensions, not of a module.");
    require(file.size()>=headerSize&&file.size()<=savedGameMostBytes,"The saved game is damaged: its size cannot be right.");
    In in{file.data()+4,file.size()-4};
    const auto version=in.u16(),count=in.u16();
    const auto size=in.u32(),sum=in.u32();
    require(version>=1,"The saved game is damaged: it names no version.");
    require(version<=savedGameFormat,"This saved game needs a newer FFSeraph.");
    require(size==file.size(),"The saved game is damaged: it is not as long as it says.");
    require(crc32(in.at,in.left)==sum,"The saved game is damaged: its contents do not match their check.");
    Parts out;
    for(unsigned k=0;k<count;++k){
        const auto* id=in.take(4);
        const std::string name(id,id+4);
        const auto flags=in.u32();
        const auto bytes=std::size_t(in.u32());
        const auto* data=in.take(bytes);
        const bool ours=std::find(known.begin(),known.end(),name)!=known.end()||name=="LEVL"||
            std::any_of(extras.begin(),extras.end(),[&](const Extra& extra){return name==extra.id;});
        require(ours||!(flags&required),"This saved game needs a newer FFSeraph.");
        require(out.of.emplace(name,In{data,bytes}).second,"The saved game is damaged: a part is there twice.");
    }
    in.end();
    for(const char* name:known)require(out.of.count(name)!=0,"The saved game is damaged: a part of it is missing.");
    return out;
}
// Whose it is. Throws when it is another module's, or an older kind of save of this one.
void whose(const Module& module,In in){
    const auto id=in.text();
    const auto saves=in.u32();
    const auto ruleset=in.text(),title=in.text();
    in.text();in.end(); // the module's version, to be shown
    if(id!=module.id)refuse("This saved game belongs to \""+(title.empty()?id:title)+"\".");
    if(saves!=module.saves||ruleset!=module.ruleset.name)refuse("This saved game is from a version of \""+module.title+"\" whose saves this one cannot take.");
}

void put(Out& out,const std::vector<Stone>& stones){
    std::uint32_t count=0;
    for(const auto& s:stones)count+=s.kind>=0;
    out.u32(count);
    for(std::size_t i=0;i<stones.size();++i)if(stones[i].kind>=0){out.u32(std::uint32_t(i));out.i32(stones[i].kind);out.u32(stones[i].points);}
}
void take(In& in,std::vector<Stone>& stones,const StonesDoor* door){
    std::fill(stones.begin(),stones.end(),Stone{});
    for(auto n=in.many(12);n--;){
        const auto at=std::size_t(in.u32());
        const int kind=in.i32();
        const auto points=in.u32();
        require(at<stones.size()&&door&&kind>=0&&std::size_t(kind)<door->count()&&stones[at].kind<0,"The saved game holds a stone these rules do not have.");
        stones[at]={kind,points};
    }
}
void put(Out& out,const std::vector<bool>& flags){out.u32(std::uint32_t(flags.size()));for(const bool flag:flags)out.u8(flag);}
// By the rows of a table, which may have grown since: what is new stays as in a new game.
void take(In& in,std::vector<bool>& flags){
    const auto n=in.many(1);
    require(n<=flags.size(),"The saved game knows more than this version of the module has.");
    for(std::size_t i=0;i<n;++i)flags[i]=in.flag();
}
std::size_t rowsOf(const Tables& tables,std::string_view name){const auto* table=tables.find(name);return table?table->rows:0;}
// Numbers from -1 (none) to below `count`, as many as there are places for them.
void take(In& in,std::vector<int>& places,std::size_t count){
    const auto saved=in.row();
    require(saved.size()==places.size()&&std::all_of(saved.begin(),saved.end(),[&](int v){return v>=-1&&(v<0||std::size_t(v)<count);}),
        "The saved game has something that this version of the module does not have.");
    places=saved;
}
std::size_t charactersIn(In& in,const Game& g){
    const auto n=in.many(4);
    require(n<=g.characters.size(),"The saved game has characters this version of the module does not have.");
    return n;
}
// What lies in a bag stands by its table and row: the numbers of a bag move when a table before it grows.
void put(Out& out,const std::vector<BagPlace>& bag,const Rules& rules){
    const auto kinds=rules.bag()?rules.bag()->kinds():std::vector<BagKind>{};
    out.u16(unsigned(kinds.size()));
    for(const auto& kind:kinds)out.text(kind.table);
    std::uint32_t count=0;
    for(const auto& place:bag)count+=place.number>=0;
    out.u32(count);
    for(std::size_t i=0;i<bag.size();++i)if(bag[i].number>=0){
        const auto kind=std::find_if(kinds.begin(),kinds.end(),[&](const BagKind& k){return bag[i].number>=k.first&&bag[i].number-k.first<k.many;});
        if(kind==kinds.end())throw std::logic_error("something in the bag that the bag does not know");
        out.u32(std::uint32_t(i));out.u16(unsigned(kind-kinds.begin()));out.i32(bag[i].number-kind->first);out.i32(bag[i].count);
    }
}
void take(In& in,std::vector<BagPlace>& bag,const Rules& rules){
    std::fill(bag.begin(),bag.end(),BagPlace{});
    std::vector<std::string> tables;
    for(auto n=in.u16();n--;)tables.push_back(in.text());
    std::set<int> numbers;
    for(auto n=in.many(14);n--;){
        const auto at=std::size_t(in.u32()),table=std::size_t(in.u16());
        const int row=in.i32(),many=in.i32();
        require(table<tables.size(),"The saved game is damaged: something in the bag is of no table.");
        const int number=rules.bag()&&row>=0?rules.bag()->number(tables[table],row):-1;
        const auto* kind=rules.bag()?rules.bag()->kindOf(number):nullptr;
        require(kind&&at<bag.size()&&bag[at].number<0&&numbers.insert(number).second&&many>=1&&many<=kind->most,"The saved game has something in the bag that this version of the module does not have.");
        bag[at]={number,many};
    }
}
// Who stands on the places of a party: nobody twice.
std::vector<int> party(In& in,const Game& game){
    const auto saved=in.row();
    std::set<int> there;
    for(const int who:saved)require(who>=-1&&(who<0||(std::size_t(who)<game.characters.size()&&there.insert(who).second)),"The saved game is damaged: its party cannot be right.");
    return saved;
}
template<class F> bool anybody(const Game& g,F&& has){return std::any_of(g.characters.begin(),g.characters.end(),has);}
const std::array<Extra,16> extras{{
    // The stones in the sockets of every character, and the stock.
    {"STON",1,
     [](const Game& g){return !g.stock.empty()||anybody(g,[](const Character& c){return !c.stones.empty();});},
     [](Out& o,const Game& g){o.u32(std::uint32_t(g.characters.size()));for(const auto& c:g.characters)put(o,c.stones);put(o,g.stock);},
     [](In& in,unsigned,Game& g,const Rules& rules,const Tables&){
         for(std::size_t i=0,n=charactersIn(in,g);i<n;++i)take(in,g.characters[i].stones,rules.stones());
         take(in,g.stock,rules.stones());
     }},
    // Jobs: those the party can choose from; by character the job, the levels of each, the points to raise one, what is learned for good; since version 2 what is set in cells.
    {"JOBS",2,
     [](const Game& g){return !g.jobs.empty()||anybody(g,[](const Character& c){return c.job>=0||!c.jobs.empty()||!c.abilities.empty()||!c.spells.empty()||!c.cells.empty();});},
     [](Out& o,const Game& g){
         put(o,g.jobs);
         o.u32(std::uint32_t(g.characters.size()));
         for(const auto& c:g.characters){
             o.i32(c.job);o.i32(c.jobPoints);
             o.u32(std::uint32_t(c.jobs.size()));for(const auto& state:c.jobs){o.i32(state.level);o.i32(state.most);o.i32(state.points);}
             put(o,c.abilities);put(o,c.spells);o.row(c.cells);
         }
     },
     [](In& in,unsigned version,Game& g,const Rules& rules,const Tables& tables){
         const auto* door=rules.jobs();
         require(door!=nullptr,"The saved game has jobs, which these rules do not have.");
         const auto rows=rowsOf(tables,door->table());
         take(in,g.jobs);
         for(std::size_t i=0,n=charactersIn(in,g);i<n;++i){
             auto& c=g.characters[i];
             c.job=in.i32();c.jobPoints=in.i32();
             require(c.job>=-1&&(c.job<0||std::size_t(c.job)<rows)&&c.jobPoints>=0,"The saved game has a job that this version of the module does not have.");
             const auto many=in.many(12);
             require(many<=c.jobs.size(),"The saved game has jobs that this version of the module does not have.");
             for(std::size_t k=0;k<many;++k){
                 auto& state=c.jobs[k];
                 const int most=std::max(door->topLevel(),std::max(state.level,state.most));
                 state.level=in.i32();state.most=in.i32();state.points=in.i32();
                 require(state.level>=0&&state.level<=most&&state.most>=0&&state.most<=most&&state.points>=0,"The saved game is damaged: the level of a job cannot be right.");
             }
             take(in,c.abilities);take(in,c.spells);
             const auto* cells=rules.cells();
             if(version<2){if(cells)cells->clear(c);continue;} // saved before there were any: none is set
             c.cells=in.row();
             require(cells?cells->sound(c):c.cells.empty(),"The saved game has an ability set that this version of the module does not have.");
         }
     }},
    // Spells held by number, where they stand, and what the player has set.
    {"HELD",1,
     [](const Game& g){return anybody(g,[](const Character& c){return !c.heldSpells.empty()||!c.junctions.empty()||!c.setCommands.empty()||!c.setAbilities.empty();});},
     [](Out& o,const Game& g){
         o.u32(std::uint32_t(g.characters.size()));
         for(const auto& c:g.characters){
             o.u32(std::uint32_t(c.heldSpells.size()));for(const auto& held:c.heldSpells){o.i32(held.spell);o.i32(held.count);}
             o.row(c.junctions);o.row(c.setCommands);o.row(c.setAbilities);
         }
     },
     [](In& in,unsigned,Game& g,const Rules& rules,const Tables& tables){
         const auto* stocks=rules.stocks();
         const auto spells=stocks?rowsOf(tables,stocks->table()):0,learned=rules.guardians()?rowsOf(tables,rules.guardians()->abilities()):0;
         for(std::size_t i=0,n=charactersIn(in,g);i<n;++i){
             auto& c=g.characters[i];
             require(in.many(8)==c.heldSpells.size(),"The saved game is damaged: a character does not fit its rules.");
             for(auto& held:c.heldSpells){
                 held.spell=in.i32();held.count=in.i32();
                 require(held.spell>=-1&&(held.spell<0||std::size_t(held.spell)<spells)&&held.count>=0&&held.count<=stocks->most(),"The saved game holds a spell that this version of the module does not have.");
             }
             take(in,c.junctions,spells);take(in,c.setCommands,learned);take(in,c.setAbilities,learned);
         }
     }},
    // Guardians: what each is and knows; by character which go with them, and how the two stand to each other.
    {"GRDN",1,
     [](const Game& g){return !g.guardians.empty();},
     [](Out& o,const Game& g){
         o.u32(std::uint32_t(g.guardians.size()));
         for(const auto& one:g.guardians){
             o.u8(one.here);o.u32(one.experience);o.i32(one.hp);
             for(std::size_t word=0;word<one.knows.size();word+=32){std::uint32_t bits=0;for(std::size_t k=0;k<32;++k)bits|=std::uint32_t(one.knows[word+k])<<k;o.u32(bits);}
             o.row(one.points);o.i32(one.learning);o.u32(one.forgotten);
         }
         o.u32(std::uint32_t(g.characters.size()));
         for(const auto& c:g.characters){o.u32(c.guardians);o.row(c.bonds);}
     },
     [](In& in,unsigned,Game& g,const Rules& rules,const Tables& tables){
         const auto* door=rules.guardians();
         require(door&&in.many(29)==g.guardians.size(),"The saved game has guardians that this version of the module does not have.");
         const auto learned=rowsOf(tables,door->abilities());
         for(auto& one:g.guardians){
             one.here=in.flag();one.experience=in.u32();one.hp=in.i32();
             for(std::size_t word=0;word<one.knows.size();word+=32){
                 const auto bits=in.u32();
                 for(std::size_t k=0;k<32;++k){const bool on=bits>>k&1;require(!on||word+k<learned,"The saved game has an ability that this version of the module does not have.");one.knows[word+k]=on;}
             }
             const auto points=in.row();
             one.learning=in.i32();one.forgotten=in.u32();
             require(one.hp>=0&&points.size()==one.points.size()&&std::all_of(points.begin(),points.end(),[](int v){return v>=0;})&&
                 one.learning>=-1&&(one.learning<0||std::size_t(one.learning)<learned),"The saved game is damaged: a guardian does not fit its rules.");
             one.points=points;
         }
         std::uint32_t taken=0;
         for(std::size_t i=0,n=charactersIn(in,g);i<n;++i){
             auto& c=g.characters[i];
             c.guardians=in.u32();
             require((g.guardians.size()>=32||c.guardians>>g.guardians.size()==0)&&!(c.guardians&taken),"The saved game is damaged: a guardian goes with two, or is none.");
             taken|=c.guardians;
             const auto bonds=in.row();
             require(bonds.size()==c.bonds.size(),"The saved game is damaged: a character does not fit its rules.");
             c.bonds=bonds;
         }
     }},
    // Limit breaks.
    {"LIMT",1,
     [](const Game& g){return anybody(g,[](const Character& c){return !c.limits.used.empty();});},
     [](Out& o,const Game& g){
         o.u32(std::uint32_t(g.characters.size()));
         for(const auto& c:g.characters){o.i32(c.limits.level);o.i32(c.limits.gauge);o.u32(c.limits.known);o.i32(c.limits.beaten);o.row(c.limits.used);}
     },
     [](In& in,unsigned,Game& g,const Rules& rules,const Tables&){
         const auto* door=rules.limit();
         require(door!=nullptr,"The saved game has limit breaks, which these rules do not have.");
         const int places=door->tiers()*door->places();
         for(std::size_t i=0,n=charactersIn(in,g);i<n;++i){
             auto& limits=g.characters[i].limits;
             limits.level=in.i32();limits.gauge=in.i32();limits.known=in.u32();limits.beaten=in.i32();
             const auto used=in.row();
             require(limits.level>=1&&limits.level<=door->tiers()&&limits.gauge>=0&&limits.gauge<=door->full()&&limits.beaten>=0&&(places>=32||limits.known>>places==0)&&
                 used.size()==limits.used.size()&&std::all_of(used.begin(),used.end(),[](int v){return v>=0;}),"The saved game is damaged: a limit break cannot be right.");
             limits.used=used;
         }
     }},
    // What a character learns from what is worn, and what of it is set.
    {"LRND",1,
     [](const Game& g){return anybody(g,[](const Character& c){return !c.learned.empty();});},
     [](Out& o,const Game& g){o.u32(std::uint32_t(g.characters.size()));for(const auto& c:g.characters){o.row(c.learned);put(o,c.chosen);}},
     [](In& in,unsigned,Game& g,const Rules&,const Tables&){
         for(std::size_t i=0,n=charactersIn(in,g);i<n;++i){
             auto& c=g.characters[i];
             const auto points=in.row();
             require(points.size()==c.learned.size()&&std::all_of(points.begin(),points.end(),[](int v){return v>=0&&v<=valueMost;}),"The saved game has something learnt that this version of the module does not have.");
             c.learned=points;
             take(in,c.chosen);
         }
     }},
    // The cards, what the player knows how to make, and the shops the party has been to.
    {"MADE",1,
     [](const Game& g){return !g.cards.empty()||!g.designs.empty()||!g.visited.empty();},
     [](Out& o,const Game& g){o.row(g.cards);put(o,g.designs);put(o,g.visited);},
     [](In& in,unsigned,Game& g,const Rules& rules,const Tables&){
         const auto cards=in.row();
         require(cards.size()<=g.cards.size(),"The saved game has cards that this version of the module does not have.");
         for(std::size_t i=0;i<cards.size();++i){
             require(cards[i]>=0&&cards[i]<=rules.refining()->mostOf(int(i)),"The saved game is damaged: there cannot be so many of a card.");
             g.cards[i]=cards[i];
         }
         take(in,g.designs);take(in,g.visited);
     }},
    // The chests that are opened, by their marks.
    {"CHST",1,
     [](const Game& g){return !g.opened.empty();},
     [](Out& o,const Game& g){o.row(g.opened);},
     [](In& in,unsigned,Game& g,const Rules&,const Tables&){
         g.opened=in.row();
         require(std::adjacent_find(g.opened.begin(),g.opened.end(),[](int a,int b){return a>=b;})==g.opened.end()&&(g.opened.empty()||(g.opened.front()>=0&&g.opened.back()<=65535)),
             "The saved game is damaged: a chest cannot be right.");
     }},
    // The gauge of Trance, where there are no limit breaks to keep it with.
    {"TRNC",1,
     [](const Game& g){return anybody(g,[](const Character& c){return c.limits.used.empty()&&c.limits.gauge!=0;});},
     [](Out& o,const Game& g){o.u32(std::uint32_t(g.characters.size()));for(const auto& c:g.characters)o.i32(c.limits.gauge);},
     [](In& in,unsigned,Game& g,const Rules& rules,const Tables&){
         require(rules.trance()!=nullptr,"The saved game has a gauge of Trance, which these rules do not have.");
         for(std::size_t i=0,n=charactersIn(in,g);i<n;++i){
             const int gauge=in.i32();
             require(gauge>=0&&gauge<=rules.trance()->full(),"The saved game is damaged: a gauge cannot be right.");
             g.characters[i].limits.gauge=gauge;
         }
     }},
    // What battles leave behind: the bytes their scripts keep for later ones, how many were run from, and who stands in the back row.
    {"BTLS",1,
     [](const Game& g){return !g.shared.empty()||g.fled||!g.parties.empty()||anybody(g,[](const Character& c){return c.back;});},
     [](Out& o,const Game& g){
         o.u32(std::uint32_t(g.shared.size()));for(const auto byte:g.shared)o.u8(byte);
         o.u32(g.fled);
         o.u32(std::uint32_t(g.characters.size()));for(const auto& c:g.characters)o.u8(c.back);
     },
     [](In& in,unsigned,Game& g,const Rules&,const Tables&){
         const auto n=in.many(1);
         require(n<=std::max<std::size_t>(256,g.shared.size()),"The saved game is damaged: its battles have left more than they can.");
         g.shared.resize(std::max(g.shared.size(),n));
         for(std::size_t i=0;i<n;++i)g.shared[i]=std::uint8_t(in.u8());
         g.fled=in.u32();
         for(std::size_t i=0,many=in.many(1);i<many;++i){
             require(i<g.characters.size(),"The saved game has characters this version of the module does not have.");
             g.characters[i].back=in.flag();
         }
     }},
    // The way: what the rule of its battles keeps between two squares, the fights that waited at a place and are won, and the cheat that no battle comes.
    {"ROAD",1,
     [](const Game& g){return !g.road.empty()||!g.fought.empty()||g.peace;},
     [](Out& o,const Game& g){o.row(g.road);o.row(g.fought);o.u8(g.peace);},
     [](In& in,unsigned,Game& g,const Rules& rules,const Tables&){
         const auto road=in.row();
         g.fought=in.row();g.peace=in.flag();
         require(std::adjacent_find(g.fought.begin(),g.fought.end(),[](int a,int b){return a>=b;})==g.fought.end()&&(g.fought.empty()||(g.fought.front()>=0&&g.fought.back()<=65535)),
             "The saved game is damaged: a fight cannot be right.");
         if(rules.encounters()&&road.size()==g.road.size())g.road=road; // of another rule by now: the way begins anew
     }},
    // How far the story has come: its number, its marks, and what is left of a countdown.
    {"STRY",1,
     [](const Game& g){return g.story.begun();},
     [](Out& o,const Game& g){o.i32(g.story.number);o.row(g.story.marks);o.i32(g.story.clock);},
     [](In& in,unsigned,Game& g,const Rules&,const Tables&){
         g.story.number=in.i32();g.story.marks=in.row();g.story.clock=in.i32();
         const auto& marks=g.story.marks;
         require(g.story.number>=0&&g.story.clock>=-1&&std::adjacent_find(marks.begin(),marks.end(),[](int a,int b){return a>=b;})==marks.end()&&(marks.empty()||(marks.front()>=0&&marks.back()<=65535)),
             "The saved game is damaged: its story cannot be right.");
     }},
    // What a story keeps that runs on the shared event machine (story_field.h): the names the player gave, and its own bytes, which only it can read.
    {"TALE",1,
     [](const Game& g){return !g.tale.empty()||std::any_of(g.names.begin(),g.names.end(),[](const std::string& name){return !name.empty();});},
     [](Out& o,const Game& g){
         o.u32(std::uint32_t(g.names.size()));for(const auto& name:g.names)o.text(name);
         o.u32(std::uint32_t(g.tale.size()));o.b.insert(o.b.end(),g.tale.begin(),g.tale.end());
     },
     [](In& in,unsigned,Game& g,const Rules&,const Tables&){
         g.names.resize(in.many(2));for(auto& name:g.names)name=in.text();
         require(g.names.size()<=g.characters.size(),"The saved game is damaged: it has more names than characters.");
         g.tale.resize(in.many(1));for(auto& byte:g.tale)byte=std::uint8_t(in.u8());
     }},
    // What one rides, sails and flies: by name, whether it is there and where it waits; and which the party sits in.
    {"RIDE",1,
     [](const Game& g){return !g.fleet.all.empty();},
     [](Out& o,const Game& g){
         o.i32(g.fleet.in);
         o.u32(std::uint32_t(g.fleet.all.size()));
         for(const auto& one:g.fleet.all){o.text(one.name);o.u8(one.here);o.text(one.map);o.i32(one.x);o.i32(one.y);}
     },
     [](In& in,unsigned,Game& g,const Rules&,const Tables&){
         g.fleet.in=in.i32();
         g.fleet.all.resize(in.many(13));
         for(auto& one:g.fleet.all){one.name=in.text();one.here=in.flag();one.map=in.text();one.x=in.i32();one.y=in.i32();}
         require(g.fleet.in>=-1&&(g.fleet.in<0||std::size_t(g.fleet.in)<g.fleet.all.size())&&std::all_of(g.fleet.all.begin(),g.fleet.all.end(),[](const Fleet::One& one){return one.map.empty()||validModuleName(one.map);}),
             "The saved game is damaged: a vehicle cannot be right.");
     }},
    // Of several parties and bags: those that wait, which are in use, and what everybody knows who carries a bag.
    {"PRTS",1,
     [](const Game& g){return !g.parties.empty();},
     nullptr,
     [](In& in,unsigned,Game& g,const Rules& rules,const Tables&){
         require(rules.parties()!=nullptr,"The saved game has several parties, which these rules do not have.");
         const auto parties=in.many(4);
         require(parties==g.parties.size(),"The saved game has parties that this version of the module does not have.");
         const auto places=g.party.size();
         g.led=in.i32();
         require(g.led>=0&&std::size_t(g.led)<parties,"The saved game is damaged: nobody leads its party.");
         for(std::size_t i=0;i<parties;++i){
             auto saved=party(in,g);
             require(saved.size()==(int(i)==g.led?0:places),"The saved game has a party of another size than this version of the module.");
             g.parties[i]=std::move(saved);
         }
         const auto bags=in.many(20);
         require(bags==g.packs.size(),"The saved game has bags that this version of the module does not have.");
         g.carried=in.i32();
         require(g.carried>=0&&std::size_t(g.carried)<bags,"The saved game is damaged: nobody carries its bag.");
         const auto known=[&](Known& to){to.abilities.assign(g.characters.empty()?0:g.characters[0].abilities.size(),false);to.spells.assign(g.characters.empty()?0:g.characters[0].spells.size(),false);take(in,to.abilities);take(in,to.spells);};
         const auto size=g.bag.size();
         for(std::size_t i=0;i<bags;++i){
             auto& pack=g.packs[i];
             if(int(i)==g.carried){pack=Pack{};known(g.together);continue;}
             pack.bag.assign(size,BagPlace{});
             take(in,pack.bag,rules);pack.gil=in.u32();known(pack.together);
         }
         tell(g);
     },
     [](Out& o,const Game& g,const Rules& rules){
         o.u32(std::uint32_t(g.parties.size()));o.i32(g.led);
         for(const auto& one:g.parties)o.row(one);
         o.u32(std::uint32_t(g.packs.size()));o.i32(g.carried);
         for(std::size_t i=0;i<g.packs.size();++i){
             const auto& pack=g.packs[i];
             const bool here=int(i)==g.carried;
             if(!here){put(o,pack.bag,rules);o.u32(pack.gil);}
             const auto& known=here?g.together:pack.together;
             put(o,known.abilities);put(o,known.spells);
         }
     }},
    // Whether gameplay boosts or gifts have been used on this save (matching regular FFSeraph's ASST marker).
    {"ASST",1,
     [](const Game& g){return g.assisted;},
     [](Out& o,const Game& g){o.u8(g.assisted);},
     [](In& in,unsigned,Game& g,const Rules&,const Tables&){g.assisted=in.flag();}},
}};
// For each name of the file its place in `now`, -1 where these rules have none of that name.
std::vector<int> matched(const std::vector<std::string>& names,const std::vector<std::string>& now){
    std::vector<int> out;
    for(const auto& name:names){
        const auto found=std::find(now.begin(),now.end(),name);
        out.push_back(found==now.end()?-1:int(found-now.begin()));
    }
    return out;
}
std::vector<std::string> valueNames(const Rules& rules){
    std::vector<std::string> out;
    for(std::size_t i=0;i<rules.values().size();++i)out.push_back(rules.values()[i].name);
    return out;
}
std::vector<std::string> placeNames(const Rules& rules){
    std::vector<std::string> out;
    if(rules.equipment())for(const auto& place:rules.equipment()->places())out.push_back(place.name);
    return out;
}
}

bool operator==(const Whereabouts& a,const Whereabouts& b){
    const auto& [map,x,y,facing,behind,level]=a;
    return map==b.map&&x==b.x&&y==b.y&&facing==b.facing&&level==b.level&&std::equal(behind.begin(),behind.end(),b.behind.begin(),b.behind.end(),
        [](const Whereabouts::Square& p,const Whereabouts::Square& q){return p.map==q.map&&p.x==q.x&&p.y==q.y&&p.level==q.level;});
}
// Every member of a character and of a game is named here. When one is added to
// core/character.h or core/game.h this does not compile until it is compared,
// and SaveFolder reads every file back and compares: so it cannot be forgotten
// that it has to be saved as well, with an Extra of its own (above).
namespace {
template<class T,class F> bool alike(const std::vector<T>& a,const std::vector<T>& b,F&& same){return std::equal(a.begin(),a.end(),b.begin(),b.end(),same);}
bool same(const Stone& a,const Stone& b){const auto& [kind,points]=a;return kind==b.kind&&(kind<0||points==b.points);}
bool same(const BagPlace& a,const BagPlace& b){const auto& [number,count]=a;return number==b.number&&(number<0||count==b.count);}
bool same(const HeldSpell& a,const HeldSpell& b){const auto& [spell,count]=a;return spell==b.spell&&(spell<0||count==b.count);}
bool same(const JobState& a,const JobState& b){const auto& [level,most,points]=a;return level==b.level&&most==b.most&&points==b.points;}
bool same(const Guardian& a,const Guardian& b){
    const auto& [here,experience,hp,knows,points,learning,forgotten]=a;
    return here==b.here&&experience==b.experience&&hp==b.hp&&knows==b.knows&&points==b.points&&learning==b.learning&&forgotten==b.forgotten;
}
bool same(const Limits& a,const Limits& b){const auto& [level,gauge,learned,beaten,used]=a;return level==b.level&&gauge==b.gauge&&learned==b.known&&beaten==b.beaten&&used==b.used;}
bool same(const Known& a,const Known& b){const auto& [abilities,spells]=a;return abilities==b.abilities&&spells==b.spells;}
bool same(const Character& a,const Character& b){
    const auto& [row,level,experience,own,added,hp,mp,mood,worn,stones,job,jobs,jobPoints,abilities,spells,together,cells,heldSpells,junctions,setCommands,setAbilities,guardians,bonds,limits,learned,chosen,back]=a;
    return row==b.row&&level==b.level&&experience==b.experience&&own==b.own&&added==b.added&&hp==b.hp&&mp==b.mp&&mood==b.mood&&worn==b.worn&&
        alike(stones,b.stones,[](const Stone& x,const Stone& y){return same(x,y);})&&job==b.job&&alike(jobs,b.jobs,[](const JobState& x,const JobState& y){return same(x,y);})&&
        jobPoints==b.jobPoints&&abilities==b.abilities&&spells==b.spells&&same(together,b.together)&&cells==b.cells&&alike(heldSpells,b.heldSpells,[](const HeldSpell& x,const HeldSpell& y){return same(x,y);})&&
        junctions==b.junctions&&setCommands==b.setCommands&&setAbilities==b.setAbilities&&guardians==b.guardians&&bonds==b.bonds&&same(limits,b.limits)&&learned==b.learned&&chosen==b.chosen&&back==b.back;
}
bool same(const Fleet::One& a,const Fleet::One& b){const auto& [name,here,map,x,y]=a;return name==b.name&&here==b.here&&map==b.map&&x==b.x&&y==b.y;}
bool same(const Fleet& a,const Fleet& b){const auto& [all,in]=a;return in==b.in&&alike(all,b.all,[](const Fleet::One& x,const Fleet::One& y){return same(x,y);});}
bool same(const Pack& a,const Pack& b){
    const auto& [bag,gil,together]=a;
    return alike(bag,b.bag,[](const BagPlace& x,const BagPlace& y){return same(x,y);})&&gil==b.gil&&same(together,b.together);
}
}
bool sameGame(const Game& a,const Game& b){
    const auto& [characters,party,bag,stock,gil,parties,packs,led,carried,together,opened,guardians,met,jobs,cards,designs,visited,road,fleet,fought,story,peace,savePoint,chance,magicOrder,shared,fled,names,tale,seconds,boosts,assisted,encounterSkip]=a;
    (void)savePoint;     // is not saved: where the party stands says it
    (void)seconds;       // is saved beside the game: Played::seconds
    (void)boosts;        // player preferences, kept outside individual save files
    (void)encounterSkip; // transient Half-encounter step parity
    return alike(characters,b.characters,[](const Character& x,const Character& y){return same(x,y);})&&party==b.party&&
        alike(bag,b.bag,[](const BagPlace& x,const BagPlace& y){return same(x,y);})&&alike(stock,b.stock,[](const Stone& x,const Stone& y){return same(x,y);})&&gil==b.gil&&opened==b.opened&&
        parties==b.parties&&alike(packs,b.packs,[](const Pack& x,const Pack& y){return same(x,y);})&&led==b.led&&carried==b.carried&&same(together,b.together)&&
        alike(guardians,b.guardians,[](const Guardian& x,const Guardian& y){return same(x,y);})&&met==b.known&&jobs==b.jobs&&cards==b.cards&&designs==b.designs&&visited==b.visited&&chance==b.chance&&magicOrder==b.magicOrder&&names==b.names&&tale==b.tale&&shared==b.shared&&fled==b.fled&&road==b.road&&same(fleet,b.fleet)&&fought==b.fought&&story==b.story&&peace==b.peace&&assisted==b.assisted;
}

std::vector<std::uint8_t> encodeSave(const Module& module,const Rules& rules,const Played& played,std::uint64_t savedAt){
    std::map<std::string,Out> out;
    const auto& game=played.game;
    {auto& o=out["GAME"];o.text(module.id);o.u32(module.saves);o.text(module.ruleset.name);o.text(module.title);o.text(module.version);}
    {auto& o=out["META"];o.u64(savedAt);o.u32(played.seconds);o.text(SERAPH_ENGINE_VERSION);}
    {
        auto& o=out["CARD"];
        std::vector<int> party;
        for(std::size_t i=0;i<rules.fighting(game);++i)if(game.party[i]>=0)party.push_back(game.party[i]);
        o.text(party.empty()?std::string():!game.called(std::size_t(party[0])).empty()?game.called(std::size_t(party[0])):rules.name("characters",party[0]));
        o.i32(party.empty()||!rules.levels()?0:game.characters.at(std::size_t(party[0])).level);
        o.row(party);
        std::vector<int> jobs;
        for(const int who:party)jobs.push_back(game.characters[std::size_t(who)].job);
        o.row(jobs);
        o.text(played.place);
    }
    {auto& o=out["SPOT"];o.text(played.spot.map);o.i32(played.spot.x);o.i32(played.spot.y);o.u32(played.spot.facing);
     o.u32(std::uint32_t(played.spot.behind.size()));for(const auto& square:played.spot.behind){o.text(square.map);o.i32(square.x);o.i32(square.y);}}
    {
        auto& o=out["RULE"];
        for(const auto& names:{valueNames(rules),placeNames(rules)}){o.u16(unsigned(names.size()));for(const auto& name:names)o.text(name);}
        o.u8(rules.levels()!=nullptr);
    }
    {
        auto& c=out["CHAR"];
        c.u32(std::uint32_t(game.characters.size()));
        for(const auto& who:game.characters){
            c.i32(who.row);c.i32(who.level);c.u32(who.experience);c.row(who.own);c.row(who.added);c.i32(who.hp);c.i32(who.mp);c.i32(who.mood);c.row(who.worn);
        }
        auto& g=out["GAMS"];
        g.row(game.party);
        put(g,game.known);
        put(g,game.bag,rules);
        g.u32(game.gil);g.u32(game.chance);g.i32(game.magicOrder);
    }
    Out body;
    unsigned chunks=0;
    const auto chunk=[&](const char* name,const std::vector<std::uint8_t>& part){
        body.b.insert(body.b.end(),name,name+4);body.u32(required);body.u32(std::uint32_t(part.size()));body.b.insert(body.b.end(),part.begin(),part.end());
        ++chunks;
    };
    for(const char* name:known)chunk(name,out.at(name).b);
    if(played.spot.level||std::any_of(played.spot.behind.begin(),played.spot.behind.end(),[](const auto& square){return square.level!=0;})){
        Out o;o.u16(1);o.u8(unsigned(played.spot.level));
        for(const auto& square:played.spot.behind)o.u8(unsigned(square.level));
        chunk("LEVL",o.b);
    }
    for(const auto& extra:extras)if(extra.has(game)){Out o;o.u16(extra.version);extra.writeBy?extra.writeBy(o,game,rules):extra.write(o,game);chunk(extra.id,o.b);}
    Out file;
    for(const char letter:{'F','F','M','S'})file.u8(unsigned(letter));
    file.u16(savedGameFormat);file.u16(chunks);file.u32(std::uint32_t(headerSize+body.b.size()));file.u32(crc32(body.b.data(),body.b.size()));
    file.b.insert(file.b.end(),body.b.begin(),body.b.end());
    if(file.b.size()>savedGameMostBytes)throw std::logic_error("a saved game larger than a saved game can be");
    return std::move(file.b);
}

Played decodeSave(const Module& module,const Rules& rules,const std::vector<std::uint8_t>& bytes){
    auto part=parts(bytes).of;
    whose(module,part.at("GAME"));
    Played out;
    {auto& in=part.at("META");in.u64();out.seconds=in.u32();in.text();in.end();}
    {auto& in=part.at("CARD");in.text();in.i32();in.row();in.row();out.place=in.text();in.end();}
    {
        auto& in=part.at("SPOT");
        out.spot.map=in.text();out.spot.x=in.i32();out.spot.y=in.i32();out.spot.facing=in.u32();
        out.spot.behind.resize(in.many(10));
        bool named=true;
        for(auto& square:out.spot.behind){square.map=in.text();square.x=in.i32();square.y=in.i32();named=named&&validModuleName(square.map);}
        in.end();
        require(named&&(out.spot.map.empty()||validModuleName(out.spot.map))&&out.spot.facing<4,"The saved game is damaged: where the party stands makes no sense.");
        if(const auto found=part.find("LEVL");found!=part.end()){
            auto& levels=found->second;
            require(levels.u16()==1,"This saved game needs a newer FFSeraph.");
            out.spot.level=int(levels.u8());
            bool any=out.spot.level!=0,right=out.spot.level<4;
            for(auto& square:out.spot.behind){square.level=int(levels.u8());any=any||square.level;right=right&&square.level<4;}
            levels.end();
            require(any&&right,"The saved game is damaged: where the party stands makes no sense.");
        }
    }
    std::vector<int> values,places;
    bool levelled=false;
    {
        auto& in=part.at("RULE");
        for(const bool worn:{false,true}){
            std::vector<std::string> names;
            for(auto n=in.u16();n--;)names.push_back(in.text());
            require(std::set<std::string>(names.begin(),names.end()).size()==names.size(),"The saved game is damaged: a name is there twice.");
            (worn?places:values)=matched(names,worn?placeNames(rules):valueNames(rules));
        }
        levelled=in.flag();in.end();
    }
    // What the file does not say stays as in a new game.
    out.game=rules.newGame();
    {
        auto& game=out.game;
        auto& c=part.at("CHAR");
        const auto count=std::size_t(c.u32());
        require(count<=game.characters.size(),"The saved game has characters this version of the module does not have.");
        const auto* equipment=rules.equipment();
        for(std::size_t i=0;i<count;++i){
            auto& who=game.characters[i];
            require(c.i32()==who.row,"The saved game has its characters in another order than this version of the module.");
            const int savedLevel=c.i32();
            const auto savedExperience=c.u32();
            const auto savedOwn=c.row(),savedAdded=c.row();
            const int savedHp=c.i32(),savedMp=c.i32();
            who.mood=c.i32();
            const auto savedWorn=c.row();
            require(savedOwn.size()==values.size()&&savedAdded.size()==values.size()&&savedWorn.size()==places.size()&&savedHp>=0&&savedMp>=0,"The saved game is damaged: a character does not fit its rules.");
            for(const auto* all:{&savedOwn,&savedAdded})require(std::all_of(all->begin(),all->end(),[](int v){return v>=-valueMost&&v<=valueMost;}),"The saved game is damaged: a value cannot be right.");
            for(std::size_t v=0;v<values.size();++v)if(values[v]>=0){who.own[std::size_t(values[v])]=savedOwn[v];who.added[std::size_t(values[v])]=savedAdded[v];}
            if(levelled||!rules.levels()){ // a game from before its rules had levels goes on with those of the record
                require(savedLevel>=1&&(!rules.levels()||savedLevel<=std::max(rules.levels()->topLevel(),who.level)),"The saved game is damaged: a level cannot be right.");
                who.level=savedLevel;who.experience=savedExperience;who.hp=savedHp;who.mp=savedMp;
            }
            for(std::size_t p=0;p<places.size();++p)if(places[p]>=0){
                const auto place=std::size_t(places[p]);
                require(savedWorn[p]>=-1&&(savedWorn[p]<0||std::size_t(savedWorn[p])<equipment->count(place)),"The saved game has something worn that this version of the module does not have.");
                who.worn[place]=savedWorn[p];
            }
        }
        c.end();
        auto& g=part.at("GAMS");
        auto savedParty=party(g,game);
        if(rules.parties()&&savedParty.size()==rules.fighting(game))savedParty.resize(game.party.size(),-1); // from before there were places behind those who fight
        require(savedParty.size()==game.party.size(),"The saved game has a party of another size than this version of the module.");
        game.party=std::move(savedParty);
        take(g,game.known);
        take(g,game.bag,rules);
        game.gil=g.u32();game.chance=g.u32();game.magicOrder=g.i32();
        g.end();
        require(game.chance!=0&&game.magicOrder>=0&&game.magicOrder<std::max(1,rules.choices().magicOrder),"The saved game is damaged: a choice cannot be right.");
    }
    for(const auto& extra:extras)if(const auto found=part.find(extra.id);found!=part.end()){
        const auto version=found->second.u16();
        require(version>=1,"The saved game is damaged: a part names no version.");
        require(version<=extra.version,"This saved game needs a newer FFSeraph.");
        extra.read(found->second,version,out.game,rules,module.tables);
        found->second.end();
    }
    return out;
}
SaveCard decodeSaveCard(const Module& module,const std::vector<std::uint8_t>& bytes){
    auto part=parts(bytes).of;
    whose(module,part.at("GAME"));
    SaveCard out;
    out.title=module.title;
    {auto& in=part.at("META");out.savedAt=in.u64();out.seconds=in.u32();in.text();in.end();}
    {auto& in=part.at("CARD");out.leader=in.text();out.level=in.i32();out.party=in.row();out.jobs=in.row();require(out.jobs.size()==out.party.size(),"The saved game is damaged: its party cannot be right.");out.place=in.text();in.end();}
    if(const auto found=part.find("ASST");found!=part.end()){
        auto in=found->second;
        require(in.u16()==1,"This saved game needs a newer FFSeraph.");
        out.assisted=in.flag();
        in.end();
    }
    return out;
}

SaveFolder::SaveFolder(const Module& module,std::filesystem::path folder,std::function<Now()> where,std::function<void(const Now&)> loaded,std::function<std::uint64_t()> clock):
    module_(module),folder_(std::move(folder)),where_(std::move(where)),loaded_(std::move(loaded)),clock_(std::move(clock)){
    if(!clock_)clock_=[]{return std::uint64_t(std::max<std::int64_t>(0,std::chrono::duration_cast<std::chrono::seconds>(std::chrono::system_clock::now().time_since_epoch()).count()));};
}
std::filesystem::path SaveFolder::file(std::size_t slot) const {
    const auto number=std::to_string(slot+1);
    return folder_/("save-"+std::string(number.size()<2?"0":"")+number+savedGameExtension);
}
namespace {
std::vector<std::uint8_t> bytesOf(const std::filesystem::path& path){
    std::ifstream in(path,std::ios::binary);
    if(!in)refuse("The saved game cannot be opened.");
    std::vector<std::uint8_t> out;
    out.reserve(65536);
    char piece[16384];
    while(in.read(piece,sizeof piece)||in.gcount()){
        out.insert(out.end(),piece,piece+in.gcount());
        if(out.size()>savedGameMostBytes)refuse("The saved game is damaged: its size cannot be right.");
    }
    return out;
}
// The file, or the copy kept beside it when the file itself is damaged. What
// is wrong with the file is what the player hears when neither will do.
template<class Read> auto whole(const std::filesystem::path& path,Read&& read)->decltype(read(std::vector<std::uint8_t>())){
    try{return read(bytesOf(path));}
    catch(const std::runtime_error&){
        std::error_code error;
        const auto copy=replaceBackupPath(path);
        if(std::filesystem::is_regular_file(copy,error))try{return read(bytesOf(copy));}catch(const std::runtime_error&){}
        throw;
    }
}
}
std::vector<Saves::Slot> SaveFolder::slots(){
    std::vector<Slot> out;
    out.resize(std::size_t(savedGameSlots));
    for(std::size_t i=0;i<out.size();++i){
        const auto path=file(i);
        if(!(out[i].there=restoreInterruptedReplace(path)))continue;
        try{out[i].card=whole(path,[&](const auto& bytes){return decodeSaveCard(module_,bytes);});}
        catch(const std::exception& e){out[i].problem=e.what();}
    }
    return out;
}
Saves::Slot SaveFolder::specialSlot(const std::filesystem::path& path) const {
    Slot out;
    if(!(out.there=restoreInterruptedReplace(path)))return out;
    try{out.card=whole(path,[&](const auto& bytes){return decodeSaveCard(module_,bytes);});}
    catch(const std::exception& e){out.problem=e.what();}
    return out;
}
std::string SaveFolder::saveTo(const std::filesystem::path& path,const Rules& rules,const Game& game){
    try{
        const auto now=where_();
        const auto bytes=encodeSave(module_,rules,{game,now.spot,now.seconds,now.place},clock_());
        // What was written is read back before it takes the place of anything.
        if(!sameGame(decodeSave(module_,rules,bytes).game,game))throw std::logic_error("a saved game does not come back as it was");
        std::filesystem::create_directories(folder_);
        replaceFileContents(path,bytes,{true},"The saved game");
        return {};
    }catch(const std::exception& e){return std::string("Not saved: ")+e.what();}
}
std::string SaveFolder::loadFrom(const std::filesystem::path& path,const Rules& rules,Game& game){
    try{
        auto played=whole(path,[&](const auto& bytes){return decodeSave(module_,rules,bytes);});
        played.game.savePoint=game.savePoint;
        played.game.boosts=game.boosts;
        played.game.seconds=played.seconds;
        std::swap(game,played.game); // where one stands depends on its story
        try{loaded_({played.spot,played.seconds,{}});}
        catch(...){std::swap(game,played.game);throw;} // refused: the game stays the one it was
        return {};
    }catch(const std::exception& e){return e.what();}
}
std::optional<std::filesystem::path> SaveFolder::newestFile() const {
    std::optional<std::filesystem::path> best;
    std::uint64_t newest=0;
    const auto consider=[&](const std::filesystem::path& path){
        const auto slot=specialSlot(path);
        if(slot.card&&slot.card->savedAt>=newest&&(!best||slot.card->savedAt>newest)){
            newest=slot.card->savedAt;
            best=path;
        }
    };
    for(std::size_t i=0;i<std::size_t(savedGameSlots);++i)consider(file(i));
    consider(quickFile());
    consider(recoveryFile());
    return best;
}
std::string SaveFolder::save(std::size_t slot,const Rules& rules,const Game& game){
    return saveTo(file(slot),rules,game);
}
std::string SaveFolder::load(std::size_t slot,const Rules& rules,Game& game){
    return loadFrom(file(slot),rules,game);
}
std::string SaveFolder::erase(std::size_t slot){
    const auto path=file(slot);
    std::error_code error;
    // The copy first: a file without its copy still loads, a copy alone would come back as the file.
    std::filesystem::remove(replaceBackupPath(path),error);
    if(!error)std::filesystem::remove(path,error);
    return error?"The saved game could not be deleted: "+error.message():std::string();
}
}
