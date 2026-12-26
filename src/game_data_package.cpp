#include "game_data_package.h"
#include "game_card.h"
#include "artwork_overlay.h"
#include "file_replace.h"
#include "story_save.h"
#include "sd_asset_directory.h"
#include <algorithm>
#include <fstream>
#include <iostream>
#include <map>
#include <sstream>
#include <stdexcept>

namespace seraph {
namespace fs=std::filesystem;
namespace {
constexpr char header[]="FFSeraph game data package 1";
std::string hex(std::uint64_t v){char b[17];std::snprintf(b,sizeof b,"%016llx",static_cast<unsigned long long>(v));return b;}
std::uint64_t parseHex(const std::string& s){
    if(s.size()!=16||s.find_first_not_of("0123456789abcdef")!=std::string::npos)throw std::runtime_error("Package manifest has a bad identity");
    return std::stoull(s,nullptr,16);
}
std::vector<GameDataPackageFile> listFiles(const fs::path& root){
    if(!fs::is_directory(root))throw std::runtime_error("Game data folder not found: "+root.string());
    std::vector<GameDataPackageFile> files;
    for(const auto& entry:fs::directory_iterator(root)){
        if(entry.is_directory())throw std::runtime_error("Game data must be one flat folder; found "+entry.path().filename().string());
        if(!entry.is_regular_file())continue;
        const auto name=entry.path().filename().u8string();
        const std::string text(name.begin(),name.end());
        if(text.find_first_of("\r\n")!=std::string::npos)throw std::runtime_error("Unsupported file name in game data");
        files.push_back({text,entry.file_size()});
    }
    std::sort(files.begin(),files.end(),[](const auto& a,const auto& b){return a.name<b.name;});
    if(files.empty())throw std::runtime_error("Game data folder is empty");
    return files;
}
fs::path named(const fs::path& dir,const std::string& name){return dir/fs::u8path(name);}
}
GameDataPackage describeGameData(const fs::path& root,const std::string& runtime){
    GameDataPackage p;p.runtime=runtime;p.files=listFiles(root);
    const auto identity=storyGameDataIdentity(root);
    p.replay=identity.replayFingerprint();p.content=identity.content.value_or(0);
    p.musicLoops=fs::is_regular_file(root.parent_path()/gameDataMusicLoopsName);
    p.gameCard=gameCardBeside(root).has_value();
    return p;
}
std::string serializeGameDataPackage(const GameDataPackage& p){
    std::ostringstream out;
    out<<header<<'\n'<<"replay="<<hex(p.replay)<<'\n'<<"content="<<hex(p.content)<<'\n'
       <<"runtime="<<p.runtime<<'\n'<<"music-loops="<<(p.musicLoops?1:0)<<'\n';
    if(p.gameCard)out<<"game-card=1\n";
    for(const auto& f:p.files)out<<"file="<<f.size<<' '<<f.name<<'\n';
    for(const auto& f:p.mobile)out<<"mobile-file="<<f.size<<' '<<f.name<<'\n';
    return out.str();
}
GameDataPackage parseGameDataPackage(const std::string& text){
    std::istringstream in(text);std::string line;
    if(!std::getline(in,line)||(line!=header&&line!=std::string(header)+"\r"))throw std::runtime_error("Not an FFSeraph game data package");
    GameDataPackage p;bool replay=false,content=false;
    while(std::getline(in,line)){
        if(!line.empty()&&line.back()=='\r')line.pop_back();
        if(line.empty())continue;
        const auto eq=line.find('=');if(eq==std::string::npos)throw std::runtime_error("Package manifest line has no value");
        const auto key=line.substr(0,eq),value=line.substr(eq+1);
        if(key=="replay"){p.replay=parseHex(value);replay=true;}
        else if(key=="content"){p.content=parseHex(value);content=true;}
        else if(key=="runtime")p.runtime=value;
        else if(key=="music-loops")p.musicLoops=value=="1";
        else if(key=="game-card")p.gameCard=value=="1";
        else if(key=="file"||key=="mobile-file"){
            const auto space=value.find(' ');
            if(space==std::string::npos||space==0||value.find_first_not_of("0123456789")<space)throw std::runtime_error("Package manifest has a bad file line");
            (key=="file"?p.files:p.mobile).push_back({value.substr(space+1),std::stoull(value.substr(0,space))});
        }
        // Unknown keys are left for newer builds.
    }
    if(!replay||!content||p.files.empty())throw std::runtime_error("Package manifest is incomplete");
    return p;
}
GameDataPackage exportGameData(const fs::path& root,const fs::path& destination,const std::string& runtime,const fs::path& mobile){
    auto p=describeGameData(root,runtime);
    if(!mobile.empty()){
        if(!fs::is_directory(mobile))throw std::runtime_error("Mobile assets folder not found: "+mobile.string());
        for(const auto& entry:fs::directory_iterator(mobile)){
            const auto name=entry.path().filename().string();
            if(entry.is_regular_file()&&eligibleMobileTexture(name))p.mobile.push_back({name,entry.file_size()});
        }
        std::sort(p.mobile.begin(),p.mobile.end(),[](const auto& a,const auto& b){return a.name<b.name;});
        if(p.mobile.empty())throw std::runtime_error("The Mobile assets folder has no Mobile textures");
    }
    if(fs::exists(destination/gameDataManifestName))throw std::runtime_error("The destination already holds a package; choose an empty folder");
    const auto game=destination/"game";
    fs::create_directories(game);
    for(const auto& f:p.files)fs::copy_file(named(root,f.name),named(game,f.name),fs::copy_options::overwrite_existing);
    if(p.musicLoops)fs::copy_file(root.parent_path()/gameDataMusicLoopsName,destination/gameDataMusicLoopsName,fs::copy_options::overwrite_existing);
    if(p.gameCard){
        const auto card=gameCardBeside(root);
        fs::copy_file(root.parent_path()/gameCardName,destination/gameCardName,fs::copy_options::overwrite_existing);
        if(!card->titlePicture.empty())fs::copy_file(named(root.parent_path(),card->titlePicture),named(destination,card->titlePicture),fs::copy_options::overwrite_existing);
    }
    if(!p.mobile.empty()){
        fs::create_directories(destination/"mobile");
        for(const auto& f:p.mobile){
            fs::copy_file(named(mobile,f.name),named(destination/"mobile",f.name),fs::copy_options::overwrite_existing);
            if(fs::file_size(named(destination/"mobile",f.name))!=f.size)throw std::runtime_error("A Mobile texture did not copy completely: "+f.name);
        }
    }
    // The copy must describe the same data before the manifest exists.
    const auto copied=describeGameData(game,runtime);
    if(copied.replay!=p.replay||copied.content!=p.content||copied.files.size()!=p.files.size())
        throw std::runtime_error("The copied game data does not match the source");
    replaceFileContents(destination/gameDataManifestName,serializeGameDataPackage(p),ReplaceOptions{},"Package manifest");
    return p;
}
namespace {
constexpr char recordHeader[]="FFSeraph game data check 1";
// One line naming the manifest: its text and its modification time.
std::string recordKey(const fs::path& manifest,const std::string& text){
    std::uint64_t hash=14695981039346656037ULL;
    for(const unsigned char c:text)hash=(hash^c)*1099511628211ULL;
    std::error_code error;
    const auto modified=fs::last_write_time(manifest,error);
    const long long ticks=error?0:static_cast<long long>(modified.time_since_epoch().count());
    return "manifest="+hex(hash)+" modified="+std::to_string(ticks);
}
}
GameDataCheck verifyGameDataPackage(const fs::path& package,const GameDataCheckOptions& options){
    GameDataCheck check;
    try{
        std::ifstream in(package/gameDataManifestName,std::ios::binary);
        if(!in){check.problems.push_back("No ffseraph-data.txt here. Copy the whole exported folder from the launcher.");return check;}
        std::string text((std::istreambuf_iterator<char>(in)),std::istreambuf_iterator<char>());
        in.close();
        check.manifest=parseGameDataPackage(text);
        const auto key=recordKey(package/gameDataManifestName,text);
        const auto game=package/"game";
        const auto count=check.manifest.files.size()+check.manifest.mobile.size();
        std::size_t done=0;
        auto advance=[&]{
            ++done;
            if(options.progress)options.progress(done,4*count);
        };
        if(options.progress)options.progress(0,4*count);
#if defined(__3DS__) || defined(__vita__)
        std::map<std::string,std::uintmax_t> sizes;
        if(const auto directory=sdAssetDirectory(game))
            for(const auto& entry:*directory)
                if(!entry.directory)sizes.emplace(entry.path.filename().string(),entry.size);
#endif
        for(const auto& f:check.manifest.files){
            std::error_code error;
#if defined(__3DS__) || defined(__vita__)
            const auto listed=sizes.find(f.name);
            const auto size=listed!=sizes.end()?listed->second:fs::file_size(named(game,f.name),error);
#else
            const auto size=fs::file_size(named(game,f.name),error);
#endif
            advance();
            if(error)check.problems.push_back("Missing file: game/"+f.name);
            else if(size!=f.size)check.problems.push_back("Incomplete file: game/"+f.name+" ("+std::to_string(size)+" of "+std::to_string(f.size)+" bytes)");
            if(check.problems.size()>=20){check.problems.push_back("More files are missing or incomplete; copy the folder again.");return check;}
        }
        if(!check.manifest.mobile.empty()){
            std::map<std::string,std::uintmax_t> present;
#if defined(__3DS__) || defined(__vita__)
            if(const auto directory=sdAssetDirectory(package/"mobile")){
                for(const auto& entry:*directory)if(!entry.directory)present.emplace(entry.path.filename().string(),entry.size);
            }else
#endif
            {
            std::error_code error;
            for(fs::directory_iterator i(package/"mobile",error),end;!error&&i!=end;i.increment(error))
                if(i->is_regular_file())present.emplace(i->path().filename().string(),i->file_size());
            }
            for(const auto& f:check.manifest.mobile){
                advance();
                const auto found=present.find(f.name);
                if(found==present.end())check.mobileProblems.push_back("Missing file: mobile/"+f.name);
                else if(found->second!=f.size)check.mobileProblems.push_back("Incomplete file: mobile/"+f.name);
                if(check.mobileProblems.size()>=5)break;
            }
            check.mobileOk=check.mobileProblems.empty();
        }
        if(check.manifest.musicLoops&&!fs::is_regular_file(package/gameDataMusicLoopsName))
            check.problems.push_back("Missing ffseraph-music-loops.txt beside the game folder.");
        if(check.manifest.gameCard&&!fs::is_regular_file(package/gameCardName))
            check.problems.push_back("Missing ffseraph-game.txt beside the game folder.");
        if(!check.problems.empty())return check;
        if(!options.record.empty()){
            std::ifstream remembered(options.record,std::ios::binary);
            std::string header,line;
            if(std::getline(remembered,header)&&header==recordHeader&&std::getline(remembered,line)&&line==key){
                check.remembered=true;
                if(options.progress)options.progress(1,1);
                check.ok=true;
                return check;
            }
        }
        // Content decides compatibility. The legacy replay fingerprint also
        // reads art-adjacent files such as audio, but this check never compares it.
        const auto progress=[&](std::size_t current,std::size_t total){
            if(options.progress)options.progress(total+3*current,4*total);
        };
        if(storyGameDataContent(game,progress)!=check.manifest.content)
            check.problems.push_back("The game data differs from the exported data (content identity).");
        else if(!options.record.empty()){
            // A record that cannot be written only means the next start checks again.
            try{
                if(options.record.has_parent_path())fs::create_directories(options.record.parent_path());
                replaceFileContents(options.record,std::string(recordHeader)+"\n"+key+"\n",ReplaceOptions{},"Game data check record");
            }catch(const std::exception&){}
        }
    }catch(const std::exception& e){check.problems.push_back(e.what());}
    check.ok=check.problems.empty();
    return check;
}
std::string jsonText(const std::string& value){
    std::string out="\"";
    for(const unsigned char c:value){
        if(c=='"'||c=='\\'){out+='\\';out+=char(c);}
        else if(c<0x20){char b[8];std::snprintf(b,sizeof b,"\\u%04x",c);out+=b;}
        else out+=char(c);
    }
    return out+"\"";
}
std::optional<int> runGameDataPackageCommand(const std::vector<fs::path>& args,const std::string& runtime){
    if(args.empty())return std::nullopt;
    const auto command=args[0].u8string();
    try{
        if(command==u8"--export-game-data"&&(args.size()==3||args.size()==4)){
            const auto p=exportGameData(args[1],args[2],runtime,args.size()==4?args[3]:fs::path{});
            std::uint64_t bytes=0,mobileBytes=0;for(const auto& f:p.files)bytes+=f.size;for(const auto& f:p.mobile)mobileBytes+=f.size;
            std::cout<<"{\"files\":"<<p.files.size()<<",\"bytes\":"<<bytes<<",\"replay\":\""<<hex(p.replay)<<"\",\"content\":\""<<hex(p.content)
                <<"\",\"musicLoops\":"<<(p.musicLoops?"true":"false")<<",\"mobileFiles\":"<<p.mobile.size()<<",\"mobileBytes\":"<<mobileBytes<<"}\n";
            return 0;
        }
        if(command==u8"--verify-game-data"&&args.size()==2){
            const auto c=verifyGameDataPackage(args[1]);
            std::cout<<"{\"ok\":"<<(c.ok?"true":"false")<<",\"content\":\""<<hex(c.manifest.content)
                <<"\",\"mobileFiles\":"<<c.manifest.mobile.size()<<",\"mobileOk\":"<<(c.mobileOk?"true":"false")<<",\"problems\":[";
            for(std::size_t i=0;i<c.problems.size();++i)std::cout<<(i?",":"")<<jsonText(c.problems[i]);
            std::cout<<"]}\n";
            return 0;
        }
    }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
    if(command==u8"--export-game-data"||command==u8"--verify-game-data"){std::cerr<<"Usage: --export-game-data GAME_DATA DESTINATION [MOBILE] | --verify-game-data PACKAGE\n";return 2;}
    return std::nullopt;
}
}
