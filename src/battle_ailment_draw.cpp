#include "battle_ailment_draw.h"
#include <cmath>
namespace seraph {
std::optional<BattleAilmentAnimation> battleBasicAilmentDraw(const BattleState& b,unsigned slot,
    bool visible,std::array<float,2> position,std::array<float,2> offset,unsigned flip){
    const auto a=b.actor(slot);const int sequence=a.i32(0x838);
    if(!a.u8(0)||(a.u8(0xb4)&0xc0U)||(a.u8(0xb9)&4U)||!visible||!a.u8(0x505)||!a.u8(0x834)||
        (sequence!=0&&sequence!=1&&sequence!=2&&sequence!=3&&sequence!=4&&sequence!=5&&sequence!=6&&sequence!=10&&sequence!=8&&sequence!=9))return {};
    const auto integer=[](float v){if(!std::isfinite(v)||double(v)<INT32_MIN||double(v)>INT32_MAX)
        throw Unsupported("Basic ailment display requires original representable geometry");return float(int(v));};
    const unsigned tick=b.view().u32(0)+a.u32(4)*2U;
    return BattleAilmentAnimation{sequence,int(tick<=INT32_MAX?std::int64_t(tick):std::int64_t(tick)-0x100000000LL),
        {integer(position[0]+offset[0]),integer(position[1]+offset[1]),0},flip&1U,0xffffffffU};
}
std::vector<BattleDrawCommand> battleBasicAilmentSprites(const BattleAilmentAnimation& d,
    std::shared_ptr<const BattleAnimation> animation,bool mirrored){
    const auto& sequence=animation->sequences.at(d.sequence);
    const auto& key=sequence.keys.at(animationKeyAt(sequence,d.tick));std::vector<BattleDrawCommand> out;
    // BattleDraw runs StatusDispDraw inside the same x -> 490-x matrix as the actors.
    const float anchorX=mirrored?490-d.position[0]:d.position[0];
    const bool flipX=bool(d.flip)!=mirrored;
    for(const auto& part:key.parts){if(part.sprite<0)continue;
        if(part.rotation!=0)throw Unsupported("Basic ailment raster requires rotated animation parts");
        const auto& r=animation->frames.at(part.sprite);const auto texture=animation->imageReferences.at(r.texture)[1]+1;
        if(part.flip<0||part.flip>7)throw Unsupported("Basic ailment sprite requires original flip modes");
        const float width=float(part.flip&4?r.height:r.width),height=float(part.flip&4?r.width:r.height);
        const float x=flipX?-float(part.x)-width:float(part.x);
        const int flip=part.flip^(flipX?(part.flip&4?2:1):0);
        out.push_back({texture,-1,9,flip,{int(r.x),int(r.y),int(r.width),int(r.height)},
            {anchorX+x,d.position[1]+float(part.y),width,height},part.color});
    }
    return out;
}
void drawBattleBasicAilmentSprite(ImagePixels& destination,const ImagePixels& image,const BattleDrawCommand& command){
    if(command.flip<4){drawBattleRectangle(destination,image,command);return;}
    if(command.flip>7)throw Unsupported("Basic ailment raster requires original flip modes");
    const auto [x,y,w,h]=command.source;
    if(x<0||y<0||w<0||h<0||x>image.width-w||y>image.height-h)throw Unsupported("Basic ailment raster source extent");
    ImagePixels transposed{h,w,std::vector<std::uint8_t>(std::size_t(w)*h*4)};
    for(int row=0;row<h;++row)for(int col=0;col<w;++col)for(unsigned k=0;k<4;++k)
        transposed.rgba[(std::size_t(col)*h+row)*4+k]=image.rgba[(std::size_t(y+row)*image.width+x+col)*4+k];
    auto cmd=command;cmd.source={0,0,h,w};
    // Native DrawImageEx modes4/5/6/7: CCW, transpose, anti-transpose, CW.
    cmd.flip=command.flip==4?2:command.flip==5?0:command.flip==6?3:1;
    drawBattleRectangle(destination,transposed,cmd);
}
}
