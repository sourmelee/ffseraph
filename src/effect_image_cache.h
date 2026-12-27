#pragma once
#include "field_effect.h"
#include <list>

namespace seraph {
// A battle can release and immediately reacquire a hit effect. Retain the
// decoded source only. Each caller still owns its texture and palette state.
class EffectImageCache {
    struct Entry {
        std::filesystem::path root;
        EffectImageKey key;
        std::array<unsigned,2> canvas;
        FieldImage image;
    };
    std::list<Entry> recent_;
    std::size_t used_=0;
    const std::size_t limit_;
public:
    explicit EffectImageCache(std::size_t limit):limit_(limit){}
    template<class Read>
    FieldImage get(const std::filesystem::path& root,EffectImageKey key,std::array<unsigned,2> canvas,Read read){
        for(auto it=recent_.begin();it!=recent_.end();++it){
            if(it->key.bank==key.bank&&it->key.entry==key.entry&&it->key.variant==key.variant&&
               it->canvas==canvas&&it->root==root){
                recent_.splice(recent_.begin(),recent_,it);
                return recent_.front().image;
            }
        }
        auto result=read();
        const auto size=result.pixels.rgba.size();
        if(!size||size>limit_)return result;
        while(!recent_.empty()&&(used_>limit_-size||recent_.size()>=16)){
            used_-=recent_.back().image.pixels.rgba.size();
            recent_.pop_back();
        }
        recent_.push_front({root,key,canvas,result});
        used_+=size;
        return result;
    }
};
}
