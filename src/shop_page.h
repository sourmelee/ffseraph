#pragma once
// The page of a shop in each menu look. It knows no game: Final Fantasy
// Dimensions' shops fill it in, and so do those of game modules (neutral/).
#include "page_style.h"

namespace seraph {
struct ShopOffer {std::string name,count,price;int icon=-1;bool enabled=true;};
// A party member beside the pointed-at equipment. `brief` is the change in
// a few letters, for the smallest screens.
struct ShopMember {int member=-1;std::string name,mark,change,brief,detail;std::uint32_t color=0xffffffff;};
struct ShopPage {
    std::string title,gil,hint,notice;
    bool selling=false;int command=-1;          // the cursor is on Buy, Sell or Exit (0 to 2), or in the list
    std::vector<ShopOffer> offers;int cursor=0,columns=1;
    std::string owned,equipped;                 // of the pointed-at offer
    bool compares=false;                        // the shop sells equipment: keep room for the party
    std::vector<ShopMember> party;
    // How many, once an offer is chosen; a spell is bought once.
    bool asking=false,single=false;std::string item,total;int quantity=1;
    // A shop that makes things of others: its bar has one entry of that name and Exit; what the pointed-at one takes, `count` how many there are of how many.
    bool buys=true;std::string entry="Buy",deed="Buy";
    std::vector<ShopOffer> takes;
};
// `faces` holds the party's pictures (file shopFace, member the member's
// id); `commands` the bar's entries and, with a pointer, the buttons of the
// question, with the shop's own keys.
inline constexpr int shopFace=-2;
// Where a member stands inside the 56x48 picture.
inline constexpr int shopFaceWidth=34,shopFaceHeight=48,shopFaceInset=11;
FieldMenuPresentation shopPage(const ShopPage&,const PartyPageStyle&);
}
