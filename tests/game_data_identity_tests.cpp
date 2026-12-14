// Content identity of game data and its use by native saves (no game data
// needed; synthetic folders). See docs/NATIVE_SAVE_IDENTITY.md.
#include "native_save.h"
#include "story_save.h"
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

using namespace seraph;
namespace fs=std::filesystem;
namespace {
void check(bool condition,const std::string& reason){if(!condition)throw std::runtime_error(reason);}
void put(const fs::path& p,const std::vector<std::uint8_t>& b){std::ofstream(p,std::ios::binary).write(reinterpret_cast<const char*>(b.data()),std::streamsize(b.size()));}
void put(const fs::path& p,const std::string& s){std::ofstream(p,std::ios::binary)<<s;}
void le32(std::vector<std::uint8_t>& b,std::uint32_t v){for(int i=0;i<4;++i)b.push_back(std::uint8_t(v>>(8*i)));}
void page(std::vector<std::uint8_t>& out,unsigned flags,std::uint64_t granule,const std::vector<std::uint8_t>& payload){
    for(char c:{'O','g','g','S'})out.push_back(std::uint8_t(c));
    out.push_back(0);out.push_back(std::uint8_t(flags));
    le32(out,std::uint32_t(granule));le32(out,std::uint32_t(granule>>32));le32(out,1);le32(out,0);le32(out,0);
    out.push_back(1);out.push_back(std::uint8_t(payload.size()));out.insert(out.end(),payload.begin(),payload.end());
}
// A minimal Ogg Vorbis stream: identification header, then an end page.
// `padding` changes the bytes without changing the duration.
std::vector<std::uint8_t> ogg(std::uint32_t rate,std::uint64_t samples,unsigned padding){
    std::vector<std::uint8_t> id{1,'v','o','r','b','i','s',0,0,0,0,2};le32(id,rate);
    while(id.size()<30)id.push_back(0);
    std::vector<std::uint8_t> out;page(out,2,0,id);
    page(out,4,samples,std::vector<std::uint8_t>(8+padding,std::uint8_t(padding)));
    return out;
}
void baseFolder(const fs::path& dir){
    fs::remove_all(dir);fs::create_directories(dir);
    put(dir/"boot_data.dat","tables v1");put(dir/"mpk0_0.dat","map zero");put(dir/"system_message.msd","names");
    put(dir/"bgm_loop.dat",std::string("\0\1\0",3));
    put(dir/"snd0_1.ogg",ogg(44100,44100*10,0));       // 300 frames
    put(dir/"sndc0_1.ogg",ogg(22050,22050*10,0));      // chiptune: never part of identity
    put(dir/"fldchr1_0.dat","artwork");put(dir/"title.png","artwork");
}
NativeSaveState sample(){
    NativeSaveState s;s.engine="test";s.savedAt=1;s.frames=10;s.map=805;s.x=3;s.y=17;s.leader="Sol";
    for(auto& g:s.groups){g.fill(-1);g[0]=0;g[1]=1;}
    return s;
}
}

int main(int argc,char** argv){
    try{
        check(argc==2,"usage: seraph_game_data_identity_tests <scratch-directory>");
        const fs::path root=fs::path(argv[1])/"game-data-identity";
        const auto dir=root/"data";baseFolder(dir);
        const auto base=storyGameDataContent(dir);

        // Unchanged by packaging-like differences.
        put(dir/"readme.txt","stray");put(dir/"extra.bin","stray");
        check(storyGameDataContent(dir)==base,"stray files changed the identity");
        put(dir/"fldchr1_0.dat","other artwork");put(dir/"title.png","other artwork");
        check(storyGameDataContent(dir)==base,"artwork changed the identity");
        put(dir/"sndc0_1.ogg",ogg(44100,44100*99,3));
        check(storyGameDataContent(dir)==base,"the chiptune soundtrack changed the identity");
        put(dir/"snd0_1.ogg",ogg(22050,22050*10,7));
        check(storyGameDataContent(dir)==base,"re-encoded music of equal duration changed the identity");
        fs::rename(dir/"boot_data.dat",dir/"BOOT_DATA.DAT");
        check(storyGameDataContent(dir)==base,"file-name case changed the identity");
        fs::rename(dir/"BOOT_DATA.DAT",dir/"boot_data.dat");

        // Changed by gameplay differences.
        put(dir/"boot_data.dat","tables v2");
        const auto changedTable=storyGameDataContent(dir);check(changedTable!=base,"a table change kept the identity");
        baseFolder(dir);put(dir/"snd0_1.ogg",ogg(44100,44100*11,0));
        check(storyGameDataContent(dir)!=base,"a music duration change kept the identity");
        baseFolder(dir);put(dir/"system_message.msd","renamed");
        check(storyGameDataContent(dir)!=base,"a text change kept the identity");
        baseFolder(dir);fs::remove(dir/"mpk0_0.dat");
        check(storyGameDataContent(dir)!=base,"a missing map kept the identity");
        baseFolder(dir);put(dir/"bgm_loop.dat",std::string("\0\1\1",3));
        check(storyGameDataContent(dir)!=base,"a loop-table change kept the identity");
        baseFolder(dir);
        const auto identity=storyGameDataIdentity(dir);
        check(identity.content&&*identity.content==base,"identity pair disagrees with content identity");

        // Saves: GDID round trip and the compatibility rule.
        auto save=sample();save.gameData=0x1111;save.gameDataContent=base;
        const auto decoded=decodeNativeSave(encodeNativeSave(save));
        check(decoded.gameDataContent==base,"GDID did not survive encoding");
        check(decodeNativeSaveSummary(encodeNativeSave(save)).gameDataContent==base,"summary lost GDID");
        check(nativeSaveGameDataCompatible(decoded,GameDataIdentity{0x2222,base}),"equal content identity refused");
        check(!nativeSaveGameDataCompatible(decoded,GameDataIdentity{0x2222,changedTable}),"different content accepted");
        check(nativeSaveGameDataCompatible(decoded,GameDataIdentity{0x1111,changedTable}),"equal byte identity refused");
        auto older=sample();older.gameData=0x1111;
        const auto old=decodeNativeSave(encodeNativeSave(older));
        check(!old.gameDataContent,"a save without GDID gained one");
        check(nativeSaveGameDataCompatible(old,GameDataIdentity{0x1111,base}),"older save refused by its byte identity");
        check(!nativeSaveGameDataCompatible(old,GameDataIdentity{0x2222,base}),"older save accepted without any matching identity");
        const auto alias=GameDataIdentity{0x14c8a8c6dd5661dfULL,base};older.gameData=0x6dc8a8b544445e17ULL;
        check(nativeSaveGameDataCompatible(older,alias),"Android 1.1.9 save refused with 1.2.0 data");

        std::error_code ignored;fs::remove_all(root,ignored);
        std::cout<<"game-data content identity ignores layout, case, strays, artwork and audio encoding\n";
        return 0;
    }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}
