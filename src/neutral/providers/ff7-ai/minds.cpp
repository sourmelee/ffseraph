// Final Fantasy VII: the scripts of its battles, of its monsters and of what
// a character does unasked.
//
// A script is a row of bytes for a machine with a stack. A value there is
// one number, or ten columns of numbers, one for each place of the battle,
// with a mark for each column that counts, or the name of a place in the
// battle's words. The language is told in FFSentinel tools/ff7_ai.py; read
// in BATTLE.X 800B1D48 and what it calls.
#include "minds.h"
#include <algorithm>
#include <array>
#include <map>
#include <stdexcept>

namespace seraph::neutral {
namespace {
constexpr std::string_view me="ff7-ai";
constexpr int columns=10,everyColumn=0x3FF;
constexpr int ofFighters=0x4000; // from here on a place is one of each fighter's
constexpr int stepsMost=20000;   // a script that goes round for ever is a wrong one

struct Value {
    enum class Is {number,place,each} is=Is::number;
    int width=0;                         // 0 and 1: a byte, 2: two, 3: three
    std::uint32_t marks=everyColumn;     // which columns count
    std::array<std::uint32_t,columns> v{};
    static Value of(int width,std::uint32_t number){Value x;x.width=width;x.v.fill(number);return x;}
    // A number that stands for all: of columns, the first that counts.
    std::uint32_t one() const {
        if(is!=Is::each)return v[0];
        for(int i=0;i<columns;++i)if(marks>>i&1)return v[std::size_t(i)];
        return 0;
    }
    bool any() const {
        for(int i=0;i<columns;++i)if((marks>>i&1)&&v[std::size_t(i)])return true;
        return false;
    }
};

class Machine {
public:
    Machine(MindScene& scene,int who,const std::vector<std::uint8_t>& code,int figure):scene_(scene),code_(code),who_(who),figure_(figure){}
    void run(){
        for(int steps=0;steps<stepsMost;++steps){
            const int op=byte();
            const int low=op&15;
            switch(op>>4){
            case 0:{
                const int place=word();
                if(place<ofFighters){push(Value::of(low,std::uint32_t(scene_.read(who_,place,low))));break;}
                Value x;x.is=Value::Is::each;x.width=low;
                for(int i=0;i<columns;++i)x.v[std::size_t(i)]=std::uint32_t(scene_.read(i,place,low));
                push(x);
                break;}
            case 1:{Value x=Value::of(low,std::uint32_t(word()));x.is=Value::Is::place;stack_.push_back(x);break;}
            case 3:reckon(low);break;
            case 4:compare(low);break;
            case 5:
                if(low==2)push(Value::of(0,!pop().any()));
                else{const bool b=pop().any(),a=pop().any();push(Value::of(0,low?a||b:a&&b));}
                break;
            case 6:{
                std::uint32_t n=std::uint32_t(byte());
                if(low>0)n|=std::uint32_t(byte())<<8;
                if(low>1)n|=std::uint32_t(byte())<<16;
                push(Value::of(low+1,n));
                break;}
            case 7:if(!go(low))return;break;
            case 8:ask(low);break;
            case 9:act(low);break;
            case 10:
                if(low==0){int many=byte();while(byte()){}while(many-->0)pop();}
                else{pop();pop();}
                break;
            default:wrong();
            }
        }
        wrong();
    }
private:
    [[noreturn]] void wrong() const {throw std::runtime_error("ff7-ai: a script does not follow its language, at "+std::to_string(at_)+" of "+std::to_string(code_.size())+".");}
    int byte(){if(at_>=code_.size())wrong();return code_[at_++];}
    int word(){const int low=byte();return low|byte()<<8;}
    void push(Value x){
        const std::uint32_t fits=x.width<2?0xFF:x.width==2?0xFFFF:0xFFFFFF;
        for(auto& n:x.v)n&=fits;
        stack_.push_back(x);
    }
    Value pop(){if(stack_.empty())wrong();auto x=stack_.back();stack_.pop_back();return x;}

