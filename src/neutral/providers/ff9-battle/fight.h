#pragma once
// A battle of Final Fantasy IX while it is fought.
//
// Eight places: 0 to 3 the party's, 4 to 7 the monsters'. Gauges fill; whose
// gauge is full gives an order, or lets a script give one; orders wait in one
// row, those that answer or that something brings about before the others;
// one after the other they are carried out. A monster's script goes on all
// the time beside it. fight.cpp has the course of it, deed.cpp how an order
// is carried out, blows.cpp what it does, scene.cpp what a script sees and
// does, ask.cpp the menus, spoils.cpp what is left when it is over.
#include "blows.h"
#include <algorithm>
#include <deque>
#include <functional>
#include <optional>

namespace seraph::neutral::ff9 {
// The commands by their number: below 30h somebody gives them, from there on something brings them about.
namespace command {
inline constexpr int attack=1,steal=2,jump=3,defend=4,change=7,back=10,up=11,jumpAlone=12,item=14,thrown=15,summon=16,eidolon=18,white=19,twoWhite=21,black=22,twoBlack=23,blue=24,flair=28,elan=29,swordMagic=31,
    theirs=0x2F,counter=0x31,returned=0x32,potion=0x33,charge=0x34,answer=0x35,last=0x36,flee=0x38,again=0x39,phoenix=0x3A,transforms=0x3B,falls=0x3C,rises=0x3D,petrifies=0x3E;
}
template<class T,class U> void drop(std::vector<T>& from,const U& what){from.erase(std::remove(from.begin(),from.end(),what),from.end());}
struct Doors9 {const TimeDoor* time=nullptr;const MindsDoor* minds=nullptr;const TranceDoor* trance=nullptr;const BagDoor* bag=nullptr;const LevelsDoor* levels=nullptr;const AbilitiesDoor* learning=nullptr;};

class Fight final:public Battle,public Blows,public MindHost {
public:
    // `group`: which of the groups that can wait there comes, -1 by chance. `fed`: chances the bench hands in; then none are thrown here, and its parts are asked for one by one.
    Fight(const Book&,const Doors9&,const Game&,const std::vector<Worth>&,std::size_t battle,std::uint32_t chance,int speed,int group=-1,const std::vector<int>* fed=nullptr);

    std::size_t places() const override {return std::size_t(placesAll);}
    int ground() const override {return meeting_.ground;}
    Standing at(std::size_t) const override;
    void tick(bool away) override;
    bool act() override;
    std::vector<Happening> take() override {auto out=std::move(news_);news_.clear();return out;}
    const std::vector<int>& ready() const override {return ready_;}
    const Abilities& abilities(std::size_t place) const override;
    std::vector<Command> besides(std::size_t place) const override;
    bool can(std::size_t place,const Command&) const override;
    std::string called(std::size_t place,const Order&) const override;
    std::string help(std::size_t place,const Command&) const override;
    std::vector<Choice> choices(std::size_t place,const Order&) const override;
    bool twice(std::size_t place,const Order&) const override;
    long long sum(std::size_t,const Order&) const override {return 0;}
    std::vector<Wheel> wheels(std::size_t,const Order&) const override {return {};}
    Aims aims(std::size_t place,const Order&) const override;
    bool order(const Order&) override;
    End end() const override {return end_;}
    int next() const override {return -1;}
    Spoils settle(Game&) override;

