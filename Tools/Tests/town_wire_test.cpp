// Exercise the same bounded owner and visiting-town snapshots as the plugin.
#include "TownWire.h"
#include "DreamRaid.h"
#include <algorithm>
#include <array>
#include <cassert>
#include <cstdio>
#include <cstring>
#include <random>

namespace
{
using DreamTown::Town;
using TownWire::Packet;
using Bytes = std::array<int,DreamTown::FieldCount>;
Bytes Values(Town t)
{
    Bytes result{};
    int i=0;
    DreamTown::Fields(t,[&](int& n) { assert(i<DreamTown::FieldCount); result[i++]=n; });
    assert(i==DreamTown::FieldCount);
    return result;
}
void Reject(const std::uint8_t* data,int count)
{
    Town sentinel{};
    DreamTown::Start(sentinel,321);
    const auto before=Values(sentinel);
    assert(!TownWire::Decode(data,count,sentinel));
    assert(Values(sentinel)==before);
}
void CheckMidway()
{
    Town t{},decoded{};
    DreamTown::Start(t,5);
    Packet redacted,owner;
    assert(redacted.Encode(t) && redacted.data[0]==1 && redacted.size==70);
    assert(DreamTown::MidwayFinish(t,2,3100,3,18)==24);
    t.midPlays[1]=DreamTown::MaxCounter;
    t.midLevel[0]=3;
    assert(owner.Encode(t) && owner.data[0]==2 && owner.size>redacted.size);
    assert(TownWire::Decode(owner.data,owner.size,decoded) && Values(decoded)==Values(t));
    for (int n=0;n<owner.size;++n) Reject(owner.data,n);
    Reject(owner.data,owner.size+1);
    owner.data[0]=3; Reject(owner.data,owner.size);
    owner.data[0]=1; Reject(owner.data,owner.size);
    owner.data[0]=2;
    owner.data[owner.size-2]=4; Reject(owner.data,owner.size); // four stars
    DreamTown::ClearMidway(t);
    assert(!DreamTown::HasMidway(t) && owner.Encode(t));
    assert(owner.size==redacted.size && std::memcmp(owner.data,redacted.data,owner.size)==0);
    assert(TownWire::Decode(owner.data,owner.size,decoded) && !DreamTown::HasMidway(decoded));
    // A version 2 packet containing only default progress is noncanonical.
    owner.data[0]=2;
    DreamTown::MidwayFields(t,[&](int& v){ owner.data[owner.size++]=std::uint8_t(v); });
    Reject(owner.data,owner.size);
}
void CheckBadInput()
{
    Town t{};
    DreamTown::Start(t,321);
    t.cash=520;
    Packet p;
    assert(p.Encode(t));
    Reject(nullptr,p.size);
    Reject(p.data,-1);
    Reject(p.data,TownWire::Capacity+1);
    Reject(p.data,p.size+1);
    for (int n=0;n<p.size;++n) Reject(p.data,n);
    // The first field is the well-formed two-byte value 520.
    assert(t.cash==520 && p.data[1]==136 && p.data[2]==4);
    p.data[0]=0; Reject(p.data,p.size);
    p.data[0]=2; Reject(p.data,p.size);
    p.data[0]=1; p.data[2]=0; Reject(p.data,p.size); // overlong
    assert(p.Encode(t));
    p.data[4]=99; Reject(p.data,p.size); // bad lot kind
    assert(p.Encode(t));
    std::fill_n(p.data+1,5,std::uint8_t(255)); Reject(p.data,p.size);
    p.data[5]=8; Reject(p.data,p.size); // int overflow
    t.cash=-1;
    assert(!p.Encode(t) && p.size==0);
    DreamTown::Start(t,321);
    t.kind[12]=0;
    assert(!p.Encode(t) && p.size==0);
}
}

