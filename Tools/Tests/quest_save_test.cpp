// Exercise the actual save visitors and only the host-to-owner town codec.
#include "TownWire.h"
#include <array>
#include <cassert>
#include <climits>
#include <cstdio>
#include <cstring>
#include <initializer_list>

namespace
{
using namespace DreamTown;
using Record=std::array<int,FieldCount>;
static_assert(FieldCount==243 && NightSaveFieldCount==150 && ReelSaveFieldCount==135 && StorySaveFieldCount==125 && FamilySaveFieldCount==119 && QuestFieldCount==4 && ShopFieldCount==2);

Record Store(Town t)
{
    Record data{};
    int at=0;
    Fields(t,[&](int& value){assert(at<FieldCount);data[at++]=value;});
    assert(at==FieldCount);
    return data;
}
bool Load(Town& out,const Record& data,int version=9,int count=FieldCount)
{
    return RestoreFields(out,version,count,[&](int i,int& value)
    {
        assert(i>=0 && i<count && i<FieldCount);
        value=data[i];
        return true;
    });
}
void Reject(const TownWire::Packet& packet,int length)
{
    Town out{};
    Start(out,789);
    out.questStep=3;
    const auto before=Store(out);
    assert(!TownWire::Decode(packet.data,length,out) && Store(out)==before);
}
void RoundTrip(const Town& original,int flags,int overhead)
{
    Town copy{};
    const auto record=Store(original);
    assert(Load(copy,record) && Store(copy)==record);
    assert(record[123]==original.shopOwned && record[124]==original.shopDisplay);
    TownWire::Packet packet,again,prior;
    assert(packet.Encode(original) && packet.data[0]==1+flags);
    assert(TownWire::Decode(packet.data,packet.size,copy) && Store(copy)==record);
    assert(again.Encode(copy) && packet.size==again.size && !std::memcmp(packet.data,again.data,packet.size));
    for (int i=0;i<packet.size;++i) Reject(packet,i);
    if (packet.size<TownWire::Capacity) Reject(packet,packet.size+1);
    // A public town keeps its display, while a pre-v6 fixture has neither feature.
    ClearQuests(copy);
    TownWire::Packet scout;
    assert(scout.Encode(copy) && scout.data[0]==1+(flags&23));
    Town visitor{};
    assert(TownWire::Decode(scout.data,scout.size,visitor) && !visitor.questStep &&
           visitor.shopOwned==original.shopOwned && visitor.shopDisplay==original.shopDisplay);
    copy.shopOwned=copy.shopDisplay=0;
    assert(prior.Encode(copy) && prior.data[0]==1+(flags&7));
    assert(prior.size+overhead==packet.size && !std::memcmp(packet.data+1,prior.data+1,prior.size-1));
    Town migrated{};
    assert(Load(migrated,record,5,FamilySaveFieldCount) && Store(migrated)==Store(copy));
    assert(!Load(migrated,record,5,FieldCount) && !Load(migrated,record,6,FamilySaveFieldCount));
    assert(Store(migrated)==Store(copy));
}
void Wire()
{
    // All combinations of midway, daily, family, campaign and shop flags.
    for (int flags=0;flags<8;++flags)
    {
        Town t{};Start(t,flags+20);
        if (flags&2) TodayOpen(t,20350,true);
        if (flags&4) assert(FamilyFinish(t,0,3,710,620)==30);
        t.tickets=(flags&1)?110:0;
        RoundTrip(t,flags,0);
        Town stocked=t;
        stocked.shopOwned=1; // only the first utility, no public trinkets
        RoundTrip(stocked,flags|16,2);
        stocked.shopOwned=4095;
        stocked.shopDisplay=0x861;
        RoundTrip(stocked,flags|16,4);
        stocked.questStep=7; stocked.questProgress=49;
        RoundTrip(stocked,flags|24,6);
        for (int i=1;i<=26;++i)
        {
            t.questStep=i;
            RoundTrip(t,flags|8,1);
        }
        t.questStep=7;
        t.questProgress=49;
        RoundTrip(t,flags|8,2);
        t.questProgress|=StoryNoPark|StoryNoTrip;
        RoundTrip(t,flags|8,3);
        t.questStep=21;
        t.questProgress=99;
        RoundTrip(t,flags|8,2);
        t.cash=MaxCash;
        t.questStep=26;t.questProgress=0;
        t.questCash=500;
        RoundTrip(t,flags|8,3);
        t.tickets=MaxTickets;
        t.questTickets=50;
        RoundTrip(t,flags|9,5);
        t.questCash=0;
        RoundTrip(t,flags|9,3);
    }
}
void Displays()
{
    Town t{};
    Start(t,44);
    t.shopOwned=4095;
    int accepted=0;
    for (int slots=0;slots<4096;++slots)
    {
        t.shopDisplay=slots;
        const int a=slots&15,b=(slots>>4)&15,c=slots>>8;
        const bool good=a<=8 && b<=8 && c<=8 && (!a || (a!=b && a!=c)) && (!b || b!=c);
        TownWire::Packet p;
        assert(ShopValid(t)==good && p.Encode(t)==good);
        if (!good) continue;
        ++accepted;
        Town out{};
        assert(TownWire::Decode(p.data,p.size,out) && out.shopDisplay==slots && out.shopOwned==4095);
        for (int item=1;item<=8;++item)
        {
            Town other=t;
            other.shopOwned&=~(1<<(item+3));
            assert(ShopValid(other)==(a!=item && b!=item && c!=item));
        }
    }
    assert(accepted==529); // 1 empty, 24 single, 168 double and 336 triple displays.
}
void CheckCorruption()
{
    Town t{}; Start(t,992);
    t.questStep=7; t.questProgress=49;
    TownWire::Packet p;
    assert(p.Encode(t));
    for (int n:{0,27,31,32,39,65,127})
    {
        auto q=p;
        q.data[q.size-2]=static_cast<unsigned char>(n);
        if (n==39) q.data[q.size-1]=0; // progress advertised but encoded as zero
        Reject(q,q.size);
    }
    auto q=p;
    q.data[0]=65; Reject(q,q.size);
    q=p; q.data[p.size-1]=50; Reject(q,q.size); // a finished goal must have advanced
    q=p; q.data[p.size-2]=0xA7; q.data[p.size-1]=2; q.data[q.size++]=1;
    Reject(q,q.size); // reserved header bits
    q=p; q.data[0]=1; Reject(q,q.size);
    q=p; q.data[p.size-2]=0xA7; q.data[p.size-1]=0; q.data[q.size++]=1;
    Reject(q,q.size); // overlong header
    const auto good=Store(t);
    for (int display:{9,0x111,0xE08,4096})
    {
        auto bad=good;
        bad[123]=4095;
        bad[124]=display;
        assert(!Load(t,bad) && Store(t)==good);
    }
    for (int owned:{0,1,15,4096})
    {
        auto bad=good;
        bad[123]=owned;
        bad[124]=1;
        assert(!Load(t,bad) && Store(t)==good);
    }
    auto emptyShop=p;
    emptyShop.data[0]+=16;
    emptyShop.data[emptyShop.size++]=0;
    emptyShop.data[emptyShop.size++]=0;
    Reject(emptyShop,emptyShop.size); // a zero,zero suffix must be absent
    emptyShop.data[emptyShop.size-1]=1;
    Reject(emptyShop,emptyShop.size); // unowned display
    emptyShop.data[emptyShop.size-2]=16;
    emptyShop.data[emptyShop.size-1]=17;
    Reject(emptyShop,emptyShop.size); // duplicate decoration
    assert(!Load(t,good,6,123) && !Load(t,good,6,124));
    assert(good[119]==7 && good[120]==49 && !good[121] && !good[122]);
    for (int i=119;i<FieldCount;++i)
    {
        for (int bad:{INT_MIN,-1,INT_MAX})
        {
            auto data=good;
            data[i]=bad;
            assert(!Load(t,data) && Store(t)==good);
        }
    }
    for (int step:{0,1,26,27})
    {
        auto bad=good;
        bad[119]=step;
        assert(!Load(t,bad) && Store(t)==good);
    }
    for (int i:{121,122})
    {
        auto bad=good;
        bad[i]=1; // deferred rewards may only exist when the wallet is full
        assert(!Load(t,bad) && Store(t)==good);
    }
}
void ReelSnapshots()
{
    static_assert(ReelCount==9 && ReelFieldCount==10);
    // The level mask is sparse. Every order of completion is legal, with all
    // combinations of park, daily, family, quest and shop state.
    for (int flags=0;flags<32;++flags)
    {
        Town base{};
        Start(base,flags+1);
        if (flags&2) TodayOpen(base,20900,true);
        if (flags&4) assert(FamilyFinish(base,0,2,2600,470)==20);
        if (flags&8) { base.questStep=7; base.questProgress=14; }
        if (flags&16) { base.shopOwned=0xfff; base.shopDisplay=0x378; }
        base.tickets=(flags&1) ? MaxTickets : 0;
        TownWire::Packet prefix;
        assert(prefix.Encode(base) && prefix.data[0]==1+flags);
        for (int mask=0;mask<(1<<ReelCount);++mask)
        {
            Town owner=base;
            int payload=0;
            for (int i=0;i<ReelCount;++i)
            {
                if (!(mask&(1<<i))) continue;
                owner.reelBest[i]=i==0 ? 1 : i==8 ? ReelMaxScore : 1000+i;
                payload+=i==0 ? 1 : i==8 ? 3 : 2;
            }
            if (flags&1) owner.reelPending=ReelTotal(owner)*ReelStarTickets;
            const int packed=(owner.reelPending<<ReelCount)|mask;
            if (packed) payload+=packed<128 ? 1 : packed<16384 ? 2 : 3;
            const Record full=Store(owner);
            for (int i=0;i<ReelCount;++i) assert(full[125+i]==owner.reelBest[i]);
            assert(full[134]==owner.reelPending);
            Town copy{};
            assert(Load(copy,full) && Store(copy)==full);
            TownWire::Packet packet,again;
            assert(packet.Encode(owner) && packet.size==prefix.size+payload);
            assert(packet.data[0]==prefix.data[0]+(mask ? 32 : 0));
            assert(!std::memcmp(prefix.data+1,packet.data+1,prefix.size-1));
            assert(TownWire::Decode(packet.data,packet.size,copy) && Store(copy)==full);
            assert(again.Encode(copy) && packet.size==again.size && !std::memcmp(packet.data,again.data,packet.size));
            for (int n=prefix.size;n<packet.size;++n) Reject(packet,n);
            Reject(packet,packet.size+1);
            ClearReels(copy);
            assert(again.Encode(copy) && again.size==prefix.size && !std::memcmp(again.data,prefix.data,again.size));
            assert(Load(copy,full,6,125) && Store(copy)==Store(base));
            assert(!Load(copy,full,6,FieldCount) && !Load(copy,full,7,125) && Store(copy)==Store(base));
        }
    }
    Town t{};
    Start(t,5);
    TownWire::Packet p;
    assert(p.Encode(t));
    p.data[0]+=32;
    const auto badSuffix=[&](std::initializer_list<int> suffix)
    {
        auto bad=p;
        for (int n:suffix) bad.data[bad.size++]=static_cast<unsigned char>(n);
        Reject(bad,bad.size);
    };
    badSuffix({0});                 // Missing mask
    badSuffix({0x80,4});            // Held tickets without a score
    badSuffix({1,0});               // Present but unplayed
    badSuffix({0x81,0,1});          // Overlong mask
    badSuffix({1,0x81,0});          // Overlong score
    badSuffix({3,1});               // Missing a score
    badSuffix({1,1,2});             // Extra score
    badSuffix({0x81,4,1});          // Held with room in wallet
    badSuffix({1,0xc1,0x84,0x3d});  // 1,000,001
    t.tickets=MaxTickets;
    for (int i=0;i<ReelCount;++i) t.reelBest[i]=ReelMaxScore;
    for (int pending=0;pending<=ReelCount*3*ReelStarTickets;++pending)
    {
        t.reelPending=pending;
        Town copy{};
        assert(p.Encode(t) && TownWire::Decode(p.data,p.size,copy) && Store(t)==Store(copy));
    }
    ++t.reelPending;
    Town out{};
    assert(!p.Encode(t) && !Load(out,Store(t)));
}
}
int main()
{
    Wire();
    Displays();
    CheckCorruption();
    ReelSnapshots();
    std::puts("PASS all 64 pre-event town packet flag sets, 512 Dream Reels masks, 4096 shop displays, quest steps 1 through 26, old snapshot prefixes, held rewards, malformed data and migrations from 119 and 125 to 243 fields.");
}
