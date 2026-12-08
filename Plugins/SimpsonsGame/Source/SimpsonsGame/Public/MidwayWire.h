#pragma once

#include "DreamMidway.h"
#include <cstdint>

// Complete, player-only frames. Any packet can follow a drop or a pause.
// Only visible state crosses the wire. Seeds, future spawns and action locks
// remain on the host. The enclosing RPC carries the run ID and any payout.
namespace MidwayWire
{
inline constexpr int Version=1, BaseBytes=12, Capacity=BaseBytes+2*DreamMidway::MaxObjects;
static_assert(DreamMidway::Games==3 && DreamMidway::Lanes==3 &&
              DreamMidway::Duration<1024 && DreamMidway::MaxScore<131072 &&
              DreamMidway::MaxObjects<16 && DreamMidway::Gold==7);

namespace Detail
{
// CRC-16/CCITT-FALSE catches accidental damage to the header and objects.
inline std::uint16_t Checksum(const std::uint8_t* data,int count)
{
    unsigned crc=0xffffu;
    for (int i=0;i<count;++i)
    {
        crc^=unsigned(data[i])<<8;
        for (int bit=0;bit<8;++bit)
            crc=((crc<<1)^((crc&0x8000u)?0x1021u:0u))&0xffffu;
    }
    return std::uint16_t(crc);
}
inline void Put16(std::uint8_t* dest,unsigned value)
{
    dest[0]=std::uint8_t(value);
    dest[1]=std::uint8_t(value>>8);
}
inline unsigned Get16(const std::uint8_t* src)
{
    return unsigned(src[0]) | (unsigned(src[1])<<8);
}
}

struct Packet
{
    std::uint8_t data[Capacity]{};
    int size=0;
    bool Encode(const DreamMidway::State& s)
    {
        size=0;
        if (!DreamMidway::Valid(s)) return false;
        data[0]=Version;
        Detail::Put16(data+1,unsigned(s.tick | (s.game<<10) | (s.count<<12)));
        Detail::Put16(data+3,unsigned(s.score));
        data[5]=std::uint8_t((s.score>>16) | (s.lane<<1) | (s.armed<<3) |
                            ((s.feedbackLane+1)<<4) | (s.feedback<<6));
        data[6]=std::uint8_t(s.misses);
        // 6 bits for each streak statistic, 3 bits for the flash timer.
        // The three high bits are reserved and must be zero.
        const unsigned streak=unsigned(s.hits | (s.combo<<6) | (s.bestCombo<<12) | (s.flash<<18));
        Detail::Put16(data+7,streak);
        data[9]=std::uint8_t(streak>>16);
        for (int i=0;i<s.count;++i)
        {
            const auto& o=s.objects[i];
            // 3-bit sprite, 2-bit lane, 6-bit age, 5-bit lifetime offset.
            const unsigned item=unsigned(o.kind | (o.lane<<3) | (o.age<<5) | ((o.life-14)<<11));
            Detail::Put16(data+10+2*i,item);
        }
        size=BaseBytes+2*s.count;
        Detail::Put16(data+size-2,Detail::Checksum(data,size-2));
        return true;
    }
};

inline bool Decode(const std::uint8_t* data,int count,DreamMidway::State& out)
{
    if (!data || count<BaseBytes || count>Capacity || data[0]!=Version || (data[9]&0xe0u))
        return false;
    const unsigned header=Detail::Get16(data+1);
    const int objects=int(header>>12);
    if (count!=BaseBytes+2*objects ||
        Detail::Checksum(data,count-2)!=Detail::Get16(data+count-2)) return false;

    DreamMidway::State next{};
    next.tick=int(header&1023u);
    next.game=int((header>>10)&3u);
    next.count=objects;
    next.score=int(Detail::Get16(data+3)) | ((data[5]&1)<<16);
    next.lane=(data[5]>>1)&3;
    next.armed=(data[5]>>3)&1;
    next.feedbackLane=((data[5]>>4)&3)-1;
    next.feedback=data[5]>>6;
    next.misses=data[6];
    const unsigned streak=Detail::Get16(data+7) | (unsigned(data[9])<<16);
    next.hits=int(streak&63u);
    next.combo=int((streak>>6)&63u);
    next.bestCombo=int((streak>>12)&63u);
    next.flash=int(streak>>18);
    for (int i=0;i<objects;++i)
    {
        const unsigned item=Detail::Get16(data+10+2*i);
        auto& o=next.objects[i];
        o.kind=int(item&7u);
        o.lane=int((item>>3)&3u);
        o.age=int((item>>5)&63u);
        o.life=14+int(item>>11);
    }
    if (!DreamMidway::Valid(next)) return false;
    out=next;
    return true;
}
} // namespace MidwayWire
