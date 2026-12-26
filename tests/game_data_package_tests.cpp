// Device game-data packages (game_data_package.h). No game data needed: a
// synthetic folder stands in for prepared data.
#include "game_data_package.h"
#include "story_save.h"
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <random>
#include <stdexcept>
#include <string>

using namespace seraph;
namespace fs=std::filesystem;
namespace {
void check(bool condition,const std::string& reason){if(!condition)throw std::runtime_error(reason);}
void write(const fs::path& path,const std::string& text){std::ofstream(path,std::ios::binary)<<text;}
bool mentions(const GameDataCheck& c,const std::string& words){
    for(const auto& p:c.problems)if(p.find(words)!=std::string::npos)return true;
    return false;
}
}

int main(int argc,char** argv) {
    try {
        const auto work=fs::temp_directory_path()/("ffseraph-package-"+std::to_string(std::random_device{}()));
        const auto source=work/"profile"/"android";
        fs::create_directories(source);
        write(source/"boot_data.dat",std::string(512,'\1'));     // A gameplay file: part of the content identity.
        write(source/"msg0.msd","dialogue");
        write(source/"field_constant.dat",std::string(64,'\2'));
        write(source/"chr0.png","not really a picture");          // Artwork: copied, not identity.
        write(work/"profile"/gameDataMusicLoopsName,"loops");

        const auto described=describeGameData(source,"test");
        check(described.files.size()==4&&described.musicLoops&&described.files.front().name=="boot_data.dat","describe lists flat files by name");
        const auto parsed=parseGameDataPackage(serializeGameDataPackage(described));
        check(parsed.replay==described.replay&&parsed.content==described.content&&parsed.files.size()==4&&
              parsed.files[0].size==512&&parsed.musicLoops,"manifest round trip");
        bool refused=false;
        try{parseGameDataPackage("FFSeraph game data package 1\nreplay=12\n");}catch(const std::exception&){refused=true;}
        check(refused,"a bad manifest is refused");

        const auto package=work/"export";
        const auto exported=exportGameData(source,package,"test");
        check(exported.content==described.content&&fs::exists(package/gameDataManifestName)&&
              fs::exists(package/"game"/"chr0.png")&&fs::exists(package/gameDataMusicLoopsName),"export copies data, loops and manifest");
        auto result=verifyGameDataPackage(package);
        check(result.ok,"a fresh export verifies: "+(result.problems.empty()?std::string():result.problems.front()));
        {
            // A passed check is remembered for the same manifest, so later
            // starts compare sizes only. Copying the folder again repeats it.
            GameDataCheckOptions options;
            options.record=work/"records"/"game-data-check.txt";
            std::size_t calls=0,last=0,total=0;
            bool sizes=false;
            options.progress=[&](std::size_t done,std::size_t all){
                if(all&&done&&done*4<=all)sizes=true;
                ++calls;last=done;total=all;
            };
            auto first=verifyGameDataPackage(package,options);
            check(first.ok&&!first.remembered&&fs::exists(options.record)&&calls>2&&last==total,"the first check measures, reports progress and is recorded");
            check(sizes,"report progress while checking sizes");
            sizes=false;
            auto second=verifyGameDataPackage(package,options);
            check(sizes&&last==total,"cached checks still report file sizes and finish");
            check(second.ok&&second.remembered,"a recorded check is not measured again");
            write(package/"game"/"msg0.msd","DIALOGUE");
            second=verifyGameDataPackage(package,options);
            check(second.ok&&second.remembered,"a recorded check trusts same-size files until the manifest changes");
            const auto manifestText=[&]{std::ifstream in(package/gameDataManifestName,std::ios::binary);
                return std::string((std::istreambuf_iterator<char>(in)),std::istreambuf_iterator<char>());}();
            write(package/gameDataManifestName,manifestText);
            fs::last_write_time(package/gameDataManifestName,fs::last_write_time(package/gameDataManifestName)+std::chrono::hours(1));
            second=verifyGameDataPackage(package,options);
            check(!second.ok&&!second.remembered&&mentions(second,"content identity"),"a rewritten manifest repeats the full check");
            write(package/"game"/"msg0.msd","dialogue");
            check(verifyGameDataPackage(package,options).ok,"the restored copy verifies");
            write(package/"game"/"msg0.msd","dial");
            second=verifyGameDataPackage(package,options);
            check(!second.ok&&mentions(second,"Incomplete file: game/msg0.msd"),"sizes are still checked with a record");
            write(package/"game"/"msg0.msd","dialogue");
            fs::remove_all(work/"records");
        }
        unsigned replayReads=0;
        const GameDataIdentity checked(result.manifest.content,[&]{++replayReads;return storyReplayDataFingerprint(package/"game");});
        NativeSaveSummary summary;
        summary.gameData=result.manifest.replay;
        summary.gameDataContent=result.manifest.content;
        check(nativeSaveGameDataCompatible(summary,checked)&&replayReads==0,"a content-matched save needs no legacy scan");
        summary.gameDataContent.reset();
        check(nativeSaveGameDataCompatible(summary,checked)&&replayReads==1,"a legacy save still checks the replay identity");
        ++summary.gameData;
        check(!nativeSaveGameDataCompatible(summary,checked)&&replayReads==1,"the measured replay identity rejects a mismatch");
        refused=false;
        try{exportGameData(source,package,"test");}catch(const std::exception&){refused=true;}
        check(refused,"export refuses a folder that already holds a package");

        write(package/"game"/"Thumbs.db","device junk");
        check(verifyGameDataPackage(package).ok,"stray device files do not fail the check");
        write(package/"game"/"msg0.msd","dial");
        result=verifyGameDataPackage(package);
        check(!result.ok&&mentions(result,"Incomplete file: game/msg0.msd"),"a short copy is reported");
        write(package/"game"/"msg0.msd","DIALOGUE");
        result=verifyGameDataPackage(package);
        check(!result.ok&&mentions(result,"content identity"),"different data of the same size is reported");
        write(package/"game"/"msg0.msd","dialogue");
        fs::remove(package/"game"/"chr0.png");
        result=verifyGameDataPackage(package);
        check(!result.ok&&mentions(result,"Missing file: game/chr0.png"),"a missing file is reported");
        check(!verifyGameDataPackage(work).ok&&mentions(verifyGameDataPackage(work),"No ffseraph-data.txt"),"a folder without a manifest is explained");

        {
            // Mobile assets: copied to mobile/, listed in the manifest and
            // checked by size. Their problems never block play.
            const auto mobile=work/"profile"/"overlay";
            fs::create_directories(mobile);
            write(mobile/"fldchr1_0.png","mobile hero");
            write(mobile/"mon2_0.png","mobile monster");
            write(mobile/"notes.txt","not a texture");
            const auto withMobile=work/"export-mobile";
            const auto p=exportGameData(source,withMobile,"test",mobile);
            check(p.mobile.size()==2&&p.mobile[0].name=="fldchr1_0.png"&&fs::exists(withMobile/"mobile"/"mon2_0.png")&&
                  !fs::exists(withMobile/"mobile"/"notes.txt"),"export copies the Mobile textures only");
            check(parseGameDataPackage(serializeGameDataPackage(p)).mobile.size()==2,"mobile lines round trip");
            auto m=verifyGameDataPackage(withMobile);
            check(m.ok&&m.mobileOk&&m.manifest.mobile.size()==2,"a Mobile export verifies");
            write(withMobile/"mobile"/"mon2_0.png","short");
            m=verifyGameDataPackage(withMobile);
            check(m.ok&&!m.mobileOk&&!m.mobileProblems.empty(),"a short Mobile texture disables Mobile assets only");
            check(verifyGameDataPackage(package).manifest.mobile.empty()&&!verifyGameDataPackage(package).mobileOk,"exports without Mobile assets have none");
            refused=false;
            try{exportGameData(source,work/"export-empty","test",work/"missing");}catch(const std::exception&){refused=true;}
            check(refused,"a missing Mobile folder is refused");
        }

        fs::create_directories(source/"nested");
        refused=false;
        try{describeGameData(source,"test");}catch(const std::exception&){refused=true;}
        check(refused,"nested folders in game data are refused");

        if(argc==2) {
            // Retail data: identities match the ones the game computes in place.
            const auto real=describeGameData(argv[1],"test");
            const auto identity=storyGameDataIdentity(argv[1]);
            check(real.replay==identity.replayFingerprint()&&real.content==*identity.content,"retail identities");
            std::cout<<"retail data: "<<real.files.size()<<" files\n";
        }
        fs::remove_all(work);
        std::cout<<"game data package OK\n";
        return 0;
    }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}
