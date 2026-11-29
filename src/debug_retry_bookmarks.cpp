#include "debug_retry_bookmarks.h"
#include <algorithm>
#include <string_view>

namespace seraph {
bool retryBookmarkNameCharacter(char c){
    return (c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9')||c==' '||c=='-'||c=='_';
}
namespace {
constexpr std::string_view prefix="bookmark-";
constexpr char fileName[]="retry.ffsave";
bool validName(const std::string& name){
    return !name.empty()&&name.size()<=retryBookmarkNameLimit&&name.front()!=' '&&name.back()!=' '&&
        std::all_of(name.begin(),name.end(),retryBookmarkNameCharacter);
}
char lowerAscii(char c){return c>='A'&&c<='Z'?char(c+('a'-'A')):c;}
template<class Write> std::filesystem::path writeBookmark(const std::filesystem::path& root,const std::string& name,Write write){
    checkDebugRetryBookmarkName(root,name);
    std::filesystem::create_directories(root);
    if(!std::filesystem::is_directory(std::filesystem::symlink_status(root)))throw std::runtime_error("Bookmark location is unavailable.");
    const auto folder=root/(std::string(prefix)+name);
    if(!std::filesystem::create_directory(folder))throw std::runtime_error("That bookmark name is already in use.");
    const auto path=folder/fileName;
    try{write(path);}
    catch(...){std::error_code ignored;std::filesystem::remove(folder,ignored);throw;}
    return path;
}
}
void checkDebugRetryBookmarkName(const std::filesystem::path& root,const std::string& name){
    if(!validName(name))throw std::runtime_error("Use 1 to 36 letters, digits, spaces, hyphens or underscores.");
    if(root.empty())throw std::runtime_error("Bookmark location is unavailable.");
    if(std::filesystem::exists(std::filesystem::symlink_status(root/(std::string(prefix)+name))))
        throw std::runtime_error("That bookmark name is already in use.");
}
std::vector<DebugRetryBookmark> debugRetryBookmarks(const std::filesystem::path& root){
    std::vector<DebugRetryBookmark> bookmarks;
    if(root.empty()||!std::filesystem::is_directory(std::filesystem::symlink_status(root)))return bookmarks;
    for(const auto& entry:std::filesystem::directory_iterator(root)){
        if(!std::filesystem::is_directory(entry.symlink_status()))continue;
        const auto file=entry.path().filename().u8string();
        if(file.compare(0,prefix.size(),prefix)!=0)continue;
        const auto name=file.substr(prefix.size());
        if(!validName(name))continue;
        const auto path=entry.path()/fileName;
        if(!std::filesystem::is_regular_file(std::filesystem::symlink_status(path)))continue;
        DebugRetryBookmark item;item.name=name;item.path=path;
        try{
            auto save=readNativeSave(path);
            item.data=save.gameData;item.scenario=save.debugProfile!=0;
            item.frame=save.frames;item.map=save.map;item.story=save.story;item.exact=save.suspend.has_value();
            if(!item.exact)item.mapNameId=save.mapNameId;
            if(item.exact){
                const auto session=storySuspendFromNativeSave(std::move(save));
                item.frame=session.frame;item.map=session.map;
            }
            item.valid=true;
        }catch(const std::exception&){} // A damaged bookmark stays visible and leaves the other entries usable.
        bookmarks.push_back(std::move(item));
    }
    std::sort(bookmarks.begin(),bookmarks.end(),[](const auto& a,const auto& b){
        return std::lexicographical_compare(a.name.begin(),a.name.end(),b.name.begin(),b.name.end(),
            [](char l,char r){return lowerAscii(l)<lowerAscii(r);});
    });
    return bookmarks;
}
std::filesystem::path writeDebugRetryBookmark(const std::filesystem::path& root,const std::string& name,const NativeSaveState& save){
    if(save.suspend||save.mapEntry||save.kind!=NativeSaveKind::normal)throw std::runtime_error("A field bookmark needs an ordinary field checkpoint.");
    return writeBookmark(root,name,[&](const auto& path){writeNativeSave(path,save);});
}
std::filesystem::path writeDebugRetryBookmark(const std::filesystem::path& root,const std::string& name,const StorySuspend& save){
    return writeBookmark(root,name,[&](const auto& path){writeNativeStorySuspend(path,save);});
}
}
