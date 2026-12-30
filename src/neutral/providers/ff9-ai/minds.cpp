// Final Fantasy IX: the script of a battle.
//
// The language is the one of its fields: entries with functions, commands,
// expressions with a stack. In a battle an expression works on sets: "who of
// them has less than", "each one's HP becomes", "one of us by chance". Every
// monster is a person of the script: function 1 goes on and on, 5 is its
// turn, 6 answers a blow, 7 follows whatever was done to it, 9 is the last it
// does. A call has a level, and what runs is only left for a lower one.
// Read in the main program (80052870, 80051F54, 800372A4, 80036CCC,
// 80036FFC, 8004B5CC, 8004AB7C, 800384D0, 80038278); FFSentinel
// docs/games/ff9-psx-script.md.
#include "minds.h"
#include <algorithm>
#include <array>
#include <map>
#include <stdexcept>

namespace seraph::neutral {
namespace {
constexpr std::string_view me="ff9-ai";
constexpr int places=8,ours=4,heads=9; // the last nine entries are the characters'
constexpr std::size_t head=0x80;
int bitsOf(std::uint32_t v){int n=0;for(;v;v&=v-1)++n;return n;}
int firstOf(std::uint32_t v){int n=0;for(;n<32&&!(v>>n&1);++n){}return n;}
enum Function {begins=0,goesOn=1,itsTurn=5,struck=6,afterwards=7,falls=9};
enum Level {lastDeed=0,answers=1,follows=2,turnLevel=3,free=7};

struct Entry {std::size_t at=0,size=0;int own=0;std::map<int,std::size_t> functions;};
struct Script {
    std::vector<std::uint8_t> b;
    std::vector<Entry> entries;
    int u8(std::size_t p) const {return p<b.size()?b[p]:0;}
    int u16(std::size_t p) const {return u8(p)|u8(p+1)<<8;}
    int s16(std::size_t p) const {return std::int16_t(u16(p));}
};

struct Person {
    int entry=0,number=0,level=0,wait=0,state=0; // state 0: made, does not run yet; 1 runs; 2 its beginning runs; 3 whose fighter is not there waits
    std::size_t at=0;bool runs=false;
    std::vector<std::uint8_t> own;
    struct Left {std::size_t at;bool runs;int level,wait;};
    std::vector<Left> left;                       // what was interrupted
    bool turn=false;
    std::int64_t last=0;                          // of the last expression
};

class Mind9 final:public Mind {
public:
    Mind9(const Script& script,const std::vector<int>& party):s_(script){
        make(0,0);people_[0]->state=2;            // the first entry begins at once and makes the others
        for(std::size_t i=0;i<party.size()&&i<std::size_t(ours);++i)if(party[i]>=0){
            const int entry=int(s_.entries.size())-heads+std::min(party[i],heads-1);
            if(entry>0){at_[i]=make(entry,0);}
        }
        people_[0]->state=2;
    }
    void round(MindHost& host) override {
        host_=&host;
        const auto there=host.side(1);
        for(int i=ours;i<places;++i)if(Person* p=at_[std::size_t(i)]){if(p->state==1&&!(there>>i&1))p->state=3;else if(p->state==3&&there>>i&1)p->state=1;} // 80048E80
        for(std::size_t i=0;i<people_.size();++i){
            Person& p=*people_[i];
            if(p.state==0){p.state=2;continue;}
            if(p.state==3)continue;
            if(!p.runs)continue;
            if(p.wait){--p.wait;continue;}
            goes(p);
        }
        for(auto& p:people_)if(p->turn&&call(*p,turnLevel,itsTurn))p->turn=false;
    }
    bool turn(int place) override {
        if(place<0||place>=places||!at_[std::size_t(place)]||at_[std::size_t(place)]->level<=turnLevel)return false; // 8004AB7C: it is still at it
        at_[std::size_t(place)]->turn=true;
        return true;
    }
    bool happens(int place,int moment,std::uint32_t by,int with) override {
        if(place<0||place>=places||!at_[std::size_t(place)])return false;
        if(moment)target_=by;
        with_=with;
        return moment==1?call(*at_[std::size_t(place)],answers,struck):moment==2?call(*at_[std::size_t(place)],lastDeed,falls):call(*at_[std::size_t(place)],follows,afterwards);
    }
private:
    // An operand on the stack: a number, a variable, a set of fighters, or "each one's ...".
    struct Part {enum class Is {number,variable,mask,each,of} is=Is::number;std::int64_t v=0;int bank=0,kind=0;};

