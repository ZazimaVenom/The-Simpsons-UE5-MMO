// Springfield crew and land. Exercises real host rules independently of UE.
#include "DreamTown.h"
#include <array>
#include <cassert>
#include <climits>
#include <cstdio>
#include <cstring>

namespace
{
using namespace DreamTown;
static_assert(Roles==10 && LegacyRoles==3 && NightSaveFieldCount==150);
static_assert(CrewSaveFieldCount==164 && FieldCount==243 && Plots==25 && MaxPlots==64);
using Record=std::array<int,FieldCount>;

Record Save(Town t)
{
    int i=0;
    Record a{};
    Fields(t,[&](int v){assert(i<FieldCount); a[i++]=v;});
    assert(i==FieldCount);
    return a;
}
bool Read(Town& t,const Record& data,int version=9,int size=FieldCount)
{
    return RestoreFields(t,version,size,[&](int i,int& v) {
        assert(i>=0 && i<size && i<FieldCount);
        v=data[i];
        return true;
    });
}
void Reject(Town& t,int op,int p,int arg,int expected)
{
    const auto before=Save(t);
    assert(Act(t,op,p,arg)==expected && expected!=Ok);
    assert(before==Save(t));
}
Town Campus()
{
    Town t{};
    Start(t,33);
    t.cash=MaxCash;
    t.donuts=MaxDonuts;
    for (int k:{4,6,7,8,5,5,5})
    {
        const int p=BotPlot(t,k,123);
        assert(OpenLot(t,p) && Act(t,1,p,k)==Ok);
    }
    assert(Valid(t) && Capacity(t)>=Total(t)+Roles);
    return t;
}
void Training()
{
    Town starter{};
    Start(starter,1);
    assert(CrewDiversity(starter)==3 && CrewBonus(starter)==0 && Income(starter)==43);
    assert(CrewAt(starter,-1)==-1 && CrewAt(starter,6)==-1);
    assert(!IsRole(-1) && !IsRole(10) && !Required(INT_MAX) && !TrainTime(starter,-1));
    for (int r:{-1,10,INT_MAX,INT_MIN}) Reject(starter,5,0,r,BadRole);
    for (int r:{3,4,8,9}) Reject(starter,5,0,r,NeedBuilding);
    for (int r:{5,6,7}) assert(Act(starter,5,0,r)==Ok);
    assert(Reserved(starter)==9 && Total(starter)==6 && CrewBonus(starter)==0);
    Tick(starter,15);
    assert(starter.crew[6]==1 && !starter.crew[5] && !starter.crew[7]);
    assert(CrewAt(starter,6)==6 && CrewBonus(starter)==0);
    Tick(starter,2);
    assert(starter.crew[7]==1 && CrewDiversity(starter)==5 && CrewBonus(starter)==5);
    Tick(starter,3);
    assert(Total(starter)==9 && starter.crew[5]==1 && CrewAt(starter,6)==5);
    assert(Income(starter)==48);

    auto town=Campus();
    const int income=Income(town);
    for (int r=0;r<Roles;++r)
    {
        assert(*AbilityName(r) && *Specialty(r) && *CrewName(r));
        for(int j=0;j<r;++j)
        {
            assert(std::strcmp(AbilityName(r),AbilityName(j))!=0);
            assert(std::strcmp(CrewName(r),CrewName(j))!=0);
        }
        Town poor=town;
        poor.cash=TrainCost(r)-1;
        Reject(poor,5,0,r,NotEnoughCash);
        if (TrainDonuts(r))
        {
            poor.cash=TrainCost(r);
            poor.donuts=TrainDonuts(r)-1;
            Reject(poor,5,0,r,NeedDonuts);
        }
        const int cash=town.cash, donuts=town.donuts, ready=town.crew[r];
        assert(Act(town,5,0,r)==Ok && town.training[r]==TrainTime(town,r));
        assert(town.cash==cash-TrainCost(r) && town.donuts==donuts-TrainDonuts(r) && town.crew[r]==ready);
        Reject(town,5,0,r,Busy);
        if (Count(town,Required(r))==1)
            for (int p=0;p<Lots(town);++p) if (town.kind[p]==Required(r)) Reject(town,4,p,0,TrainingHere);
        auto fast=Campus();
        const int venue=Required(r);
        for (int p=0;p<Lots(fast);++p)
            if (fast.kind[p]==1 || fast.kind[p]==venue) fast.level[p]=3;
        assert(Valid(fast) && TrainTime(fast,r)==TrainTime(town,r)-8);
        fast.shopOwned|=1;
        assert(Valid(fast) && TrainTime(fast,r)==TrainTime(town,r)-10 && TrainTime(fast,r)>0);
    }
    assert(Reserved(town)==16 && Total(town)==6 && Income(town)==income);
    auto working=Save(town);
    Town again{};
    assert(Read(again,working) && Save(again)==working);
    Tick(again,25);
    assert(Valid(again) && Total(again)==16 && Reserved(again)==16 && CrewDiversity(again)==10);
    assert(CrewBonus(again)==15 && Income(again)==income+15);
    for(int i=0;i<Roles;++i) assert(again.crew[i]==town.crew[i]+1 && !again.training[i]);
    for(int n=0;n<=Roles;++n) assert(CrewBonusFor(n)==(n<5?0:n<8?5:n<10?10:15));

    const int cash=again.cash,donuts=again.donuts;
    assert(Act(again,RetireOp,again.crew[8],8)==Ok && CrewDiversity(again)==9 && CrewBonus(again)==10);
    assert(again.cash==cash && again.donuts==donuts);
    Reject(again,RetireOp,1,8,CrewChanged);
    Reject(again,RetireOp,0,9,CrewChanged);
    Reject(again,RetireOp,1,Roles,BadRole);
    Reject(again,7,0,0,BadCommand);
    assert(Act(again,RetireOp,4,0)==Ok);
    Reject(again,RetireOp,4,0,CrewChanged);
    for(int& ready:again.crew) ready=0;
    again.crew[4]=1;
    Reject(again,RetireOp,1,4,LastResident);
    assert(Valid(again));
}
void Catchup()
{
    // Cross the first recruit to trigger each bonus on either side of
    // payday. A large host tick must give the same income as 1s updates.
    for (int ready:{4,7,9})
    for (int clock=0;clock<Payday;++clock)
    for (int remaining=1;remaining<=19;++remaining)
    {
        auto t=Campus();
        for (int i=0;i<Roles;++i) t.crew[i]=i<ready;
        t.clock=clock;
        t.training[ready]=remaining;
        assert(Valid(t));
        auto copy=t;
        for (int i=0;i<92;++i) Tick(t,1);
        Tick(copy,92);
        assert(Valid(t) && Save(copy)==Save(t));
    }
}
void LandAndRecords()
{
    Town t{};
    Start(t,8);
    const auto original=Save(t);
    assert(original[52]==3 && original[53]==2 && original[54]==1);
    assert(Count(t,0)==21 && !OpenLot(t,25) && !OpenLot(t,63));
    Reject(t,1,25,2,BadPlot);
    Reject(t,3,HQ(t),25,BadPlot);
    t.cash=MaxCash;
    for (int tier=0;tier<MaxExpansion;++tier)
    {
        const int old=Lots(t);
        const int cost=LandCost(tier);
        t.donuts=cost-1;
        auto before=Save(t);
        assert(!Expand(t,tier) && before==Save(t));
        t.donuts=cost;
        assert(Expand(t,tier) && !t.donuts && !Expand(t,tier));
        assert(Lots(t)==(6+tier)*(6+tier) && SideOf(t)==6+tier);
        assert(Act(t,1,old,2)==Ok);
        const int end=Lots(t)-1;
        assert(Act(t,1,end,5)==Ok && Act(t,3,HQ(t),end-1)==Ok && HQ(t)==end-1);
        assert(Act(t,2,HQ(t),0)==(tier<2?Ok:Limit));
        assert(Valid(t) && Count(t,2)==tier+2 && Count(t,5)==tier+2);
        for (int p=0;p<Lots(t);++p)
        {
            assert(Lot(Col(p),Row(p))==p);
            for(int q=0;q<Lots(t);++q)
                assert(Dist(p,q)==AbsI(Col(p)-Col(q))+AbsI(Row(p)-Row(q)));
        }
    }
    assert(!Expand(t,MaxExpansion) && !OpenLot(t,MaxPlots) && !OpenLot(t,-1));
    assert(Act(t,1,Lot(7,5),7)==Ok && Act(t,1,Lot(6,5),2)==Ok);
    assert(Power(t,Lot(6,5))==1 && Power(t,Lot(0,4))==0);
    t.donuts=42;
    t.crew[6]=2;
    t.training[4]=22;
    const auto extended=Save(t);
    assert(extended[150+6-3]==2 && extended[157+4-3]==22 && extended[164]==3);
    assert(extended[165+Lot(6,5)-25]==2 && extended[204+Lot(6,5)-25]==1);
    Town restored{};
    assert(Read(restored,extended) && Save(restored)==extended);
    assert(!Read(restored,extended,8,FieldCount) && !Read(restored,extended,9,NightSaveFieldCount));
    assert(Save(restored)==extended);
    assert(Read(restored,original,8,NightSaveFieldCount) && Save(restored)==original);
    for(int i=NightSaveFieldCount;i<FieldCount;++i)
    {
        auto bad=original;
        bad[i]=INT_MAX;
        assert(!Read(restored,bad) && Save(restored)==original);
    }
    auto bad=extended; bad[CrewSaveFieldCount]=0;
    assert(!Read(restored,bad) && Save(restored)==original);
    for(int p=0;p<Lots(t);++p)
    {
        t.kind[p]=p==63?1:5;
        t.level[p]=3;
    }
    for(int& timer:t.training) timer=0;
    assert(Valid(t) && Capacity(t)==160);
    t.crew[0]+=Capacity(t)-Total(t);
    assert(Valid(t) && Total(t)==160);
    Reject(t,5,0,5,FullCrew);
    for (int& count:t.crew) count=0;
    t.crew[5]=159;
    assert(Act(t,5,0,5)==Ok && Reserved(t)==160);
    Tick(t,Payday);
    assert(Valid(t) && t.crew[5]==160);
    Reject(t,5,0,5,FullCrew);
    assert(Read(restored,Save(t)) && restored.crew[5]==160);
}
void Planning()
{
    for(int i=0;i<100;++i)
    {
        Town t{};
        Start(t,i);
        for(int step=0;step<500;++step)
        {
            Tick(t,30);Bot(t,step+i);
            assert(Valid(t));
        }
        assert(Grade(t,1)==3 && t.expansion==3 && !Count(t,0));
        assert(CrewDiversity(t)==Roles && Total(t)<=Capacity(t));
    }
    auto full=Campus();
    full.crew[0]+=Capacity(full)-Reserved(full);
    full.cash=MaxCash;
    for (int i=0;i<7;++i)
    {
        assert(BotTrain(full,std::uint32_t(i)) && Valid(full));
        Tick(full,25);
    }
    assert(CrewDiversity(full)==Roles && Reserved(full)==Capacity(full));
}
}
int main()
{
    Training(); Catchup(); LandAndRecords(); Planning();
    std::puts("PASS ten queues, training venues, retirement guards, 1710 payout comparisons, 243-field saves, all 64 lots and 100 full bot towns.");
}
