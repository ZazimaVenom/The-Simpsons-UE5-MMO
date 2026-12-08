// Shared by the host, inspectors and town renderer. Product numbers are 1..12.
// The first four bits record utility upgrades, the remaining eight decorations.
inline constexpr int ShopItems=12, ShopServices=4, ShopSpots=3;
inline bool Owned(const Town& t,int item)
{
    return item>=1 && item<=ShopItems && (t.shopOwned&(1<<(item-1)))!=0;
}
inline int Decor(const Town& t,int slot)
{
    return slot>=0 && slot<ShopSpots ? (t.shopDisplay>>(slot*4))&15 : 0;
}
inline bool ShopValid(const Town& t)
{
    if (t.shopOwned<0 || t.shopOwned>=4096 || t.shopDisplay<0 || t.shopDisplay>=4096) return false;
    int seen=0;
    for (int slot=0;slot<ShopSpots;++slot)
    {
        const int id=Decor(t,slot);
        if (!id) continue;
        if (id>8 || !Owned(t,ShopServices+id) || (seen&(1<<id))) return false;
        seen|=1<<id;
    }
    return true;
}

struct ShopProduct {const char* name; const char* description; int price,art;};
inline const ShopProduct& Product(int item)
{
    static constexpr ShopProduct Stock[]={
        {"Springfield Express","Otto runs a faster school bus. All new crew training takes two seconds less.",8,3},
        {"Marge's Market Day","Marge sets up a farmers' market. Every payout earns an extra $12.",12,2},
        {"Treehouse Annex","Two more sleeping bags for the treehouse. Permanent space for two more crew.",16,5},
        {"Homer's Baker Pass","A standing order with Lard Lad adds one donut to every town payout.",24,4},
        {"Donut Fountain","Pink frosting and a steady stream of water. Even Homer knows which part to eat.",15,1},
        {"Springfield Lemon Tree","A piece of Springfield history. Keep an eye out for visitors from Shelbyville.",20,2},
        {"Buzz Cola Cup","A cup so big the town council classified it as a water tower.",15,3},
        {"Kang's Parking Spot","An extra-terrestrial visitor has landed. Somebody feed the meter.",40,4},
        {"Lisa's Golden Sax","A little jazz for your neighbourhood. Bleeding Gums Murphy would approve.",25,5},
        {"The Family Sedan","A familiar pink ride. Plenty of room for the family and a box of donuts.",30,6},
        {"Krusty's Big Wheel","A little piece of the boardwalk, right on the front lawn.",45,7},
        {"Channel 6 Gold TV","Tonight's feature is your town. Kent Brockman is standing by.",35,8}
    };
    static constexpr ShopProduct Invalid={"Unavailable","Choose a product.",0,0};
    return item>=1 && item<=ShopItems ? Stock[item-1] : Invalid;
}
// Kept outside the product bitset. A land order includes the previous tier
// so a retransmission cannot buy the following ring, even with a full wallet.
inline constexpr int LandItem=64;
enum class ShopResult : int { Bought,Placed,Stored,Already,Funds,Invalid,Stale,Locked,Expanded };
inline const char* ShopFeedback(ShopResult result)
{
    switch(result)
    {
    case ShopResult::Expanded:return "Land secured! Your new lots are ready to build on.";
    case ShopResult::Bought:return "Purchased! Your new item is ready.";
    case ShopResult::Placed:return "On display! Change its spot anytime.";
    case ShopResult::Stored:return "Back in your collection.";
    case ShopResult::Already:return "You already own this item.";
    case ShopResult::Funds:return "You need more currency for this item.";
    case ShopResult::Stale:return "Your collection changed. Choose the item again.";
    case ShopResult::Locked:return "Buy this decoration before placing it.";
    default:return "Choose a valid product or lawn spot.";
    }
}
// Regular products spend at spot -1. For land the spot holds the seen tier.
inline ShopResult Shop(Town& t,int item,int spot,int seenOwned,int seenDisplay)
{
    if (item==LandItem)
    {
        if (!Valid(t) || spot<0 || spot>=MaxExpansion) return ShopResult::Invalid;
        if (spot!=t.expansion || seenOwned!=t.shopOwned || seenDisplay!=t.shopDisplay) return ShopResult::Stale;
        return Expand(t,spot) ? ShopResult::Expanded : ShopResult::Funds;
    }
    if (item<0 || item>ShopItems || spot< -1 || spot>=ShopSpots || !Valid(t)) return ShopResult::Invalid;
    if (seenOwned!=t.shopOwned || seenDisplay!=t.shopDisplay) return ShopResult::Stale;
    if (spot==-1)
    {
        if (!item) return ShopResult::Invalid;
        if (Owned(t,item)) return ShopResult::Already;
        const int price=Product(item).price;
        int& wallet=item<=ShopServices ? t.donuts:t.tickets;
        if (wallet<price) return ShopResult::Funds;
        wallet-=price;
        t.shopOwned|=1<<(item-1);
        TodayDeposit(t);
        if (item>ShopServices)
        {
            for(int i=0;i<ShopSpots;++i) if (!Decor(t,i))
            {
                t.shopDisplay|=(item-ShopServices)<<(i*4);
                break;
            }
        }
        return ShopResult::Bought;
    }
    if (item && item<=ShopServices) return ShopResult::Invalid;
    if (item && !Owned(t,item)) return ShopResult::Locked;
    const int next=item ? item-ShopServices : 0;
    if (Decor(t,spot)==next) return ShopResult::Invalid;
    // Moving a displayed item swaps with the old occupant. Choosing an item
    // from inventory returns the previous occupant to the collection.
    for (int i=0;next && i<ShopSpots;++i) if (Decor(t,i)==next)
    {
        t.shopDisplay=(t.shopDisplay&~(15<<(i*4)))|(Decor(t,spot)<<(i*4));
        break;
    }
    t.shopDisplay=(t.shopDisplay&~(15<<(spot*4)))|(next<<(spot*4));
    return item ? ShopResult::Placed:ShopResult::Stored;
}
inline void ShopBot(Town& t,int seed)
{
    // Keep a training and booth reserve. Bots pay the same listed prices.
    if (seed<0 || !t.questStep || t.shopOwned==4095) return;
    const int first=int(Mix(std::uint32_t(seed))%ShopItems);
    for (int i=0;i<ShopItems;++i)
    {
        const int item=1+(first+i)%ShopItems;
        if (Owned(t,item)) continue;
        if ((item<=ShopServices ? t.donuts-6:t.tickets-45)<Product(item).price) continue;
        (void)Shop(t,item,-1,t.shopOwned,t.shopDisplay);
        return;
    }
}
