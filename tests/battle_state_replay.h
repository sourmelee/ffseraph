#pragma once
// Fixture adapters only. Native gameplay never reads FOV, runs/changes, or JSON.
#include "oracle_data.h"
#include "battle_state.h"
#include <set>
#include <algorithm>

namespace battle_test {
using oracle::Node;
using namespace seraph;
inline void require(bool ok,const std::string& why) {if(!ok) throw std::runtime_error(why);}
inline Node number(std::int64_t n) {Node x;x.type='i';x.integer=n;return x;}
inline Node array() {Node x;x.type='a';return x;}
inline Node object() {Node x;x.type='o';return x;}
inline Node text(std::string s) {Node x;x.type='s';x.text=std::move(s);return x;}
inline bool same(const Node& a,const Node& b) {
    if(a.type!=b.type) return false;
    if(a.type=='i') return a.integer==b.integer;
    if(a.type=='d') return a.real==b.real;
    if(a.type=='s') return a.text==b.text;
    if(a.type=='a') {
        if(a.array.size()!=b.array.size()) return false;
        for(unsigned i=0;i<a.array.size();++i) if(!same(a.at(i),b.at(i))) return false;
    } else if(a.type=='o') {
        if(a.object.size()!=b.object.size()) return false;
        for(const auto& [k,v]:a.object) {const auto it=b.object.find(k);if(it==b.object.end() || !same(v,it->second)) return false;}
    }
    return true;
}
inline Bytes hex(const std::string& s) {
    require(s.size()%2==0,"Odd hex image");Bytes b;
    auto nib=[](char c) {if(c>='0'&&c<='9') return c-'0';if(c>='a'&&c<='f') return c-'a'+10;throw std::runtime_error("Invalid image hex");};
    for(std::size_t i=0;i<s.size();i+=2) b.data.push_back(std::uint8_t(nib(s[i])*16+nib(s[i+1])));
    return b;
}
inline std::string hex(const Bytes& b) {
    static constexpr char digits[]="0123456789abcdef";std::string out;
    for(const auto v:b.data) {out+=digits[v>>4];out+=digits[v&15];}return out;
}
inline void unruns(BattleImageView image,const Node& runs) {
    for(const auto& row:runs.array) {require(row.at(0).number()>=0,"Negative image run");image.copy(std::size_t(row.at(0).number()),hex(row.at(1).string()));}
}
inline Node runs(ConstBattleImageView image) {
    // FFOracle runs bridges at most two zero bytes. Preserve its exact encoding.
    const auto b=image.bytes();Node out=array();std::size_t i=0;
    while(i<b.data.size()) {
        if(!b.data[i]) {++i;continue;}
        auto j=i;
        while(j<b.data.size() && (b.data[j] || (j+1<b.data.size() && b.data[j+1]) || (j+2<b.data.size() && b.data[j+2]))) ++j;
        Bytes chunk;chunk.data.assign(b.data.begin()+i,b.data.begin()+j);
        auto row=array();row.array={number(i),text(hex(chunk))};out.array.push_back(std::move(row));i=j;
    }return out;
}
struct Scalar {unsigned offset,width;};
// Frozen actor.py BCX/SCENE. The image, rather than this catalog, owns values.
inline const std::map<std::string,Scalar> scalarFields={
    {"hp_regen_timer",{0x14c,4}},{"mp_regen_timer",{0x150,4}},{"field_element",{0x154,4}},{"field_element_turns",{0x15c,4}},
    {"atb_base",{0x7e8c,4}},{"wait_flags",{0x7df4,4}},{"wait_time",{0x7df8,4}},
    {"dmg_phase",{0x7db0,1}},{"dmg_phase_hold",{0x7db1,1}},{"regen_display",{0x7db3,1}},{"apply_pending",{0x7db4,1}},
    {"apply_flag",{0x7db5,1}},{"script_hold",{0x6e7c,1}},{"bg_dirty",{0x20,1}},{"start_flags",{0x7de8,4}},
    {"control_flags",{0x7dec,4}},{"wait_mode",{0x6e0d,1}},{"menu_busy",{0x7c4c,1}},{"menu_depth",{0x6e18,4}},
    {"hooks_off",{0x8b8c,1}},{"formation_script",{0x8bc0,4}},{"tick_count",{0x7dc0,4}},{"enemy_turns",{0x7e80,4}},
    {"cmd_head",{0x8058,4}},{"cmd_tail",{0x805c,4}},{"menu_tail",{0x7fec,4}},{"menu_head",{0x7fe8,4}},
    {"phase",{0x6dfc,4}},{"phase_step",{0x6e00,4}},{"phase_timer",{0x6e04,4}},{"phase_timer2",{0x6e08,4}},
    {"battle_menu_on",{0x6e0c,1}},{"enemy_count",{0x7e00,4}},{"exp_total",{0x7e04,4}},{"gil_total",{0x7e08,4}},
    {"ap_total",{0x7e0c,4}},{"pending_count",{0x8134,4}},{"drop_count",{0x7e2c,4}},{"script_display",{0x7db2,1}},
    {"dmg_wait_force",{0x6e7d,1}},{"hit_effect",{0x7db6,1}},{"script_top",{0x81c0,4}},{"seq",{0x8130,4}},
    {"msg_unit",{0x7de4,4}},{"msg_timer",{0x7d70,4}},{"play_action",{0x81c4,4}},{"target_mask",{0x7e98,4}},
    {"bsc_x81c8",{0x81c8,4}},{"auto_on",{0x6e35,1}},
    {"scene_state",{0x6de8,4}},{"main_state",{0x6dec,4}},{"scene_count",{0x6df0,4}},{"scene_step",{0x6df4,4}},
    {"scene_timer",{0x6df8,4}},{"scene_frames",{0x7dbc,4}},{"bottom_msg",{0x7d78,1}},{"bottom_msg2",{0x7d79,1}},
    {"bottom_count",{0x7d88,4}},{"bottom_line",{0x7d8c,4}},{"result_wait",{0x38,1}},{"result_x3c0",{0x3c,1}},
    {"result_x3c1",{0x3d,1}},{"result_x3c2",{0x3e,1}},{"result_wait_mode",{0x3f,1}},{"result_wait_timer",{0x40,4}},
    {"return_mode",{0x8bb0,4}},{"encounter_flags",{0x7dd4,4}},{"msg_on",{0x7c6c,1}}
};
struct RoutineState {
    BattleState battle;
    BattlePersistentState game;
    // The routine schema carries a member per actor, not a persistent roster.
    // Keep those fixture records separate; production must link the actual save.
    std::map<int,MemberStatusImage> actorMembers;
    std::set<int> actors;
    std::map<int,int> objectVisible;
    std::map<int,std::array<double,2>> objectSize;
    std::map<int,std::array<int,4>> bscHooks;
    std::map<int,int> bscOffsets;
    std::set<std::pair<int,int>> bothHand;
    std::optional<std::vector<int>> bottomTable;
    int partyCount=0;
    std::size_t alternateCount=0;
    std::int32_t& gameScalar(const std::string& k) {
        if(k=="cfg_active") return game.configActive;
        if(k=="exp_rate") return game.experienceRate;
        if(k=="gil_rate") return game.gilRate;
        if(k=="ap_rate") return game.apRate;
        throw std::runtime_error("Unknown GameClass scalar "+k);
    }
    std::uint32_t scalar(const std::string& k) {
        if(!scalarFields.count(k)) return std::uint32_t(gameScalar(k));
        const auto f=scalarFields.at(k);return f.width==1?battle.view().u8(f.offset):battle.view().u32(f.offset);
    }
    void setScalar(const std::string& k,std::uint32_t v) {
        if(!scalarFields.count(k)) {gameScalar(k)=v<=INT32_MAX?std::int32_t(v):std::int32_t(std::int64_t(v)-0x100000000LL);return;}
        const auto f=scalarFields.at(k);if(f.width==1) battle.view().put8(f.offset,v);else battle.view().put32(f.offset,v);
    }
};
template<class Image> inline void tables(std::map<int,Image>& to,const Node& n) {
    for(const auto& [k,v]:n.object) unruns(to[std::stoi(k)].view(),v);
}
template<class Image> inline Node tables(const std::map<int,Image>& from) {
    auto n=object();for(const auto& [k,v]:from) n.object[std::to_string(k)]=runs(v.view());return n;
}
inline std::optional<int> slot(const Node& n) {return n.type=='n'?std::optional<int>{}:int(n.number());}
inline Node slotNode(std::optional<int> n) {return n?number(*n):Node{};}
inline void pointerList(RoutineState& s,const Node& n,unsigned base) {
    for(unsigned i=0;i<n.array.size();++i) {
        const auto v=slot(n.at(i));require(!v || s.actors.count(*v),"Fixture pointer to absent actor");
        s.battle.view().put64(base+8*i,battleActorHandle(v));
    }
}
inline Node pointerList(const RoutineState& s,unsigned base,std::size_t count) {
    auto out=array();for(unsigned i=0;i<count;++i) out.array.push_back(slotNode(battleActorSlot(s.battle.view().u64(base+8*i))));return out;
}
inline void words(BattleImageView image,unsigned base,const Node& values,unsigned stride=4) {
    for(unsigned i=0;i<values.array.size();++i) image.put32(base+stride*i,std::uint32_t(values.at(i).number()));
}
inline Node words(ConstBattleImageView image,unsigned base,unsigned count,unsigned stride=4,bool sign=true) {
    auto n=array();for(unsigned i=0;i<count;++i) n.array.push_back(number(sign?std::int64_t(image.i32(base+stride*i)):image.u32(base+stride*i)));return n;
}
inline double real(const Node& n) {return n.type=='d'?n.real:double(n.number());}
inline RoutineState decode(const Node& d) {
    RoutineState s;auto image=s.battle.view();
    // Defaults used by FFOracle's routine-state decoder, not InitBtl execution.
    for(unsigned i=0;i<13;++i) image.put32(0x8138+4*i,UINT32_MAX);
    std::vector<std::uint32_t> rng;for(const auto& n:d.at("rand").array) rng.push_back(std::uint32_t(n.number()));s.game.random.inject(std::move(rng));
    for(unsigned side=0;side<2;++side) {words(image,0x11c+side*24,d.at("side_mod").at(side));words(image,0x160+side*24,d.at("side_mod2").at(side));}
    for(unsigned i=0;i<3;++i) image.put32(0x154+4*i,std::uint32_t(d.at("field").at(i).number()));
    image.put32(0x7db8,std::uint32_t(d.at("field").at(3).number()));
    for(const auto& [k,off]:std::map<std::string,unsigned>{{"time_unit",0x7de0},{"atb_base",0x7e8c},{"flags_7df0",0x7df0},{"wait_count",0x6ce8}}) image.put32(off,std::uint32_t(d.at(k).number()));
    for(const auto& row:d.at("both_hand").array) s.bothHand.emplace(int(row.at(0).number()),int(row.at(1).number()));
    tables(s.game.items,d.at("items"));tables(s.game.magic,d.at("magic"));
    for(const auto& [k,v]:d.at("actors").object) {
        const auto id=std::stoi(k);s.actors.insert(id);unruns(s.battle.actor(unsigned(id)),v.at("b"));
        if(v.at("member").type!='n') unruns(s.actorMembers[id].view(),v.at("member"));
    }
    for(const auto& [k,v]:d.at("actors").object) s.battle.actor(unsigned(std::stoi(k))).put64(0x4f0,battleActorHandle(slot(v.at("hit_by"))));
    image.put32(0x7f08,d.at("targets").array.size());pointerList(s,d.at("targets"),0x7f10);
    if(d.object.count("monsters")) tables(s.game.monsters,d.at("monsters"));
    if(d.object.count("commands")) tables(s.game.commands,d.at("commands"));
    if(d.object.count("bcx")) for(const auto& [k,v]:d.at("bcx").object) s.setScalar(k,std::uint32_t(v.number()));
    if(d.object.count("bcw")) for(const auto& [k,v]:d.at("bcw").object) image.put32(std::stoul(k,nullptr,16),std::uint32_t(v.number()));
    if(d.object.count("party_count")) s.partyCount=int(d.at("party_count").number());
    if(d.object.count("scene")) for(const auto& [k,v]:d.at("scene").object) {
        if(k=="bottom_table") {if(v.type!='n') {s.bottomTable=std::vector<int>{};for(const auto& n:v.array) s.bottomTable->push_back(int(n.number()));}}
        else s.setScalar(k,std::uint32_t(v.number()));
    }
    if(d.object.count("alt_targets")) {s.alternateCount=d.at("alt_targets").array.size();pointerList(s,d.at("alt_targets"),0x7f80);}
    if(d.object.count("cur_targets")) {image.put32(0x7e9c,d.at("cur_targets").array.size());pointerList(s,d.at("cur_targets"),0x7ea0);}
    if(d.object.count("extra")) {
        const auto& ex=d.at("extra");
        for(const auto& [k,v]:ex.at("bsc_hooks").object) for(unsigned i=0;i<4;++i) s.bscHooks[std::stoi(k)][i]=int(v.at(i).number());
        words(image,0x8138,ex.at("pending"));image.put32(0x7e2c,std::uint32_t(ex.at("drops").at(0).number()));
        words(image,0x7e30,ex.at("drops").at(1));words(image,0x7e58,ex.at("drops").at(2));words(image,0x7e18,ex.at("party_bonus"));
        for(const auto& [k,v]:ex.at("obj").object) s.objectVisible[std::stoi(k)]=int(v.number());
        if(ex.object.count("frame_seq")) words(image,0x81d4,ex.at("frame_seq"),0x2c);
        if(ex.object.count("bsc_offsets")) for(const auto& [k,v]:ex.at("bsc_offsets").object) s.bscOffsets[std::stoi(k)]=int(v.number());
        if(ex.object.count("menu_actor")) image.put64(0x6e20,battleActorHandle(slot(ex.at("menu_actor"))));
        if(ex.object.count("obj_size")) for(const auto& [k,v]:ex.at("obj_size").object) s.objectSize[std::stoi(k)]={real(v.at(0)),real(v.at(1))};
    }
    if(d.object.count("queues")) {
        const auto& q=d.at("queues");pointerList(s,q.at("cmd"),0x8060);pointerList(s,q.at("menu"),0x7ff0);
        for(unsigned i=0;i<13;++i) image.put8(0x8b8d+i,std::uint64_t(q.at("hook0").at(i).number()));
    }return s;
}
inline Node encode(RoutineState& s,const Node& shape) {
    auto out=object();const auto image=s.battle.view();
    out.object["rand"]=array();for(const auto raw:s.game.random.injected()) out.object["rand"].array.push_back(number(raw));
    for(const auto& k:{"side_mod","side_mod2"}) {auto n=array();for(unsigned side=0;side<2;++side) n.array.push_back(words(image,(std::string(k)=="side_mod"?0x11c:0x160)+24*side,6));out.object[k]=n;}
    auto field=words(image,0x154,3);field.array.push_back(number(image.i32(0x7db8)));out.object["field"]=field;
    for(const auto& [k,off]:std::map<std::string,unsigned>{{"time_unit",0x7de0},{"atb_base",0x7e8c},{"flags_7df0",0x7df0},{"wait_count",0x6ce8}}) out.object[k]=number(k=="flags_7df0"?std::int64_t(image.u32(off)):image.i32(off));
    auto hands=array();for(const auto& [h,id]:s.bothHand) {auto row=array();row.array={number(h),number(id)};hands.array.push_back(row);}out.object["both_hand"]=hands;
    out.object["items"]=tables(s.game.items);out.object["magic"]=tables(s.game.magic);
    auto actors=object();for(const auto id:s.actors) {
        auto n=object();BattleImage<0x840> normalized;normalized.view().copy(0,s.battle.actor(unsigned(id)).bytes());
        for(const auto off:{8,0x4f0,0x648}) normalized.view().put64(unsigned(off),0);
        n.object["b"]=runs(normalized.view());n.object["member"]=s.actorMembers.count(id)?runs(s.actorMembers.at(id).view()):Node{};
        n.object["hit_by"]=slotNode(battleActorSlot(s.battle.actor(unsigned(id)).u64(0x4f0)));actors.object[std::to_string(id)]=n;
    }out.object["actors"]=actors;out.object["targets"]=pointerList(s,0x7f10,image.u32(0x7f08));
    if(shape.object.count("monsters")) out.object["monsters"]=tables(s.game.monsters);
    if(shape.object.count("commands")) out.object["commands"]=tables(s.game.commands);
    if(shape.object.count("party_count")) out.object["party_count"]=number(s.partyCount);
    for(const auto& k:{"bcx","scene","bcw"}) if(shape.object.count(k)) {
        auto n=object();for(const auto& [name,unused]:shape.at(k).object) {
            if(name=="bottom_table") {Node table;if(s.bottomTable) {table=array();for(const auto v:*s.bottomTable) table.array.push_back(number(v));}n.object[name]=table;}
            else n.object[name]=number(std::string(k)=="bcw"?image.u32(std::stoul(name,nullptr,16)):s.scalar(name));
        }out.object[k]=n;
    }
    if(shape.object.count("cur_targets")) out.object["cur_targets"]=pointerList(s,0x7ea0,image.u32(0x7e9c));
    if(shape.object.count("alt_targets")) out.object["alt_targets"]=pointerList(s,0x7f80,s.alternateCount);
    if(shape.object.count("extra")) {
        const auto& shapeEx=shape.at("extra");auto ex=object();
        auto hooks=object();for(const auto& [id,values]:s.bscHooks) {auto n=array();for(const auto v:values) n.array.push_back(number(v));hooks.object[std::to_string(id)]=n;}ex.object["bsc_hooks"]=hooks;
        ex.object["pending"]=words(image,0x8138,13);auto drops=array();drops.array={number(image.i32(0x7e2c)),words(image,0x7e30,10),words(image,0x7e58,10)};ex.object["drops"]=drops;
        ex.object["party_bonus"]=words(image,0x7e18,5);auto obj=object();for(const auto& [id,v]:s.objectVisible) obj.object[std::to_string(id)]=number(v);ex.object["obj"]=obj;
        if(shapeEx.object.count("frame_seq")) ex.object["frame_seq"]=words(image,0x81d4,unsigned(shapeEx.at("frame_seq").array.size()),0x2c);
        if(shapeEx.object.count("menu_actor")) ex.object["menu_actor"]=slotNode(battleActorSlot(image.u64(0x6e20)));
        if(shapeEx.object.count("bsc_offsets")) {auto n=object();for(const auto& [id,v]:s.bscOffsets) n.object[std::to_string(id)]=number(v);ex.object["bsc_offsets"]=n;}
        if(shapeEx.object.count("obj_size")) {auto n=object();for(const auto& [id,v]:s.objectSize) {auto size=array();for(unsigned i=0;i<2;++i) {Node value;value.type='d';value.real=v[i];size.array.push_back(value);}n.object[std::to_string(id)]=size;}ex.object["obj_size"]=n;}
        out.object["extra"]=ex;
    }
    if(shape.object.count("queues")) {
        auto q=object();q.object["cmd"]=pointerList(s,0x8060,13);q.object["menu"]=pointerList(s,0x7ff0,13);auto hooks=array();
        for(unsigned i=0;i<13;++i) hooks.array.push_back(number(image.u8(0x8b8d+i)));q.object["hook0"]=hooks;out.object["queues"]=q;
    }return out;
}
}
