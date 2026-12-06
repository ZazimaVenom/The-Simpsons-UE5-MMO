#pragma once
#include "DreamSim.h"
#include <bit>
#include <cmath>
#include <cstdint>
#include <type_traits>

// Fixed-capacity, schema-versioned, independently decodable snapshots.
// Integers are signed ZigZag varints. Self floats keep every bit. Remote ghosts
// use quarter-pixel signed fixed point and contain no account strings.
namespace DreamWire
{
struct Ghost
{
    int id = 0;
    float x = 0, y = 0;
    bool bot = false, rival = false, left = false;
};
inline constexpr int MaxGhosts=48, Capacity=768;
struct Packet
{
    std::uint8_t data[Capacity]{};
    int size=0;
    bool ok=true;
    void Byte(std::uint8_t b) { if (size < Capacity) data[size++]=b; else ok=false; }
    void Number(int v)
    {
        std::uint32_t n=(std::uint32_t(v)<<1) ^ (v<0 ? 0xffffffffu : 0u);
        while (n>=128) { Byte(std::uint8_t(n|128)); n>>=7; }
        Byte(std::uint8_t(n));
    }
    void Fixed(float x)
    {
        int a=int(std::round(Dream::ClampF(x,-8191.f,8191.f)*4.f));
        Byte(std::uint8_t(a)); Byte(std::uint8_t(std::uint32_t(a)>>8));
    }
    void Pack(Dream::Runner r,const Ghost* ghosts,int count)
    {
        size=0; ok=count>=0 && count<=MaxGhosts && (!count || ghosts);
        if (!ok) return;
        Byte(1);
        Dream::Fields(r,[this](const char*,auto& v)
        {
            using T=std::remove_reference_t<decltype(v)>;
            if constexpr (std::is_same_v<T,float>)
            {
                auto bits=std::bit_cast<std::uint32_t>(v);
                for (int i=0;i<4;++i) Byte(std::uint8_t(bits>>(8*i)));
            }
            else Number(int(v));
        });
        Byte(std::uint8_t(count));
        for (int i=0;i<count;++i)
        {
            const auto& g=ghosts[i];
            Number(g.id); Fixed(g.x); Fixed(g.y);
            Byte(std::uint8_t(int(g.bot)+2*int(g.rival)+4*int(g.left)));
        }
    }
};
struct Reader
{
    const std::uint8_t* data;
    int size;
    int pos=0;
    bool ok=true;
    std::uint8_t Byte()
    {
        if (pos>=size) { ok=false; return 0; }
        return data[pos++];
    }
    int Number()
    {
        std::uint32_t n=0;
        for (int i=0;i<5;++i)
        {
            const auto b=Byte();
            if (i==4 && b>15) { ok=false; return 0; }
            n|=std::uint32_t(b&127)<<(i*7);
            if (!(b&128)) return (n&1) ? -1-int(n>>1) : int(n>>1);
        }
        ok=false; return 0;
    }
    float Fixed()
    {
        int a=Byte(); a|=int(Byte())<<8;
        return float(a>=32768 ? a-65536 : a)*.25f;
    }
    bool Unpack(Dream::Runner& r,Ghost (&ghosts)[MaxGhosts],int& count)
    {
        if (!data || size>Capacity || size<2 || Byte()!=1) return false;
        Dream::Fields(r,[this](const char*,auto& v)
        {
            using T=std::remove_reference_t<decltype(v)>;
            if constexpr (std::is_same_v<T,float>)
            {
                std::uint32_t bits=0;
                for (int i=0;i<4;++i) bits|=std::uint32_t(Byte())<<(8*i);
                v=std::bit_cast<float>(bits);
                if (!std::isfinite(v)) ok=false;
            }
            else if constexpr (std::is_same_v<T,bool>)
            {
                int a=Number(); if (a<0 || a>1) ok=false;
                v=(a!=0);
            }
            else v=Number();
        });
        count=Byte();
        if (!ok || count>MaxGhosts || r.level<0 || r.level>=Dream::LevelCount || r.id<1 || !Dream::Valid(r)) return false;
        for (int i=0;i<count;++i)
        {
            auto& g=ghosts[i];
            g.id=Number(); g.x=Fixed(); g.y=Fixed();
            int flags=Byte();
            if (flags>7 || g.id<1) return false;
            g.bot=(flags&1)!=0; g.rival=(flags&2)!=0; g.left=(flags&4)!=0;
        }
        return ok && pos==size;
    }
};
}
