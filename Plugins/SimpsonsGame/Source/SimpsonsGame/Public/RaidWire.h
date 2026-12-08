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
inline constexpr int Version=3, Capacity=528;
static_assert(DreamTown::MaxPlots==64 && DreamTown::MaxSide==8 && DreamTown::Roles==10 &&
              DreamRaid::MaxUnits==12 && DreamRaid::MaxGuards==4 &&
              DreamTown::Kinds<=15 && DreamTown::MaxLevel<=3);
// Largest frame includes all 64 wounded lots and every temporary status.
static_assert(97+42*DreamTown::MaxPlots+85*(DreamRaid::MaxUnits+DreamRaid::MaxGuards)+16<=8*Capacity);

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

inline bool ValidTimers(int jam,int slow)
{
    return jam>=0 && jam<=12 && slow>=0 && slow<=12;
}
inline bool ValidUnit(const DreamRaid::State& s,const DreamRaid::Unit& u,bool defending,int index)
{
    const float edge=float(DreamTown::SideOf(s));
    const auto enemy=[&s,defending](int id)
    {
        if (id<0) return id==-1;
        if (defending) return id<s.sent;
        if (id>=DreamTown::MaxPlots) return id<DreamTown::MaxPlots+s.guards;
        return DreamTown::OpenLot(s,id) && s.kind[id]!=0;
    };
    if (u.link!= -1)
    {
        if (!u.swing || u.link<0) return false;
        if (u.role==3)
        {
            if (u.link==index || u.link>=(defending?s.guards:s.sent)) return false;
        }
        else if (u.role!=4 || !enemy(u.link)) return false;
    }
    return u.x>=-1.f && u.x<=edge && u.y>=-1.f && u.y<=edge &&
        DreamTown::IsRole(u.role) && u.maxHp>0 && u.maxHp<=255 && u.hp>=0 && u.hp<=u.maxHp &&
        enemy(u.target) && u.cd>=0 && u.cd<=30 && ValidTimers(u.jam,u.slow) &&
        u.heal>=0 && u.heal<=5 && u.cheer>=0 && u.cheer<=15 &&
        (u.hp || !(u.jam || u.slow || u.heal || u.cheer || u.swing)) &&
        u.flash>=0 && u.flash<=5 && u.swing>=0 && u.swing<=5;
}

