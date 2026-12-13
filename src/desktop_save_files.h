#pragma once
#include "artwork_overlay.h"
#include "battle_render.h"
#include "field_map_name.h"
#include <fstream>
#include <map>
#include <tuple>

namespace seraph {
class SaveLocationNames {
    std::filesystem::path root_;
    std::vector<std::string> names_;
    std::map<int,std::vector<MapPackEntry>> indices_;
    std::map<std::pair<int,int>,int> headers_;
public:
    explicit SaveLocationNames(const std::filesystem::path& root):root_(root),
        names_(fieldMapNames(Bytes::load(root/"system_message.msd"),1)){}
    const std::filesystem::path& root()const{return root_;}
    std::string name(int mapId,std::optional<int> savedName={},int storyBank=0){
        if(const auto name=fieldMapName(names_,savedName.value_or(0));!name.empty())return name;
        const auto key=std::make_pair(storyBank,mapId);
        auto header=headers_.find(key);
        if(header==headers_.end()) {
            int nameId=0;
            const auto bank=std::to_string(storyBank);
            auto index=indices_.find(storyBank);
            const auto indexPath=root_/("mpkh"+bank+".dat");
            if(index==indices_.end()&&std::filesystem::is_regular_file(indexPath))
                index=indices_.emplace(storyBank,mapPackIndex(Bytes::load(indexPath))).first;
            if(index!=indices_.end()){
                const auto& records=index->second;
                const auto entry=std::find_if(records.begin(),records.end(),[=](const auto& row){return row.mapId==mapId;});
                if(entry!=records.end()&&entry->size>=8) {
                    std::ifstream input(root_/("mpk"+bank+"_"+std::to_string(entry->pack)+".dat"),std::ios::binary);
                    Bytes bytes;bytes.data.resize(8);
                    if(input.seekg(std::streamoff(entry->offset))&&
                        input.read(reinterpret_cast<char*>(bytes.data.data()),std::streamsize(bytes.data.size())))
                        nameId=fieldMapHeaderName(bytes);
                }
            }
            header=headers_.emplace(key,nameId).first;
        }
        if(const auto name=fieldMapName(names_,header->second);!name.empty())return name;
        return mapId==1?"World Map":"Unknown location";
    }
};

struct GameFileArt {
    Bytes layout;
    BattleMemberTables tables;
    std::vector<std::vector<std::string>> jobs;
    std::vector<std::string> messages;
    std::shared_ptr<const BattleAnimation> animation;
    std::map<std::tuple<int,int,bool,bool>,ImagePixels> portraits;

    std::filesystem::path root;
    explicit GameFileArt(const std::filesystem::path& assets):layout(Bytes::load(assets/"layout.dat")),
        tables(battleMemberTables(Bytes::load(assets/"boot_data.dat"))),root(assets){
        const auto msd=Bytes::load(assets/"system_message.msd");
        jobs=battleLocalizedSection(msd,0x20,2,1);messages=battleSystemMessages(msd,1);
        animation=std::make_shared<const BattleAnimation>(battleAnimation(Bytes::load(assets/"btlanm_sp.dat"),0,9));
    }
    ImagePixels& portrait(const MemberStatusImage& member,bool bgra=false) {
        const auto appearance=battlePlayerAppearance(member,tables,member.view().u32(0x120)&0x80,true,true);
        const auto key=std::make_tuple(appearance.image,appearance.palette,artworkActive(),bgra);
        if(const auto it=portraits.find(key);it!=portraits.end())return it->second;
        const auto stem="fldchr"+std::to_string(appearance.image)+"_"+std::to_string(appearance.palette)+"_1";
        ImagePixels pixels;
        for(const char* extension:{".png",".dat"}){
            const auto path=root/(stem+extension);
            if(!std::filesystem::is_regular_file(path))continue;
            auto sheet=decodeFieldImage(Bytes::load(path));sheet.source=path;
            BattlePlayerModel model;
            model.data=animation;model.singleImage=false;model.textures={0};model.clock.sequence=0;
            // Battle stand pose spans origin -24..+23 rows, -16..+16 columns (all party sheets);
            // the old 48x56 raster with its origin at row 42 cut the feet off.
            pixels={56,48,std::vector<std::uint8_t>(56*48*4)};
            for(const auto& command:battleModelDraw(model,{28.f,24.f}))
                drawBattleRectangle(pixels,artworkPixels(sheet),command);
            if(bgra)for(std::size_t i=0;i<pixels.rgba.size();i+=4)std::swap(pixels.rgba[i],pixels.rgba[i+2]);
            break;
        }
        return portraits.emplace(key,std::move(pixels)).first->second;
    }
};
}