    void reckon(int what){
        const bool alone=what==7;
        const Value b=alone?Value{}:pop(),a=pop();
        Value out;
        out.width=std::max(a.width,b.width);
        if(a.is!=Value::Is::number||b.is!=Value::Is::number){out.is=Value::Is::each;out.marks=a.marks&b.marks;}
        for(std::size_t i=0;i<columns;++i){
            const auto x=a.v[i],y=b.v[i];
            switch(what){
            case 0:out.v[i]=x+y;break;
            case 1:out.v[i]=x-y;break;
            case 2:out.v[i]=x*y;break;
            case 3:out.v[i]=y?x/y:0;break;
            case 4:out.v[i]=y?x%y:0;break;
            case 5:out.v[i]=x&y;break;
            case 6:out.v[i]=x|y;break;
            case 7:out.v[i]=~x;break;
            default:wrong();
            }
        }
        push(out);
    }
    // Between numbers the answer is yes or no; between columns it is a mask of those for whom it holds.
    void compare(int what){
        const Value b=pop(),a=pop();
        std::uint32_t held=0;
        for(int i=0;i<columns;++i)if(a.marks&b.marks&(1u<<i)){
            const auto x=a.v[std::size_t(i)],y=b.v[std::size_t(i)];
            const bool yes=what==0?x==y:what==1?x!=y:what==2?x>=y:what==3?x<=y:what==4?x>y:x<y;
            if(yes)held|=1u<<i;
        }
        const bool plain=a.is==Value::Is::number&&b.is==Value::Is::number;
        push(plain?Value::of(0,held!=0):Value::of(2,held));
    }
    // Jumps, the end. False: the script is over.
    bool go(int what){
        switch(what){
        case 0:{const int to=word();if(!pop().one())at_=std::size_t(to);return true;}
        case 1:{const int to=word();const auto b=pop().one();if(stack_.empty())wrong();if(stack_.back().one()!=b)at_=std::size_t(to);return true;}
        case 2:at_=std::size_t(word());return true;
        case 3:return false;
        case 4:pop();return true;
        case 5:{const auto to=pop().one();if(figure_>=0)scene_.figure(figure_,int(to));return true;}
        default:wrong();
        }
    }
    void ask(int what){
        const auto best=[&](bool most){
            const Value x=pop();
            std::uint32_t held=0,edge=most?0:0xFFFFFF;
            for(int i=0;i<columns;++i)if(x.marks>>i&1){
                const auto n=x.v[std::size_t(i)];
                if(n==edge)held|=1u<<i;
                else if(most?n>edge:n<edge){edge=n;held=1u<<i;}
            }
            push(Value::of(2,held));
        };
        switch(what){
        case 0:{ // "of": only the columns of those in the mask count; the name of a place keeps its mask below it
            if(stack_.empty())wrong();
            if(stack_.back().is==Value::Is::place)return;
            Value x=pop();
            x.marks&=pop().v[0];
            push(x);
            return;}
        case 1:push(Value::of(2,std::uint32_t(scene_.wide())));return;
        case 2:push(Value::of(2,oneOf(pop().v[0]&0xFFFF)));return;
        case 3:{
            const Value x=pop();
            if(x.is==Value::Is::each){push(Value::of(x.width,x.one()));return;}
            std::uint32_t many=0;
            for(int i=0;i<columns;++i)many+=x.v[0]>>i&1;
            push(Value::of(1,many));
            return;}
        case 4:best(true);return;
        case 5:best(false);return;
        case 6:push(Value::of(2,std::uint32_t(scene_.costs(int(pop().v[0])))));return;
        case 7:push(Value::of(2,1u<<(pop().v[0]&31)));return;
        default:wrong();
        }
    }
    std::uint32_t oneOf(std::uint32_t mask){ // by a throw
        int many=0;
        for(int i=0;i<16;++i)many+=int(mask>>i&1);
        if(!many)return 0;
        int which=scene_.dice()%many;
        for(int i=0;i<16;++i)if((mask>>i&1)&&which--==0)return 1u<<i;
        return 0;
    }
    void act(int what){
        switch(what){
        case 0:{
            const auto value=pop().one();
            const Value place=pop();
            const int to=int(place.v[0]);
            if(to<ofFighters){scene_.write(who_,to,place.width,value);return;}
            const Value whose=pop();
            const auto mask=std::uint32_t(scene_.read(who_,int(whose.v[0]),whose.width));
            for(int i=0;i<columns;++i)if(mask>>i&1)scene_.write(i,to,place.width,value);
            return;}
        case 1:pop();return;
        case 2:{const auto what_=pop().v[0],how=pop().v[0];scene_.order(who_,int(how),int(what_));return;}
        case 3:{
            std::vector<std::uint8_t> said;
            std::vector<std::int64_t> numbers;
            for(int c=byte();c!=0xFF;c=byte()){
                said.push_back(std::uint8_t(c));
                if(c>=0xEA&&c<=0xF1){said.push_back(std::uint8_t(byte()));said.push_back(std::uint8_t(byte()));}
            }
            scene_.say(who_,said,numbers);
            return;}
        case 4:{
            const auto old=pop().v[0],fresh=pop().v[0];
            for(int from=0;from<columns;++from)if(old>>from&1){
                for(int i=0;i<columns;++i)if(fresh>>i&1)scene_.stands(i,from);
                return;
            }
            return;}
        case 5:{const auto place=pop().v[0],how=pop().v[0];if(how<2)scene_.shared(how==1,int(place));return;}
        case 6:{const auto elements=pop().v[0],whom=pop().v[0];scene_.answers(whom,elements);return;}
        default:wrong();
        }
    }
    MindScene& scene_;
    const std::vector<std::uint8_t>& code_;
    std::vector<Value> stack_;
    std::size_t at_=0;
    int who_,figure_;
};

class Ff7Ai final:public Provider,public MindsDoor {
public:
    explicit Ff7Ai(const Tables& t){
        take(Whose::monster,reads(t,me,"monster_scripts","monster"),reads(t,me,"monster_scripts","event"),reads(t,me,"monster_scripts","code"),t.table("monster_scripts").rows);
        take(Whose::battle,reads(t,me,"battle_scripts","battle"),reads(t,me,"battle_scripts","event"),reads(t,me,"battle_scripts","code"),t.table("battle_scripts").rows);
        take(Whose::character,reads(t,me,"character_scripts","character"),reads(t,me,"character_scripts","event"),reads(t,me,"character_scripts","code"),t.table("character_scripts").rows);
    }
    const MindsDoor* minds() const override {return this;}
    bool has(Whose whose,int row,int event) const override {return scripts_.count({int(whose),row,event})!=0;}
    void run(MindScene& scene,int who,Whose whose,int row,int event) const override {
        const auto at=scripts_.find({int(whose),row,event});
        if(at!=scripts_.end())Machine(scene,who,at->second,whose==Whose::character?row:-1).run();
    }
private:
    using Key=std::array<int,3>;
    void take(Whose whose,const Column& row,const Column& event,const Column& code,std::size_t rows){
        for(std::size_t i=0;i<rows;++i){
            auto& to=scripts_[Key{int(whose),int(row.number(i)),int(event.number(i))}];
            for(std::size_t k=0;k<code.listSize(i);++k)to.push_back(std::uint8_t(code.listValue(i,k)));
        }
    }
    std::map<Key,std::vector<std::uint8_t>> scripts_;
};
}
std::unique_ptr<Provider> makeFf7Ai(const Tables& tables){return std::make_unique<Ff7Ai>(tables);}
}