    Person* make(int entry,int number){
        if(entry<0||std::size_t(entry)>=s_.entries.size())return nullptr;
        const Entry& e=s_.entries[std::size_t(entry)];
        auto p=std::make_unique<Person>();
        p->entry=entry;p->number=number?number:entry;p->own.assign(std::size_t(std::max(e.own,1)),0);
        if(e.size)if(const auto f=e.functions.find(begins);f!=e.functions.end()){p->at=f->second;p->runs=true;}
        people_.push_back(std::move(p));
        return people_.back().get();
    }
    bool call(Person& p,int level,int function){ // 800384D0
        if(p.level<=level)return false;
        const auto& known=s_.entries[std::size_t(p.entry)].functions;
        const auto f=known.find(function);
        if(f==known.end())return false;
        p.left.push_back({p.at,p.runs,p.level,p.wait});
        p.at=f->second;p.runs=true;p.level=level;p.wait=0;
        return true;
    }
    void back(Person& p){ // 80038278
        if(!p.left.empty()){const auto l=p.left.back();p.left.pop_back();p.at=l.at;p.runs=l.runs;p.level=l.level;p.wait=l.wait;return;}
        if(p.state!=2){p.runs=false;return;}
        p.state=1;p.level=free;
        const auto& known=s_.entries[std::size_t(p.entry)].functions;
        const auto f=known.find(goesOn);
        p.runs=f!=known.end();
        if(p.runs)p.at=f->second;
    }
    int placeOf(const Person& p) const {for(int i=0;i<places;++i)if(at_[std::size_t(i)]==&p)return i;return -1;}

    void goes(Person& p){
        for(int step=0;step<20000;++step){
            if(p.at>=s_.b.size()){p.runs=false;return;}
            const std::size_t q=p.at+1;
            const int op=s_.b[p.at];
            switch(op){
            case 0x00:p.at=q;return;                                               // the end of its turn
            case 0x01:p.at=std::size_t(std::ptrdiff_t(q)+2+s_.s16(q));break;
            case 0x02:case 0x03:p.at=(p.last!=0)==(op==3)?std::size_t(std::ptrdiff_t(q)+2+s_.s16(q)):q+2;break;
            case 0x04:back(p);return;
            case 0x05:p.at=q;p.last=worth(p,p.at);break;
            case 0x06:{
                const int n=s_.u8(q);
                std::size_t to=q+3+std::size_t(s_.u16(q+1));
                for(int i=0;i<n;++i)if((p.last&0xFFFF)==s_.u16(q+3+std::size_t(4*i))){to=q+3+std::size_t(s_.u16(q+5+std::size_t(4*i)));break;}
                p.at=to;
                break;
            }
            case 0x0B:case 0x0D:{
                const std::size_t from=op==0x0D?q+1:q;
                const int n=op==0x0D?s_.u16(q):s_.u8(q);
                const auto i=p.last-s_.s16(from+1);
                p.at=from+std::size_t(i<0||i>=n?s_.u16(from+3):s_.u16(from+5+std::size_t(2*i)));
                break;
            }
            case 0x07:case 0x08:case 0x09:{
                Person* made=make(s_.u8(q),s_.u8(q+1));
                p.at=q+2;
                if(op==9&&made)for(std::size_t i=std::size_t(ours);i<std::size_t(places);++i)if(!at_[i]){at_[i]=made;break;} // the monsters, in the order they are made
                break;
            }
            case 0x1C:p.at=q+2;break;
            default:if(does(p,op,q))return;break;
            }
        }
        p.runs=false; // it goes round and round and never waits
    }
    // The commands with a byte of marks: which of their arguments is an expression. True: its turn is over.
    bool does(Person& p,int op,std::size_t q){
        std::array<int,6> wide{};std::size_t many=0;
        const auto takes=[&](std::initializer_list<int> w){many=0;for(const int n:w)wide[many++]=n;};
        switch(op){
        case 0x1B:takes({1});break;case 0x1F:takes({1,1,2});break;case 0x22:takes({1});break;case 0x38:takes({1});break;case 0x4A:takes({1,2});break;case 0x4C:takes({1,1,1});break;
        case 0x66:takes({1,2});break;case 0xD0:takes({2});break;case 0xE5:takes({1});break;case 0xEC:takes({1,1,1,1,1,1});break;
        case 0xE1:case 0xEB:p.at=q;return false;                                   // windows: ours are not the script's
        default:p.runs=false;return true;                                          // no battle of the game has another
        }
        const int marks=s_.u8(q++);
        std::array<std::int64_t,6> a{};
        for(std::size_t i=0;i<many;++i){
            if(marks>>i&1)a[i]=worth(p,q);
            else{for(int k=0;k<wide[i];++k)a[i]|=std::int64_t(s_.u8(q+std::size_t(k)))<<8*k;q+=std::size_t(wide[i]);}
        }
        p.at=q;
        const int place=placeOf(p);
        switch(op){
        case 0x22:if(!a[0])return false;p.wait=int(a[0])-1;return true;
        case 0x1F:host_->says(int(a[2]),numbers_);p.wait=30;return true;                    // it waits for the player there; here for two seconds
        case 0x38:
            if(p.level==turnLevel)host_->orders(place,0,int(a[0]),target_);
            else if(p.level==answers)host_->orders(place,1,int(a[0]),target_);
            else if(p.level==lastDeed)host_->orders(place,2,int(a[0]),target_);
            return false;
        case 0x66:numbers_[std::size_t(a[0]&7)]=a[1];return false;                 // for the texts
        case 0x4A:host_->battle(int(a[0]),std::int16_t(a[1]));return false;
        case 0xD0:host_->says(int(a[0]),numbers_);return false;
        case 0xE5:host_->shows(place,int(a[0]));return false;
        default:return false;
        }
    }