    // The battle in its parts. Between them the game's clock goes on while something is shown; there FFSentinel's
    // bench stops the game's own program to compare (tools/ff9_battle_bench.py, tests/neutral_ff9_battles.cpp).
    std::unique_ptr<Fight> bench(const Game& game,const std::vector<Worth>& worths,int speed) const {const std::vector<int> none;return std::make_unique<Fight>(book_,doors_,game,worths,std::size_t(battle_),1,speed,-1,&none);}
    void gathers(int group);        // who waits there
    void arrives();                 // they stand there, and who surprises whom
    void stands(const Game&,const std::vector<Worth>&); // and so does the party
    void scripts(int setUp=0x7F){setUp_=setUp;if(mind_)mind_->round(*this);if(playing_)--playing_;}
    void arrived();
    void opens();                   // the opening is over
    void pictures(bool away);       // a picture of the television, 60 a second
    void clamp(int place);
    void wear(int place);           // a round of the program's loop, 15 a second, for one of them
    void ending(int place);         // the same when the battle ends
    enum class Begun {nothing,done,shows}; // no order can begin; one began and nothing comes of it; it is shown now
    Begun begins();
    void covers();                  // somebody steps in front of the target
    void mirrors();                 // Reflect throws it back; again when that has been shown
    void strike(int whom);
    void finishes();
    void fallen(int place);         // somebody lies on the ground
    void concludes();
    void gives(int place,bool secondOfTwo,int command,int number,std::uint32_t at,bool spread); // an order as the menu hands it on
    void feed(const std::vector<int>& more){fed_.insert(fed_.end(),more.begin(),more.end());}
    int missed() const {return missed_;}
    std::size_t left() const {return fed_.size();}
    int state() const {return state_;}
    int step() const {return step_;}
    int group() const {return group_;}
    std::vector<std::array<long long,5>> queue() const; // place, slot, command, number, at
    std::optional<std::pair<int,int>> begun() const {return now_;}
    std::uint32_t targets() const {return now_?slot(*now_).at:0;}
    bool busy() const {return now_.has_value();}
    bool showing=false;               // a deed is still being shown (800CA774); a bench says it itself
    std::array<long long,2> won() const {return {wonExperience_,wonGil_};}
    const std::vector<int>& found() const {return wonThings_;}
    void knows(bool alert,bool initiative){alert_=alert;initiative_=initiative;} // of the party, for the bench
    int byte() override;

private:
    enum Slot {own,answers,lies,second,changes,wakes,slots}; // the orders somebody can have waiting at once
    struct Wait {
        int command=0,number=0;
        std::uint32_t at=0;
        bool spread=false,first=false,covered=false; // first: before those that are given
        Deed deed;
    };
    using Key=std::pair<int,int>;                    // place, slot; place 8: the party's flight
    // fight.cpp
    void round();
    void monsters();
    void gauges(std::uint32_t of);
    void bars();
    void joins();
    void meanwhile(bool shown,int rounds);
    void byItself(int place);
    void refresh();                                  // who can still be asked
    Wait& slot(const Key& k){return k.first<placesAll?waits_[std::size_t(k.first)][std::size_t(k.second)]:flight_;}
    const Wait& slot(const Key& k) const {return k.first<placesAll?waits_[std::size_t(k.first)][std::size_t(k.second)]:flight_;}
    void put(int place,int which,int command,int number,std::uint32_t at,bool spread=false);
    void enqueue(const Key&);
    void answersWith(int place,int command,int number,std::uint32_t at); // 800B3D54
    bool pending(int place,int which) const;         // it waits, or is being carried out
    bool wants(int place,int command) const;
    bool dropOrders(int place);                      // 800B4040; true: one of them had been given
    void unqueue(int place,int command);             // 800B41A4
    void dropAll(int below,bool keepsAnswers);       // 800B2DD4, 800B2F24
    void forget(const Key&);
    void sideOut(int place);                         // 800C0EC8: is anybody of the side left
    void stopsMenus();
    std::uint32_t side(bool ours,bool aimableOnly,std::uint32_t with=0) const; // 800BEC64, 800C1CA0
    std::uint32_t oneOf(bool ours);                  // 800C1F7C
    int coverer(int whom) const;                     // 800B081C
    void tryToFlee();                                // 800B918C
    bool canFlee() const;                            // 800BAEA8
    // deed.cpp
    bool prepares(Wait&,int place);                  // 800B1B48
    bool finds(Wait&);                               // 800B23B4
    bool pays(const Wait&,int place);                // 800B4390
    void reflected(Wait&,int place);                 // 800B3188
    void throwsBack(Wait&);
    int costOf(int place,const Action&) const;
    void useUp(int item);
    const Action& rowOf(int command,int number) const;
    std::string nameOf(int command,int number) const;
    // Blows
    void told(Told,int whom,int number) override;
    void came(int whom,std::uint32_t status) override;
    void went(int whom,std::uint32_t status) override;
    bool turnsToStone(int whom) const override {return wants(whom,command::petrifies);}
    bool comes(int,std::uint32_t s) override {return s!=status::petrified;}
    bool stays(int whom,std::uint32_t s) const override {return whom>=partySize&&state_==5&&s&(status::petrified|status::venom|status::stopped);}
    void struck(int by,int on,const Deed&,const Sheet&,bool answered) override;
    void after(int by,int on,const Deed&) override;
    // MindHost
    std::int64_t value(int place,int what) const override;
    void value(int place,int what,std::int64_t) override;
    std::int64_t battle(int what) const override;
    void battle(int what,std::int64_t) override;
    std::uint32_t side(int which) const override {return which==0?side(true,false):which==1?side(false,false):side(true,false)|side(false,false);}
    int dice() override {return byte();}
    void orders(int place,int moment,int attack,std::uint32_t at) override;
    void shows(int place,int attack) override;
    void says(int line,const std::array<std::int64_t,8>& numbers) override;
    std::vector<std::uint8_t>& shared() override {return shared_;}
    // ask.cpp
    std::array<int,2> commandsOf(int place) const;
    const Action* actionOf(int command,int what) const;
    // spoils.cpp
    void leavings(const Beast&);
    // What is shown
    void tell(Happening h){news_.push_back(std::move(h));}
    void words(std::string text){Happening h;h.kind=Happening::Kind::words;h.text=std::move(text);tell(std::move(h));}
    void message(int number);
    struct Before {std::array<std::uint32_t,placesAll> now{};std::array<bool,placesAll> stood{};};
    Before before() const;
    void shown(int by,const Before&);                // what a strike has changed

