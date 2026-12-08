#include "FamilySim.h"
#include "TownWire.h"
#include "RaidWire.h"
#include <array>
#include <cassert>
#include <cstdio>
#include <cstring>

using namespace DreamTown;
static bool Reload(Town t,Town& copy)
{
    std::array<int,FieldCount> values{};
    int index=0;
    Fields(t,[&](int& v){values[index++]=v;});
    return RestoreFields(copy,9,index,[&](int i,int& x){x=values[i];return true;});
}
int main()
{
    Town t{},copy{};
    Start(t,17);
    t.cash=5000;
    for (int k=10;k<=Kinds;++k)
    {
        assert(!Permitted(t,k) && Act(t,1,k-10,k)==RouteLocked && t.cash==5000);
        assert(Cost(k)>0 && Specialist(k)>=0 && *Perk(k));
        for (int n=1;n<k;++n) assert(std::strcmp(Name(k),Name(n)));
    }
    for (int r=0;r<FamilySim::Routes;++r)
    {
        FamilySim::State run{};
        assert(FamilySim::Start(run,r,r%FamilySim::Heroes));
        for (int n=0;n<FamilySim::Duration && FamilySim::Active(run);++n)
            FamilySim::Step(run,FamilySim::Bot(run));
        assert(run.outcome==1);
        const int base=Income(t);
        assert(FamilyFinish(t,r,FamilySim::Stars(run),run.score,run.tick)>0);
        assert(FamilyFinish(t,r,FamilySim::Stars(run),run.score,run.tick)==0);
        if (r>=5) assert(Income(t)==base+6 && Encore(t,r+5)==6);
        for (int k=10;k<=Kinds;++k)
        {
            assert(Permitted(t,k)==(r>=PermitRoute(k)));
            if (r!=PermitRoute(k)) continue;
            const int money=t.cash, income=Income(t);
            assert(Act(t,1,k-10,k)==Ok && t.cash==money-Cost(k));
            assert(Act(t,1,24,k)==AlreadyBuilt && t.cash==money-Cost(k));
            assert(Income(t)>income);
            if (k==15) assert(Income(t)==income+42);
        }
        assert(Reload(t,copy) && Income(copy)==Income(t));
    }
    assert(TrainTime(t,1)==19 && Capacity(t)==13 && Treats(t)==3 && Power(t,1)==1);
    assert(DreamRaid::Range(14)==3.f && DreamRaid::Durability(15,1)>0);
    assert(Act(t,2,0,0)==HouseFirst && Act(t,2,HQ(t),0)==Ok);
    for (int k=10;k<=Kinds;++k)
    {
        const int p=k-10;
        assert(Act(t,2,p,0)==Ok && Act(t,3,p,24)==Ok);
        assert(t.kind[24]==k && t.level[24]==2);
        const int money=t.cash, refund=SellValue(t,24);
        assert(Act(t,4,24,0)==Ok && t.cash==money+refund && Act(t,1,p,k)==Ok);
    }
    Town view=t;
    ClearFamily(view); ClearMidway(view);
    TownWire::Packet packet{};
    assert(Valid(view) && packet.Encode(view) && TownWire::Decode(packet.data,packet.size,copy));
    assert(Grade(copy,15)==1 && !FamilyTotal(copy) && !Reload(view,copy));
    view=t;view.kind[24]=15;view.level[24]=1;
    assert(!Reload(view,copy));
    Town other{};Start(other,12);
    DreamRaid::State battle{},live{};
    RaidWire::Packet frame{};
    assert(!DreamRaid::Begin(battle,other,t) && frame.Encode(battle));
    assert(RaidWire::Decode(frame.data,frame.size,live));
    for (int k=10;k<=Kinds;++k) assert(live.kind[k-10]==k);
    // Old bots may have occupied all 25 lots before the first campaign.
    for (int seed=0;seed<100;++seed)
    {
        Town bot{};Start(bot,seed);
        for (int n=0;n<500;++n){ Tick(bot,30); Bot(bot,n+seed); }
        assert(!Count(bot,0));
        for (int k=10;k<=Kinds;++k) assert(!Count(bot,k));
        for (int n=0;n<10;++n)assert(FamilyFinish(bot,n,1,5,600)==10);
        for (int n=0;n<100;++n){Tick(bot,30);Bot(bot,n*2+seed);}
        assert(Valid(bot) && Reload(bot,copy));
        for (int k=10;k<=Kinds;++k)assert(Count(bot,k)==1);
    }
    std::puts("Road Trip: 6 permits, encore profits, owner saves, scouts, commerce, invasion frames and 100 full bot towns passed.");
}
