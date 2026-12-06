#pragma once

// The map is a pure function of a persistent slot number. No map array,
// client clock or mutable random stream is needed to discover nearby land.
#include "DreamTown.h"
#include <cmath>
#include <cstdint>
#include <limits>

namespace DreamPlanet
{
inline constexpr int MaxSlots=1000000, Radius=9, HomeReach=6;
struct Hex { int q=0,r=0; };
inline constexpr bool Valid(int slot) { return slot>0 && slot<=MaxSlots; }

namespace Detail
{
// Zero-based district IDs increase clockwise on successive square rings.
// A ring starts at (k,1-k) and finishes at (k,-k). The integer correction
// keeps side boundaries exact even if floating square roots round down.
inline int Ring(int district)
{
    const int guess=int(std::sqrt(double(district)));
    return ((guess+1)*(guess+1)<=district ? guess+2 : guess+1)/2;
}
inline Hex District(int district)
{
    if (!district) return {};
    const int k=Ring(district), edge=2*k, first=(edge-1)*(edge-1);
    const int side=(district-first)/edge, d=(district-first)%edge+1;
    switch (side)
    {
    case 0: return {k,d-k};
    case 1: return {k-d,k};
    case 2: return {-k,k-d};
    default:return {d-k,-k};
    }
}
inline int DistrictAt(int q,int r)
{
    const int k=DreamTown::MaxI(DreamTown::AbsI(q),DreamTown::AbsI(r));
    if (!k) return 0;
    const int edge=2*k, first=(edge-1)*(edge-1);
    if (q==k && r> -k) return first+k+r-1;
    if (r==k) return first+edge+k-q-1;
    if (q== -k) return first+2*edge+k-r-1;
    return first+3*edge+k+q-1;
}
// All four homes have a tier-one location at most two steps away even
// when the latest district is only partially populated. Mirror each
// district independently to vary the patterns of forests and settlements.
inline constexpr Hex Homes[4]={{3,3},{3,1},{1,3},{1,1}};
inline constexpr Hex Posts[4]={{2,2},{4,1},{1,4},{1,0}};
inline Hex Reflect(int district,Hex local)
{
    const auto hash=DreamTown::Mix(std::uint32_t(district));
    if (hash&1u) local.q=4-local.q;
    if (hash&2u) local.r=4-local.r;
    return local;
}
inline Hex Project(int slot,const Hex (&cells)[4])
{
    if (!Valid(slot)) return {2000,2000};
    const int district=(slot-1)/4;
    const auto d=District(district);
    const auto local=Reflect(district,cells[(slot-1)%4]);
    return {d.q*5+local.q-3,d.r*5+local.r-3};
}
inline int Find(Hex h,const Hex (&cells)[4])
{
    // Check before adding offsets. Host queries may contain arbitrary signed
    // coordinates, including INT_MIN. Positive division also avoids negative
    // remainder rules at the left and upper boundaries.
    constexpr int rings=250, diameter=2*rings+1, bound=rings*5+3;
    static_assert(MaxSlots<=4*diameter*diameter);
    if (h.q< -bound || h.q>bound || h.r< -bound || h.r>bound) return 0;
    const int q=(h.q+bound)/5-rings, r=(h.r+bound)/5-rings;
    const int district=DistrictAt(q,r);
    const auto local=Reflect(district,{h.q-q*5+3,h.r-r*5+3});
    for (int i=0;i<4;++i)
        if (local.q==cells[i].q && local.r==cells[i].r)
        {
            const int id=district*4+1+i;
            return Valid(id) ? id : 0;
        }
    return 0;
}
inline constexpr std::int64_t Magnitude(std::int64_t n) { return n<0 ? -n : n; }
inline constexpr int Saturate(std::int64_t n)
{
    return n>(std::numeric_limits<int>::max)() ? (std::numeric_limits<int>::max)() :
           n<(std::numeric_limits<int>::min)() ? (std::numeric_limits<int>::min)() : int(n);
}
}

inline Hex Home(int slot) { return Detail::Project(slot,Detail::Homes); }
inline Hex Site(int site) { return Detail::Project(site,Detail::Posts); }
inline int HomeAt(Hex h) { return Detail::Find(h,Detail::Homes); }
inline int SiteAt(Hex h) { return Detail::Find(h,Detail::Posts); }
inline int Extent(int population)
{
    if (population<=0) return 0;
    return 5*Detail::Ring((DreamTown::MinI(population,MaxSlots)-1)/4)+3;
}
inline constexpr int Distance(Hex a,Hex b)
{
    const auto dq=std::int64_t(a.q)-b.q, dr=std::int64_t(a.r)-b.r;
    return Detail::Saturate((Detail::Magnitude(dq)+Detail::Magnitude(dr)+Detail::Magnitude(dq+dr))/2);
}
inline Hex Neighbor(Hex h,int side)
{
    // Pointy-top axial coordinates. East first, clockwise in screen space.
    constexpr Hex steps[]={{1,0},{0,1},{-1,1},{-1,0},{0,-1},{1,-1}};
    if (side<0 || side>=6) return h;
    return {Detail::Saturate(std::int64_t(h.q)+steps[side].q),
            Detail::Saturate(std::int64_t(h.r)+steps[side].r)};
}

// Resource bases favour income. Frontier outposts extend the chain of
// owned hexes further. A district has two of each, drawn from all six
// themes, with the order of the two categories varied between districts.
inline int Theme(int site)
{
    if (!Valid(site)) return 0;
    const int district=(site-1)/4, i=(site-1)%4;
    const auto seed=DreamTown::Mix(std::uint32_t(district));
    const bool frontier=((i+int(seed&1u))%2)!=0;
    const int offset=int((seed>>(frontier ? 10 : 2))%3u);
    return 1+(frontier ? 3 : 0)+(offset+i/2)%3;
}
inline int Tier(int site)
{
    if (!Valid(site)) return 0;
    const int i=(site-1)%4;
    if (i==0) return 1;
    const auto seed=DreamTown::Mix(std::uint32_t(site-1)/4u+0x5d081a97u);
    return 1+(i-1+int(seed%3u))%3;
}
inline bool Resource(int site) { return Valid(site) && Theme(site)<=3; }
inline const char* ThemeName(int theme)
{
    constexpr const char* names[]={"Open countryside","Lard Lad Donut Works","Duff Brewery",
        "Krusty Burger Depot","Burns Power Annex","Channel 6 Relay","Kang & Kodos Landing"};
    return names[theme>=1 && theme<=6 ? theme : 0];
}
inline const char* Name(int site) { return ThemeName(Theme(site)); }
inline const char* Perk(int site)
{
    constexpr const char* perks[]={"","Fresh donuts from the giant pink glaze line.",
        "Duff deliveries bring in the most cash.","Krusty combos pay cash and donuts.",
        "Power lines reach six hexes and generate cash.","Kent Brockman's signal reaches seven hexes.",
        "Alien deliveries bring cash and donuts from orbit."};
    return perks[Theme(site)];
}
inline int Reach(int site)
{
    constexpr int reach[]={0,4,4,4,6,7,6};
    // Centre posts are five hexes apart. This minimum keeps even a new,
    // partially populated district connected to the previous district.
    if (site==0) return HomeReach;
    const int n=reach[Theme(site)];
    return n && (site-1)%4==0 ? DreamTown::MaxI(5,n) : n;
}
// Per full minute of ownership. The host applies the owner's storage limits.
inline int Cash(int site)
{
    constexpr int rates[]={0,10,48,28,32,16,18};
    return rates[Theme(site)]*(1+Tier(site))/2;
}
inline int Donuts(int site)
{
    constexpr int rates[]={0,2,0,1,0,0,1};
    return rates[Theme(site)]*(Tier(site)==3 ? 2 : 1);
}

// Scout and battle both call this function. A rotation changes the entry
// choices while preserving the coverage and cost of the same base plan.
inline void Garrison(int site,DreamTown::Town& out)
{
    out=DreamTown::Town{};
    if (!Valid(site)) return;
    const int tier=Tier(site), type=Theme(site);
    const auto seed=DreamTown::Mix(std::uint32_t(site)^0x4c4c4144u);
    const auto put=[&](int plot,int kind,int level)
    {
        int x=plot%5,y=plot/5;
        if (seed&1u) x=4-x;
        if (seed&2u) y=4-y;
        const int p=(seed&4u) ? 5*x+y : 5*y+x;
        out.kind[p]=kind;
        out.level[p]=level;
    };
    constexpr int feature[]={0,4,8,2,7,3,6};
    constexpr int support[]={0,2,7,4,3,6,7};
    put(12,1,tier);
    put(7,feature[type],tier);
    put(13,support[type],1);
    out.crew[(type-1)%3]=2;
    if (tier>=2)
    {
        put(16,5,1);
        put(17,2,1);
        out.crew[type%3]=3;
    }
    if (tier>=3)
    {
        put(8,9,2);
        put(11,feature[type],2);
        out.crew[(type+1)%3]=3;
    }
}
} // namespace DreamPlanet
