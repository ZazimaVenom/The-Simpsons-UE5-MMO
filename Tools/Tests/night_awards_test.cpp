// Published After Dark scores are receipts. Exercise the same visitors and
// codec used by the account host, bot JSON and redacted visiting towns.
#include "TownWire.h"
#include <array>
#include <cassert>
#include <climits>
#include <cstdio>
#include <cstring>

namespace
{
using namespace DreamTown;
using Record=std::array<int,FieldCount>;
static_assert(ReelSaveFieldCount==135 && FieldCount==243 && NightSaveFieldCount==150 && NightFieldCount==15);
Record Save(Town t)
{
    Record r{};
    int n=0;
    Fields(t,[&](int& v){assert(n<FieldCount);r[n++]=v;});
    assert(n==FieldCount);
    return r;
}
bool Load(Town& t,const Record& r,int format=9,int n=FieldCount)
{
    return RestoreFields(t,format,n,[&](int i,int& v){assert(i>=0 && i<n);v=r[i];return true;});
}
void Rewards()
{
    Town t{};
    Start(t,721);
    const auto initial=Save(t);
    for (int game:{INT_MIN,-1,AfterDark::Games,INT_MAX})
        assert(NightFinish(t,game,0)==-1 && Save(t)==initial);
    for (int score:{INT_MIN,-1,AfterDark::MaxScore+1,INT_MAX})
        assert(NightFinish(t,0,score)==-1 && Save(t)==initial);
    const int pay=Income(t),crew=Capacity(t);
    int total=0;
    for (int g=0;g<AfterDark::Games;++g)
    {
        assert(NightFinish(t,g,0)==0 && t.nightPlays[g]==1 && !t.nightBest[g]);
        for (int star=1;star<=3;++star)
        {
            const int target=AfterDark::Target(g,star);
            assert(NightFinish(t,g,target-1)==0);
            ++total;
            const int award=8+(total==18?25:0)+(total==21?50:0);
            assert(NightFinish(t,g,target)==award && NightTotal(t)==total);
            assert(NightFinish(t,g,target+1)==0 && NightFinish(t,g,target)==0);
            assert(t.nightBest[g]==target+1 && t.nightPlays[g]==1+4*star);
            assert(Income(t)==pay+(total>=6?5:0) && Capacity(t)==crew+(total>=12?1:0));
            assert(Valid(t));
        }
    }
    assert(t.tickets==243 && !t.nightPending);
    t.nightPlays[0]=MaxCounter;
    assert(NightFinish(t,0,AfterDark::MaxScore)==0 && t.nightPlays[0]==MaxCounter);
    t.bank=t.clock=0;
    Tick(t,Payday);
    assert(t.bank==pay+5);
    t.crew[0]=crew-t.crew[1]-t.crew[2];
    assert(Reserved(t)==crew && Act(t,5,0,0)==Ok && Reserved(t)==crew+1);
    Tick(t,25);
    assert(Total(t)==crew+1 && Act(t,5,0,0)==FullCrew);
    Town copy{};
    assert(Load(copy,Save(t)) && Save(copy)==Save(t));
    assert(NightFinish(copy,6,AfterDark::MaxScore)==0 && copy.tickets==243);
    // Private records disappear on scout. A deployed bonus defender remains.
    ClearMidway(copy);
    ClearNight(copy);
    assert(Valid(copy) && copy.nightScoutSeat && !NightTotal(copy) && !copy.nightPending);
    for (int plays:copy.nightPlays) assert(!plays);
    TownWire::Packet scout{};
    Town view{};
    assert(scout.Encode(copy) && scout.data[0]==65 && !scout.data[scout.size-1]);
    assert(TownWire::Decode(scout.data,scout.size,view) && view.nightScoutSeat && Valid(view));
    assert(Total(view)==Total(t) && !Load(view,Save(copy))); // scout marker cannot enter a save
    assert(NightFinish(view,0,100)==-1);
    --t.crew[0];
    ClearMidway(t);
    ClearNight(t);
    assert(!t.nightScoutSeat && scout.Encode(t) && scout.data[0]==1);
}
void Held()
{
    Town t{};
    Start(t,2);
    t.tickets=MaxTickets-3;
    for (int g=6;g>=0;--g)
        assert(NightFinish(t,g,AfterDark::MaxScore)==24+(g==1?25:0)+(g==0?50:0));
    assert(t.nightPending==240 && TodayBalance(t)==MaxTickets+240);
    assert(Shop(t,5,-1,0,0)==ShopResult::Bought && t.tickets==MaxTickets && t.nightPending==225);
    assert(Shop(t,5,-1,0,0)==ShopResult::Stale && t.nightPending==225);
    assert(MidwayTrade(t,0)==Ok && TodayBalance(t)==MaxTickets+195);
    assert(ReelFinish(t,0,ReelGoal(0,3))==15 && t.reelPending==15);
    assert(MidwayTrade(t,0)==Ok && t.nightPending==180 && !t.reelPending);
    Town loaded{};
    assert(Load(loaded,Save(t)) && loaded.nightPending==180 && Save(t)==Save(loaded));
    assert(NightFinish(loaded,2,AfterDark::MaxScore)==0 && loaded.nightPending==180);
    loaded.tickets-=181;
    TodayDeposit(loaded);
    assert(loaded.tickets==MaxTickets-1 && !loaded.nightPending && Valid(loaded));
    const auto r=Save(t);
    auto bad=r;
    bad[149]=244;
    assert(!Load(loaded,bad));
    bad=r;bad[142]=0;
    assert(!Load(loaded,bad));
    bad=r;bad[135]=AfterDark::MaxScore+1;
    assert(!Load(loaded,bad));
    assert(!Load(loaded,r,7,150) && !Load(loaded,r,8,135));
    assert(Load(loaded,r,7,135) && !NightTotal(loaded) && !loaded.nightPending && loaded.reelBest[0]==r[125]);
}
void Snapshots()
{
    for (int flags=0;flags<64;++flags)
    {
        Town base{};
        Start(base,flags+12);
        if (flags&2) TodayOpen(base,20900,true);
        if (flags&4) assert(FamilyFinish(base,0,2,2600,470)==20);
        if (flags&8) { base.questStep=7; base.questProgress=14; }
        if (flags&16) { base.shopOwned=0xfff; base.shopDisplay=0x378; }
        if (flags&32) base.reelBest[5]=7510;
        base.tickets=(flags&1) ? MaxTickets : 0;
        TownWire::Packet original;
        assert(original.Encode(base) && original.data[0]==1+flags);
        for (int mask=0;mask<=TownWire::NightMask;++mask)
        {
            Town t=base;
            for (int g=0;g<AfterDark::Games;++g)
            {
                if (!(mask&(1<<g))) continue;
                t.nightBest[g]=g==0?0:g==6?AfterDark::MaxScore:AfterDark::Target(g,g%3+1);
                t.nightPlays[g]=g==6?MaxCounter:1+g;
            }
            if (flags&1) t.nightPending=NightTickets(NightTotal(t));
            TownWire::Packet p,q;
            assert(p.Encode(t) && p.data[0]==1+flags+(mask?64:0));
            assert(!std::memcmp(p.data+1,original.data+1,original.size-1));
            Town decoded{};
            const auto before=Save(t);
            assert(TownWire::Decode(p.data,p.size,decoded) && Save(decoded)==before);
            assert(q.Encode(decoded) && p.size==q.size && !std::memcmp(q.data,p.data,p.size));
            for (int n=original.size;n<p.size;++n)
                assert(!TownWire::Decode(p.data,n,decoded) && Save(decoded)==before);
            assert(!TownWire::Decode(p.data,p.size+1,decoded) && Save(decoded)==before);
            ClearNight(decoded);
            assert(q.Encode(decoded) && q.size==original.size && !std::memcmp(q.data,original.data,q.size));
        }
    }
    Town t{};
    Start(t,5);
    TownWire::Packet p;
    assert(p.Encode(t));
    p.data[0]+=64;
    const auto reject=[&](std::initializer_list<int> suffix)
    {
        auto bad=p;
        for (int n:suffix) bad.data[bad.size++]=static_cast<unsigned char>(n);
        Town out{};
        assert(!TownWire::Decode(bad.data,bad.size,out));
    };
    reject({0});                  // Unneeded scout marker
    reject({0x80,1});             // Held balance without records
    reject({1,1,0});              // No plays
    reject({0x81,0,0,1});         // Overlong header
    reject({0x81,1,0,1});         // Unbacked pending ticket
    reject({1,0xa0,0x8d,6,1});    // 100,000
}
}
int main()
{
    Rewards();
    Held();
    Snapshots();
    std::puts("PASS After Dark 21 stars, 243 tickets, permanent perks, scout privacy, 128 packet flag sets, 128 play masks and v7 migration.");
}
