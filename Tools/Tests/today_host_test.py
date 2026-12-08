"""Exercise Springfield Today through host simulation, RPCs and owner snapshots.

The stand-in clock supplies a fixed issue. Scores, live input acceptance, rewards,
board routing, snapshots and town persistence use production code.
"""
from host_adapter import src
from test_driver import compile_and_run

src+=r"""
namespace TodayTest {
using namespace DreamTown;
struct Host: ADreamWorldMode {
    UDreamAccounts db;
    ADreamController local[3]{};
    Host(){
        *GetDefault<UDreamSettings>()=UDreamSettings{};
        SpringfieldClock::issue=20520;
        FPlatformTime::now+=500;
        Accounts=&db;
        Seats.Reserve(32);
        LastTownSecond=FPlatformTime::now;
        NextPlanetBot=NextTownRaid=NextMidwayBot=NextNightBot=LastTownSecond+100000;
    }
    ADreamController& Join(int i,const FString& name){
        auto& pc=local[i];pc.host=this;
        if(!db.Find(name))db.Create(name,1,0);
        Admit(&pc,name);
        assert(pc.bReady && pc.bTownReady && pc.Panel==5 && Seat(&pc));
        return pc;
    }
    void TownTimePasses(int seconds){
        FPlatformTime::now+=seconds;
        TickTowns(FPlatformTime::now);
    }
};
void PlayDream(Host& host,ADreamController& pc){
    auto& s=*host.Seat(&pc);
    FPlatformTime::now+=.45;
    pc.ServerSelect(0);
    assert(pc.Panel==0 && !s.bInTown);
    const int goal=TodayGoal(s.Town,1);
    for(int step=0;step<2200 && s.Town.todayProgress[1]<goal;++step){
        FPlatformTime::now+=1./30.;
        const auto input=Dream::Bot(s.Run);
        const int bits=(input.x<0 ? 1 : input.x>0 ? 2 : 0) |
            (input.y<0 ? 4 : input.y>0 ? 8 : 0) | (input.jump ? 16 : 0) | (input.action ? 32 : 0);
        pc.ServerMoveDream(uint8(bits));
        host.Simulate(1.f/30.f);
    }
    assert(s.Town.todayProgress[1]==goal);
    pc.ServerTownView(0);
    assert(pc.Town.todayProgress[1]==goal && pc.Panel==5);
}
int Park(Host& host,ADreamController& pc){
    auto& s=*host.Seat(&pc);
    FPlatformTime::now+=.5;
    pc.OpenMidway();
    assert(pc.bShowMidway && s.bMidwayOpen);
    FPlatformTime::now+=.5;
    pc.MidwayCommand(1,0);
    const int run=pc.MidwayRun;
    assert(run && run==s.MidwayId);
    const auto prev=s.Town;
    for(int tick=0;tick<DreamMidway::Duration+2 && s.MidwayId;++tick){
        FPlatformTime::now+=1./DreamMidway::Hz;
        const int lane=DreamMidway::Bot(s.Midway,98);
        if(lane>=0) pc.ServerMidway(2,lane,run);
        host.TickMidway(1.f/DreamMidway::Hz);
    }
    assert(!s.MidwayId && DreamMidway::Ended(pc.Midway) && pc.Midway.score>=TodayGoal(prev,2));
    const int base=MidwayReward(prev,0,pc.Midway.score,DreamMidway::Stars(pc.Midway));
    assert(base>0 && pc.Town.tickets==s.Town.tickets);
    const int total=pc.Town.tickets;
    for(int n=0;n<20;++n)pc.ServerMidway(2,n%3,run);
    host.TickMidway(.1f);
    assert(pc.Town.tickets==total && s.Town.tickets==total);
    pc.MidwayCommand(6,0);
    pc.CloseMidway();
    return base;
}
void FromNewTown(){
    Host host;
    auto& pc=host.Join(0,"simpson");
    auto& other=host.Join(1,"flanders");
    auto& s=*host.Seat(&pc);
    assert(pc.Town.todayDay==20520 && !TodayCompleted(pc.Town));
    // A local wallet edit and stale lot command cannot submit a stamp.
    pc.Town.tickets=9999;pc.Town.todayProgress[0]=2;
    pc.ServerTownAct(88,0,0,0,0,0);
    assert(!s.Town.tickets && !TodayCompleted(s.Town) && !pc.Town.tickets);
    for(int n=1;n<=2;++n){
        host.TownTimePasses(30); pc.TownAct(6,0,0);
        assert(pc.Town.todayProgress[0]==n && s.Town.todayProgress[0]==n);
        FPlatformTime::now+=.2;
        pc.TownAct(6,0,0);
        assert(pc.Town.todayProgress[0]==n);
    }
    assert(pc.Town.tickets==8 && !other.Town.tickets);
    PlayDream(host,pc); assert(pc.Town.tickets==20);
    const int prize=Park(host,pc);
    assert(pc.Town.tickets==60+prize && TodayCompleted(pc.Town)==3);
    assert(host.db.towns.at(pc.UserName).tickets==60+prize);
    other.ServerTownView(pc.SeatId);
    assert(other.RivalId==pc.SeatId && !other.RivalTown.todayDay && !TodayCompleted(other.RivalTown));
    assert(!other.RivalTown.tickets && !other.RivalTown.todayPending);
    host.Logout(&pc);
    auto& back=host.Join(2,"simpson");
    assert(TodayCompleted(back.Town)==3 && back.Town.tickets==60+prize);
    const int second=Park(host,back);
    assert(back.Town.tickets==60+prize+second);
    ++SpringfieldClock::issue;
    host.TownTimePasses(2);
    assert(!TodayCompleted(back.Town) && back.Town.todayDay==20521 && back.Town.tickets==60+prize+second);
    back.TownAct(5,0,0);
    assert(TodayCompleted(back.Town)==1 && back.Town.tickets==68+prize+second);
    --SpringfieldClock::issue;
    host.TownTimePasses(1);
    assert(back.Town.todayDay==20521 && TodayCompleted(back.Town)==1);
    std::puts("PASS first-day card through host RPCs, replay, reopening, private scouts, midnight, backward clock and local edits.");
}
void BotPlay(){
    Host host;
    host.Bots=3;
    GetDefault<UDreamSettings>()->BotManagementSeconds=2;
    for(int i=1;i<=host.Bots;++i){
        auto& seat=host.Seats.Add(i);
        seat.bBot=seat.Run.bot=true;
        seat.Run.id=i;
        seat.Name=FString::Printf("bot_%04d",i);
        seat.Run.unlocks=511;
        Dream::Enter(seat.Run,i+1);
        Start(seat.Town,i);
    }
    GetDefault<UDreamSettings>()->bEnableRanked=false;
    for(int tick=0;tick<2100;++tick){
        FPlatformTime::now+=1./30.;
        host.Simulate(1.f/30.f);
        host.TickTowns(FPlatformTime::now);
    }
    auto& bot=host.Seats.FindChecked(1);
    // This bot has finished four permanent missions alongside the two
    // Channel 6 goals. Reconcile additional Dream Reels earnings and actual
    // shopping separately from these two existing award streams.
    assert(TodayCompleted(bot.Town)==2 && bot.Town.questStep==5);
    int extra=0;
    for(int i=1;i<bot.Town.questStep;++i)extra+=Quest(i).tickets;
    const int reels=ReelTotal(bot.Town)*ReelStarTickets;
    int shopping=0;
    for(int item=ShopServices+1;item<=ShopItems;++item)
        if(Owned(bot.Town,item)) shopping+=Product(item).price;
    assert(extra==20 && reels>0 && shopping>0 && bot.Town.tickets==20+extra+reels-shopping);
    const Town before=bot.Town;
    host.StartMidway(bot,0);
    for(int tick=0;tick<DreamMidway::Duration+2;++tick)host.TickMidway(1.f/DreamMidway::Hz);
    assert(TodayCompleted(bot.Town)==3 && bot.Town.midPlays[0]==1);
    const int gamePrize=MidwayReward(before,0,bot.Midway.score,DreamMidway::Stars(bot.Midway));
    assert(bot.Town.questStep==before.questStep && bot.Town.tickets==60+extra+reels-shopping+gamePrize-40);
    assert(bot.Town.midLevel[0]+bot.Town.midLevel[1]+bot.Town.midLevel[2]==4);
    std::puts("PASS bot Channel 6, Springfield Stories and Dream Reels awards, shop spending, park payout and exact booth upgrade expense.");
}
void RaceProgress(){
    Host host;
    auto& pc=host.Join(0,"lisa");auto& other=host.Join(1,"bart");
    auto& left=*host.Seat(&pc);auto& right=*host.Seat(&other);
    pc.ServerQueue(); other.ServerQueue();
    host.Simulate(1.f/30.f);
    assert(left.Rival==right.Run.id && right.Rival==left.Run.id);
    for(int step=0;step<1500 && left.Rival;++step){
        FPlatformTime::now+=1./30.;
        for(auto* seat:{&left,&right}){
            const auto input=Dream::Bot(seat->Run);
            const int mask=(input.x<0 ? 1 : input.x>0 ? 2 : 0) |
                (input.y<0 ? 4 : input.y>0 ? 8 : 0) | (input.jump ? 16 : 0) | (input.action ? 32 : 0);
            seat->Owner->ServerMoveDream(uint8(mask));
        }
        host.Simulate(1.f/30.f);
    }
    assert(!left.Rival && !right.Rival && left.bInTown && right.bInTown);
    for(auto* p:{&pc,&other}){
        const auto& saved=host.db.towns.at(p->UserName);
        assert(p->Town.todayProgress[1]==TodayGoal(p->Town,1) && p->Town.tickets==12);
        assert(!p->Self.score && saved.tickets==12 && saved.todayProgress[1]==p->Town.todayProgress[1]);
    }
    std::puts("PASS ranked race points credit each seat, survive runner restoration and update both private records.");
}
void NewsKeys(){
    Host host;
    auto& pc=host.Join(0,"brockman");
    auto tap=[&](EKeys::Key key){
        FPlatformTime::now+=.5;
        pc.key=key;pc.PlayerTick(1.f/60.f);
        pc.key=EKeys::None;pc.PlayerTick(1.f/60.f);
    };
    for(auto close:{EKeys::T,EKeys::Escape,EKeys::N}){
        tap(EKeys::N);assert(pc.bShowToday && pc.Panel==5 && !pc.bShowMidway && !pc.bShowPlanet);
        tap(close);assert(!pc.bShowToday && pc.Panel==5 && !pc.bConfirmLeave);
    }
    for(auto jump:{EKeys::K,EKeys::P,EKeys::L}){
        tap(EKeys::N);assert(pc.bShowToday);
        tap(jump);assert(!pc.bShowToday);
        if(jump==EKeys::K)assert(pc.bShowMidway);
        if(jump==EKeys::P)assert(pc.bShowPlanet);
        if(jump==EKeys::L)assert(pc.Panel==1);
        tap(EKeys::N);assert(!pc.bShowToday);
        tap(EKeys::Escape);
        assert(pc.Panel==5 && !pc.bShowMidway && !pc.bShowPlanet && !pc.bShowToday);
    }
    pc.bConfirmLeave=true;
    tap(EKeys::N);assert(!pc.bShowToday);
    std::puts("PASS Channel 6 opens with N, closes with N/T/Escape, hands off to K/P/L and respects leave confirmation.");
}
void HeldBalance(){
    Host host;
    host.db.Create("smithers",1,0);
    Town& saved=host.db.towns.at("smithers");
    saved.tickets=MaxTickets;
    TodayOpen(saved,20520,true);
    for(int i:{0,1,2})TodayAdvance(saved,i,INT_MAX);
    auto& pc=host.Join(0,"smithers");
    pc.OpenMidway();
    const int stale=TodayBalance(pc.Town);
    assert(stale==MaxTickets+60);
    FPlatformTime::now+=.5;pc.MidwayCommand(5,0);
    assert(pc.Town.tickets==MaxTickets && pc.Town.todayPending==30);
    FPlatformTime::now+=.5;pc.ServerMidway(5,0,stale);
    assert(pc.Town.tickets==MaxTickets && pc.Town.todayPending==30);
    std::puts("PASS held-ticket refill and rejection of a duplicate shop request at a full ticket balance.");
}
}
int main(){TodayTest::RaceProgress();TodayTest::NewsKeys();TodayTest::FromNewTown();TodayTest::BotPlay();TodayTest::HeldBalance();}
"""
compile_and_run("springfield_today",src,optimise=False)
