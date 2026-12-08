// Exercise the real host reward, save and snapshot paths without Unreal.
#include "TownWire.h"
#include "FamilySim.h"
#include <algorithm>
#include <array>
#include <cassert>
#include <climits>
#include <cstdio>
#include <cstring>

namespace
{
using namespace DreamTown;
using Record=std::array<int,FieldCount>;
static_assert(FamilyCourses==FamilySim::Routes && FamilyMaxTicks==FamilySim::Duration &&
              FamilyMaxScore==FamilySim::MaxScore && FamilySim::Heroes==5);
static_assert(TodaySaveFieldCount==88 && FamilyFieldCount==31 && FamilySaveFieldCount==119 && FieldCount==243 && NightSaveFieldCount==150 && ReelSaveFieldCount==135 && StorySaveFieldCount==125);
Record Save(Town t)
{
    Record a{};
    int n=0;
    Fields(t,[&](int& v){assert(n<FieldCount);a[n++]=v;});
    assert(n==FieldCount);
    return a;
}
bool Read(Town& t,const Record& a,int version=9,int count=FieldCount)
{
    return RestoreFields(t,version,count,[&](int i,int& v)
    {
        assert(i>=0 && i<count && i<FieldCount);
        v=a[i];
        return true;
    });
}
void Progress()
{
    Town t{};
    Start(t,31);
    assert(!FamilyTotal(t) && FamilyUnlocked(t,0));
    const auto initial=Save(t);
    for (int route:{INT_MIN,-1,1,FamilyCourses,INT_MAX})
    {
        assert(!FamilyUnlocked(t,route));
        assert(FamilyFinish(t,route,1,500,500)==-1 && Save(t)==initial);
    }
    for (int bad:{INT_MIN,-1,INT_MAX})
    {
        assert(FamilyFinish(t,0,bad,300,500)==-1);
        assert(FamilyFinish(t,0,1,bad,500)==-1);
        assert(FamilyFinish(t,0,1,300,bad)==-1 && Save(t)==initial);
    }
    assert(FamilyFinish(t,0,0,500,500)==-1 && FamilyFinish(t,0,4,500,500)==-1);
    assert(FamilyFinish(t,0,1,500,0)==-1 && FamilyFinish(t,0,1,500,FamilyMaxTicks+1)==-1);
    assert(FamilyFinish(t,0,1,FamilyMaxScore+1,123)==-1 && Save(t)==initial);
    Town damaged=t;
    damaged.cash=-1;
    assert(FamilyFinish(damaged,0,1,500,100)==-1 && !FamilyTotal(damaged));
    for (int route=0;route<FamilyCourses;++route)
    {
        assert(FamilyUnlocked(t,route) && !FamilyUnlocked(t,route+1));
        assert(FamilyFinish(t,route,1,2500,4000)==10);
        assert(FamilyFinish(t,route,3,1700,3200)==20);
        assert(FamilyFinish(t,route,2,2800,3900)==0);
        assert(FamilyFinish(t,route,1,100,2500)==0);
        assert(t.familyStars[route]==3 && t.familyBest[route]==2800 && t.familyTicks[route]==2500);
        const Record save=Save(t);
        assert(save[88+route]==3 && save[98+route]==2800 && save[108+route]==2500);
        assert(Read(t,save) && FamilyFinish(t,route,3,2800,2500)==0 && Save(t)==save);
        assert(Valid(t) && FamilyTotal(t)==(route+1)*3 && TodayBalance(t)==(route+1)*30);
    }
    for (int i=0;i<FamilyCourses;++i)
    {
        auto corrupted=Save(t);
        corrupted[88+i]=0;
        assert(!Read(t,corrupted)); // score and time without a clear
        corrupted[98+i]=corrupted[108+i]=0;
        if (i<FamilyCourses-1) assert(!Read(t,corrupted)); // non-contiguous
    }
    assert(!FamilyUnlocked(t,FamilyCourses) && t.tickets==300);
}
void Overflow()
{
    Town t{};
    Start(t,7);
    t.tickets=MaxTickets-2;
    TodayOpen(t,20612,true);
    assert(FamilyFinish(t,0,3,2000,1000)==30 && t.familyPending==28);
    TodayAdvance(t,1,1000);
    assert(t.todayPending==12 && t.familyPending==28 && TodayBalance(t)==MaxTickets+40);
    assert(Read(t,Save(t)));
    TodayOpen(t,20613,true);
    assert(t.todayPending==12 && t.familyPending==28 && FamilyFinish(t,0,3,2500,1050)==0);
    assert(MidwayTrade(t,0)==Ok && !t.todayPending && t.familyPending==10 && t.tickets==MaxTickets);
    assert(MidwayUpgrade(t,1)==Ok && !t.familyPending && t.tickets==MaxTickets-30 && Valid(t));
    t.tickets=MaxTickets;
    for (int i=1;i<FamilyCourses;++i) assert(FamilyFinish(t,i,3,FamilyMaxScore,FamilyMaxTicks)==30);
    assert(t.familyPending==270 && Valid(t));
    for (int j=0;j<9;++j)
    {
        const int balance=TodayBalance(t);
        assert(MidwayTrade(t,0)==Ok && TodayBalance(t)==balance-30 && t.tickets==MaxTickets);
    }
    assert(!t.familyPending && Valid(t));
}
void Legacy()
{
    Town t{},out{};
    Start(t,55);
    TodayOpen(t,19003,true);
    t.tickets=MaxTickets;
    TodayAdvance(t,1,1000);
    const auto old=Save(t);
    assert(FamilyFinish(t,0,3,3000,850)==30);
    const auto full=Save(t);
    assert(!Read(out,full,4,119) && !Read(out,full,5,88));
    assert(Read(out,full,4,88) && Save(out)==old);
    assert(TodayCompleted(out)==1 && out.todayPending==12 && !FamilyTotal(out));
    assert(Read(out,full) && Save(out)==full && out.familyPending==30);
    for (int x:{-1,31,INT_MAX})
    {
        auto bad=full;
        bad[FamilySaveFieldCount-1]=x;
        assert(!Read(out,bad) && Save(out)==full);
    }
    for (int v=2;v<=4;++v)
    {
        auto bad=full;
        int i=0;
        while(t.kind[i]) ++i;
        bad[2+i]=10;
        bad[27+i]=1;
        assert(!Read(out,bad,v,v==2 ? 68 : v==3 ? 82 : 88) && Save(out)==full);
    }
}
void Wire()
{
    Town t{};
    Start(t,22);
    TownWire::Packet clean,p,q;
    assert(clean.Encode(t) && clean.data[0]==1);
    for (int flags=0;flags<4;++flags)
    {
        Start(t,22);
        if (flags&2) TodayOpen(t,20218,true);
        for (int route=0;route<FamilyCourses;++route)
        {
            if (flags&1) t.tickets=MaxTickets;
            assert(FamilyFinish(t,route,3,FamilyMaxScore,FamilyMaxTicks)==30);
            if (!(flags&1)) t.tickets=0; // spent all tickets, records must survive
            assert(p.Encode(t) && p.data[0]==5+flags);
            Town decoded{};
            assert(TownWire::Decode(p.data,p.size,decoded) && Save(decoded)==Save(t));
            assert(q.Encode(decoded) && p.size==q.size && !std::memcmp(p.data,q.data,p.size));
            for (int n=0;n<p.size;++n)
                assert(!TownWire::Decode(p.data,n,decoded) && Save(decoded)==Save(t));
            assert(!TownWire::Decode(p.data,p.size+1,decoded));
            Town redacted=t;
            ClearMidway(redacted);ClearToday(redacted);ClearFamily(redacted);
            assert(q.Encode(redacted) && q.size==clean.size && !std::memcmp(q.data,clean.data,q.size));
        }
    }
    Start(t,22);
    assert(FamilyFinish(t,0,1,1,1)==10);
    t.tickets=0;
    assert(p.Encode(t) && p.size==clean.size+3);
    Town out{};
    for (int x:{0,2,11,15,17})
    {
        q=p;
        q.data[clean.size]=static_cast<unsigned char>(x);
        assert(!TownWire::Decode(q.data,q.size,out));
    }
    for (int x:{0,1,4})
    {
        q=p;
        q.data[clean.size+1]=static_cast<unsigned char>(x);
        assert(!TownWire::Decode(q.data,q.size,out));
    }
}
}
int main()
{
    Progress();Overflow();Legacy();Wire();
    std::puts("PASS ten family routes, independent records, star payouts, held tickets, format 4 migration and private compact snapshots.");
}
