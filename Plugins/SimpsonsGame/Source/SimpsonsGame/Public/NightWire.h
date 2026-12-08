#pragma once

#include "NightSim.h"
#include "MidwayWire.h"
#include <cstdint>

// Each frame stands alone. Only the current player receives it. The shared
// Midway RPC carries the round number and reliable settlement separately.
namespace NightWire
{
inline constexpr std::uint8_t Version=0x4e;
inline constexpr int Slots=24, Base=7, Capacity=Base+3*(6+Slots);
static_assert(AfterDark::Games==7 && AfterDark::Hz==DreamMidway::Hz &&
              AfterDark::MaxScore<=99999 && Version!=MidwayWire::Version);
static_assert(sizeof(AfterDark::State{}.data)/sizeof(int)==Slots);

struct Packet
{
    std::uint8_t data[Capacity]{};
    int size=0;

    bool Encode(const AfterDark::State& s)
    {
        size=0;
        if (!AfterDark::Valid(s) || unsigned(s.flash)>7 || unsigned(s.feedback)>2) return false;
        data[0]=Version;
        data[1]=std::uint8_t(s.game | (s.flash<<3) | (s.feedback<<6));
        data[2]=data[3]=data[4]=0;
        int pos=5;
        const auto Put=[&](int value)
        {
            if (unsigned(value)>99999u) return false;
            while (value>=128)
            {
                data[pos++]=std::uint8_t((value&127)|128);
                value>>=7;
            }
            data[pos++]=std::uint8_t(value);
            return true;
        };
        if (!Put(s.tick) || !Put(s.score) || !Put(s.hits) || !Put(s.misses) ||
            !Put(s.combo) || !Put(s.bestCombo)) return false;
        for (int i=0;i<Slots;++i)
        {
            if (!s.data[i]) continue;
            data[2+i/8]|=std::uint8_t(1u<<(i%8));
            if (unsigned(s.data[i])>65535u || !Put(s.data[i])) return false;
        }
        MidwayWire::Detail::Put16(data+pos,MidwayWire::Detail::Checksum(data,pos));
        size=pos+2;
        return true;
    }
};

inline bool Decode(const std::uint8_t* data,int count,AfterDark::State& out)
{
    if (!data || count<Base+6 || count>Capacity || data[0]!=Version ||
        MidwayWire::Detail::Checksum(data,count-2)!=MidwayWire::Detail::Get16(data+count-2)) return false;
    AfterDark::State next{};
    next.game=data[1]&7;
    next.flash=(data[1]>>3)&7;
    next.feedback=data[1]>>6;
    int pos=5;
    const auto Get=[&](int& value)
    {
        value=0;
        for (int shift=0;shift<=14 && pos<count-2;shift+=7)
        {
            const int b=data[pos++];
            value|=(b&127)<<shift;
            if (!(b&128)) return (!shift || b) && value<=99999;
        }
        return false;
    };
    if (!Get(next.tick) || !Get(next.score) || !Get(next.hits) || !Get(next.misses) ||
        !Get(next.combo) || !Get(next.bestCombo)) return false;
    for (int i=0;i<Slots;++i)
        if ((data[2+i/8] & (1u<<(i%8))) &&
            (!Get(next.data[i]) || next.data[i]<1 || next.data[i]>65535)) return false;
    if (pos!=count-2 || !AfterDark::Valid(next)) return false;
    out=next;
    return true;
}
}
