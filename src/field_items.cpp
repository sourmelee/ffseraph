#include "field_items.h"
#include "battle_equipment.h"
#include <algorithm>

namespace seraph {
namespace {
int mul(int a,int b){return std::int32_t(std::uint32_t(a)*std::uint32_t(b));}
int add(int a,int b){return fieldCalculate(a,1,b);}
int adjusted(int n){return n>99?100+((n-100)/2):n;}
bool equipment(unsigned t){return t>=1&&t<=23&&t!=15;}
}
bool fieldItemSelectable(ConstBattleImageView i,bool noUse,bool saveFlag,bool saveEnabled){
    const auto f=i.u16(0x20);if((f&8)&&saveFlag&&saveEnabled)return true;
    if((f&2)&&noUse)return false;return (f&1)||equipment(i.u8(0x10));
}
bool fieldUseEventItem(FieldItemServices& s,int id){
    const auto i=s.game.items.at(id).view();const auto f=i.u16(0x20);
    if(!(f&0x20U))throw Unsupported("Field event item requires its event-only use flag");
    if(i.u16(0x1a)){
        if(!s.callItemEvent)throw Unsupported("Field event item requires CallItemEvent");
        s.callItemEvent(int(i.u16(0x1a))-1);
    }
    if(f&0x10U)addEquipmentInventoryItem(s.bag,s.game,id,-1);
    return true;
}
std::string fieldItemUnavailable(const BattlePersistentState& g,int id){
    if(id<=0||!g.items.count(id))return "No item in this slot.";
    const auto i=g.items.at(id).view();if(equipment(i.u8(0x10)))return {};
    const auto f=i.u16(0x20);
    if(i.u16(0x1a)||(f&0x20))return "This item's field event is not available yet.";
    if(!(f&1))return f&8?"This item requires a save point.":"This item cannot be used here.";
    if(f&2)return "This item requires its field restriction provider.";
    if(i.u8(0x18)>=9)return "This item's special screen is not available yet.";
    if(i.u8(0x18)==7||i.u8(0x18)==8)return {};
    const int magic=i.u16(0x1c);if(!magic||!g.magic.count(magic))return "This item has no field effect.";
    const auto m=g.magic.at(magic).view();
    if(m.i16(0x34)<0||m.i16(0x34)>3||m.i16(0x3c))return "This item's field service is not available yet.";
    return {};
}
void fieldItemListCount(BattleImageView v,const FieldItemInventory& bag){
    const auto& slots=bag.slots.at(bag.activeBag);unsigned n=2;
    for(unsigned k=0;k<slots.size();++k)if(slots[k])n=k+1;
    n=std::max(2U,(n+1)&~1U);v.put32(0x2c8,n);
    if(v.i32(0x28)>=int(n)-1)v.put32(0x28,n-1);v.put32(0xbe8,n/2);
}
const std::array<int,18>& fieldNormalItemSortOrder(){
    static constexpr std::array<int,18> order{255,0,1,2,3,4,5,100,100,100,6,7,100,100,100,100,100,8};
    return order;
}
void fieldSortItems(FieldItemInventory& bag,const BattlePersistentState& game,const std::array<int,18>& order){
    auto& counts=bag.counts.at(bag.activeBag);auto& slots=bag.slots.at(bag.activeBag);
    std::vector<std::pair<std::int64_t,int>> keyed;
    for(int id=0;id<int(counts.size());++id){
        if(counts[std::size_t(id)]<=0)continue;
        const auto it=game.items.find(id);if(it==game.items.end())throw Unsupported("SortItem requires the stocked item's record");
        const auto r=it->second.view();const unsigned t=r.u8(0x10);
        if(t>=0x19){counts[std::size_t(id)]=0;continue;}
        std::uint64_t group=0;
        if(t==0){const unsigned f=r.u16(0x20);group=0x30000000000ULL;if(f&8)group=0x10000000000ULL;if(f&1)group=0;if(f&0x200)group=0x20000000000ULL;}
        std::int32_t value;
        if(t<1||t>23){const unsigned c=r.u8(0x18);value=c<0x12?order[c]<<8:0xffff;}
        else value=std::int32_t(std::uint32_t(std::int32_t(r.i16(0x3a))+std::int32_t(r.i16(0x38))*0x100));
        const int l2=(t&0xf8)==0x10?5:3,l3=(t>=1&&t<=14)?4:l2;
        const auto x=std::int32_t(std::uint32_t(l3)-std::uint32_t(bag.sortMode)); // 32-bit, as the original.
        const std::uint64_t row=std::uint32_t(x-3*(x/3));
        const std::uint64_t key=(std::uint64_t(id)|(std::uint64_t(t)<<52))+group+(row<<60)+std::uint64_t(std::int64_t(value)*0x400);
        keyed.emplace_back(std::int64_t(key),id);
    }
    std::sort(keyed.begin(),keyed.end());
    for(std::size_t k=0;k<slots.size();++k)slots[k]=k<keyed.size()?keyed[k].second:0;
}
void fieldMargePartyData(FieldItemInventory& bag,FieldMoney& money,BattlePersistentState& game,const std::array<int,18>& order){
    if(game.bagSide>=game.sharedAbilities.size()||bag.activeBag>=bag.counts.size()||money.side>=money.wallets.size())
        throw Unsupported("MargePartyData requires valid item bags");
    const auto total=std::int32_t(std::uint32_t(money.wallets[0])+std::uint32_t(money.wallets[1])+std::uint32_t(money.wallets[2]));
    money.wallets[1]=money.wallets[2]=0;money.wallets[0]=std::min<std::int32_t>(total,99999999);
    // MargeItem: SetUseItemBagNo(0), then bags 1 and 2 into bag 0 item by item.
    bag.activeBag=0;money.side=0;game.bagSide=0;
    for(unsigned source=1;source<3;++source)for(std::size_t id=0;id<bag.counts[source].size();++id){
        auto& count=bag.counts[source][id];if(count<=0)continue;
        const auto item=game.items.find(int(id));
        if(item==game.items.end())throw Unsupported("MargeItem requires the stocked item's record");
        if(item->second.view().u8(0x10)!=0x19){
            auto& merged=bag.counts[0][id];
            merged=std::clamp<std::int32_t>(std::int32_t(std::uint32_t(merged)+std::uint32_t(count)),0,99);
        }
        count=0;
    }
    for(unsigned b=0;b<3;++b){bag.activeBag=b;fieldSortItems(bag,game,order);}
    bag.activeBag=0;
    for(std::size_t k=0;k<game.sharedMagic[0].size();++k){
        game.sharedMagic[0][k]|=game.sharedMagic[1][k]|game.sharedMagic[2][k];game.sharedMagic[1][k]=game.sharedMagic[2][k]=0;}
    for(std::size_t k=0;k<game.sharedAbilities[0].size();++k){
        game.sharedAbilities[0][k]|=game.sharedAbilities[1][k]|game.sharedAbilities[2][k];game.sharedAbilities[1][k]=game.sharedAbilities[2][k]=0;}
}
void fieldSortItemScreen(BattleImageView v,FieldItemInventory& bag,const BattlePersistentState& game){
    v.put64(0x28,0);v.put32(0x30,0);v.put32(0xbe4,0);
    fieldSortItems(bag,game);fieldItemListCount(v,bag);
    v.put32(0x2cc,bag.sortMode);bag.sortMode=(bag.sortMode+1)%3;
}
bool fieldMagicEffect(BattleImageView menu,FieldItemServices& s,int spell,bool fromMenu){
    const auto g=s.game.magic.at(spell).view();bool did=false;
    auto member=[&](int p){return s.game.members.at(s.party.at(p)).view();};
    auto sound=[&](int id,bool second=false){if(s.sound)s.sound(id,second);};
    auto alive=[&](int p){return !(member(p).u8(0x120)&0xc0);};
    auto change=[&](int p,unsigned off,unsigned max,int n){auto m=member(p);m.put32(off,std::min(std::max(add(m.i32(off),n),0),m.i32(max)));};
    const bool all=menu.i32(0x2b4)==1;const int lo=all?0:menu.i32(0x30),hi=all?8:lo+1;
    if(lo<0||hi>8)throw Unsupported("Field item targets require actual party positions");
    const int caster=menu.i32(0x38);const bool hasCaster=caster>=0&&caster<8&&s.party[caster]!=-1;
    if(hasCaster&&s.equipment)s.equipment(s.party[caster]);
    auto casterImage=[&](){if(!hasCaster)throw Unsupported("Field item formula requires its actual caster");return member(caster);};
    const int kind=g.u16(0x22),mode=g.i16(0x24),power=g.i16(0x2a),factor=g.i16(0x2c),formula=g.i16(0x28);
    auto random=[&](int n){return s.game.random.rand(std::max(n,0));};
    if(kind>=1&&kind<=2&&mode==2){
        bool variance=false;int amount=0;
        if(formula==6)amount=mul(factor,power);
        else{
            const auto c=casterImage();const int stat=formula==2?mul(adjusted(c.i32(0x208)),2):formula==1?mul(adjusted(c.i32(0x204)),2):2;
            variance=!(g.u8(0x42)&0x20);amount=mul(mul(std::max(factor,1),power),add(mul(add(c.i8(0x114)+1,stat),256)/9,256))>>8;
            if(all){int wounded=0;for(int p=lo;p<hi;++p)if(s.party[p]!=-1&&alive(p)&&member(p).i32(0x118)!=member(p).i32(0x1f0))++wounded;if(wounded>1)amount=mul(500,amount)/1000;}
        }
        for(int p=lo;p<hi;++p)if(s.party[p]!=-1&&alive(p)){
            const auto m=member(p);int value=amount;
            if(formula>=3&&formula<=5){const auto source=g.i16(0x26)==2?m:casterImage();
                if(formula==3)value=mul(source.i32(0x1f0),power)/100;
                else if(formula==4)value=mul(source.i32(0x118),power)/100;
                else value=mul(fieldCalculate(source.i32(0x1f0),2,source.i32(0x118)),power)/100;
            }
            else if(formula==7)value=add(random(power),factor);
            if(variance)value=add(value,random(std::max(2,mul(amount,3)/100)));
            const unsigned off=kind==2?0x11c:0x118,max=kind==2?0x1f4:0x1f0;
            if(m.i32(off)!=m.i32(max)){change(p,off,max,value);sound(2);did=true;}
        }
    }
    bool changed=false;const auto mask=g.u16(0x40);
    for(int p=lo;p<hi;++p)if(s.party[p]!=-1){
        auto m=member(p);const auto old=m.u32(0x120);auto status=old;
        if(g.u8(0x3e)==1&&alive(p)){
            const auto signedMask=std::uint32_t(std::int32_t(std::int16_t(mask)));status=(old^(signedMask&0x30))|(signedMask&0xffffffcf);
            m.put32(0x120,status);if(status!=old){if(mask&0x2000)sound(0x37,true);if(mask&0x30)sound(0x2d,true);}
        }else if(g.u8(0x3e)==2){
            if((old&0x80)&&!(mask&0x80))continue;if(!(old&0x80)&&(old&0x40)&&!(mask&0x40))continue;
            if(old&0x80){const int q=m.i32(0x1f0)/16;change(p,0x118,0x1f0,std::max(add(random(q),q),1));}
            status=old&std::uint32_t(std::int32_t(std::int16_t(~mask)));m.put32(0x120,status);if(status!=old)sound(mask&0x80?0x3c:2);
        }
        if(status!=old){did=true;changed=true;}
    }
    for(int p=lo;p<hi;++p)if(s.party[p]!=-1&&alive(p)){
        const auto m=member(p);const bool hp=m.i32(0x118)==m.i32(0x1f0),mp=m.i32(0x11c)==m.i32(0x1f4);const int special=g.i16(0x34);
        if(special==3&&!(hp&&mp)){change(p,0x118,0x1f0,9999);change(p,0x11c,0x1f4,999);sound(2);did=true;}
        else if(special==2&&!mp){change(p,0x11c,0x1f4,999);sound(2);did=true;}
        else if(special==1&&!hp){change(p,0x118,0x1f0,9999);sound(mask&0x80?0x3c:2);did=true;}
    }
    if(changed&&s.models)s.models();
    if(did&&fromMenu&&hasCaster)change(caster,0x11c,0x1f4,s.game.boosts.on(StoryBoosts::freeMagic)?0:-int(g.u8(0x19)));
    return did;
}
bool fieldItemEffect(BattleImageView menu,FieldItemServices& s,int id,int target){
    if(target<0||target>=8||s.party.at(target)==-1)return false;
    const auto item=s.game.items.at(id).view();const int cat=item.u8(0x18);
    auto member=[&](int p){return s.game.members.at(s.party.at(p)).view();};
    auto sound=[&](int id,bool second=false){if(s.sound)s.sound(id,second);};
    auto alive=[&](int p){return !(member(p).u8(0x120)&0xc0);};
    bool did=false;
    if(cat==7||cat==8){
        auto m=member(target);const unsigned max=cat==7?0x1f0:0x1f4,bonus=cat==7?0x3c:0x3e;const int cap=cat==7?9999:999;
        if(!alive(target)||m.i32(max)>=cap)return false;
        sound(2);m.put16(bonus,std::clamp(add(m.i16(bonus),item.i16(0x38)),0,cap));
        if(!s.job)throw Unsupported("Field item requires its actual job refresh");s.job(s.party.at(target));s.job(s.party.at(target));did=true;
    }else{const int spell=item.u16(0x1c);if(!spell)return false;did=fieldMagicEffect(menu,s,spell,false);}

    if(did&&(item.u16(0x20)&0x10))addEquipmentInventoryItem(s.bag,s.game,id,-1);
    return did;
}
}