inline bool Valid(const DreamRaid::State& s)
{
    if (s.phase<DreamRaid::Playing || s.phase>DreamRaid::Retreat ||
        s.limit<600 || s.limit>1200 || s.tick<0 || s.tick>s.limit ||
        s.sent<0 || s.sent>DreamRaid::MaxUnits || s.guards<0 || s.guards>DreamRaid::MaxGuards ||
        !DreamTown::SideOf(s) || s.focus< -1 || s.focus>=DreamTown::Lots(s) || s.rally<0 || s.rally>100) return false;
    int total=0,broken=0,homes=0;
    for (int i=0;i<DreamTown::Lots(s);++i)
    {
        if (!s.kind[i])
        {
            if (s.level[i] || s.hp[i] || s.maxHp[i] || s.flash[i] || s.swing[i] || s.cd[i] || s.aim[i]!=-1 || s.jam[i] || s.slow[i]) return false;
            continue;
        }
        if (s.kind[i]<1 || s.kind[i]>DreamTown::Kinds || s.level[i]<1 || s.level[i]>DreamTown::MaxLevel ||
            s.maxHp[i]!=DreamRaid::Durability(s.kind[i],s.level[i]) || s.hp[i]<0 || s.hp[i]>s.maxHp[i] ||
            !ValidTimers(s.jam[i],s.slow[i]) ||
            ((s.jam[i] || s.slow[i]) && (!s.hp[i] || !DreamRaid::Range(s.kind[i]))) ||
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
    for (int i=DreamTown::Lots(s);i<DreamTown::MaxPlots;++i)
        if (s.kind[i] || s.level[i] || s.hp[i] || s.maxHp[i] || s.jam[i] || s.slow[i] ||
            s.flash[i] || s.swing[i] || s.cd[i] || s.aim[i]) return false;
    if (homes!=1 || total!=s.total || broken!=s.broken || (s.focus>=0 && !s.kind[s.focus])) return false;
    int alive=0,used[DreamTown::Roles]{};
    for (int i=0;i<s.sent;++i)
    {
        const auto& u=s.units[i];
        if (!ValidUnit(s,u,false,i)) return false;
        ++used[u.role];
        if (u.hp>0) ++alive;
    }
    for (int i=0;i<s.guards;++i)
        if (!ValidUnit(s,s.guard[i],true,i)) return false;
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

// Seven to eleven bytes per resident. Position resolution is 1/256 of
// a cell, so the maximum rounding error at default zoom is under one pixel.
template<bool Writing> inline void Resident(Bits<Writing>& b,DreamRaid::Unit& u,int bits,bool defending)
{
    u.role=b.Value(u.role,4);
    auto coord=[&b,bits](float v)
    {
        const int q=b.Value(int((v+1.f)*256.f+.5f),bits);
        return float(q)/256.f-1.f;
    };
    u.x=coord(u.x); u.y=coord(u.y);
    u.maxHp=b.Value(u.maxHp,8); u.hp=b.Value(u.hp,8);
    u.target=b.Value(u.target+1,defending?4:7)-1;
    u.cd=b.Value(u.cd,5); u.flash=b.Value(u.flash,3); u.swing=b.Value(u.swing,3);
    if (b.Value(u.jam || u.slow || u.heal || u.cheer,1))
    {
        u.jam=b.Value(u.jam,4); u.slow=b.Value(u.slow,4);
        u.heal=b.Value(u.heal,3); u.cheer=b.Value(u.cheer,4);
        if (!(u.jam || u.slow || u.heal || u.cheer)) b.ok=false;
    }
    if (u.swing && (u.role==3 || u.role==4))
        u.link=b.Value(u.link+1,u.role==3 || defending ? 4 : 7)-1;
}

template<bool Writing> inline bool Transfer(Bits<Writing>& b,DreamRaid::State& s)
{
    s.tick=b.Value(s.tick,11); s.limit=b.Value(s.limit,11);
    s.phase=b.Value(s.phase,3); s.focus=b.Value(s.focus+1,7)-1;
    s.rally=b.Value(s.rally,7);
    for (int& n:s.ready) n=b.Value(n,4);
    s.sent=b.Value(s.sent,4); s.guards=b.Value(s.guards,3);
    s.capture=b.Value(s.capture ? 1 : 0,1)!=0;
    s.expansion=b.Value(s.expansion,2);
    if (!b.ok || s.sent>DreamRaid::MaxUnits || s.guards>DreamRaid::MaxGuards) return false;

    // Empty lots use four bits. Undamaged and idle buildings omit their
    // redundant health and animation values. Reconstruct totals from the grid.
    s.hq=-1; s.total=0; s.broken=0;
    for (int i=0;i<DreamTown::Lots(s);++i)
    {
        s.kind[i]=b.Value(s.kind[i],4);
        if (!s.kind[i]) { s.aim[i]=-1; continue; }
        ++s.total;
        if (s.kind[i]==1) s.hq=i;
        s.level[i]=b.Value(s.level[i],2);
        // Health caps follow the shared kind/level table and need no bits.
        s.maxHp[i]=DreamRaid::Durability(s.kind[i],s.level[i]);
        if (b.Value(s.hp[i]!=s.maxHp[i],1))
        {
            s.hp[i]=b.Value(s.hp[i],10);
            if (s.hp[i]==s.maxHp[i]) return false;
        }
        else s.hp[i]=s.maxHp[i];
        if (!s.hp[i]) ++s.broken;
        const auto effects=[&s,i](){ return s.cd[i] || s.flash[i] || s.swing[i] || s.aim[i]!=-1 || s.slow[i] || s.jam[i]; };
        if (b.Value(effects(),1))
        {
            s.aim[i]=b.Value(s.aim[i]+1,4)-1;
            s.cd[i]=b.Value(s.cd[i],5);
            s.flash[i]=b.Value(s.flash[i],3);
            s.swing[i]=b.Value(s.swing[i],3);
            if (b.Value(s.slow[i] || s.jam[i],1))
            {
                s.jam[i]=b.Value(s.jam[i],4);
                s.slow[i]=b.Value(s.slow[i],4);
                if (!s.jam[i] && !s.slow[i]) return false;
            }
            if (!effects()) return false;
        }
        else s.aim[i]=-1;
    }

    s.count=0;
    const int bits=DreamTown::SideOf(s)<=6 ? 11 : 12;
    for (int& n:s.deployed) n=0;
    for (int i=0;i<s.sent;++i)
    {
        auto& u=s.units[i];
        Resident(b,u,bits,false);
        if (!DreamTown::IsRole(u.role)) return false;
        ++s.deployed[u.role];
        if (u.hp>0) ++s.count;
    }
    for (int i=0;i<s.guards;++i) Resident(b,s.guard[i],bits,true);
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
