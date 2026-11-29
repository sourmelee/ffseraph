#include "manual_issue_capture.h"
#include <chrono>
#include <fstream>
#include <sstream>

namespace seraph {
void ManualIssueInputs::attempting(unsigned frame,const StoryInput& input) noexcept {
    // Keep gameplay input semantics. Text typed into name entry stays out of the input ring.
    entries_[next_]={frame,input.kind,input.keys,input.amount,input.confirm,Result::attempted};
    next_=(next_+1)%entries_.size();
    if(count_<entries_.size())++count_;
}
void ManualIssueInputs::finished(bool service) noexcept {
    if(count_)entries_[(next_+entries_.size()-1)%entries_.size()].result=service?Result::service:Result::completed;
}
void ManualIssueInputs::write(std::ostream& out) const {
    out<<"frame_before,kind,key_mask,confirm,argument,result\n";
    for(std::size_t i=0;i<count_;++i){
        const auto& input=entries_[(next_+entries_.size()-count_+i)%entries_.size()];
        const char* result=input.result==Result::completed?"completed":input.result==Result::service?"field service":"attempted";
        out<<input.frame<<','<<int(input.kind)<<",0x"<<std::hex<<input.keys<<std::dec<<','<<int(input.confirm)<<','<<input.amount<<','<<result<<'\n';
    }
}

ManualIssueBundle writeManualIssueBundle(const std::filesystem::path& root,const std::string& diagnostic,
    const ManualIssueInputs& inputs,const std::function<void(const std::filesystem::path&)>& screenshot){
    if(root.empty())throw std::runtime_error("Issue report location is unavailable.");
    std::filesystem::create_directories(root);
    if(!std::filesystem::is_directory(std::filesystem::symlink_status(root)))throw std::runtime_error("Issue report location is unavailable.");
    const auto now=std::chrono::system_clock::now().time_since_epoch().count();
    const auto name="issue-"+std::to_string(now);
    const auto draft=root/("pending-"+name);
    const auto destination=root/name;
    if(std::filesystem::exists(std::filesystem::symlink_status(destination))||!std::filesystem::create_directory(draft))
        throw std::runtime_error("Could not allocate an issue report directory.");
    const auto png=draft/"screen.png";
    bool savedImage=false;
    std::string imageStatus="No completed game frame was available.";
    try{
        if(screenshot)try{
            screenshot(png);
            if(!std::filesystem::is_regular_file(std::filesystem::symlink_status(png))||std::filesystem::file_size(png)==0)
                throw std::runtime_error("The PNG capture was empty.");
            imageStatus="screen.png";savedImage=true;
        }catch(const std::exception& e){
            std::error_code ignore;std::filesystem::remove(png,ignore);
            imageStatus=std::string("PNG capture failed: ")+e.what();
        }
        std::ofstream report(draft/"diagnostic.txt",std::ios::binary);
        report<<"FFSeraph manual issue report\nScreenshot: "<<imageStatus<<"\n\n"<<diagnostic;
        report.close();if(!report)throw std::runtime_error("Could not write the issue diagnostic.");
        std::ofstream recent(draft/"recent-inputs.csv",std::ios::binary);
        inputs.write(recent);recent.close();if(!recent)throw std::runtime_error("Could not write the recent inputs.");
        std::filesystem::rename(draft,destination);
        return {destination,savedImage};
    }catch(...){
        std::error_code ignore;
        for(const char* file:{"screen.png","diagnostic.txt","recent-inputs.csv"})std::filesystem::remove(draft/file,ignore);
        std::filesystem::remove(draft,ignore);
        throw;
    }
}
}
