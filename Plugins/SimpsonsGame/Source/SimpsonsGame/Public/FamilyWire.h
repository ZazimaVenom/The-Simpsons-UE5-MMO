#pragma once

#include "FamilySim.h"
#include <cstdint>

// A full visual snapshot fits in 26 bytes plus 13 per nearby runner.
// The run identifier is on the enclosing RPC. No account names, balances,
// controls, saved records or host-only simulation counters enter this stream.
namespace FamilyWire
{
inline constexpr int Version=1, MaxGhosts=3, BaseBytes=26, PeerBytes=13;
inline constexpr int Capacity=BaseBytes+MaxGhosts*PeerBytes;
static_assert(FamilySim::MaxDonuts<=24 && FamilySim::Duration<65536 &&
    FamilySim::MaxScore<16777216 && FamilySim::Routes<=16 && FamilySim::Heroes<=8);

struct Ghost
{
    int id=0,hero=0,x=0,y=0,vx=0,vy=0,face=1,active=0,floor=-1;
    bool bot=false;
};
struct View
{
    FamilySim::State state{};
    Ghost peers[MaxGhosts]{};
    int count=0;
};
namespace Detail
{
using Byte=std::uint8_t;
inline void Put(Byte* dst,unsigned v,int bytes)
{
    for (int i=0;i<bytes;++i) { dst[i]=Byte(v); v>>=8; }
}
inline unsigned Get(const Byte* src,int bytes)
{
    unsigned v=0;
    for (int i=bytes-1;i>=0;--i) v=(v<<8)|src[i];
    return v;
}
inline unsigned Checksum(const Byte* src,int n)
{
    unsigned v=65535;
    for (int i=0;i<n;++i)
    {
        v^=unsigned(src[i])<<8;
        for (int j=0;j<8;++j) v=((v<<1)^((v&32768u)?0x1021u:0u))&65535u;
    }
    return v;
}
inline bool Legal(const View& v)
{
    if (!FamilySim::Valid(v.state) || v.count<0 || v.count>MaxGhosts) return false;
    for (int i=0;i<v.count;++i)
    {
        const auto& p=v.peers[i];
        if (p.id<=0 || !FamilySim::IsHero(p.hero) || p.x<0 || p.x>FamilySim::Map(v.state.route).finish+40 ||
            p.y<0 || p.y>768 || p.vx< -25 || p.vx>25 || p.vy< -32 || p.vy>32 ||
            (p.face!=1 && p.face!=-1) || p.active<0 || p.active>255 || p.floor< -1 ||
            p.floor>=FamilySim::Map(v.state.route).count) return false;
        for (int j=0;j<i;++j) if (v.peers[j].id==p.id) return false;
    }
    return true;
}
}
struct Packet
{
    std::uint8_t data[Capacity]{};
    int size=0;
    bool Encode(const View& v)
    {
        size=0;
        if (!Detail::Legal(v)) return false;
        const auto& s=v.state;
        using B=std::uint8_t;
        data[0]=Version;
        data[1]=B(s.route|(s.hero<<4)|(s.face<0?128:0));
        Detail::Put(data+2,unsigned(s.tick),2);
        Detail::Put(data+4,unsigned(s.x),2);
        Detail::Put(data+6,unsigned(s.y),2);
        data[8]=B(s.vx+128); data[9]=B(s.vy+128);
        data[10]=B(s.hp|(s.checkpoint<<3)|((s.outcome+1)<<5));
        Detail::Put(data+11,unsigned(s.mask),3);
        Detail::Put(data+14,unsigned(s.score),3);
        data[17]=B(s.active); data[18]=B(s.cooldown); data[19]=B(s.invuln); data[20]=B(s.stun);
        data[21]=B(s.floor+1); data[22]=B(v.count); data[23]=0;
        for (int i=0;i<v.count;++i)
        {
            const auto& p=v.peers[i];
            B* dst=data+BaseBytes-2+i*PeerBytes;
            Detail::Put(dst,unsigned(p.id),4);
            Detail::Put(dst+4,unsigned(p.x),2); Detail::Put(dst+6,unsigned(p.y),2);
            dst[8]=B(p.vx+128); dst[9]=B(p.vy+128); dst[10]=B(p.active);
            dst[11]=B(p.floor+1); dst[12]=B(p.hero|(p.face<0?8:0)|(p.bot?16:0));
        }
        size=BaseBytes+PeerBytes*v.count;
        Detail::Put(data+size-2,Detail::Checksum(data,size-2),2);
        return true;
    }
};

inline bool Decode(const std::uint8_t* data,int n,View& out)
{
    if (!data || n<BaseBytes || n>Capacity || data[0]!=Version || data[23] ||
        (data[10]&128) || n!=BaseBytes+PeerBytes*data[22] ||
        Detail::Get(data+n-2,2)!=Detail::Checksum(data,n-2)) return false;
    View v{};
    auto& s=v.state;
    s.route=data[1]&15; s.hero=(data[1]>>4)&7; s.face=(data[1]&128)?-1:1;
    s.tick=int(Detail::Get(data+2,2)); s.x=int(Detail::Get(data+4,2)); s.y=int(Detail::Get(data+6,2));
    s.vx=data[8]-128; s.vy=data[9]-128;
    s.hp=data[10]&7; s.checkpoint=(data[10]>>3)&3; s.outcome=(data[10]>>5)-1;
    s.mask=int(Detail::Get(data+11,3)); s.score=int(Detail::Get(data+14,3));
    s.active=data[17]; s.cooldown=data[18]; s.invuln=data[19]; s.stun=data[20]; s.floor=data[21]-1;
    v.count=data[22];
    for (int i=0;i<v.count;++i)
    {
        const auto* src=data+BaseBytes-2+i*PeerBytes;
        if ((src[3]&128) || (src[12]&224)) return false;
        auto& p=v.peers[i];
        p.id=int(Detail::Get(src,4)); p.x=int(Detail::Get(src+4,2)); p.y=int(Detail::Get(src+6,2));
        p.vx=src[8]-128; p.vy=src[9]-128; p.active=src[10]; p.floor=src[11]-1;
        p.hero=src[12]&7; p.face=(src[12]&8)?-1:1; p.bot=(src[12]&16)!=0;
    }
    if (!Detail::Legal(v)) return false;
    out=v;
    return true;
}
}
