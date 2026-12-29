#pragma once
// What the player chose on a module's page `config`, in a small text file that
// all modules share: a name and a value a line, both as they are called, so
// that a list which grows or changes its order loses nothing. A name with a
// module's own behind it ("look:MODULE") counts for that module alone.
#include <filesystem>
#include <map>
#include <string>
#include <string_view>
#include <vector>

namespace seraph::neutral {
class Settings {
public:
    Settings()=default; // kept nowhere: only as long as this lives
    // A file that is not there, or is not one of these, is an empty one.
    explicit Settings(std::filesystem::path file);
    // Which of `values` was chosen; `otherwise` when none was, or it is no longer offered.
    std::size_t chosen(const std::string& name,const std::vector<std::string>& values,std::size_t otherwise) const;
    void choose(const std::string& name,const std::string& value);
    // Writes the file when something was chosen since; false when it cannot be written (it is tried again the next time).
    bool write();
private:
    std::filesystem::path file_;
    std::map<std::string,std::string> all_;
    bool changed_=false;
};
}
