#pragma once
#include "image_assets.h"
#include "seraph.h"
#include <array>
#include <cstdint>
#include <functional>
#include <optional>
#include <vector>

namespace seraph {
// Op 0xaa's World Map screen: MenuInit(0x10) -> SetWorldMapParam, ExecWorldMap and
// DrawWorldMap (libjniproxy.so_new.c:176009, 182475, 193701). Native fields keep their
// MenuClass offsets in the comments. Touch pan/pinch and marker taps have no desktop
// equivalent; FieldWorldMap::step maps keys onto the same list and view operations.
struct FieldWorldMapPlace {
    int event=0;  // local event index (not stored natively; kept for inspection)
    int kind=0;   // +0x04: event header byte 0x2f (2 Town, 3 Dungeon)
    int message=0;// +0x08: story message id, header word 0x30
    int x=0,y=0;  // +0x0c/+0x10: GetEventPosition cell
    int width=1,height=1; // +0x14/+0x18: header bytes 4/5 for area events, else 1
    int order=0;  // +0x1c: header word 0x32, the list sort key
};
struct FieldWorldMapIcon {int icon=0,x=0,y=0;};
struct FieldWorldMap {
    std::vector<FieldWorldMapPlace> places; // +0xc40, count +0xc4c
    std::array<int,2> mapSize{1,1};          // +0xc50/+0xc54: FieldClass+0xdc18 map cells
    ImagePixels image;                       // texture 0xb: sys_etc_img0_0
    int tab=0;                               // +0xc48: 0 Town (0x1ea), 1 Dungeon (0x1eb)
    std::vector<int> list;                   // list items: place indices (item +0x10)
    int selection=-1;                        // list +0xf8: the highlighted item, or -1
    std::array<float,2> view{0.f,0.f},zoom{1.f,1.f},target{0.f,0.f}; // +0xc58, +0xc60, +0xc68
    std::array<int,2> player{};              // GameClass+0x3eb38 chara cell (icon 0xa5)
    std::vector<FieldWorldMapIcon> vehicles; // constants 0x126..0x12a, icons {-1,167,166,-1,-1}
    unsigned frames=0;                       // GameClass+0x17540 stand-in for blink phases

    static int tabKind(int tab) {return tab==0?2:tab==1?3:-1;}
    // CreateWorldMapPlaceList(tab): appearing places of the tab's kind, sorted by
    // (order<<8 | record index); the list keeps the previous highlighted item.
    void createList(int tab);
    std::array<float,2> scale() const;                 // 384/texture*zoom
    std::array<float,2> point(int x,int y) const;      // cell -> 384x384 view
    int highlighted() const {return selection>=0&&selection<int(list.size())?list[std::size_t(selection)]:-1;}
    void center(int place);                            // list event 2: target centres the place
    void ease();                                       // clamps zoom/target, MoveValue toward target
    // Desktop seam. Left/Right press the Town/Dungeon buttons, Up/Down move the highlighted
    // item and centre it (list event 2), Confirm re-centres it, Q/E zoom about the view centre,
    // Cancel (0x400000) closes with SE 1. Returns true when ExecWorldMap returns 1.
    bool step(std::uint32_t pressed,const std::function<void(int)>& soundEffect);
};
// The maps an entrance leads to, in the order of its commands: a direct map
// change (op 0x41), or the retail pattern of setting variables 0..8 (op 0x6b,
// variable 0 the map) for common event 260 (op 0x66). The retail places name
// no message, so a frontend takes their names from here.
std::vector<int> fieldEventDestinations(const FieldEvent&);
float fieldMoveValue(float from,float to,float step);
using FieldWorldMapCell=std::function<std::optional<std::array<int,2>>(const FieldEvent&)>;
// SetWorldMapParam over the local events in order: appearing events with header byte 0x2f.
// charaCell answers GetAfterPosition for events without an area (header byte 7 == 0).
FieldWorldMap fieldWorldMap(const std::vector<FieldEvent>& local,const std::function<bool(const FieldEvent&)>& appears,
    const FieldWorldMapCell& charaCell,std::array<int,2> mapSize,ImagePixels image);
}
