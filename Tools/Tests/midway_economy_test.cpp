// Portable tests exercise the same code used by account .sav, bot JSON and the host.
#include "DreamTown.h"
#include <algorithm>
#include <array>
#include <cassert>
#include <climits>
#include <cstdio>

namespace
{
using namespace DreamTown;
using Record=std::array<int,FieldCount>;
Record Save(Town t)
{
    Record data{};
    int i=0;
    Fields(t,[&](int& n){ assert(i<FieldCount); data[i++]=n; });
    assert(i==FieldCount);
    return data;
}
bool Load(Town& t,int format,int count,const Record& data,int failAt=-1)
{
    return RestoreFields(t,format,count,[&](int i,int& n)
    {
        assert(i>=0 && i<count && i<FieldCount);
        n=data[i];
        return i!=failAt;
    });
}
void TestMigration()
{
    static_assert(LegacyFieldCount==68 && MidwayFieldCount==82 && TodaySaveFieldCount==88 && FamilySaveFieldCount==119 && FieldCount==243 && NightSaveFieldCount==150 && ReelSaveFieldCount==135 && StorySaveFieldCount==125);
    // Build a format 2 fixture independently from the current field visitor.
    Record fixture{};
    fixture[0]=8921; fixture[1]=127;
    fixture[2+12]=1; fixture[27+12]=3;
    fixture[2+2]=3; fixture[27+2]=2;
    fixture[52]=4; fixture[53]=2; fixture[54]=3;
    fixture[55]=5;
    fixture[58]=113; fixture[59]=17; fixture[60]=832; fixture[61]=42; fixture[62]=22;
    fixture[63]=59; fixture[64]=27; fixture[65]=31; fixture[66]=28; fixture[67]=7;
    Town t{};
    Start(t,17);
    assert(MidwayFinish(t,2,2500,3,18)>0);
    assert(Load(t,2,68,fixture) && !HasMidway(t));
    const auto upgraded=Save(t);
    assert(std::equal(fixture.begin(),fixture.begin()+68,upgraded.begin()));
    assert(t.cash==8921 && t.donuts==127 && t.kind[2]==3 && t.level[2]==2 &&
           t.kind[12]==1 && t.level[12]==3 && t.crew[1]==2 && t.training[0]==5 &&
           t.clock==22 && t.shield==113 && t.cooldown==17 && t.bank==832 && t.box==42 &&
           t.raids==59 && t.holds==27 && t.victories==31 && t.losses==28 && t.defeats==7);
    for (int i=0;i<3;++i) assert(t.midLevel[i]==1 && MidwayFinish(t,i,3500+i,3,33+i)==24);
    assert(MidwayUpgrade(t,1)==Ok);
    const auto current=Save(t);
    Town restored{};
    assert(Load(restored,3,82,current) && Save(restored)==current);
    for (int format : {-1,0,1,2,3,4,INT_MAX})
        for (int count=-1;count<=83;++count)
        {
            if ((format==2 && count==68) || (format==3 && count==82)) continue;
            assert(!Load(restored,format,count,current) && Save(restored)==current);
        }
    for (int i=0;i<MidwayFieldCount;++i)
    {
        assert(!Load(restored,3,82,current,i) && Save(restored)==current);
        auto bad=current;
        bad[i]=INT_MAX;
        assert(!Load(restored,3,82,bad) && Save(restored)==current);
        if (i<68) assert(!Load(restored,2,68,bad) && Save(restored)==current);
    }
}
void TestEconomy()
{
    Town t{};
    Start(t,154);
    const auto initial=Save(t);
    assert(!HasMidway(t) && !t.tickets);
    for (int n : {INT_MIN,-1,3,INT_MAX})
    {
        assert(!MidwayCost(t,n) && !MidwayReward(t,n,4200,3));
        assert(!MidwayFinish(t,n,4200,3,20) && MidwayUpgrade(t,n)==BadCommand);
        assert(MidwayTrade(t,n)==BadCommand && Save(t)==initial);
    }
    assert(MidwayTrade(t,2)==BadCommand);
    assert(MidwayUpgrade(t,0)==NeedTickets && MidwayTrade(t,1)==NeedTickets);
    assert(!MidwayFinish(t,1,0,3,0) && !MidwayFinish(t,1,INT_MAX,3,1));
    assert(!MidwayFinish(t,1,-1,3,0) && !MidwayFinish(t,1,900,4,1));
    assert(!MidwayFinish(t,1,3000,2,-1) && !MidwayFinish(t,1,3000,2,601));
    assert(!MidwayFinish(t,1,3000,-1,0) && Save(t)==initial);
    assert(!MidwayFinish(t,0,0,0,0) && t.midPlays[0]==1 && !t.tickets);
    assert(!MidwayFinish(t,0,675,0,1) && !t.tickets); // No passive ticket farming.
    assert(MidwayFinish(t,0,4200,3,42)==24 && t.midPlays[0]==3);
    assert(MidwayFinish(t,0,2100,2,7)==16 && t.midPlays[0]==4);
    assert(t.midBest[0]==4200 && t.midStars[0]==3 && t.midCombo==42);
    assert(MidwayCost(t,0)==40 && MidwayUpgrade(t,0)==Ok && !t.tickets && t.midLevel[0]==2);
    assert(MidwayReward(t,0,4200,3)==30 && MidwayReward(t,1,4200,3)==24);
    assert(MidwayCost(t,0)==85);
    t.tickets=84;
    assert(MidwayUpgrade(t,0)==NeedTickets && t.tickets==84);
    t.tickets=85;
    assert(MidwayUpgrade(t,0)==Ok && !t.tickets && t.midLevel[0]==3);
    assert(MidwayReward(t,0,4200,3)==36 && MidwayCost(t,0)==0);
    assert(MidwayUpgrade(t,0)==BoothMaxed && t.midLevel[0]==3);
    t.tickets=MaxTickets-2;
    t.midPlays[0]=MaxCounter;
    assert(MidwayReward(t,0,4200,3)==2 && MidwayFinish(t,0,4200,3,8)==2);
    assert(!MidwayFinish(t,0,99999,3,600) && t.tickets==MaxTickets && t.midPlays[0]==MaxCounter);
    assert(t.midBest[0]==99999 && t.midCombo==600 && Valid(t));
    t.cash=MaxCash-149; t.donuts=MaxDonuts-4; t.tickets=75;
    auto before=Save(t);
    assert(MidwayTrade(t,0)==FullWallet && MidwayTrade(t,1)==FullWallet && Save(t)==before);
    --t.cash; --t.donuts;
    assert(MidwayTrade(t,0)==Ok && t.cash==MaxCash && t.tickets==45);
    assert(MidwayTrade(t,1)==Ok && t.donuts==MaxDonuts && t.tickets==0);
    t.midLevel[1]=0;
    before=Save(t);
    assert(MidwayUpgrade(t,0)==BadTown && MidwayTrade(t,0)==BadTown);
    assert(MidwayBotShop(t,1)==BadTown && !MidwayFinish(t,1,2200,2,19) && Save(t)==before);
}
void TestBotShop()
{
    for (int id=1;id<=1000;++id)
    {
        Town t{};
        Start(t,id);
        int received=0,spent=0;
        for (int turn=0;turn<80;++turn)
        {
            const int game=(turn+id)%3;
            const int score=1000+int(Mix(std::uint32_t(turn+100*id))%4000);
            const int stars=score<2000 ? 1 : score<3400 ? 2 : 3;
            const int credit=MidwayReward(t,game,score,stars);
            assert(MidwayFinish(t,game,score,stars,turn)==credit);
            received+=credit;
            auto old=t;
            const int result=MidwayBotShop(t,turn-id);
            if (result!=Ok) assert(result==NeedTickets && Save(t)==Save(old));
            else
            {
                const int price=old.tickets-t.tickets;
                int expected=(t.cash-old.cash)/150*30+(t.donuts-old.donuts)/5*45;
                for (int i=0;i<3;++i)
                    if (t.midLevel[i]!=old.midLevel[i]) expected+=MidwayCost(old,i);
                assert(price==expected && price>0);
                spent+=price;
            }
            assert(Valid(t) && t.tickets==received-spent);
        }
        for (int i=0;i<3;++i) assert(t.midLevel[i]==3 && t.midPlays[i]>=26);
        assert(t.cash>520 || t.donuts>12);
    }
}
}
int main()
{
    TestMigration(); TestEconomy(); TestBotShop();
    std::puts("PASS format 2 -> 3 migration, strict restore, payouts, upgrades, prizes and 80,000 bot shopping turns.");
}
