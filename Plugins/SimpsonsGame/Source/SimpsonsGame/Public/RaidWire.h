#pragma once
#include "DreamRaid.h"
#include <cstdint>
#include <cstring>
#include <type_traits>

// Independent, server-to-client spectator frames. Decoding one requires no
// prior frame, even if intermediate packets were dropped. Only the host runs
// the live simulation. These bytes never stand for a command or a save.
namespace RaidWire
{
inline constexpr int Version=2, Capacity=320;
static_assert(DreamTown::Plots==25 && DreamTown::Roles==3 &&
              DreamRaid::MaxUnits==12 && DreamRaid::MaxGuards==4 &&
              DreamTown::Kinds<=15 && DreamTown::MaxLevel<=3);
static_assert(65+43*DreamTown::Plots+56*(DreamRaid::MaxUnits+DreamRaid::MaxGuards)+16<=8*Capacity);

namespace Detail
{
// Frame checksum detects accidental damage. It is not authentication.
inline std::uint16_t Checksum(const std::uint8_t* data,int size)
{
    unsigned crc=0xffffu;
    for (int i=0;i<size;++i)
    {
        crc^=unsigned(data[i])<<8;
        for (int bit=0;bit<8;++bit)
            crc=((crc<<1)^((crc&0x8000u)?0x1021u:0u))&0xffffu;
    }
    return static_cast<std::uint16_t>(crc);
}

template<bool Writing> struct Bits
{
    using Byte=std::conditional_t<Writing,std::uint8_t,const std::uint8_t>;
    Byte* data;
    int end;
    int pos=8; // first byte is the version
    bool ok=true;

    int Value(int value,int width)
    {
        if (!ok || pos+width>end || (Writing && (value<0 || value>=(1<<width))))
        { ok=false; return 0; }
        unsigned out=0;
        for (int offset=0;offset<width;)
        {
            const int shift=pos&7;
            const int take=DreamTown::MinI(width-offset,8-shift);
            const unsigned mask=(1u<<take)-1u;
            if constexpr (Writing)
                data[pos/8]|=std::uint8_t(((unsigned(value)>>offset)&mask)<<shift);
            else
                out|=((unsigned(data[pos/8])>>shift)&mask)<<offset;
            pos+=take; offset+=take;
        }
        return Writing ? value : int(out);
    }
    int Bytes() const { return (pos+7)/8; }
};

inline bool ValidUnit(const DreamRaid::Unit& u,int targets)
{
    return u.x>=-1.f && u.x<=5.f && u.y>=-1.f && u.y<=5.f &&
        DreamTown::IsRole(u.role) && u.maxHp>0 && u.maxHp<=255 && u.hp>=0 && u.hp<=u.maxHp &&
        u.target>=-1 && u.target<targets && u.cd>=0 && u.cd<=30 &&
        u.flash>=0 && u.flash<=5 && u.swing>=0 && u.swing<=5;
}

inline bool Valid(const DreamRaid::State& s)
{
    if (s.phase<DreamRaid::Playing || s.phase>DreamRaid::Retreat ||
        s.limit<600 || s.limit>1200 || s.tick<0 || s.tick>s.limit ||
        s.sent<0 || s.sent>DreamRaid::MaxUnits || s.guards<0 || s.guards>DreamRaid::MaxGuards ||
        s.focus< -1 || s.focus>=DreamTown::Plots || s.rally<0 || s.rally>100) return false;
    int total=0,broken=0,homes=0;
    for (int i=0;i<DreamTown::Plots;++i)
    {
        if (!s.kind[i])
        {
            if (s.level[i] || s.hp[i] || s.maxHp[i] || s.flash[i] || s.swing[i] || s.cd[i] || s.aim[i]!=-1) return false;
            continue;
        }
        if (s.kind[i]<1 || s.kind[i]>DreamTown::Kinds || s.level[i]<1 || s.level[i]>DreamTown::MaxLevel ||
            s.maxHp[i]<1 || s.maxHp[i]>1023 || s.hp[i]<0 || s.hp[i]>s.maxHp[i] ||
            s.flash[i]<0 || s.flash[i]>5 || s.swing[i]<0 || s.swing[i]>5 ||
            s.cd[i]<0 || s.cd[i]>30 || s.aim[i]< -1 || s.aim[i]>=s.sent) return false;
        ++total;
        if (s.hp[i]==0) ++broken;
        if (s.kind[i]==1)
        {
            ++homes;
            if (s.hq!=i) return false;
        }
    }
    if (homes!=1 || total!=s.total || broken!=s.broken || (s.focus>=0 && !s.kind[s.focus])) return false;
    int alive=0,used[DreamTown::Roles]{};
    for (int i=0;i<s.sent;++i)
    {
        const auto& u=s.units[i];
        if (!ValidUnit(u,DreamTown::Plots+s.guards) ||
            (DreamTown::IsPlot(u.target) && !s.kind[u.target])) return false;
        ++used[u.role];
        if (u.hp>0) ++alive;
    }
    for (int i=0;i<s.guards;++i)
        if (!ValidUnit(s.guard[i],s.sent)) return false;
    for (int i=0;i<DreamTown::Roles;++i)
        if (s.ready[i]<0 || s.ready[i]>DreamRaid::MaxUnits-used[i] || used[i]!=s.deployed[i]) return false;
    if (alive!=s.count || (s.focus>=0 && !s.hp[s.focus])) return false;
    const bool won=DreamRaid::Won(s);
    const bool exhausted=!alive && !DreamRaid::Reserve(s);
    if (won) return s.phase==DreamRaid::Victory;
    if (exhausted) return s.phase==DreamRaid::Defeat && s.sent>0;
    if (s.tick==s.limit) return s.phase==DreamRaid::Timeout && s.sent>0;
    return s.phase==DreamRaid::Retreat ||
        (s.phase==DreamRaid::Playing && (s.sent>0 || s.tick<DreamRaid::FirstDrop));
}

// Exactly seven bytes per deployed resident. Position resolution is 1/256 of
// a cell, so the maximum rounding error at default zoom is under one pixel.
template<bool Writing> inline void Resident(Bits<Writing>& b,DreamRaid::Unit& u)
{
    u.role=b.Value(u.role,2);
    auto coord=[&b](float v)
    {
        const int q=b.Value(int((v+1.f)*256.f+.5f),11);
        return float(q)/256.f-1.f;
    };
    u.x=coord(u.x); u.y=coord(u.y);
    u.maxHp=b.Value(u.maxHp,8); u.hp=b.Value(u.hp,8);
    u.target=b.Value(u.target+1,5)-1;
    u.cd=b.Value(u.cd,5); u.flash=b.Value(u.flash,3); u.swing=b.Value(u.swing,3);
}

template<bool Writing> inline bool Transfer(Bits<Writing>& b,DreamRaid::State& s)
{
    s.tick=b.Value(s.tick,11); s.limit=b.Value(s.limit,11);
    s.phase=b.Value(s.phase,3); s.focus=b.Value(s.focus+1,5)-1;
    s.rally=b.Value(s.rally,7);
    for (int& n:s.ready) n=b.Value(n,4);
    s.sent=b.Value(s.sent,4); s.guards=b.Value(s.guards,3);
    s.capture=b.Value(s.capture ? 1 : 0,1)!=0;
    if (!b.ok || s.sent>DreamRaid::MaxUnits || s.guards>DreamRaid::MaxGuards) return false;

    // Empty lots use four bits. Undamaged and idle buildings omit their
    // redundant health and animation values. Reconstruct totals from the grid.
    s.hq=-1; s.total=0; s.broken=0;
    for (int i=0;i<DreamTown::Plots;++i)
    {
        s.kind[i]=b.Value(s.kind[i],4);
        if (!s.kind[i]) { s.aim[i]=-1; continue; }
        ++s.total;
        if (s.kind[i]==1) s.hq=i;
        s.level[i]=b.Value(s.level[i],2);
        s.maxHp[i]=b.Value(s.maxHp[i],10);
        if (b.Value(s.hp[i]!=s.maxHp[i],1))
        {
            s.hp[i]=b.Value(s.hp[i],10);
            if (s.hp[i]==s.maxHp[i]) return false;
        }
        else s.hp[i]=s.maxHp[i];
        if (!s.hp[i]) ++s.broken;
        const auto effects=[&s,i](){ return s.cd[i] || s.flash[i] || s.swing[i] || s.aim[i]!=-1; };
        if (b.Value(effects(),1))
        {
            s.aim[i]=b.Value(s.aim[i]+1,4)-1;
            s.cd[i]=b.Value(s.cd[i],5);
            s.flash[i]=b.Value(s.flash[i],3);
            s.swing[i]=b.Value(s.swing[i],3);
            if (!effects()) return false;
        }
        else s.aim[i]=-1;
    }

    s.count=0;
    for (int& n:s.deployed) n=0;
    for (int i=0;i<s.sent;++i)
    {
        auto& u=s.units[i];
        Resident(b,u);
        if (!DreamTown::IsRole(u.role)) return false;
        ++s.deployed[u.role];
        if (u.hp>0) ++s.count;
    }
    for (int i=0;i<s.guards;++i) Resident(b,s.guard[i]);
    return b.ok;
}
}

struct Packet
{
    std::uint8_t data[Capacity]{};
    int size=0;
    bool Encode(const DreamRaid::State& state)
    {
        size=0;
        if (!Detail::Valid(state)) return false;
        DreamRaid::State copy=state;
        std::memset(data,0,sizeof(data));
        data[0]=Version;
        Detail::Bits<true> b{data,(Capacity-2)*8};
        if (!Detail::Transfer(b,copy)) return false;
        size=b.Bytes();
        const auto crc=Detail::Checksum(data,size);
        data[size++]=std::uint8_t(crc);
        data[size++]=std::uint8_t(crc>>8);
        return true;
    }
};

inline bool Decode(const std::uint8_t* data,int size,DreamRaid::State& out)
{
    if (!data || size<3 || size>Capacity || data[0]!=Version) return false;
    const int len=size-2;
    if (Detail::Checksum(data,len)!=(unsigned(data[len])|(unsigned(data[len+1])<<8))) return false;
    Detail::Bits<false> b{data,len*8};
    DreamRaid::State candidate{};
    if (!Detail::Transfer(b,candidate) || b.Bytes()!=len ||
        ((b.pos&7) && (data[len-1]>>(b.pos&7))) || !Detail::Valid(candidate)) return false;
    out=candidate;
    return true;
}
}
