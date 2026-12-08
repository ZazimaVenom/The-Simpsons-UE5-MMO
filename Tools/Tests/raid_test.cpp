#include "DreamRaid.h"
#include <array>
#include <cassert>
#include <climits>
#include <cstdio>
#include <utility>

namespace
{
using namespace DreamRaid;
using DreamTown::Town;
using Record=std::array<int,DreamTown::FieldCount>;

Record Snapshot(Town t)
{
    Record out{};
    int i=0;
    DreamTown::Fields(t,[&](int& v){ out[i++]=v; });
    assert(i==DreamTown::FieldCount);
    return out;
}

Town Starter(int seed=0)
{
    Town t;
    DreamTown::Start(t,seed);
    return t;
}

void Check(const State& s)
{
    assert(s.tick>=0 && s.tick<=s.limit);
    assert(s.limit>=600 && s.limit<=1200);
    assert(s.sent>=0 && s.sent<=MaxUnits);
    assert(s.guards>=0 && s.guards<=MaxGuards);
    assert(s.rally>=0 && s.rally<=100);
    assert(s.focus==-1 || (DreamTown::IsPlot(s.focus) && s.hp[s.focus]>0));
    int deployed[DreamTown::Roles]{}, alive=0, occupied=0, destroyed=0;
    for (int i=0;i<s.sent+s.guards;++i)
    {
        const bool guard=i>=s.sent;
        const auto& u=guard ? s.guard[i-s.sent] : s.units[i];
        assert(DreamTown::IsRole(u.role));
        assert(u.maxHp>0 && u.maxHp<=255 && u.hp>=0 && u.hp<=u.maxHp);
        assert(u.x>=-1 && u.y>=-1 && u.x<=DreamTown::SideOf(s) && u.y<=DreamTown::SideOf(s));
        assert(u.target>=-1 && u.target<(guard ? s.sent : DreamTown::MaxPlots+s.guards));
        assert(u.cd>=0 && u.cd<=30 && u.flash>=0 && u.flash<=5 && u.swing>=0 && u.swing<=5);
        if (!guard) { ++deployed[u.role]; alive+=u.hp>0; }
    }
    for (int r=0;r<DreamTown::Roles;++r)
    {
        assert(deployed[r]==s.deployed[r]);
        assert(s.ready[r]>=0 && s.ready[r]+deployed[r]<=MaxUnits);
        assert(Available(s,r)<=Reserve(s));
    }
    assert(alive==s.count && Casualties(s)==s.sent-s.count);
    assert(Reserve(s)>=0 && Reserve(s)+s.sent<=MaxUnits);
    for (int p=0;p<DreamTown::Lots(s);++p)
    {
        assert(s.maxHp[p]==Durability(s.kind[p],s.level[p]));
        assert(s.hp[p]>=0 && s.hp[p]<=s.maxHp[p] && s.maxHp[p]<=1023);
        assert(s.aim[p]>=-1 && s.aim[p]<s.sent);
        assert(s.cd[p]>=0 && s.cd[p]<=30 && s.flash[p]>=0 && s.flash[p]<=5);
        if (s.kind[p]) { ++occupied; destroyed+=!s.hp[p]; }
    }
    assert(occupied==s.total && destroyed==s.broken);
    assert((s.phase==Victory)==(!s.hp[s.hq] || Percent(s)>=50));
    if (s.phase==Defeat) assert(!s.count && !Reserve(s));
    if (s.phase==Timeout) assert(s.tick==s.limit);
}

void Commands()
{
    Town a=Starter(), b=Starter(2), bad{};
    State s;
    assert(Begin(s,a,a)==DreamTown::SelfVisit);
    assert(Begin(s,bad,b)==DreamTown::BadTown);
    b.shield=2;
    assert(Begin(s,a,b)==DreamTown::Protected);
    b.shield=0; a.cooldown=1;
    assert(Begin(s,a,b)==DreamTown::Resting);
    a.cooldown=0;
    for (int& n:a.crew) n=0;
    assert(Begin(s,a,b)==DreamTown::NoCrew);
    assert(!Active(s) && !Ended(s));
    a=Starter(); a.shield=100;
    const auto before=Snapshot(a), other=Snapshot(b);
    assert(!Begin(s,a,b,INT_MIN) && s.limit==600 && s.focus==-1 && s.guards==2);
    assert(Begin(s,a,b)==DreamTown::Busy);
    assert(Settle(s,a,b).error==InProgress);
    assert(Reserve(s)==6 && s.sent==0);
    for (int v : {INT_MIN,-1,INT_MAX})
    {
        assert(Deploy(s,v,0)==DreamTown::BadRole);
        assert(Deploy(s,0,v)==InvalidGate);
        assert(Deploy(s,0,0,v)==InvalidWave);
        assert(Rally(s,v)==DreamTown::BadPlot);
    }
    assert(Deploy(s,DreamTown::Roles,0)==DreamTown::BadRole);
    assert(Deploy(s,3,0)==InvalidWave);
    assert(Deploy(s,0,20)==InvalidGate && Deploy(s,0,0,0)==InvalidWave);
    assert(Deploy(s,2,0,2)==InvalidWave && Deploy(s,1,0,3)==InvalidWave);
    assert(Rally(s,0)==DreamTown::EmptyLot && Rally(s,25)==DreamTown::BadPlot);
    assert(Reserve(s)==6 && s.sent==0 && s.rally==0 && s.focus==-1);
    assert(!Rally(s,12) && s.rally==100 && s.focus==12);
    assert(Rally(s,12)==RallyBusy);
    for (int i=0;i<70;++i) Step(s);
    assert(s.focus==-1 && s.rally==30);
    for (int i=0;i<30;++i) Step(s);
    assert(!s.rally && !Rally(s,12));
    assert(!Deploy(s,0,0,2) && Available(s,0)==1 && Reserve(s)==4);
    const float startY=s.units[0].y;
    for (int i=0;i<10;++i) Step(s);
    assert(s.units[0].y!=startY && s.units[0].target==12);
    assert(Active(s) && !s.broken && s.sent==2 && s.count==2);
    assert(Snapshot(a)==before && Snapshot(b)==other);
    Withdraw(s);
    assert(s.phase==Retreat && Deploy(s,0,1)==NotPlaying && Rally(s,12)==NotPlaying);
    const int tick=s.tick;
    Step(s); Bot(s);
    assert(s.tick==tick && Begin(s,a,b)==DreamTown::Busy);
    assert(!Settle(s,a,b).error && s.settled);
    assert(a.losses==1 && a.raids==1 && a.shield==0 && b.holds==1 && b.cash==540);
    assert(a.cooldown==75 && b.shield==75 && DreamTown::Total(a)==6);
    const auto once=Snapshot(a), twice=Snapshot(b);
    assert(Settle(s,a,b).error==AlreadySettled && Snapshot(a)==once && Snapshot(b)==twice);
    DreamTown::Tick(a,75); DreamTown::Tick(b,75);
    assert(Begin(s,a,b,INT_MAX)==0 && s.limit==1200 && !s.settled);
    for (int i=1;i<FirstDrop;++i) { Step(s); assert(Active(s)); }
    Step(s);
    assert(s.phase==Retreat && !Casualties(s));
    assert(!Settle(s,a,b).error && a.losses==2 && b.holds==2);
}

void AllPaths()
{
    Town a=Starter(), b=Starter(1);
    a.crew[0]=12; a.crew[1]=a.crew[2]=0;
    // Every gate, target and crew track. The route stays clear of even a
    // completely occupied 5x5 board and reaches the intended lot.
    for (int gate=0;gate<Gates;++gate)
    {
        State s;
        assert(!Begin(s,a,b) && Deploy(s,0,gate,MaxWave+1)==InvalidWave);
        for (int j=0;j<MaxUnits/MaxWave;++j) assert(!Deploy(s,0,gate,MaxWave));
        assert(!Reserve(s) && Deploy(s,0,gate)==InvalidWave);
        for (int p=0;p<DreamTown::Lots(s);++p)
            for (int i=0;i<MaxUnits;++i)
            {
                Unit u=s.units[i];
                for (int t=0;t<240 && Detail::ToLot(u,p)>.71f*.71f;++t)
                {
                    Detail::Walk(u,float(p%5),float(p/5),Track(i),.043f,.71f);
                    if (u.x<-.36f || u.x>4.36f || u.y<-.36f || u.y>4.36f) continue;
                    assert(std::abs(u.x-std::round(u.x))>=.36f || std::abs(u.y-std::round(u.y))>=.36f);
                }
                assert(Detail::ToLot(u,p)<=.71f*.71f);
            }
    }
}

void Waves()
{
    Town a=Starter(), b=Starter(2);
    b.kind[2]=9; b.level[2]=1;
    State s;
    assert(!Begin(s,a,b,60));
    assert(!Deploy(s,0,2));
    bool police=false, guard=false, retaliated=false;
    for (int i=0;i<300 && s.count;++i)
    {
        Step(s); Check(s);
        police|=s.swing[2]>0;
        guard|=s.guard[0].swing || s.guard[1].swing;
        retaliated|=s.units[0].swing>0;
    }
    assert(police && guard && retaliated);
    assert(!s.count && Reserve(s)==5 && Active(s));
    while (Active(s)) Step(s);
    assert(s.phase==Timeout && s.tick==600);
    assert(!Settle(s,a,b).error);
    assert(a.crew[0]==2 && a.crew[1]==2 && a.crew[2]==1);
    assert(b.kind[2]==9 && b.level[2]==1);
    a=Starter(); b=Starter();
    a.crew[0]=1; a.crew[1]=a.crew[2]=0;
    assert(!Begin(s,a,b) && !Deploy(s,0,2));
    while (Active(s)) Step(s);
    assert(s.phase==Defeat && Casualties(s)==1 && s.tick<s.limit);
    assert(!Settle(s,a,b).error && !DreamTown::Total(a));
}

void Choices()
{
    // Same town, same three residents, no rally. Entry side alone changes
    // which buildings are reached first and whether the defenders can hold.
    int wins=0, losses=0;
    for (int gate=0;gate<Gates;++gate)
    {
        Town a=Starter(), b=Starter(1);
        State s;
        assert(!Begin(s,a,b) && !Deploy(s,1,gate,2) && !Deploy(s,2,gate));
        while (Active(s) && s.count) Step(s);
        if (s.phase==Victory) ++wins;
        else { assert(Reserve(s)==3 && !s.count); ++losses; }
    }
    assert(wins && losses);

    // Direct checks for local coverage, structural damage slowing responses,
    // and disabling the building completely once its health reaches zero.
    Town a=Starter(), b=Starter(1);
    State s;
    assert(!Begin(s,a,b) && !Deploy(s,2,0));
    const int p=s.hq;
    Detail::Defend(s,p);
    assert(!s.cd[p] && s.aim[p]==-1);
    s.units[0].x=1.5f; s.units[0].y=2.f;
    Detail::Defend(s,p);
    const int base=s.cd[p];
    assert(base>0 && s.aim[p]==0);
    s.hp[p]/=2; s.cd[p]=0;
    Detail::Defend(s,p);
    assert(s.cd[p]>base);
    s.hp[p]=0; s.cd[p]=0;
    Detail::Defend(s,p);
    assert(!s.cd[p]);
}

void Economy()
{
    Town a=Starter(), b=Starter(4);
    a.cash=DreamTown::MaxCash-50;
    a.training[0]=5;
    b.bank=600;
    State s;
    assert(!Begin(s,a,b));
    int waves=0;
    while (Active(s))
    {
        const int n=s.sent;
        Bot(s); Step(s); Check(s);
        if (n!=s.sent) ++waves;
        if (s.tick%Hz==0) { DreamTown::Tick(a,1); DreamTown::Tick(b,1); }
    }
    assert(waves>=3 && s.phase==Victory && s.broken==2 && s.hp[s.hq]>0);
    const int income=b.bank;
    const auto result=Settle(s,a,b);
    assert(!result.error && result.won && result.loot==50 && a.cash==DreamTown::MaxCash);
    assert(b.bank==income-15 && b.cash==520 && b.shield==150 && a.cooldown==75);
    assert(a.victories==1 && b.defeats==1 && DreamTown::Total(a)==7-Casualties(s));
    assert(DreamTown::Valid(a) && DreamTown::Valid(b));
    for (int p=0;p<DreamTown::Lots(s);++p) assert(b.kind[p]==s.kind[p] && b.level[p]==s.level[p]);
}

void Population()
{
    int wins=0,holds=0,house=0,half=0,fastest=1200,slowest=0;
    for (int seed=0;seed<1000;++seed)
    {
        Town a=Starter(seed), b=Starter(seed+1);
        const int ages[]={0,20,50,90,200};
        auto grow=[](Town& t,int id,int turns)
        {
            for (int i=0;i<turns;++i)
            {
                DreamTown::Tick(t,40);
                DreamTown::Bot(t,id+i);
            }
        };
        grow(a,seed,ages[seed%5]); grow(b,seed+1,ages[seed/5%5]);
        State s;
        assert(!Begin(s,a,b));
        const int n=DreamTown::Total(a), initialBank=b.bank;
        while (Active(s))
        {
            Bot(s); Step(s); Check(s);
            assert(s.tick<=s.limit);
        }
        assert(s.tick>Hz && s.sent>0);
        fastest=DreamTown::MinI(fastest,s.tick);
        slowest=DreamTown::MaxI(slowest,s.tick);
        if (s.phase==Victory)
        {
            ++wins;
            if (!s.hp[s.hq]) ++house;
            else { assert(Percent(s)>=50); ++half; }
        }
        else ++holds;
        const auto result=Settle(s,a,b);
        assert(!result.error && result.won==(s.phase==Victory));
        assert(DreamTown::Total(a)==n-Casualties(s));
        assert(initialBank>=b.bank && initialBank-b.bank<=DreamTown::MinI(75,initialBank/5));
        assert(DreamTown::Valid(a) && DreamTown::Valid(b));
    }
    assert(wins && holds && house && half);
    std::printf("1,000 live invasions passed (%d wins, %d holds, %d house, %d half, %.1f-%.1fs).\n",
        wins,holds,house,half,fastest/10.,slowest/10.);
}
} // namespace

int main()
{
    Commands(); AllPaths(); Waves(); Choices(); Economy(); Population();
}