    // ---- expressions
    std::vector<std::uint8_t>& bank(Person& p,int which){return which==0?host_->shared():which==1?field_:p.own;}
    std::int64_t get(Person& p,const Part& v){
        auto& b=bank(p,v.bank);const auto n=std::size_t(v.v);
        const auto at=[&](std::size_t i)->std::uint32_t {return i<b.size()?b[i]:0;};
        switch(v.kind){
        case 0:case 1:return at(n>>3)>>(n&7)&1;
        case 2:return std::int32_t((at(n)|at(n+1)<<8|at(n+2)<<16)<<8)>>8;
        case 3:return at(n)|at(n+1)<<8|at(n+2)<<16;
        case 4:return std::int8_t(at(n));
        case 5:return at(n);
        case 6:return std::int16_t(at(n)|at(n+1)<<8);
        default:return at(n)|at(n+1)<<8;
        }
    }
    void put(Person& p,const Part& v,std::int64_t x){
        auto& b=bank(p,v.bank);const auto n=std::size_t(v.v);
        if(v.kind<2){if((n>>3)<b.size())b[n>>3]=std::uint8_t((b[n>>3]&~(1<<(n&7)))|(x?1:0)<<(n&7));return;}
        const std::size_t wide=v.kind<4?3:v.kind<6?1:2;
        for(std::size_t i=0;i<wide;++i)if(n+i<b.size())b[n+i]=std::uint8_t(x>>8*i);
    }
    std::uint32_t mask(Person& p,std::int64_t which) const { // the target, itself, us, them, everybody
        switch(which&7){case 0:return target_;case 1:{const int i=placeOf(p);return i<0?0:1u<<i;}case 2:return host_->side(0);case 3:return host_->side(1);case 4:return host_->side(2);default:return 0;}
    }
    std::int64_t system(std::int64_t what){
        switch(what){
        case 0:return host_->dice();
        case 28:return with_>>8&0xFF;
        case 29:return with_&0xFF;
        case 25:case 26:return what==26?0:host_->battle(what);
        default:return host_->battle(int(what));
        }
    }
    std::int64_t load(Person& p,const Part& v,int whom=-1){
        switch(v.is){
        case Part::Is::number:return v.v;
        case Part::Is::variable:return get(p,v);
        case Part::Is::mask:return mask(p,v.v);
        case Part::Is::each:return whom<0?0:v.v==5?(at_[std::size_t(whom)]?at_[std::size_t(whom)]->number:0):v.v==6?(at_[std::size_t(whom)]?at_[std::size_t(whom)]->level:0):v.v<32?0:host_->value(whom,int(v.v));
        case Part::Is::of:{
            const int who=v.bank;
            const Person* q=who==255?&p:nullptr;
            if(!q)for(const auto& o:people_)if(o->number==who){q=o.get();break;}
            if(!q)return 0;
            const int at=placeOf(*q);
            return v.kind==5?q->number:v.kind==6?q->level:v.kind<32||at<0?0:host_->value(at,v.kind);
        }
        }
        return 0;
    }
    void store(Person& p,const Part& to,std::int64_t x,int whom=-1){
        if(to.is==Part::Is::variable)put(p,to,x);
        else if(to.is==Part::Is::mask){if((to.v&7)==0)target_=std::uint32_t(x)&0xFFFF;}
        else if(to.is==Part::Is::each&&whom>=0&&to.v>=32)host_->value(whom,int(to.v),x);
    }
    static std::int64_t two(int op,std::int64_t x,std::int64_t y){
        const auto a=std::int32_t(x),b=std::int32_t(y);
        switch(op){
        case 0x11:return std::int32_t(std::uint32_t(a)*std::uint32_t(b));case 0x12:return b?a/b:a;case 0x13:return b?a%b:a;
        case 0x14:return std::int32_t(std::uint32_t(a)+std::uint32_t(b));case 0x15:return std::int32_t(std::uint32_t(a)-std::uint32_t(b));
        case 0x16:return std::int32_t(std::uint32_t(a)<<(b&31));case 0x17:return a>>(b&31);
        case 0x18:return a<b;case 0x19:return a>b;case 0x1A:return a<=b;case 0x1B:return a>=b;case 0x20:return a==b;case 0x21:return a!=b;
        case 0x24:return a&b;case 0x25:return a^b;case 0x26:return a|b;case 0x27:return a&&b;case 0x28:return a||b;
        default:return 0;
        }
    }
    std::int64_t worth(Person& p,std::size_t& q){
        std::vector<Part> stack;
        const auto pop=[&]{if(stack.empty())return Part{};const auto v=stack.back();stack.pop_back();return v;};
        const auto push=[&](std::int64_t v){stack.push_back({Part::Is::number,std::int32_t(v)});};
        while(q<s_.b.size()){
            const int t=s_.b[q++];
            if(t&0x80){
                Part v;v.is=Part::Is::variable;v.bank=t&3;v.kind=t>>2&7;
                if(t&0x20){v.v=s_.u16(q);q+=2;}else v.v=s_.u8(q++);
                stack.push_back(v);
                continue;
            }
            if(t==0x7F)break;
            switch(t){
            case 0x7D:push(s_.s16(q));q+=2;continue;
            case 0x7E:push(std::int32_t(std::uint32_t(s_.u16(q)|s_.u16(q+2)<<16)<<6)>>6);q+=4;continue;
            case 0x78:{Part v;v.is=Part::Is::of;v.bank=s_.u8(q);v.kind=s_.u8(q+1);q+=2;stack.push_back(v);continue;}
            case 0x79:{Part v;v.is=Part::Is::mask;v.v=s_.u8(q++);stack.push_back(v);continue;}
            case 0x7A:push(system(s_.u8(q++)));continue;
            case 0x29:{Part v;v.is=Part::Is::each;v.v=s_.u8(q++);stack.push_back(v);continue;}
            case 0x5F:push(s_.u8(q++));continue;
            default:break;
            }
            if(t>=0x04&&t<=0x07){const Part v=pop();const auto x=load(p,v),n=x+(t&1?-1:1);store(p,v,n);push(t<6?x:n);}
            else if(t==0x0D)push(-load(p,pop()));
            else if(t==0x0E)push(!load(p,pop()));
            else if(t==0x10)push(~load(p,pop()));
            else if((t>=0x11&&t<=0x1B)||t==0x20||t==0x21||(t>=0x24&&t<=0x28)){const Part b=pop(),a=pop();const auto x=load(p,a),y=load(p,b);push(two(t,x,y));}
            else if(t==0x2C){const Part b=pop(),a=pop();const auto x=load(p,b);store(p,a,x);push(x);}
            else if((t>=0x2F&&t<=0x35)||(t>=0x3D&&t<=0x3F)){const Part b=pop(),a=pop();const auto x=two(t<0x3D?t-0x1E:t-0x19,load(p,a),load(p,b));store(p,a,x);push(x);}
            else if(t==0x2A)push(bitsOf(std::uint32_t(load(p,pop()))));
            else if(t==0x2B){const Part v=pop();const auto who=std::uint32_t(load(p,pop()));const int first=who&0xFF?firstOf(who&0xFF):-1;push(first<0?0:load(p,v,first));}
            else if(t==0x4D){ // 8004B5CC
                const auto who=std::uint32_t(load(p,pop()));std::array<int,places> list{};int n=0;
                for(int i=0;i<places;++i)if(who>>i&1)list[std::size_t(n++)]=i;
                push(n?1<<list[std::size_t(n*host_->dice()>>8)]:0);
            }
            else if(t>=0x08&&t<=0x0B){ // each one's number up or down
                const Part v=pop();const auto who=std::uint32_t(load(p,pop()));std::int64_t out=0;
                for(int i=0;i<places;++i)if(who>>i&1){const auto x=load(p,v,i),n=x+(t&1?-1:1);store(p,v,n,i);out=t<0x0A?x:n;}
                push(out);
            }
            else if(t==0x0F||t==0x2E){ // who has none, who has any
                const Part v=pop();const auto who=std::uint32_t(load(p,pop()));std::uint32_t out=0;
                for(int i=0;i<places;++i)if(who>>i&1&&(load(p,v,i)==0)==(t==0x0F))out|=1u<<i;
                push(out);
            }
            else if(t==0x4B||t==0x4C){ // who has most, who has least
                const Part v=pop();const auto who=std::uint32_t(load(p,pop()));int best=0;std::int64_t n=t==0x4B?-0x8000:0x7FFF;
                for(int i=0;i<places;++i)if(who>>i&1){const auto x=load(p,v,i);if(t==0x4B?x>n:x<n){n=x;best=i;}}
                push(1<<best);
            }
            else if((t>=0x1C&&t<=0x1F)||t==0x22||t==0x23||(t>=0x54&&t<=0x57)){ // 800372A4
                const Part y=pop(),v=pop();const auto who=std::uint32_t(load(p,pop()));const auto n=load(p,y);std::uint32_t out=0;
                for(int i=0;i<places;++i)if(who>>i&1){
                    const auto x=load(p,v,i);bool so=false;
                    switch(t){
                    case 0x1C:so=x<n;break;case 0x1D:so=x>n;break;case 0x1E:so=x<=n;break;case 0x1F:so=x>=n;break;case 0x22:so=x==n;break;case 0x23:so=x!=n;break;
                    case 0x54:so=(x&n)!=0;break;case 0x55:so=(x&n)==0;break;case 0x56:so=(x^n)!=0;break;default:so=(x|n)!=0;break;
                    }
                    if(so)out|=1u<<i;
                }
                push(out);
            }
            else if(t==0x2D||(t>=0x36&&t<=0x3C)||(t>=0x40&&t<=0x42)){ // 80036CCC
                const Part y=pop(),v=pop();const auto who=std::uint32_t(load(p,pop()));const auto n=load(p,y);std::int64_t out=0;
                for(int i=0;i<places;++i)if(who>>i&1){out=t==0x2D?n:two(t<0x40?t-0x25:t-0x1C,load(p,v,i),n);store(p,v,out,i);}
                push(out);
            }
            else push(load(p,pop()));  // a part no battle has
        }
        return stack.empty()?0:load(p,stack.back());
    }

