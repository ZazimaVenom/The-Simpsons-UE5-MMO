// Exercise the same issue, reward, persistence and wire rules as the plugin.
#include "TownWire.h"
#include <algorithm>
#include <array>
#include <cassert>
#include <climits>
#include <cstdio>
#include <cstring>
#include <set>
#include <string>

namespace {
using namespace DreamTown;
using Record=std::array<int,FieldCount>;

Record Write(Town t)
{
    Record data{};
    int index=0;
    Fields(t,[&](int& n){assert(index<FieldCount); data[index++]=n;});
    assert(index==FieldCount);
    return data;
}
bool Read(Town& t,const Record& data,int format=9,int count=FieldCount,int failAt=-1)
{
    return RestoreFields(t,format,count,[&](int i,int& n)
    {
        assert(i>=0 && i<count && i<FieldCount);
        n=data[i]; return i!=failAt;
    });
}
void VerifyWire(const Town& t)
{
    TownWire::Packet p;
    assert(p.Encode(t));
    const bool owner=t.todayDay>0;
    assert(p.data[0]==(HasMidway(t) ? 2 : 1)+(owner ? 2 : 0));
    Town copy{};
    assert(TownWire::Decode(p.data,p.size,copy) && Write(copy)==Write(t));
    const auto snapshot=Write(copy);
    for(int n=0;n<p.size;++n)
        assert(!TownWire::Decode(p.data,n,copy) && Write(copy)==snapshot);
    assert(!TownWire::Decode(p.data,p.size+1,copy) && Write(copy)==snapshot);
}
void IssueAndSettlement()
{
    std::set<std::string> editions;
    int trials=0;
    for(int day=20520;day<20547;++day)
    {
        std::array<int,3> order{0,1,2};
        do
        {
            Town t{};
            Start(t,42);
            TodayOpen(t,day,true);
            assert(Valid(t) && !TodayCompleted(t) && t.todayDay==day);
            VerifyWire(t);
            std::string names;
            for(int s=0;s<3;++s)
            {
                names+=TodayName(t,s);
                assert(std::strlen(TodayHint(t,s))<=50 && TodayDestination(t,s)>=0 && TodayDestination(t,s)<=5);
            }
            editions.insert(names);
            int total=0,n=0;
            for(int s:order)
            {
                TodayAdvance(t,s,TodayGoal(t,s)-1);
                assert(t.tickets==total && TodayCompleted(t)==n);
                TodayAdvance(t,s,INT_MAX);
                total+=TodayReward(s);
                if(++n==3) total+=TodayBonus;
                assert(t.tickets==total && TodayCompleted(t)==n && Valid(t));
                VerifyWire(t);
                Record saved=Write(t); t={};
                assert(Read(t,saved) && Write(t)==saved);
                TodayAdvance(t,s,INT_MAX);
                TodayOpen(t,day,true);
                TodayOpen(t,day-1,true);
                TodayOpen(t,INT_MAX,true);
                TodayAdvance(t,-1,INT_MAX);
                assert(Write(t)==saved);
            }
            assert(total==60);
            TodayOpen(t,day,false);
            assert(TodayCompleted(t)==3 && t.tickets==60);
            TodayOpen(t,day+1,true);
            assert(!TodayCompleted(t) && !t.todayMode && t.tickets==60 && Valid(t));
            ++trials;
        } while(std::next_permutation(order.begin(),order.end()));
    }
    assert(editions.size()==27 && trials==162);
    std::printf("PASS %d daily editions, %d completion orders, one sweep bonus, UTC rollover, replay and clock rollback.\n",
        int(editions.size()),trials);
}
void Persistence()
{
    static_assert(FieldCount==243 && NightSaveFieldCount==150 && ReelSaveFieldCount==135 && StorySaveFieldCount==125 && FamilySaveFieldCount==119 && TodaySaveFieldCount==88 && MidwayFieldCount==82 && LegacyFieldCount==68);
    Town before{};
    Start(before,926);
    assert(MidwayFinish(before,2,3700,3,63)==24);
    auto old=Write(before);
    TodayOpen(before,20888,true);
    TodayAdvance(before,0,1);TodayAdvance(before,1,1000);
    const Record current=Write(before);
    Town out{};
    assert(Read(out,old,3,82) && Write(out)==old && !out.todayDay);
    assert(Read(out,current,4,88) && Write(out)==current);
    assert(Read(out,current) && Write(out)==current);
    for(int v=0;v<=10;++v) for(int size=-1;size<=FieldCount+1;++size)
    {
        if((v==2 && size==68) || (v==3 && size==82) || (v==4 && size==88) || (v==5 && size==119) || (v==6 && size==125) || (v==7 && size==135) || (v==8 && size==150) || (v==9 && size==243)) continue;
        assert(!Read(out,current,v,size) && Write(out)==current);
    }
    for(int i=0;i<FieldCount;++i)
    {
        assert(!Read(out,current,9,FieldCount,i) && Write(out)==current);
        for(int corrupt:{INT_MIN,-1,INT_MAX})
        {
            Record bad=current;
            bad[i]=corrupt;
            assert(!Read(out,bad) && Write(out)==current);
        }
    }
    Record orphan=current;
    orphan[82]=0;
    assert(!Read(out,orphan));
    orphan=current;orphan[86]=1;
    assert(!Read(out,orphan));
    VerifyWire(out);
    ClearMidway(out);
    ClearToday(out);
    VerifyWire(out);
    assert(!out.tickets && !out.todayDay && !out.todayPending && !TodayCompleted(out));
    std::puts("PASS formats 3/4 to 9 migration, strict 243-field restore, canonical private snapshots and legacy redaction.");
}
void AlternateRoutes()
{
    Town t{};
    Start(t,7);
    TodayOpen(t,20521,true);
    assert(Act(t,5,0,1)==NeedBuilding && !TodayCompleted(t));
    assert(Act(t,5,0,0)==Ok && TodayCompleted(t)==1 && t.tickets==8);
    TodayAdvance(t,2,TodayGoal(t,2)/2+1);
    TodayOpen(t,20521,false);
    assert(t.todayMode==1 && t.todayProgress[2]==2);
    TodayOpen(t,20521,true);
    assert(t.todayMode==1 && TodayDestination(t,2)==0);
    assert(Act(t,2,12,0)==Ok && TodayCompleted(t)==2 && t.tickets==24);
    TodayOpen(t,20522,true);
    assert(!t.todayMode && TodayGoal(t,0)==100);
    for(int i=0;i<3;++i){Tick(t,30);assert(Act(t,6,0,0)==Ok);}
    assert(TodayCompleted(t)==1 && t.tickets==32);
    TodayVictory(t);TodayVictory(t);
    assert(TodayCompleted(t)==2 && t.tickets==48);
    assert(MidwayFinish(t,1,0,0,0)==0 && t.tickets==48);
    TodayOpen(t,20523,false);
    for(int i=0;i<4;++i){Tick(t,30);assert(Act(t,6,0,0)==Ok);}
    assert(TodayCompleted(t)==2 && t.tickets==72);
    t.tickets=MaxTickets-1;
    TodayAdvance(t,1,1000);
    assert(t.tickets==MaxTickets && t.todayPending==35 && Valid(t));
    VerifyWire(t);
    const Record saved=Write(t);
    t={};
    assert(Read(t,saved));
    TodayOpen(t,20524,true);
    assert(t.todayPending==35 && TodayBalance(t)==MaxTickets+35);
    assert(MidwayTrade(t,0)==Ok && t.todayPending==5 && t.tickets==MaxTickets);
    assert(MidwayTrade(t,0)==Ok && !t.todayPending && t.tickets==MaxTickets-25 && Valid(t));
    std::puts("PASS successful actions only, training and production alternatives, disabled midway, conquest and held tickets.");
}
}
int main(){IssueAndSettlement(); Persistence(); AlternateRoutes();}
