#include "songs.h"
#include <algorithm>
#include <limits>
#include <set>
#include <stdexcept>
#include <string_view>

namespace seraph::neutral {
namespace {
[[noreturn]] void wrong(const std::string& what){throw std::runtime_error("The module's table songs "+what+" Build the module again.");}
const Column* numbers(const Table& t,std::string_view name){
    const auto* c=t.find(name);
    if(c&&(c->kind==ColumnKind::text||c->kind==ColumnKind::list||c->kind==ColumnKind::ref))wrong("has a column "+std::string(name)+" that holds no numbers.");
    return c;
}
const Column* text(const Table& t,std::string_view name){
    const auto* c=t.find(name);
    return c&&c->kind==ColumnKind::text?c:nullptr;
}
bool playable(const std::string& file){
    const auto ends=[&](std::string_view end){return file.size()>end.size()&&std::string_view(file).substr(file.size()-end.size())==end;};
    if(!ends(".ogg")&&!ends(".wav"))return false; // a MIDI file has notes and no sound
    return std::all_of(file.begin(),file.end(),[](unsigned char c){return (c>='a'&&c<='z')||(c>='0'&&c<='9')||c=='-'||c=='_'||c=='.';})&&file.front()!='.';
}
Recording recording(const Column* file,const Column* first,const Column* last,std::size_t row){
    Recording out;
    if(!file||!playable(file->text(row)))return out;
    out.file=file->text(row);
    if(first&&last){out.first=first->number(row);out.last=last->number(row);}
    return out;
}
}
Songs::Songs(const Tables& tables){
    const auto said=[&](std::string_view of,std::string_view column,std::vector<int>& out){
        const auto* table=tables.find(of);
        const auto* song=table?table->find(column):nullptr;
        if(song&&song->kind!=ColumnKind::text&&song->kind!=ColumnKind::list)
            for(const auto v:song->numbers)out.push_back(v<0||v>std::numeric_limits<int>::max()?nothing:int(v));
    };
    said("maps","song",maps_);said("maps","battle_song",fought_);said("maps","won_song",won_);said("maps","lost_song",lost_);said("battles","song",battles_);
    const auto* t=tables.find("songs");
    if(!t||!text(*t,"file"))return;
    const Column *file=text(*t,"file"),*old=text(*t,"file_old"),*name=text(*t,"name"),*number=numbers(*t,"number"),*first=numbers(*t,"loop_first"),
        *last=numbers(*t,"loop_last"),*oldFirst=numbers(*t,"old_first"),*oldLast=numbers(*t,"old_last"),*repeats=numbers(*t,"repeats");
    for(std::size_t i=0;i<t->rows;++i){
        Song s;
        const auto called=number?number->number(i):std::int64_t(i);
        if(called<-1||called>1000000)wrong("gives row "+std::to_string(i)+" the number "+std::to_string(called)+".");
        s.number=called<0?nothing-1-int(i):int(called); // no map can name it, the list of songs can
        if(name)s.name=name->text(i);
        s.now=recording(file,first,last,i);
        s.older=recording(old,oldFirst,oldLast,i);
        s.repeats=!repeats||repeats->number(i)!=0;
        if(!numbers_.emplace(s.number,songs_.size()).second)wrong("has the number "+std::to_string(s.number)+" twice.");
        songs_.push_back(std::move(s));
    }
}
const Song* Songs::find(int number) const {
    const auto at=numbers_.find(number);
    return at==numbers_.end()?nullptr:&songs_[at->second];
}
int Songs::at(const std::vector<int>& rows,int row,int told) const {
    if(row>=0&&row==told_&&told!=asBefore)return told;
    return row<0||std::size_t(row)>=rows.size()?nothing:rows[std::size_t(row)];
}
int Songs::of(int mapRow) const {return at(maps_,mapRow,said_.song);}
int Songs::ofBattle(int mapRow,int battleRow) const {
    const int own=battleRow<0||std::size_t(battleRow)>=battles_.size()?nothing:battles_[std::size_t(battleRow)];
    return own!=nothing?own:at(fought_,mapRow,said_.battle);
}
int Songs::ofVictory(int mapRow) const {return at(won_,mapRow,said_.won);}
int Songs::ofDefeat(int mapRow) const {return at(lost_,mapRow,said_.lost);}
bool Songs::any() const {return std::any_of(songs_.begin(),songs_.end(),[](const Song& s){return s.heard();});}
bool Songs::twoRecordings() const {return std::any_of(songs_.begin(),songs_.end(),[](const Song& s){return s.heard()&&!s.older.file.empty();});}

bool Playing::arrive(int mapRow){
    const int says=songs_->of(mapRow);
    if(says==Songs::nothing)return false;
    const auto* song=songs_->find(says);
    const int number=song&&song->heard()?says:Songs::silence;
    if(number==number_)return false;
    number_=number;
    if(number!=Songs::silence)++begun_;
    return true;
}

std::optional<Round> roundOf(const Song& song,const Recording& r,std::uint64_t frames){
    if(!song.repeats||!frames)return {};
    if(r.first>=0&&r.last>r.first&&std::uint64_t(r.first)+1<frames)return Round{std::uint64_t(r.first),std::min<std::uint64_t>(std::uint64_t(r.last),frames-1)};
    return Round{0,frames-1};
}
std::uint64_t lastOf(const Recording& r,std::uint64_t frames){return r.last>0?std::min<std::uint64_t>(std::uint64_t(r.last),frames-1):frames-1;}
}
