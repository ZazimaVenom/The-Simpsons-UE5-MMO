#pragma once
#include "DreamTown.h"
#include <cstdint>

// Unsigned, bounded LEB128 snapshots. These are never accepted as server commands.
namespace TownWire
{
static_assert(DreamTown::QuestCount+1<=31, "A quest state must fit the five-bit town header");
static_assert(DreamTown::ReelCount==9 && 3LL*DreamTown::ReelCount*DreamTown::ReelStarTickets<=(0x7fffffff>>DreamTown::ReelCount),
              "Check packed reel header bounds");
constexpr int ReelMask=(1<<DreamTown::ReelCount)-1;
static_assert(DreamTown::NightTickets(DreamTown::NightMaxStars)<=(0x7fffffff>>AfterDark::Games),
              "Check packed After Dark header bounds");
constexpr int NightMask=(1<<AfterDark::Games)-1;
// Byte 0 uses one plus the feature flags modulo 256. Thus the original
// 1..128 remain unchanged. Zero is legal only with all eight groups present.
static_assert(DreamTown::Roles-DreamTown::LegacyRoles==7 && DreamTown::MaxExpansion==3);
static_assert(DreamTown::Kinds<=31 && DreamTown::MaxLevel<=3);
constexpr int ExtraRoleMask=(1<<(DreamTown::Roles-DreamTown::LegacyRoles))-1;
constexpr int Capacity=1+DreamTown::FieldCount*5;
struct Packet
{
    std::uint8_t data[Capacity]{};
    int size=0;
    bool Encode(DreamTown::Town t)
    {
        size=0;
        if (!DreamTown::Valid(t)) return false;
        // Default and redacted towns retain the original lightweight packet.
        const bool extended=DreamTown::HasMidway(t);
        const bool daily=t.todayDay>0;
        int cleared=0;
        while (cleared<DreamTown::FamilyCourses && t.familyStars[cleared]) ++cleared;
        const bool quests=t.questStep!=0;
        const bool shop=t.shopOwned!=0 || t.shopDisplay!=0;
        int reels=0;
        for (int i=0;i<DreamTown::ReelCount;++i)
            if (t.reelBest[i]) reels|=1<<i;
        int night=0;
        for (int i=0;i<AfterDark::Games;++i)
            if (t.nightPlays[i]) night|=1<<i;
        int crew=0;
        for (int r=DreamTown::LegacyRoles;r<DreamTown::Roles;++r)
            if (t.crew[r] || t.training[r]) crew|=1<<(r-DreamTown::LegacyRoles);
        const bool expanded=t.expansion || crew;
        data[size++]=std::uint8_t(1+(extended ? 1 : 0)+(daily ? 2 : 0)+(cleared ? 4 : 0)+
                                    (quests ? 8 : 0)+(shop ? 16 : 0)+(reels ? 32 : 0)+
                                    ((night || t.nightScoutSeat) ? 64 : 0)+(expanded ? 128 : 0));
        int count=0;
        auto encode=[&](int& v)
        {
            ++count;
            if (count>DreamTown::FieldCount) return;
            std::uint32_t n=std::uint32_t(v);
            while (n>=128) { data[size++]=std::uint8_t(n|128); n>>=7; }
            data[size++]=std::uint8_t(n);
        };
        DreamTown::LegacyFields(t,encode);
        if (extended) DreamTown::MidwayFields(t,encode);
        if (daily) DreamTown::TodayFields(t,encode);
        if (cleared)
        {
            // Only send cleared routes. Fold stars into ticks and count into
            // held tickets. Unplayed routes and scouts cost no extra bytes.
            static_assert(DreamTown::FamilyCourses<16 && DreamTown::FamilyMaxTicks<=0x1fffffff);
            int header=t.familyPending*16+cleared;
            encode(header);
            for (int i=0;i<cleared;++i)
            {
                int stamp=t.familyTicks[i]*4+t.familyStars[i];
                encode(stamp);
                encode(t.familyBest[i]);
            }
        }
        // A quest with no partial progress or deferred reward uses one byte.
        // The extra fields are individually optional, in save-file order.
        int added=0;
        if (quests)
        {
            if (t.questStep<1 || t.questStep>31) return false;
            int header=t.questStep|(t.questProgress ? 32 : 0)|(t.questCash ? 64 : 0)|(t.questTickets ? 128 : 0);
            encode(header);
            ++added;
            if (t.questProgress) { encode(t.questProgress); ++added; }
            if (t.questCash) { encode(t.questCash); ++added; }
            if (t.questTickets) { encode(t.questTickets); ++added; }
        }
        // Shop stock and display slots remain visible in scout snapshots.
        if (shop)
        {
            DreamTown::ShopFields(t,encode);
            added+=DreamTown::ShopFieldCount;
        }
        // Dreams can be completed in any order. The nine low bits identify
        // played levels. Held tickets share the header with the sparse mask.
        if (reels)
        {
            int header=(t.reelPending<<DreamTown::ReelCount)|reels;
            encode(header);
            ++added;
            for (int score:t.reelBest)
                if (score) { encode(score); ++added; }
        }
        // Count zero-score rounds too. A zero header is reserved for a
        // redacted visit with a deployed defender occupying the bonus slot.
        if (night || t.nightScoutSeat)
        {
            int header=(t.nightPending<<AfterDark::Games)|night;
            encode(header);
            ++added;
            for (int i=0;i<AfterDark::Games;++i)
            {
                if (!(night&(1<<i))) continue;
                encode(t.nightBest[i]);
                encode(t.nightPlays[i]);
                added+=2;
            }
        }
        // No allocation or extra bytes for a town with only original roles
        // and no expansion. Newly surveyed empty land costs one byte.
        if (expanded)
        {
            const int end=DreamTown::Lots(t);
            bool built=false;
            for (int p=DreamTown::Plots;p<end;++p) if (t.kind[p]) built=true;
            int header=(crew<<3)|(built ? 4 : 0)|t.expansion;
            encode(header);
            ++added;
            for (int r=DreamTown::LegacyRoles;r<DreamTown::Roles;++r)
            {
                if (!(crew&(1<<(r-DreamTown::LegacyRoles)))) continue;
                if (t.crew[r]>255) return false;
                int pair=(t.training[r]<<8)|t.crew[r];
                encode(pair);
                ++added;
            }
            // Occupancy masks cover seven lots per byte. Each occupied lot
            // needs one more byte for the kind and level. Empty lots cost no
            // individual bytes and unpurchased rings never enter the stream.
            if (built) for (int first=DreamTown::Plots;first<end;first+=7)
            {
                const int stop=DreamTown::MinI(first+7,end);
                int mask=0;
                for (int p=first;p<stop;++p) if (t.kind[p]) mask|=1<<(p-first);
                encode(mask);
                ++added;
                for (int p=first;p<stop;++p)
                {
                    if (!t.kind[p]) continue;
                    int building=(t.level[p]<<5)|t.kind[p];
                    encode(building);
                    ++added;
                }
            }
        }
        const int expected=extended ? DreamTown::MidwayFieldCount : DreamTown::LegacyFieldCount;
        return count==expected+(daily ? DreamTown::TodayFieldCount : 0)+(cleared ? 1+2*cleared : 0)+added;
    }
};
inline bool Decode(const std::uint8_t* data,int size,DreamTown::Town& out)
{
    if (!data || size<1+DreamTown::LegacyFieldCount || size>Capacity) return false;
    const int flags=data[0] ? data[0]-1 : 255;
    const bool extended=(flags&1)!=0, daily=(flags&2)!=0, family=(flags&4)!=0, quests=(flags&8)!=0, shop=(flags&16)!=0;
    const int expected=extended ? DreamTown::MidwayFieldCount : DreamTown::LegacyFieldCount;
    if (size<1+expected+(daily ? DreamTown::TodayFieldCount : 0)) return false;
    int pos=1;
    bool ok=true;
    DreamTown::Town t{};
    auto decode=[&](int& v)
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
    };
    DreamTown::LegacyFields(t,decode);
    if (extended) DreamTown::MidwayFields(t,decode);
    if (daily) DreamTown::TodayFields(t,decode);
    if (family)
    {
        int header=0;
        decode(header);
        const int cleared=header&15;
        if (!ok || !cleared || cleared>DreamTown::FamilyCourses) return false;
        t.familyPending=header/16;
        for (int i=0;i<cleared;++i)
        {
            int stamp=0;
            decode(stamp);
            if (!ok || !(stamp&3)) return false;
            t.familyTicks[i]=stamp/4;
            t.familyStars[i]=stamp&3;
            decode(t.familyBest[i]);
        }
    }
    if (quests)
    {
        int header=0;
        decode(header);
        if (!ok || header>255 || !(header&31)) return false;
        t.questStep=header&31;
        if (header&32) { decode(t.questProgress); if (!t.questProgress) return false; }
        if (header&64) { decode(t.questCash); if (!t.questCash) return false; }
        if (header&128) { decode(t.questTickets); if (!t.questTickets) return false; }
    }
    if (shop)
    {
        DreamTown::ShopFields(t,decode);
        if (!t.shopOwned && !t.shopDisplay) return false;
    }
    if (flags&32)
    {
        int header=0;
        decode(header);
        if (!ok || !(header&ReelMask)) return false;
        t.reelPending=header>>DreamTown::ReelCount;
        for (int i=0;i<DreamTown::ReelCount;++i)
        {
            if (!(header&(1<<i))) continue;
            decode(t.reelBest[i]);
            if (!ok || !t.reelBest[i]) return false;
        }
    }
    if (flags&64)
    {
        int header=0;
        decode(header);
        if (!ok || (header && !(header&NightMask))) return false;
        t.nightScoutSeat=header==0;
        t.nightPending=header>>AfterDark::Games;
        for (int i=0;i<AfterDark::Games;++i)
        {
            if (!(header&(1<<i))) continue;
            decode(t.nightBest[i]);
            decode(t.nightPlays[i]);
            if (!ok || !t.nightPlays[i]) return false;
        }
    }
    if (flags&128)
    {
        int header=0;
        decode(header);
        if (!ok || !header || (header>>3)>ExtraRoleMask) return false;
        t.expansion=header&3;
        const int crew=header>>3;
        for (int r=DreamTown::LegacyRoles;r<DreamTown::Roles;++r)
        {
            if (!(crew&(1<<(r-DreamTown::LegacyRoles)))) continue;
            int pair=0;
            decode(pair);
            if (!ok || !pair || (pair>>8)>25) return false;
            t.crew[r]=pair&255;
            t.training[r]=pair>>8;
        }
        if (header&4)
        {
            const int end=DreamTown::Lots(t);
            bool built=false;
            for (int first=DreamTown::Plots;first<end;first+=7)
            {
                const int stop=DreamTown::MinI(first+7,end);
                int mask=0;
                decode(mask);
                if (!ok || mask>=(1<<(stop-first))) return false;
                for (int p=first;p<stop;++p)
                {
                    if (!(mask&(1<<(p-first)))) continue;
                    int building=0;
                    decode(building);
                    if (!ok || !(building&31) || (building>>5)>DreamTown::MaxLevel) return false;
                    t.kind[p]=building&31;
                    t.level[p]=building>>5;
                    built=true;
                }
            }
            if (!built) return false;
        }
    }
    if (!ok || pos!=size || !DreamTown::Valid(t) || (extended!=DreamTown::HasMidway(t)) || (daily!=(t.todayDay>0))) return false;
    out=t;
    return true;
}
}
