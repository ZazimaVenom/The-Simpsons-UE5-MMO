#pragma once
#include "DreamTown.h"
#include <cstdint>

// Unsigned, bounded LEB128 snapshots. These are never accepted as server commands.
namespace TownWire
{
constexpr int Capacity=1+DreamTown::FieldCount*5;
struct Packet
{
    std::uint8_t data[Capacity]{};
    int size=0;
    bool Encode(DreamTown::Town t)
    {
        size=0;
        if (!DreamTown::Valid(t)) return false;
        data[size++]=1;
        int count=0;
        DreamTown::Fields(t,[&](int& v)
        {
            ++count;
            if (count>DreamTown::FieldCount) return;
            std::uint32_t n=std::uint32_t(v);
            while (n>=128) { data[size++]=std::uint8_t(n|128); n>>=7; }
            data[size++]=std::uint8_t(n);
        });
        return count==DreamTown::FieldCount;
    }
};
inline bool Decode(const std::uint8_t* data,int size,DreamTown::Town& out)
{
    if (!data || size<1+DreamTown::FieldCount || size>Capacity || data[0]!=1) return false;
    int pos=1;
    bool ok=true;
    DreamTown::Town t{};
    DreamTown::Fields(t,[&](int& v)
    {
        std::uint32_t n=0;
        for (int i=0;i<5;++i)
        {
            if (!ok || pos>=size) { ok=false; return; }
            const auto b=data[pos++];
            if ((i==4 && b>7) || (i>0 && !b)) { ok=false; return; }
            n|=std::uint32_t(b&127)<<(i*7);
            if (!(b&128)) { v=int(n); return; }
        }
        ok=false;
    });
    if (!ok || pos!=size || !DreamTown::Valid(t)) return false;
    out=t;
    return true;
}
}
