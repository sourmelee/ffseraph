#include "settings.h"
#include "../file_replace.h"
#include <algorithm>
#include <exception>
#include <fstream>
#include <sstream>

namespace seraph::neutral {
namespace {
constexpr char firstLine[]="FFSeraph module settings 1";
constexpr std::size_t mostBytes=65536;
bool plain(const std::string& text){return !text.empty()&&text.size()<=200&&std::none_of(text.begin(),text.end(),[](unsigned char c){return c<32||c==127;});}
}
Settings::Settings(std::filesystem::path file):file_(std::move(file)){
    if(!restoreInterruptedReplace(file_))return;
    std::ifstream in(file_,std::ios::binary);
    std::string text(mostBytes+1,'\0');
    in.read(text.data(),std::streamsize(text.size()));
    text.resize(std::size_t(in.gcount()));
    if(text.size()>mostBytes)return;
    std::istringstream lines(text);
    std::string line;
    const auto next=[&]{if(!std::getline(lines,line))return false;if(!line.empty()&&line.back()=='\r')line.pop_back();return true;};
    if(!next()||line!=firstLine)return;
    while(next())if(const auto at=line.find('=');at!=std::string::npos&&plain(line.substr(0,at))&&plain(line.substr(at+1)))all_[line.substr(0,at)]=line.substr(at+1);
}
std::size_t Settings::chosen(const std::string& name,const std::vector<std::string>& values,std::size_t otherwise) const {
    const auto there=all_.find(name);
    const auto value=there==all_.end()?values.end():std::find(values.begin(),values.end(),there->second);
    return value==values.end()?otherwise:std::size_t(value-values.begin());
}
void Settings::choose(const std::string& name,const std::string& value){
    if(!plain(name)||name.find('=')!=std::string::npos||!plain(value))return;
    auto& there=all_[name];
    if(there==value)return;
    there=value;changed_=true;
}
bool Settings::write(){
    if(!changed_||file_.empty())return true;
    std::string text=std::string(firstLine)+"\n";
    for(const auto& [name,value]:all_)text+=name+"="+value+"\n";
    try{
        if(file_.has_parent_path())std::filesystem::create_directories(file_.parent_path());
        replaceFileContents(file_,text,{},"The settings");
        changed_=false;
        return true;
    }catch(const std::exception&){return false;}
}
}
