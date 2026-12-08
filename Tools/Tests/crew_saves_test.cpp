// Production account/bot field visitors and town packets across the survey tiers.
#include "TownWire.h"
#include <array>
#include <cassert>
#include <climits>
#include <cstdio>
#include <cstring>

namespace
{
using namespace DreamTown;
static_assert(Roles==10 && FieldCount==243 && NightSaveFieldCount==150 && CrewSaveFieldCount==164);
using Record=std::array<int,FieldCount>;
Record Saved(Town t)
{
    Record r{};
    int n=0;
    Fields(t,[&](int& v){ assert(n<FieldCount);r[n++]=v; });
    assert(n==FieldCount);
    return r;
}
bool Restore(Town& t,const Record& r,int version=9,int length=FieldCount)
{
    return RestoreFields(t,version,length,[&](int i,int& v){ assert(i>=0 && i<length);v=r[i];return true; });
}
Town Fixture(int flags)
{
    Town t{};
    Start(t,85);
    for (int i=0;i<Plots;++i)
    {
        t.kind[i]=i==12 ? 1 : 2+i%8;
        t.level[i]=3;
    }
    if (flags&2) TodayOpen(t,20922,true);
    if (flags&4) assert(FamilyFinish(t,0,3,2600,1500)==30);
    if (flags&8) { t.questStep=7; t.questProgress=32; }
    if (flags&16) { t.shopOwned=0xfff; t.shopDisplay=0x378; }
    if (flags&32) t.reelBest[3]=3520;
    if (flags&64) { t.nightPlays[1]=12;t.nightBest[1]=4300; }
    t.tickets=flags&1?MaxTickets:0;
    assert(Valid(t));
    return t;
}
void BadPacket(const TownWire::Packet& bytes,int length)
{
    Town sentinel=Fixture(127);
    const auto before=Saved(sentinel);
    assert(!TownWire::Decode(bytes.data,length,sentinel) && Saved(sentinel)==before);
}
void AcrossTiers()
{
    int cases=0,peak=0;
    for (int flags=0;flags<128;++flags)
    {
        auto base=Fixture(flags);
        TownWire::Packet old;
        assert(old.Encode(base) && old.data[0]==flags+1);
        auto prefix=Saved(base);
        for (int expansion=0;expansion<=MaxExpansion;++expansion)
        for (int mask=0;mask<=TownWire::ExtraRoleMask;++mask)
        {
            Town t=base;
            t.expansion=expansion;
            for (int r=LegacyRoles;r<Roles;++r)
                if ((mask>>(r-LegacyRoles))&1)
                {
                    t.crew[r]=1;
                    if ((flags+r)%3==0) t.training[r]=1+r;
                }
            if (expansion && mask)
                for (int p=Plots;p<Lots(t);++p)
                    if (p==Lots(t)-1 || (p+flags)%3==0)
                    {
                        t.kind[p]=2+(p+flags)%8;
                        t.level[p]=1+p%3;
                    }
            assert(Valid(t));
            auto record=Saved(t);
            for (int n=0;n<NightSaveFieldCount;++n) assert(record[n]==prefix[n]);
            assert(record[164]==expansion);
            for (int r=3;r<10;++r)
                assert(record[150+r-3]==t.crew[r] && record[157+r-3]==t.training[r]);
            for (int p=Plots;p<MaxPlots;++p)
                assert(record[165+p-Plots]==t.kind[p] && record[204+p-Plots]==t.level[p]);
            Town restored;
            assert(Restore(restored,record) && Saved(restored)==record);
            assert(Restore(restored,record,8,150) && Saved(restored)==prefix);
            TownWire::Packet wire,again;
            assert(wire.Encode(t));
            assert(wire.data[0]==((flags+1+((expansion || mask)?128:0))&255));
            assert(!std::memcmp(old.data+1,wire.data+1,old.size-1));
            if (!mask) assert(wire.size==old.size+(expansion?1:0));
            assert(TownWire::Decode(wire.data,wire.size,restored) && Saved(restored)==record);
            assert(again.Encode(restored) && again.size==wire.size && !std::memcmp(again.data,wire.data,wire.size));
            if (wire.size>peak) peak=wire.size;
            if (flags==127 && mask==127)
                for (int n=0;n<wire.size;++n) BadPacket(wire,n);
            ++cases;
        }
    }
    std::printf("PASS %d owner snapshots, 256 header values, all 128 extra crew masks, four town sizes, v8 prefix, %d bytes peak in sample.\n",cases,peak);
}
void OuterAndPrivate()
{
    Town t=Fixture(127);
    t.expansion=3;
    t.kind[12]=4;
    for (int p=Plots;p<MaxPlots;++p) { t.kind[p]=p==63?1:5; t.level[p]=3; }
    for (int r=0;r<Roles;++r)
    {
        t.crew[r]=r+1;
        t.training[r]=1+r;
    }
    t.crew[0]+=Capacity(t)-Reserved(t);
    assert(HQ(t)==63 && Valid(t));
    Town copy;
    const auto record=Saved(t);
    assert(Restore(copy,record) && Saved(copy)==record);
    TownWire::Packet wire;
    assert(wire.Encode(t) && wire.data[0]==0 && TownWire::Decode(wire.data,wire.size,copy));
    assert(HQ(copy)==63 && Saved(copy)==record);
    Tick(copy,25);
    assert(Total(copy)==Capacity(copy));
    for (int r=0;r<Roles;++r) assert(copy.crew[r]==t.crew[r]+1 && !copy.training[r]);
    for (int e=0;e<3;++e)
    {
        auto cut=record;
        cut[164]=e;
        assert(!Restore(copy,cut));
    }
    for (int i=150;i<FieldCount;++i)
        for(int invalid:{-1,INT_MAX})
        {
            auto bad=record;
            bad[i]=invalid;
            assert(!Restore(copy,bad));
        }
    ClearMidway(t);ClearFamily(t);ClearQuests(t);ClearReels(t);ClearNight(t);
    TodayFields(t,[](int& value){ value=0; });
    for (int& timer:t.training) timer=0;
    assert(wire.Encode(t) && TownWire::Decode(wire.data,wire.size,copy) && Saved(t)==Saved(copy));
    assert(copy.kind[63]==1 && copy.crew[9]==10 && !copy.training[9] && !NightTotal(copy));
    assert(copy.shopDisplay==0x378 && !copy.questStep && !copy.todayDay && !copy.tickets);
    for (int i=0;i<FieldCount;++i) assert(!Restore(copy,record,9,i));
    assert(!Restore(copy,record,10,FieldCount));
    std::puts("PASS 64 occupied lots, outer headquarters, ten parallel timers, scout privacy, malformed saves and failed downgrades.");
}
void InvalidWire()
{
    Town base=Fixture(0);
    TownWire::Packet p;
    assert(p.Encode(base) && p.data[0]==1);
    p.data[0]=129;
    const auto reject=[&](std::initializer_list<int> suffix)
    {
        auto bad=p;
        for(int v:suffix) bad.data[bad.size++]=std::uint8_t(v);
        BadPacket(bad,bad.size);
    };
    reject({0}); // empty suffix
    reject({4}); // occupancy without survey
    reject({5,0,0}); // occupancy group with no buildings
    reject({5,0,16,33}); // building beyond purchased lots
    reject({5,0,1,32}); // zero kind
    reject({5,0,1,2}); // zero level
    reject({5,0,1,33}); // second house
    reject({5,0,1,63}); // unknown building
    reject({8,0}); // empty masked role
    reject({8,128,52}); // 26s timer
    reject({8,161,1}); // 161 crew in one role
    reject({128,8,1}); // eighth new role
    reject({129,0}); // overlong survey header
    reject({1,0}); // trailing data
    std::puts("PASS extended town packet bounds, empty masks, unpurchased lots, invalid crew and noncanonical suffixes.");
}
}
int main()
{
    AcrossTiers();
    OuterAndPrivate();
    InvalidWire();
}
