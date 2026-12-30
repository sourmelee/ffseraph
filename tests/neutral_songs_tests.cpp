// The songs of a module (src/neutral/songs.*, music.*) against FFSentinel's
// tools/module_songs.py: the same route must play the same song, begun as
// often, and the same sample must be heard so long after a song began.
//
//   seraph_neutral_songs_tests FIXTURE ROUTE SONGS      the made-up module, and what the rule leaves to this side
//   seraph_neutral_songs_tests --route MODULE ROUTE SONGS   a module of the owner (private run)
//   seraph_neutral_songs_tests --files MODULE           every song of it is read, begins and comes round (private run)
#include "neutral/module.h"
#include "neutral/music.h"
#include "neutral/travel.h"
#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>
using namespace seraph::neutral;
namespace fs=std::filesystem;
namespace {
int checks=0;
void check(bool ok,const std::string& what){++checks;if(!ok)throw std::runtime_error(what);}
template<class F> std::string refusal(F f){try{f();}catch(const std::exception& e){return e.what();}return {};}

struct Line {int step=0,map=0,song=0,begun=0;};
std::vector<Line> lines(const fs::path& file){
    std::ifstream in(file);
    if(!in)throw std::runtime_error("There is no file "+file.u8string());
    std::vector<Line> out;
    for(Line l;in>>l.step>>l.map>>l.song>>l.begun;)out.push_back(l);
    return out;
}
// Walks the route of the ways and asks after every step what plays.
std::size_t route(const Module& module,const fs::path& steps,const fs::path& expected){
    const auto want=lines(expected);
    if(want.empty())throw std::runtime_error("The list of songs is empty.");
    const Songs songs(module.tables);
    Playing playing(songs);
    Traveller t(module);
    std::size_t at=0;
    int before=t.map();
    const auto compare=[&](int step){
        const Line now{step,t.map(),playing.number(),playing.begun()};
        if(at>=want.size()||want[at].step!=now.step||want[at].map!=now.map||want[at].song!=now.song||want[at].begun!=now.begun)
            throw std::runtime_error("After step "+std::to_string(step)+" on map "+std::to_string(now.map)+": song "+std::to_string(now.song)+", begun "+std::to_string(now.begun)+
                (at<want.size()?"; the reference: step "+std::to_string(want[at].step)+", map "+std::to_string(want[at].map)+", song "+std::to_string(want[at].song)+", begun "+std::to_string(want[at].begun):"; the reference has no more"));
        ++at;
    };
    playing.begin(before);compare(0);
    std::ifstream in(steps);
    int step=0;
    for(std::string line;std::getline(in,line);){
        const int what=std::atoi(line.c_str());
        if(what==4){t.ask();}
        else{t.tick(std::nullopt);t.tick(unsigned(what));while(t.walker().walking())t.tick(std::nullopt);}
        while(t.changing())t.tick(std::nullopt);
        ++step;
        if(t.map()==before)continue;
        before=t.map();playing.arrive(before);compare(step);
    }
    if(at!=want.size())throw std::runtime_error("The reference has "+std::to_string(want.size()-at)+" changes more.");
    return at;
}
// What is heard at the rate of the file, one side.
std::vector<int> heard(Music& music,std::size_t frames){
    std::vector<std::int16_t> pairs(frames*2);
    music.mix(pairs.data(),frames);
    std::vector<int> out(frames);
    for(std::size_t i=0;i<frames;++i)out[i]=pairs[2*i];
    return out;
}
bool silent(const std::vector<int>& v){for(const int x:v)if(x)return false;return true;}
double loudest(const std::vector<int>& v){int m=0;for(const int x:v)m=std::max(m,std::abs(x));return m;}
void write(const fs::path& path,const std::string& bytes){std::ofstream(path,std::ios::binary)<<bytes;}
}
int main(int argc,char** argv){
    try{
        if(argc==5&&std::string(argv[1])=="--route"){
            const auto module=loadModule(fs::u8path(argv[2]));
            std::cout<<module.module<<": "<<route(module,fs::u8path(argv[3]),fs::u8path(argv[4]))<<" maps come to, each with the song of the reference\n";
            return 0;
        }
        if(argc==3&&std::string(argv[1])=="--files"){
            const auto folder=fs::u8path(argv[2]);
            const auto module=loadModule(folder);
            const Songs songs(module.tables);
            Music music(folder,module.tables,8000);
            int good=0,bad=0;
            for(const auto& song:songs.all()){
                if(!song.heard())continue;
                for(const bool older:{false,true}){
                    if(older&&song.older.file.empty())continue;
                    music.older(older);music.over(song.number);music.settle();
                    const bool begins=music.said().empty()&&!music.finished();
                    const auto sound=heard(music,8000*20);
                    if(!begins||silent(sound)){++bad;std::cout<<"song "<<song.number<<" "<<(older?song.older:song.now).file<<": "<<(music.said().empty()?"twenty seconds of silence":music.said())<<"\n";}
                    else ++good;
                    music.back();
                }
            }
            std::cout<<module.module<<": "<<good<<" recordings begin and are heard, "<<bad<<" are not\n";
            return bad?1:0;
        }
        if(argc!=4)throw std::runtime_error("usage: seraph_neutral_songs_tests FIXTURE ROUTE SONGS   or   --route MODULE ROUTE SONGS   or   --files MODULE");
        const fs::path fixture=fs::u8path(argv[1]);
        const auto module=loadModule(fixture);
        check(route(module,fs::u8path(argv[2]),fs::u8path(argv[3]))>60,"the songs along the route of the reference");

        // The tables.
        const Songs songs(module.tables);
        check(songs.any()&&songs.twoRecordings()&&songs.all().size()==6,"the songs of the module");
        {   // Recordings no map has a number for (the PSP's of IV): in the list, each apart, and named by no map.
            const int first=songs.all()[4].number,second=songs.all()[5].number;
            check(first<Songs::nothing&&second<Songs::nothing&&first!=second&&songs.find(first)==&songs.all()[4]&&!songs.find(Songs::nothing),"songs without a number");
            Music music(fixture,module.tables,8000);
            music.begin(0);music.settle();music.over(second);music.settle();
            check(music.playing()==second&&music.said().empty()&&heard(music,1000)[900]==900,"a song without a number is played from the list");
        }
        check(songs.of(0)==10&&songs.of(1)==11&&songs.of(2)==Songs::nothing&&songs.of(4)==99&&songs.of(5)==Songs::nothing&&songs.of(-1)==Songs::nothing,"what the maps say");
        check(songs.find(11)&&songs.find(11)->name=="A town"&&!songs.find(99)&&songs.find(13)&&!songs.find(13)->heard()&&!songs.find(12)->repeats,"songs by their numbers; notes without sound are not heard");
        check(songs.ofBattle(0,0)==11&&songs.ofBattle(1,-1)==Songs::nothing&&songs.ofBattle(2,3)==12&&songs.ofBattle(5,0)==Songs::nothing&&songs.ofVictory(0)==12&&songs.ofVictory(2)==Songs::nothing&&songs.ofVictory(-1)==Songs::nothing&&songs.ofDefeat(0)==Songs::nothing&&songs.ofDefeat(1)==11,"the songs of battles and of a victory");
        check(!Songs(Tables{}).any()&&Songs(Tables{}).of(0)==Songs::nothing,"a module without songs has none");
        {
            Playing p(songs);
            p.begin(2);check(p.number()==Songs::silence&&p.begun()==0,"a map that says nothing begins in silence");
            check(p.arrive(1)&&p.number()==11&&!p.arrive(2)&&p.number()==11&&!p.arrive(1)&&p.begun()==1,"a song goes on through a map that says nothing");
            check(p.arrive(4)&&p.number()==Songs::silence&&!p.arrive(4)&&p.begun()==1,"a number that is no song is silence");
            check(p.arrive(3)&&p.number()==12&&!p.arrive(3)&&p.begun()==2,"a song that is played once is not begun again by its own map");
            p.begin(3);check(p.number()==12&&p.begun()==3,"a game that goes on begins the song of its map");
        }

        // What is heard: the samples of the made-up songs count, so that each says where it stands.
        constexpr unsigned rate=8000;
        const auto listen=[&](int map,std::size_t frames,auto&& change){
            Music music(fixture,module.tables,rate);
            change(music);
            music.begin(map);music.settle();
            return heard(music,frames);
        };
        const auto plain=[](Music&){};
        const auto open=listen(0,14000,plain);
        bool right=true;
        for(std::size_t i=0;i<open.size();++i)right=right&&open[i]==int(i<=4999?i:1000+(i-4999-1)%4000);
        check(right,"the song of the open land comes round from its last sample to its first, twice");
        const auto once=listen(3,4000,plain);
        check(once[2999]==2999&&once[3000]==0&&once[3999]==0,"the song of the cellar is played once");
        const auto older=listen(0,7000,[](Music& m){m.older(true);});
        check(older[2999]==2999&&older[3000]==0&&older[3001]==1&&older[6001]==1,"the older recording has a round of its own");
        check(silent(listen(4,500,plain)),"silence is silent");
        const auto soft=listen(0,4000,[](Music& m){m.loudness(0.5F);});
        check(soft[3000]==1500,"half as loud");
        check(loudest(listen(1,4000,plain))>4000,"an Ogg is heard");

        // Another song: the one before falls silent within a quarter of a second, the new one begins with its first sample.
        {
            Music music(fixture,module.tables,rate);
            music.begin(0);music.settle();
            heard(music,2000);
            music.arrive(2);music.settle();
            check(heard(music,1)[0]==2000&&music.playing()==10&&music.begun()==1,"a map that says nothing changes nothing, to the sample");
            music.arrive(3);music.settle();
            check(music.playing()==12&&music.begun()==2,"another song");
            const auto both=heard(music,1)[0];
            check(both==2001,"the new song's first sample lies over the old one's next");
            music.tick(Music::fadeTime/2);
            const auto half=heard(music,1)[0];
            check(half==1+1001,"half way the old one is half as loud");
            music.tick(Music::fadeTime);
            check(heard(music,1)[0]==2,"then only the new one is heard");
            // A chest's few notes, or a battle: the map's song stands still, to the sample.
            music.over(10);music.settle();
            check(music.isOver()&&music.playing()==10&&music.ofTheMap()==12&&!music.finished(),"a song over the map's");
            check(heard(music,100)[99]==99,"it begins with its first sample");
            music.back();
            check(!music.isOver()&&music.playing()==12&&heard(music,1)[0]==3,"and the map's goes on where it stood");
            music.over(12);music.settle();heard(music,3000);heard(music,1);
            check(music.finished(),"a song that is played once says when it is over");
            music.arrive(0);
            check(music.playing()==12&&music.ofTheMap()==10,"who comes to another map meanwhile does not hear its song yet");
            music.back();music.settle();music.tick(Music::fadeTime);
            check(music.playing()==10&&heard(music,1)[0]==0,"but afterwards");
            heard(music,50);
            music.over(99);music.settle();
            check(music.playing()==Songs::silence&&music.finished()&&silent(heard(music,100)),"silence can lie over a song too");
            music.back(true);music.settle();music.tick(Music::fadeTime);
            check(heard(music,1)[0]==0,"or the map's song begins again");
            music.begin(0);music.settle();music.tick(Music::fadeTime);
            check(music.begun()==4&&heard(music,1)[0]==0,"a game that is loaded begins its song");
        }
        {   // Many changes at once: the last one counts, whatever was read first.
            Music music(fixture,module.tables,rate);
            for(int i=0;i<40;++i)music.arrive(i%4==2?4:i%4);
            music.settle();music.tick(Music::fadeTime);
            check(music.playing()==12&&heard(music,3)[2]==2&&music.said().empty(),"the last song that was asked for plays");
        }

        // Damage: a sentence and silence, never a stop.
        const auto copy=fs::temp_directory_path()/("seraph-songs-"+std::to_string(std::rand()));
        fs::remove_all(copy);fs::copy(fixture,copy,fs::copy_options::recursive);
        const auto said=[&](int map){Music music(copy,module.tables,rate);music.begin(map);music.settle();const auto s=heard(music,2000);return std::make_pair(music.said(),silent(s));};
        for(const std::string& bytes:{std::string(),std::string("RIFF"),std::string("RIFF\x24\0\0\0WAVEfmt \x10\0\0\0\3\0\1\0",24),std::string(5000,'x')}){
            write(copy/"music"/"open-land.wav",bytes);
            const auto [why,quiet]=said(0);
            check(!why.empty()&&quiet,"a damaged song is not heard, and it is said why");
        }
        fs::remove(copy/"music"/"open-land.wav");
        check(!said(0).first.empty()&&said(0).second,"a song that is not there");
        {
            std::ifstream in(fixture/"music"/"a-town.ogg",std::ios::binary);
            const std::string whole((std::istreambuf_iterator<char>(in)),{});
            for(std::size_t cut=0;cut<whole.size();cut+=397){write(copy/"music"/"a-town.ogg",whole.substr(0,cut));said(1);}
            for(std::size_t at=0;at<whole.size();at+=211){auto b=whole;b[at]=char(b[at]^0x55);write(copy/"music"/"a-town.ogg",b);said(1);}
            check(true,"no damage of an Ogg stops the game");
        }
        fs::remove_all(copy);
        check(!refusal([]{readWav("nowhere.wav");}).empty(),"a WAV that is not there");
        std::cout<<"Songs of modules: "<<checks<<" checks passed.\n";
        return 0;
    }catch(const std::exception& error){std::cerr<<"FAILED: "<<error.what()<<"\n";return 1;}
}