    Doors9 doors_;
    Meeting meeting_;
    int battle_=0,group_=0;
    std::array<int,partySize> seat_{};               // of the game's party, by place here
    std::array<const Beast*,placesAll> beast_{};
    std::array<Place,placesAll> spots_{};
    std::array<Worth,partySize> worths_{};
    std::array<std::array<Wait,slots>,placesAll> waits_{};
    Wait flight_;
    std::vector<Key> queue_;
    std::optional<Key> now_;                         // what is carried out
    std::vector<int> ready_;
    std::unique_ptr<Mind> mind_;
    int state_=2,step_=0;                            // 2 the opening, 4 it is fought, 5 it ends, 1 the script has it
    int playing_=0;                                  // rounds that a movement without a deed still lasts
    int clock_=0,since_=0,held_=0,result_=0,setUp_=0;
    bool alert_=false,initiative_=false;             // somebody of the party is never surprised, or often strikes first
    bool runs_=false,fleeing_=false,inAir_=false,paidFlight_=false,saidStuck_=false;
    int eidolon_=0,eidolonIn_=0;bool eidolonWaits_=false,eidolonComes_=false; // one that comes back by itself while its summoner is in Trance
    std::vector<int> kept_=std::vector<int>(256,0);  // of the bag: promised to an order that waits
    std::vector<int> spent_=std::vector<int>(256,0);
    std::vector<std::uint8_t> shared_;
    std::vector<std::pair<int,int>> taught_;         // who, which action a monster has taught them
    long long wonGil_=0,wonExperience_=0;
    std::vector<int> wonThings_;
    std::vector<std::pair<const Beast*,std::size_t>> left_; // what a kind of monster has already left of the things it leaves now and then
    int card_=-1;
    std::vector<int> beaten_;                        // gil of those who stood there
    std::uint32_t seed_=1;
    bool benched_=false,striking_=false;int missed_=0;
    std::array<int,4> back_{nobody,nobody,nobody,nobody}; // whom Reflect throws it at
    std::deque<int> fed_;
    std::vector<Happening> news_;
    End end_=End::no;
    bool settled_=false;
    mutable std::array<Abilities,partySize> shownAbilities_{};
};
}