int main()
{
    CheckBadInput();
    CheckMidway();
    std::mt19937 rng(76);
    int rounds=0,peak=0,low=TownWire::Capacity,bytes=0;
    for (int id=1;id<=1000;++id)
    {
        Town a{},b{};
        DreamTown::Start(a,id);
        DreamTown::Start(b,id+1000);
        for (int j=0;j<12;++j)
        {
            DreamTown::Tick(a,j==9 ? 360 : 24);
            DreamTown::Tick(b,24);
            if (j!=9) DreamTown::Bot(a,id+j);
            DreamTown::Bot(b,id+j+60);
            if (j%4==0)
            {
                DreamRaid::State raid{};
                if (!DreamRaid::Begin(raid,a,b))
                {
                    while (DreamRaid::Active(raid))
                    {
                        assert(raid.tick<raid.limit);
                        DreamRaid::Bot(raid);
                        DreamRaid::Step(raid);
                    }
                    assert(!DreamRaid::Settle(raid,a,b).error);
                }
            }
            if (id%2)
            {
                DreamTown::MidwayFinish(a,j%3,j*461,j%4,j*6);
                DreamTown::MidwayBotShop(a,id+j);
            }
            if (id%3==0 && j<DreamTown::FamilyCourses)
            {
                if (id%5==0) DreamTown::TodayOpen(a,20500+j,true);
                if (id%7==0) a.tickets=DreamTown::MaxTickets;
                assert(DreamTown::FamilyFinish(a,j,(id+j)%3+1,id*(j+1),250+j*400)>0);
            }
            Town sample=j%4==0 ? b:a;
            // Mix old and new private packet variants without modifying the live towns.
            if (id%4!=0)
            {
                sample.questStep=1+(id*17+j)%26;
                if (sample.questStep==7) sample.questProgress=id%50;
                if (sample.questStep==21) sample.questProgress=id%100;
                if (sample.questStep==26 && id%3==1)
                {
                    sample.cash=DreamTown::MaxCash;
                    sample.tickets=DreamTown::MaxTickets;
                    sample.questCash=500;
                    sample.questTickets=50;
                }
            }
            Packet p;
            if (id%5!=0)
            {
                sample.shopOwned=4095;
                sample.shopDisplay=(id+j)%2 ? 0x731 : 0x852;
            }
            if (id%3!=0)
            {
                for (int level=0;level<DreamTown::ReelCount;++level)
                    if (rng()%3) sample.reelBest[level]=1+int(rng()%9000);
                if (sample.tickets==DreamTown::MaxTickets)
                    sample.reelPending=DreamTown::ReelTotal(sample)*DreamTown::ReelStarTickets;
            }
            assert(p.Encode(sample) && p.size<=TownWire::Capacity);
            Town restored{};
            assert(TownWire::Decode(p.data,p.size,restored));
            assert(Values(sample)==Values(restored));
            Packet q;
            assert(q.Encode(restored) && q.size==p.size && std::memcmp(p.data,q.data,p.size)==0);
            peak=std::max(peak,p.size); low=std::min(low,p.size);
            bytes+=p.size; ++rounds;
            Reject(p.data,p.size-1);
            if (id<5) for (int n=0;n<p.size;++n) Reject(p.data,n);
            p.data[rng()%p.size]^=static_cast<std::uint8_t>(1u<<(rng()%8));
            // A bit flip can yield another legal town. Any accepted payload
            // must be canonical and all rejected data must leave output intact.
            if (TownWire::Decode(p.data,p.size,restored))
            {
                assert(DreamTown::Valid(restored));
                assert(q.Encode(restored) && q.size==p.size && std::memcmp(p.data,q.data,p.size)==0);
            }
            else assert(Values(sample)==Values(restored));
        }
    }
    Town maxed{};
    DreamTown::Start(maxed,123);
    maxed.cash=DreamTown::MaxCash; maxed.donuts=DreamTown::MaxDonuts;
    maxed.raids=maxed.victories=maxed.holds=maxed.defeats=DreamTown::MaxCounter;
    maxed.tickets=DreamTown::MaxTickets; maxed.midCombo=DreamTown::MaxMidCombo;
    for (int i=0;i<DreamTown::MidwayGames;++i)
    {
        maxed.midLevel[i]=maxed.midStars[i]=3;
        maxed.midBest[i]=DreamTown::MaxMidScore;
        maxed.midPlays[i]=DreamTown::MaxCounter;
    }
    DreamTown::TodayOpen(maxed,DreamTown::TodayMaxDay,true);
    maxed.todayPending=DreamTown::TodayMaxDay*60;
    for (int i=0;i<DreamTown::FamilyCourses;++i)
        assert(DreamTown::FamilyFinish(maxed,i,3,DreamTown::FamilyMaxScore,DreamTown::FamilyMaxTicks)==30);
    maxed.shopOwned=4095; maxed.shopDisplay=0x876;
    maxed.questStep=26;
    maxed.questCash=500;
    maxed.questTickets=50;
    for (int& score:maxed.reelBest) score=DreamTown::ReelMaxScore;
    maxed.reelPending=DreamTown::ReelTotal(maxed)*DreamTown::ReelStarTickets;
    Packet edge;
    Town output{};
    assert(edge.Encode(maxed));
    assert(TownWire::Decode(edge.data,edge.size,output) && Values(output)==Values(maxed));
    std::printf("PASS %d town snapshot round trips, %.1f bytes mean, %d..%d bytes observed. "
                "Malformed inputs, truncation, field limits and mutation checks passed.\n",
                rounds,double(bytes)/rounds,low,peak);
}
