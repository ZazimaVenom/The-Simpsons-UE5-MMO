#include "DreamPlanet.h"
#include "DreamRaid.h"
#include <cassert>
#include <climits>
#include <cstdio>
#include <cstring>
#include <initializer_list>

namespace
{
using namespace DreamPlanet;
constexpr bool Same(Hex a,Hex b) { return a.q==b.q && a.r==b.r; }

void Geometry()
{
    assert(Extent(0)==0 && Extent(-1)==0 && Extent(INT_MAX)==Extent(MaxSlots));
    assert(Same(Home(1),{0,0}) && Same(Site(1),{-1,-1}));
    assert(Reach(0)==HomeReach);
    for (int n:{INT_MIN,-1,0,MaxSlots+1,INT_MAX})
    {
        assert(!Valid(n) && !HomeAt(Home(n)) && !SiteAt(Site(n)));
        assert(!std::strcmp(ThemeName(n),Name(0)));
        assert(!Theme(n) && !Tier(n) && !Cash(n) && !Donuts(n) && !Resource(n));
        if (n) assert(!Reach(n));
        DreamTown::Town t{}; DreamTown::Start(t,1); Garrison(n,t);
        assert(!DreamTown::Valid(t) && DreamTown::HQ(t)<0);
    }
    for (int edge:{INT_MIN,INT_MAX,-Extent(MaxSlots)-1,Extent(MaxSlots)+1})
    {
        assert(!SiteAt({edge,0}) && !SiteAt({0,edge}));
        assert(!HomeAt({edge,0}) && !HomeAt({0,edge}));
    }
    assert(Distance({INT_MIN,INT_MIN},{INT_MAX,INT_MAX})==INT_MAX);
    assert(Distance({-1,2},{3,-2})==4 && Distance({0,0},{3,2})==5);
    assert(Same(Neighbor({INT_MAX,INT_MAX},0),{INT_MAX,INT_MAX}));
    assert(Same(Neighbor({INT_MIN,INT_MIN},3),{INT_MIN,INT_MIN}));
    for (int q=-4;q<=4;++q)
        for (int r=-4;r<=4;++r)
        {
            const Hex origin{q,r};
            assert(Same(Neighbor(origin,-1),origin) && Same(Neighbor(origin,6),origin));
            for (int side=0;side<6;++side)
            {
                const Hex h=Neighbor(origin,side);
                assert(Distance(h,origin)==1 && Same(Neighbor(h,(side+3)%6),origin));
                assert(Distance(h,Neighbor(origin,(side+1)%6))==1);
            }
        }
    // Each point has exactly one inverse in its own layer and none in
    // the other layer. Every prefix of the sequence is a playable map.
    int previous=0;
    for (int slot=1;slot<=MaxSlots;++slot)
    {
        const auto town=Home(slot), post=Site(slot);
        assert(HomeAt(town)==slot && !SiteAt(town));
        assert(SiteAt(post)==slot && !HomeAt(post));
        const int extent=Extent(slot);
        assert(extent>=previous);
        previous=extent;
        for (const auto h:{town,post})
            assert(h.q>= -extent && h.q<=extent && h.r>= -extent && h.r<=extent);
        const int centre=1+(slot-1)/4*4;
        assert(Tier(centre)==1 && Distance(town,Site(centre))<=2);
        assert(Distance(town,post)>=1 && Distance(town,post)<=2);
        assert(Distance(town,post)<=HomeReach);
        // Every new arrival after the first can compete with at least one
        // existing address without first conquering an outpost. A full
        // district borders the next one on the spiral.
        if (slot>1)
        {
            const int first=centre>1 ? centre-4 : centre;
            bool nearby=false;
            for (int peer=first;peer<slot && !nearby;++peer)
                nearby=Distance(town,Home(peer))<=HomeReach;
            assert(nearby);
        }
        // Every post has a two-way edge to an earlier post. Induction
        // over slot numbers proves connectivity for every population.
        const int parent=slot==centre ? slot-4 : centre;
        if (parent>0)
        {
            const int steps=Distance(post,Site(parent));
            assert(steps<=Reach(parent) && steps<=Reach(slot));
            if (slot==centre) assert(steps==5);
        }
    }
    // Check that the inverse never invents a duplicate in the empty land.
    const int bound=Extent(MaxSlots);
    int towns=0, posts=0, scenic=0;
    for (int q=-bound;q<=bound;++q)
        for (int r=-bound;r<=bound;++r)
        {
            const Hex h{q,r};
            const int home=HomeAt(h),site=SiteAt(h);
            if (home) { ++towns; assert(!site && Same(Home(home),h)); }
            else if (site) { ++posts; assert(Same(Site(site),h)); }
            else ++scenic;
        }
    assert(towns==MaxSlots && posts==MaxSlots && scenic>MaxSlots);
    std::printf("PASS %d stable town and post pairs, two-way reach for every map prefix, %d open hexes.\n",
                towns,scenic);
}

void Economy()
{
    int counts[7][4]{};
    for (int first=1;first<=10000+512;first+=4)
    {
        int resources=0, available[4]{}, used=0;
        for (int i=first;i<first+4;++i)
        {
            const int theme=Theme(i),tier=Tier(i);
            assert(theme>=1 && theme<=6 && tier>=1 && tier<=3);
            assert(!std::strcmp(ThemeName(theme),Name(i)));
            assert(Name(i)[0] && Perk(i)[0] && Resource(i)==(theme<=3));
            assert(!(used & (1<<theme))); used|=1<<theme;
            if (Resource(i)) ++resources;
            ++available[tier]; ++counts[theme][tier];
            assert(Cash(i)>0 && Cash(i)<=96 && Donuts(i)>=0 && Donuts(i)<=4);
            assert((Donuts(i)>0)==(theme==1 || theme==3 || theme==6));
            assert(Reach(i)>=4 && Reach(i)<=7);
            assert(Resource(i) ? Reach(i)<=5 : Reach(i)>=6);
            DreamTown::Town town{};
            Garrison(i,town);
            assert(DreamTown::Valid(town) && DreamTown::Grade(town,1)==tier);
            assert(DreamTown::Total(town)==3*tier-1);
            assert(!town.cash && !town.bank && !town.box && !town.donuts);
            assert(DreamTown::Lots(town)==25 && DreamTown::Plots-DreamTown::Count(town,0)==tier*2+1);
            DreamTown::Town other{};
            DreamTown::Start(other,55);
            // Reusing a previously expanded home must never leak the host's
            // purchased land, residents or training timers to a planet site.
            other.expansion=DreamTown::MaxExpansion;
            other.kind[63]=other.level[63]=1;
            other.kind[12]=other.level[12]=0;
            other.crew[8]=1;
            other.training[6]=9;
            assert(DreamTown::Valid(other));
            Garrison(i,other);
            assert(!other.expansion && DreamTown::Valid(other));
            for(int r=0;r<DreamTown::Roles;++r)
                assert(town.crew[r]==other.crew[r] && !other.training[r]);
            for (int p=0;p<DreamTown::MaxPlots;++p)
                assert(town.kind[p]==other.kind[p] && town.level[p]==other.level[p]);
            // Simulate the regular owner's storage caps over a long production cycle.
            DreamTown::Town owner{}; DreamTown::Start(owner,i);
            owner.bank=DreamTown::MinI(DreamTown::Storage(owner),Cash(i)*60);
            owner.box=DreamTown::MinI(DreamTown::BoxSize(owner),Donuts(i)*60);
            const int cash=owner.bank,donuts=owner.box;
            assert(DreamTown::Valid(owner) && DreamTown::Act(owner,6,0,0)==0);
            assert(owner.cash==520+cash && owner.donuts==12+donuts && !owner.bank && !owner.box);
        }
        assert(resources==2 && available[1]==2 && available[2]==1 && available[3]==1);
    }
    for (int t=1;t<=6;++t)
        for (int k=1;k<=3;++k)
            assert(counts[t][k]>0);
    std::puts("PASS 10,512 active slots, six landmark themes, all three tiers, yields, storage and deterministic garrisons.");
}

void Captures()
{
    int starters=0, longest=0, advanced=0;
    for (int site=1;site<=1024;++site)
    {
        DreamTown::Town a{},b{};
        DreamTown::Start(a,site); Garrison(site,b);
        if (Tier(site)>1)
        {
            a.crew[0]=a.crew[1]=a.crew[2]=4;
            a.kind[1]=6; a.kind[2]=8;
            for (int p=0;p<DreamTown::Lots(a);++p) if (a.kind[p]) a.level[p]=3;
            ++advanced;
        }
        else ++starters;
        DreamRaid::State battle{};
        assert(DreamRaid::BeginCapture(battle,a,b)==0 && battle.capture);
        for (int tick=0;tick<battle.limit && DreamRaid::Active(battle);++tick)
        {
            DreamRaid::Bot(battle);
            DreamRaid::Step(battle);
        }
        assert(battle.tick>DreamRaid::Hz && battle.phase==DreamRaid::Victory);
        assert(DreamRaid::Percent(battle)>=90);
        longest=DreamTown::MaxI(longest,battle.tick);
        const auto result=DreamRaid::Settle(battle,a,b);
        assert(!result.error && result.won && DreamTown::Valid(a) && DreamTown::Valid(b));
        assert(DreamRaid::Settle(battle,a,b).error==DreamRaid::AlreadySettled);
    }
    assert(starters==512 && advanced==512);
    std::printf("PASS 90%% captures in %d six-recruit starter and %d veteran battles, longest %.1f seconds.\n",
                starters,advanced,double(longest)/DreamRaid::Hz);
}
}

int main()
{
    Geometry(); Economy(); Captures();
}
