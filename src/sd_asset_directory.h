#pragma once

#if defined(__3DS__) || defined(__vita__)
#ifdef __3DS__
#include <3ds.h>
#else
#include <psp2/io/dirent.h>
#endif
#include <array>
#include <filesystem>
#include <optional>
#include <vector>

namespace seraph {
struct SdAssetEntry {
    std::filesystem::path path;
    std::uint64_t size;
    bool directory;
};

// libctru's stat opens a file just to get its size. Read the same SD
// metadata in batches. Other mounts and paths use the ordinary filesystem.
inline std::optional<std::vector<SdAssetEntry>> sdAssetDirectory(const std::filesystem::path& root) {
#ifdef __vita__
    // Vita's directory entries already include size and mode. Avoid opening
    // thousands of files separately on memory cards and SD adapters.
    struct Directory {
        SceUID handle;
        ~Directory(){if(handle>=0)sceIoDclose(handle);}
    } directory{sceIoDopen(root.string().c_str())};
    if(directory.handle<0)return std::nullopt;
    std::vector<SdAssetEntry> result;
    for(;;){
        SceIoDirent entry{};
        const int status=sceIoDread(directory.handle,&entry);
        if(status<0)return std::nullopt;
        if(!status)return result;
        const std::string file(entry.d_name);
        if(file=="."||file=="..")continue;
        result.push_back({root/file,static_cast<std::uint64_t>(entry.d_stat.st_size),
                          SCE_S_ISDIR(entry.d_stat.st_mode)});
    }
#else
    const auto name=root.generic_string();
    if(name.compare(0,6,"sdmc:/")!=0 || name.find_first_not_of(
        "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789 /:._-")!=std::string::npos)
        return std::nullopt;
    struct Archive {
        FS_Archive handle{};
        bool open=false;
        ~Archive(){if(open)FSUSER_CloseArchive(handle);}
    } archive;
    if(R_FAILED(FSUSER_OpenArchive(&archive.handle,ARCHIVE_SDMC,fsMakePath(PATH_EMPTY,""))))return std::nullopt;
    archive.open=true;
    struct Directory {
        Handle handle=0;
        ~Directory(){if(handle)FSDIR_Close(handle);}
    } directory;
    if(R_FAILED(FSUSER_OpenDirectory(&directory.handle,archive.handle,fsMakePath(PATH_ASCII,name.c_str()+5))))
        return std::nullopt;
    std::vector<SdAssetEntry> result;
    std::array<FS_DirectoryEntry,64> entries;
    for(;;){
        u32 count=0;
        if(R_FAILED(FSDIR_Read(directory.handle,&count,entries.size(),entries.data())))return std::nullopt;
        if(count==0)return result;
        for(unsigned i=0;i<count;++i){
            const auto& entry=entries[i];
            std::array<std::uint8_t,4*0x106> utf8;
            const auto length=utf16_to_utf8(utf8.data(),entry.name,utf8.size());
            if(length<0 || std::size_t(length)>=utf8.size())return std::nullopt;
            const std::string file(reinterpret_cast<const char*>(utf8.data()),std::size_t(length));
            if(file=="."||file=="..")continue;
            result.push_back({root/std::filesystem::u8path(file),entry.fileSize,
                              (entry.attributes&FS_ATTRIBUTE_DIRECTORY)!=0});
        }
    }
#endif
}
}
#endif
