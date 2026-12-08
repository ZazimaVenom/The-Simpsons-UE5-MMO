#include "DreamTown.h"
#include "DreamRaid.h"
#include "DreamSim.h"
#include <array>
#include <cassert>
#include <climits>
#include <cstdio>
#include <random>
#include <set>
#include <vector>
namespace
{
using namespace DreamTown;
using Record=std::array<int,FieldCount>;
Record Save(Town t)
{
    Record a{};
    int pos=0;
    Fields(t,[&](int& value){ assert(pos<FieldCount); a[std::size_t(pos++)]=value; });
    assert(pos==FieldCount);
    return a;
}
Town Load(const Record& a)
{
    Town t{};
    int pos=0;
    Fields(t,[&](int& value){ value=a[std::size_t(pos++)]; });
    return t;
}
void Rejected(Town& t,int op,int p,int k,int code)
{
    const auto before=Save(t);
    assert(Act(t,op,p,k)==code && code!=Ok);
    assert(Save(t)==before);
}
void TestManagement()
{
    Town t{}; assert(!Valid(t));
    Start(t,1);
    assert(Valid(t) && Grade(t,1)==1 && Total(t)==6 && Capacity(t)==12);
    assert(HQ(t)==12 && Income(t)==43 && Treats(t)==1);
    const auto initial=Save(t);
    for (int v : {INT_MIN,-1,INT_MAX})
        for (int i=0;i<FieldCount;++i)
        {
            auto bad=initial; bad[std::size_t(i)]=v;
            assert(!Valid(Load(bad)));
        }
    Rejected(t,1,12,2,Occupied);
    Rejected(t,1,0,1,NoHouse);
    Rejected(t,4,12,0,NoSale);
    Rejected(t,4,0,0,EmptyLot);
    Rejected(t,6,0,0,NoIncome);
    Rejected(t,5,0,1,NeedBuilding);
    Tick(t,29); assert(!t.bank && !t.box && t.clock==29);
    Tick(t,1); assert(t.bank==43 && t.box==1 && !t.clock);
    assert(!Act(t,6,0,0) && t.cash==563 && t.donuts==13);
    assert(!Act(t,3,12,0) && HQ(t)==0 && t.kind[12]==0);
    Rejected(t,3,0,0,Occupied);
    assert(!Act(t,1,1,6));
    Rejected(t,2,1,0,HouseFirst);
    assert(!Act(t,1,2,8) && t.cash==228);
    assert(!Act(t,5,0,1) && t.training[1]==21);
    Rejected(t,5,0,1,Busy);
    Rejected(t,4,1,0,TrainingHere);
    assert(!Act(t,5,0,0) && !Act(t,5,0,2));
    assert(Reserved(t)==9 && t.donuts==10);
    const auto checkpoint=Save(t);
    auto restored=Load(checkpoint);
    assert(Valid(restored) && Save(restored)==checkpoint);
    Tick(t,16); assert(t.crew[0]==4 && t.crew[1]==2 && t.crew[2]==1);
    Tick(t,5); assert(t.crew[1]==3 && !t.training[1]);
    Tick(t,4); assert(t.crew[2]==2 && !t.training[2]);
    Tick(restored,25); assert(Save(restored)==Save(t));
    Tick(t,INT_MAX); assert(t.bank==Storage(t) && t.box==BoxSize(t));
    assert(!Act(t,6,0,0));
    assert(!Act(t,2,0,0) && Grade(t,1)==2);
    assert(!Act(t,2,1,0) && TrainTime(t,1)==17);
    const int refund=SellValue(t,1),cash=t.cash;
    assert(!Act(t,4,1,0) && t.cash==cash+refund);
    Rejected(t,5,0,1,NeedBuilding);
    t.cash=MaxCash;
    assert(!Act(t,1,1,7));
    const int boosted=Income(t);
    assert(!Act(t,3,1,24) && Income(t)<boosted);
    assert(!Act(t,2,HQ(t),0) && Grade(t,1)==3);
    Rejected(t,2,HQ(t),0,Limit);
    t.crew[0]+=Capacity(t)-Reserved(t);
    Rejected(t,5,0,0,FullCrew);
    for (int p=0;p<Lots(t);++p) if (t.kind[p]==5) Rejected(t,4,p,0,Rehouse);
    t.cash=MaxCash; t.donuts=MaxDonuts;
    Tick(t,Payday);
    Rejected(t,6,0,0,FullWallet);
    assert(Valid(t));
}
void TestRaids()
{
    Town a{},b{};
    Start(a,1); Start(b,2);
    const int p=HQ(b), oldDef=Defence(b,p);
    assert(Act(b,1,2,9)==0 && Defence(b,p)>oldDef);
    assert(!Act(b,3,2,24) && Defence(b,p)==oldDef);
    Tick(b,120);
    DreamRaid::State raid{};
    assert(DreamRaid::Begin(raid,a,a)!=0);
    const auto initialA=Save(a),initialB=Save(b);
    assert(!DreamRaid::Begin(raid,a,b));
    assert(!DreamRaid::Deploy(raid,0,1));
    for (int i=0;i<DreamRaid::Hz;++i) DreamRaid::Step(raid);
    assert(DreamRaid::Active(raid) && Save(a)==initialA && Save(b)==initialB);
    DreamRaid::Withdraw(raid);
    const auto result=DreamRaid::Settle(raid,a,b);
    assert(!result.error && !result.won && a.losses==1 && b.holds==1);
    assert(a.cooldown==RaidWait && b.shield>0 && Valid(a) && Valid(b));
    const auto savedA=Save(a),savedB=Save(b);
    assert(DreamRaid::Settle(raid,a,b).error && Save(a)==savedA && Save(b)==savedB);
    auto x=Load(savedA),y=Load(savedB);
    auto freshA=Load(initialA),freshB=Load(initialB);
    assert(DreamRaid::Begin(raid,x,freshB)!=0 && DreamRaid::Begin(raid,freshA,y)!=0);
    Tick(x,x.cooldown); Tick(y,y.shield);
    assert(!DreamRaid::Begin(raid,x,y));
    for (int& count:x.crew) count=0;
    DreamRaid::State empty{};
    assert(DreamRaid::Begin(empty,x,y)!=0);
}
void Fuzz()
{
    Town a{},b{};
    Start(a,9);Start(b,19);
    std::mt19937 rng(0x5eed);
    auto Arg=[&]()->int { const auto n=rng()%36u; return n==0 ? INT_MAX:n==1 ? INT_MIN:int(n)-5; };
    for (int i=0;i<50000;++i)
    {
        auto oldA=Save(a),oldB=Save(b);
        const int op=Arg(), plot=Arg(), arg=Arg();
        int error=0;
        if (i%4==0)
        {
            DreamRaid::State raid{};
            assert(!DreamRaid::Begin(raid,a,b));
            error=i%8 ? DreamRaid::Deploy(raid,op,plot,arg) : DreamRaid::Rally(raid,plot);
            assert(Save(a)==oldA && Save(b)==oldB); // no economy writes during a command
        }
        else error=Act(a,op,plot,arg);
        if (error) assert(Save(a)==oldA && Save(b)==oldB);
        Tick(a,i%15);Tick(b,i%13);
        if (i%8==0) { Bot(a,i); Bot(b,i+5); }
        assert(Valid(a) && Valid(b));
    }
}
void TestTowns()
{
    constexpr int count=1000;
    std::vector<Town> towns(count);
    std::vector<Dream::Runner> standings(count);
    std::set<Record> layouts;
    for (int i=0;i<count;++i)
    {
        auto& t=towns[std::size_t(i)];
        Start(t,i+1);
        assert(Valid(t));
        layouts.insert(Save(t));
    }
    assert(layouts.size()>=12);
    // Exercise concurrent battles on a shared town clock, including production
    // and recruit completions while both owners are locked to their battle.
    struct Battle { int from,to; DreamRaid::State raid; };
    std::vector<Battle> activeRaids;
    std::array<bool,count> busy{};
    int wins=0,holds=0,validRaids=0;
    std::array<int,Roles> deployed{};
    constexpr int seconds=1800;
    for (int now=1;now<=seconds;++now)
    {
        for (int i=0;i<count;++i)
        {
            auto& t=towns[std::size_t(i)];
            Tick(t,1);
            if (!busy[i] && now%5==0) Bot(t,i*8191+now);
            assert(Valid(t));
        }
        if (now%5==0 && now<=seconds-100)
        {
            for (int i=now%31;i<count;i+=31)
            {
                auto& a=towns[std::size_t(i)];
                if (busy[i] || a.cooldown || Total(a)<2) continue;
                // Search up to 24 neighbours as in host bot scheduling.
                for (int tryNo=0;tryNo<24;++tryNo)
                {
                    const int j=(i+101+(now%233)+tryNo)%count;
                    auto& b=towns[std::size_t(j)];
                    if (busy[j] || b.shield) continue;
                    auto& match=activeRaids.emplace_back(Battle{i,j,{}});
                    assert(!DreamRaid::Begin(match.raid,a,b));
                    busy[i]=busy[j]=true;
                    break;
                }
            }
        }
        for (std::size_t index=0;index<activeRaids.size();)
        {
            auto& match=activeRaids[index];
            auto& raid=match.raid;
            for (int step=0;step<DreamRaid::Hz && DreamRaid::Active(raid);++step)
            {
                DreamRaid::Bot(raid);
                DreamRaid::Step(raid);
            }
            if (DreamRaid::Active(raid)) { ++index; continue; }
            const int i=match.from,j=match.to;
            auto& a=towns[std::size_t(i)]; auto& b=towns[std::size_t(j)];
            const auto result=DreamRaid::Settle(raid,a,b);
            assert(!result.error && Valid(a) && Valid(b));
            for (int r=0;r<Roles;++r) deployed[r]+=raid.deployed[r];
            ++validRaids;
            if (result.won) ++wins; else ++holds;
            const auto first=std::size_t(result.won ? i:j),second=std::size_t(result.won ? j:i);
            Dream::Rank(standings[first],standings[second],20);
            busy[i]=busy[j]=false;
            match=activeRaids.back();
            activeRaids.pop_back();
        }
    }
    assert(activeRaids.empty());
    for (int n:deployed) assert(n>0); // each role actually invaded in a live bot match
    int totalRP=0,active=0,three=0,seen=0;
    for (int i=0;i<count;++i)
    {
        const auto& t=towns[std::size_t(i)];
        assert(Valid(t) && Save(Load(Save(t)))==Save(t));
        if (t.raids>0) ++active;
        if (Grade(t,1)==3) ++three;
        for (int k:t.kind) seen|=1<<k;
        totalRP+=standings[std::size_t(i)].rp;
    }
    assert(totalRP==1000*count && active==count && three>=count*95/100 && (seen&1022)==1022);
    assert(wins>validRaids/5 && holds>validRaids/5 && validRaids>=count && validRaids==wins+holds);
    // Heavy losses may delay an upgrade while fresh recruits are trained.
    // Even the most heavily contested towns must still be able to recover.
    for (int i=0;i<count;++i)
    {
        auto& t=towns[std::size_t(i)];
        for (int elapsed=5;elapsed<=600 && Grade(t,1)<3;elapsed+=5)
        {
            Tick(t,5);
            Bot(t,i*8191+seconds+elapsed);
        }
        assert(Valid(t) && Grade(t,1)==3);
    }
    std::printf("PASS 1,000 towns over 1,800 simulated seconds. %d raids, %d attacker wins, %d defensive holds. "
                "%d reached house level 3, all 1,000 after recovery. All ten roles deployed. All towns invaded. RP balanced.\n",validRaids,wins,holds,three);
}
}
int main()
{
    TestManagement(); TestRaids(); Fuzz(); TestTowns();
    std::puts("PASS building, adjacency, training, timed production, save schema, 50,000 adversarial requests and shield checks.");
}
