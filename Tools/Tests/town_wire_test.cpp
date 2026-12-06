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
            const Town& sample=j%4==0 ? b:a;
            Packet p;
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
    Packet edge;
    Town output{};
    assert(edge.Encode(maxed));
    assert(TownWire::Decode(edge.data,edge.size,output) && Values(output)==Values(maxed));
    std::printf("PASS %d town snapshot round trips, %.1f bytes mean, %d..%d bytes observed. "
                "Malformed inputs, truncation, field limits and mutation checks passed.\n",
                rounds,double(bytes)/rounds,low,peak);
}
