#include "story_data.h"
#include <stdexcept>

namespace seraph::neutral {
StoryFiles::StoryFiles(std::filesystem::path moduleFolder,const Tables& tables):folder_(std::move(moduleFolder)) {
    const auto& t=tables.table("story");
    const auto &what=t.column("what",ColumnKind::text),&number=t.column("number",ColumnKind::u16),&variant=t.column("variant",ColumnKind::u16),&file=t.column("file",ColumnKind::text);
    for(std::size_t row=0;row<t.rows;++row){
        const std::filesystem::path name(file.text(row));
        // One folder and one name, as the format has it: nothing outside the module is ever read.
        if(name.is_absolute()||std::distance(name.begin(),name.end())!=2||*name.begin()==".."||name.filename()=="..")
            throw std::runtime_error("The module's table \"story\" names a file that cannot be one of its own: "+file.text(row)+".");
        files_.emplace(std::make_tuple(what.text(row),int(number.number(row)),int(variant.number(row))),file.text(row));
    }
}
bool StoryFiles::has(std::string_view what,int number,int variant) const {return files_.count(std::make_tuple(std::string(what),number,variant))!=0;}
std::filesystem::path StoryFiles::path(std::string_view what,int number,int variant) const {
    const auto found=files_.find(std::make_tuple(std::string(what),number,variant));
    return found==files_.end()?std::filesystem::path{}:folder_/found->second;
}
std::shared_ptr<const Bytes> StoryFiles::bytes(std::string_view what,int number,int variant) const {
    const auto where=path(what,number,variant);
    if(where.empty())throw std::runtime_error("The module's story has no file \""+std::string(what)+"\" "+std::to_string(number)+"-"+std::to_string(variant)+".");
    return Bytes::shared(where);
}
FieldImage StoryFiles::picture(const std::string& what,int number,int variant,bool mayBeMissing) const {
    auto where=path(what,number,variant);
    if(where.empty())where=path(what,number,0); // [HIGH: src/image_assets.cpp, loadFieldImage]
    if(where.empty()){
        if(mayBeMissing)return {};
        throw std::runtime_error("The module's story has no picture \""+what+"\" "+std::to_string(number)+"-"+std::to_string(variant)+".");
    }
    auto out=decodeFieldImage(Bytes::load(where));
    out.source=where;
    return out;
}
std::vector<std::vector<std::string>> StoryFiles::words(unsigned header,int fields,int language) const {
    constexpr int languages=6;
    const auto file=bytes("system");const auto& b=*file;
    std::size_t at=b.le32(header);const std::size_t end=b.le32(header+4);
    const auto wrong=[]{return std::runtime_error("The words of the module's story are damaged.");};
    if(language<0||language>=languages||fields<1||at>=end||end>b.data.size())throw wrong();
    const int count=b.sbe16(at);at+=2;
    if(count<0)throw wrong();
    const std::vector<std::string> empty(static_cast<std::size_t>(fields));
    std::vector<std::vector<std::string>> out(static_cast<std::size_t>(count),empty);
    for(auto& row:out)for(int tongue=0;tongue<languages;++tongue)for(auto& field:row){
        if(at+2>end)throw wrong();
        const int size=b.sbe16(at);at+=2;
        if(size<0||std::size_t(size)+1>end-at||b.u8(at+std::size_t(size))!=0)throw wrong();
        if(tongue==language)field.assign(b.data.begin()+std::ptrdiff_t(at),b.data.begin()+std::ptrdiff_t(at)+size);
        at+=std::size_t(size)+1;
    }
    return out;
}
}