    const Script& s_;
    std::vector<std::unique_ptr<Person>> people_;
    std::array<Person*,places> at_{};
    std::vector<std::uint8_t> field_=std::vector<std::uint8_t>(256,0);
    std::uint32_t target_=0;
    std::array<std::int64_t,8> numbers_{};
    int with_=0;                    // with what it was struck: the command, 256 times, and the number
    MindHost* host_=nullptr;
};

class Ff9Ai final:public Provider,public MindsDoor {
public:
    explicit Ff9Ai(const Tables& t){
        const Column &battle=reads(t,me,"battle_scripts","battle"),&code=reads(t,me,"battle_scripts","code");
        for(std::size_t row=0;row<t.table("battle_scripts").rows;++row){
            Script s;
            const auto from=code.starts.at(row),to=code.starts.at(row+1);
            s.b.reserve(to-from);
            for(auto i=from;i<to;++i)s.b.push_back(std::uint8_t(code.numbers[i]));
            const auto broken=[&](const char* what){return std::runtime_error("The script of battle "+std::to_string(battle.number(row))+" "+what+".");};
            if(s.b.size()<head||s.b[0]!='E'||s.b[1]!='V')throw broken("is not one of Final Fantasy IX");
            for(int i=0;i<s.b[3];++i){
                const auto at=head+std::size_t(8*i);
                Entry e;
                e.at=head+std::size_t(s.u16(at));e.size=std::size_t(s.u16(at+2));e.own=s.u8(at+4);
                if(e.size){
                    if(e.at+e.size>s.b.size())throw broken("ends too soon");
                    for(int k=0;k<s.u8(e.at+1);++k)e.functions.emplace(s.u16(e.at+2+std::size_t(4*k)),e.at+2+std::size_t(s.u16(e.at+4+std::size_t(4*k))));
                }
                s.entries.push_back(std::move(e));
            }
            if(s.entries.empty())throw broken("is empty");
            scripts_.emplace(int(battle.number(row)),std::move(s));
        }
    }
    const MindsDoor* minds() const override {return this;}
    std::unique_ptr<Mind> beside(int battle,const std::vector<int>& party) const override {
        const auto s=scripts_.find(battle);
        return s==scripts_.end()?nullptr:std::make_unique<Mind9>(s->second,party);
    }
private:
    std::map<int,Script> scripts_;
};
}
std::unique_ptr<Provider> makeFf9Ai(const Tables& tables){return std::make_unique<Ff9Ai>(tables);}
}
