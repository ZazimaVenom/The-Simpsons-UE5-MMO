"""Run the shipped trip RPC bodies in the portable listen-host adapter.

No renderer, real UDP traffic or UE disk I/O. A deterministic input driver
plans from a fresh copy of the public course and never writes the host runner.
"""
from host_adapter import src
from test_driver import compile_and_run

src += r"""
namespace FamilyTests {
using namespace FamilySim;
struct Host:ADreamWorldMode {
    UDreamAccounts db;
    std::array<ADreamController,6> local{};
    Host(){
        FPlatformTime::now+=500;
        *GetDefault<UDreamSettings>()=UDreamSettings{};
        Accounts=&db;
        Seats.Reserve(1100);
        LastTownSecond=FPlatformTime::now;
        NextPlanetBot=NextTownRaid=NextMidwayBot=NextNightBot=LastTownSecond+100000;
    }
    ADreamController& Join(int index,const FString& name){
        auto& pc=local.at(index);
        pc.host=this;
        if(!db.Find(name))db.Create(name,1,0);
        Admit(&pc,name);
        assert(pc.bReady && pc.bTownReady && pc.Panel==5 && Seat(&pc));
        return pc;
    }
    void Advance(int ticks=1){
        for(int i=0;i<ticks;++i){
            FPlatformTime::now+=1./Hz;
            TickFamily(1.f/Hz);
        }
    }
    void AddBots(int count){
        for(int i=1;i<=count;++i){
            auto& b=Seats.Add(i);
            b.bBot=b.Run.bot=true;
            b.Run.id=i;
            b.Name=FString::Printf("bot_%04d",i);
            DreamTown::Start(b.Town,i);
            Dream::Enter(b.Run,i%Dream::LevelCount);
        }
        Bots=count;
    }
};
void Press(ADreamController& pc,EKeys::Key key){
    pc.key=key;
    pc.PlayerTick(1.f/Hz);
    pc.key=EKeys::None;
}
void Tap(ADreamController& pc,EKeys::Key key){
    FPlatformTime::now+=.2;
    Press(pc,key);
}
void Enter(ADreamController& pc){
    Tap(pc,EKeys::F);
    assert(pc.bShowFamily && !pc.bFamilyBusy && !pc.FamilyRun && pc.Panel==5);
}
void Launch(ADreamController& pc){
    Tap(pc,EKeys::Enter);
    assert(Active(pc.Family) && pc.FamilyRun>0 && !pc.bFamilyBusy && pc.bShowFamily);
}
void Forfeit(ADreamController& pc){
    Tap(pc,EKeys::Escape);
    assert(pc.bFamilyConfirm && pc.FamilyRun);
    Tap(pc,EKeys::Enter);
    assert(!pc.bFamilyConfirm && !pc.FamilyRun && pc.bShowFamily && !pc.bFamilyBusy);
}
void RunCourse(Host& host,ADreamController& pc){
    State model{};
    assert(Start(model,pc.FamilySelection,pc.FamilyHero));
    const int run=pc.FamilyRun;
    while(Active(model)){
        const auto in=Bot(model);
        pc.SendFamilyKeys(uint8(in.bits),in.hero);
        if(model.tick%4==0)pc.ServerFamilyPulse(run,pc.FamilySequence);
        Step(model,in);
        host.Advance();
        assert(pc.FamilyRun==run);
        if(pc.Family.tick==model.tick){
            assert(pc.Family.x==model.x && pc.Family.y==model.y && pc.Family.mask==model.mask && pc.Family.hp==model.hp);
        }
    }
    assert(model.outcome==1 && pc.Family.outcome==1 && pc.Family.tick==model.tick);
    assert(pc.Family.score==model.score && Stars(pc.Family)==3);
    assert(!host.Seat(&pc)->FamilyId && !pc.bFamilyBusy);
}
void Career(){
    Host host;
    auto& a=host.Join(0,"homer");
    auto& b=host.Join(1,"lisa");
    const int initial=a.Town.cash;
    // A client with an edited local star count cannot build a landmark.
    a.Town.familyStars[0]=3;
    FPlatformTime::now+=.20;
    a.TownAct(1,0,10);
    assert(!a.Town.kind[0] && !host.Seat(&a)->Town.kind[0] && a.Town.cash==initial);
    assert(!DreamTown::FamilyTotal(a.Town));
    a.SelectLevel(0);
    host.Simulate(1.f/30.f);
    const auto oldDream=host.Seat(&a)->Run;
    a.GoHome();
    assert(a.bCanResume);
    Enter(a);
    Tap(a,EKeys::Left);
    assert(a.FamilySelection==Routes-1);
    Tap(a,EKeys::Enter);
    assert(!a.FamilyRun && !a.FamilyNotice.IsEmpty());
    Tap(a,EKeys::Right);
    Tap(a,EKeys::Two);
    assert(a.FamilySelection==0 && a.FamilyHero==Homer);
    Launch(a);
    std::set<int> runs;
    for(int route=0;route<Routes;++route){
        assert(a.FamilySelection==route && a.Family.route==route);
        assert(runs.insert(a.FamilyRun).second && a.FamilyPreviousStars==0);
        RunCourse(host,a);
        assert(a.FamilyEarned==30 && a.Town.familyStars[route]==3 && a.Town.familyTicks[route]==a.Family.tick);
        assert(a.Town.familyBest[route]==a.Family.score && DreamTown::Valid(a.Town));
        assert(DreamTown::FamilyTotal(a.Town)==(route+1)*3);
        assert(host.db.towns.at("homer").familyBest[route]==a.Family.score);
        const int wallet=a.Town.tickets;
        Tap(a,EKeys::R);
        assert(runs.insert(a.FamilyRun).second && a.FamilyPreviousStars==3);
        RunCourse(host,a);
        assert(a.FamilyEarned==0 && a.Town.tickets==wallet);
        Tap(a,EKeys::Enter);
    }
    assert(!a.FamilyRun && a.bShowFamily && a.Town.tickets>=300);
    assert(a.Town.todayProgress[1]==DreamTown::TodayGoal(a.Town,1));
    assert(!DreamTown::FamilyTotal(b.Town) && b.Self.rp==a.Self.rp);
    b.VisitTown(a.SeatId);
    assert(b.RivalId==a.SeatId && !DreamTown::FamilyTotal(b.RivalTown));
    assert(!b.RivalTown.familyBest[0] && !b.RivalTown.familyTicks[1] && !b.RivalTown.familyPending);
    Tap(a,EKeys::Escape);
    assert(!a.bShowFamily && !host.Seat(&a)->bFamilyOpen);
    FPlatformTime::now+=.20;
    a.TownAct(1,0,10);
    FPlatformTime::now+=.20;
    a.TownAct(1,1,15);
    FPlatformTime::now+=.20;
    a.TownAct(1,2,10);
    assert(a.Town.kind[0]==10 && a.Town.kind[1]==15 && !a.Town.kind[2]);
    assert(a.Town.cash==initial-DreamTown::Cost(10)-DreamTown::Cost(15));
    b.GoHome();
    FPlatformTime::now+=.5;
    b.VisitTown(a.SeatId);
    assert(!DreamTown::FamilyTotal(b.RivalTown) && b.RivalTown.kind[1]==15 && b.RivalTown.kind[0]==10);
    a.ResumeAdventure();
    assert(a.Panel==0 && host.Seat(&a)->Run.age==oldDream.age && host.Seat(&a)->Run.x==oldDream.x);
    host.Logout(&a);
    auto& back=host.Join(2,"homer");
    assert(DreamTown::FamilyTotal(back.Town)==30 && back.Town.tickets>=300);
    assert(back.Town.kind[0]==10 && back.Town.kind[1]==15 && !back.Town.kind[2]);
    std::puts("PASS forged client stars rejected, new library and Channel 6 purchases, duplicate prevention, scouts and rejoin.");
    Enter(back);
    assert(back.FamilySelection==Routes-1 && !back.FamilyRun);
    std::puts("PASS all ten stops, Advance, Retry, 30 stars, no duplicate rewards, daily progress, scout privacy and rejoin.");
}
void Authority(){
    Host host;
    auto& a=host.Join(0,"bart");
    auto& b=host.Join(1,"martin");
    auto& seat=*host.Seat(&a);
    auto* settings=GetDefault<UDreamSettings>();
    settings->bEnableFamilyTrip=false;
    Tap(a,EKeys::F);
    assert(!a.bShowFamily && !seat.bFamilyOpen && !a.TownNotice.IsEmpty());
    settings->bEnableFamilyTrip=true;
    ADreamController impostor{};
    impostor.host=&host;impostor.SeatId=a.SeatId;
    impostor.ServerFamily(0,0,0,0);
    assert(!seat.bFamilyOpen);
    a.ServerFamily(1,0,0,0);
    assert(!seat.FamilyId);
    Enter(a);
    for(int i:{INT_MIN,-1,Heroes,Routes,INT_MAX}){
        a.ServerFamily(1,0,i,0);
        a.ServerFamily(1,i,0,0);
        assert(!seat.FamilyId && !a.bFamilyBusy);
    }
    a.ServerFamily(1,1,0,0);
    assert(!seat.FamilyId);
    Launch(a);
    a.ClientFamilyState(a.FamilyRun,0,FString(),TArray<uint8>());
    assert(!a.bShowFamily && !a.bFamilyBusy && !seat.FamilyId && !seat.bFamilyOpen && !a.TownNotice.IsEmpty());
    Enter(a);
    Launch(a);
    const int run=a.FamilyRun;
    for(auto key:{EKeys::K,EKeys::P,EKeys::L,EKeys::Tab,EKeys::T,EKeys::F,EKeys::N}){
        Press(a,key);
        assert(!a.bShowMidway && !a.bShowPlanet && !a.bShowToday && a.bShowFamily && a.Panel==5);
    }
    const int cash=seat.Town.cash;
    a.ServerQueue();
    a.ServerSelect(0);
    a.ServerPlanetView(0,0);
    a.ServerTownView(b.SeatId);
    a.ServerTownAct(1,0,4,0,0,0);
    a.ServerMidway(0,0,0);
    a.ServerMidway(1,0,0);
    assert(seat.Wait<0 && seat.bInTown && !seat.Visiting && !seat.bPlanetOpen && !seat.bMidwayOpen);
    assert(!seat.MidwayId && seat.Town.cash==cash && seat.FamilyId==run);
    a.ServerFamily(3,0,0,0);
    a.ServerFamily(2,0,0,run+1);
    b.ServerFamily(2,0,0,run);
    impostor.ServerFamilyInput(run,1,Right,1);
    b.ServerFamilyInput(run,1,Right,1);
    a.ServerFamilyInput(run+1,1,Right,1);
    a.ServerFamilyInput(run,2,Right,1);
    a.ServerFamilyInput(run,1,255,1);
    a.ServerFamilyInput(run,1,Right,INT_MAX);
    assert(seat.FamilyId==run && seat.bFamilyOpen && !seat.FamilySequence && !seat.FamilyKeys.bits);
    Press(a,EKeys::SpaceBar);
    Press(a,EKeys::None);
    host.Advance();
    assert(seat.Family.vy<0 && seat.Family.floor<0);
    host.Advance();
    Press(a,EKeys::SpaceBar);
    Press(a,EKeys::None);
    host.Advance();
    assert(!seat.Family.extra && seat.Family.active>0);
    constexpr EKeys::Key keys[]={EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five};
    for(int h=0;h<Heroes;++h){
        Press(a,keys[h]); host.Advance(4);
        assert(seat.Family.hero==h && a.FamilyHero==h);
    }
    Press(a,EKeys::J);
    host.Advance();
    assert(seat.Family.active>0 && seat.Family.cooldown>0);
    Press(a,EKeys::D);
    host.Advance();
    const int old=seat.FamilySequence;
    a.ServerFamilyInput(run,old,Left,Lisa);
    assert(seat.FamilyKeys.bits==Right);
    host.Advance(Hz);
    assert(!seat.Family.vx && !seat.Family.held);
    a.ServerFamilyPulse(run,old-1);
    host.Advance();
    assert(!seat.Family.vx);
    a.ServerFamilyPulse(run,old);
    host.Advance();
    assert(seat.Family.vx>0);
    Press(a,EKeys::Escape);
    assert(a.bFamilyConfirm && !seat.FamilyKeys.bits);
    Press(a,EKeys::Escape);
    assert(!a.bFamilyConfirm && a.FamilyRun==run);
    Forfeit(a);
    assert(!seat.FamilyId && !a.Town.tickets);
    Launch(a);
    a.ServerFamilyInput(run,1,Right,1);
    a.ServerFamily(2,0,0,run);
    assert(seat.FamilyId==a.FamilyRun && seat.FamilyId!=run && !seat.FamilySequence);
    host.Advance(Duration+1);
    assert(!seat.FamilyId && a.Family.outcome<0 && !a.FamilyEarned && !a.Town.tickets);
    Tap(a,EKeys::Enter);
    assert(a.FamilyRun && Active(a.Family));
    host.Logout(&a);
    auto& back=host.Join(2,"bart");
    assert(!host.Seat(&back)->FamilyId && !host.Seat(&back)->bFamilyOpen && !DreamTown::FamilyTotal(back.Town));
    std::puts("PASS menu locks, forged IDs, replayed/split input, quick double jump, live swaps, ability, idle timeout and disconnect.");
}
TArray<uint8> Frame(const State& s){
    FamilyWire::Packet p;
    assert(p.Encode({s}));
    TArray<uint8> out;out.Append(p.data,p.size);return out;
}
void Peers(){
    Host host;
    auto& a=host.Join(0,"ned");
    auto& b=host.Join(1,"lenny");
    auto& c=host.Join(2,"carl");
    Enter(a); Enter(b); Enter(c);
    Launch(a); Launch(b); Launch(c);
    host.AddBots(10);
    GetDefault<UDreamSettings>()->FamilyBotCount=2;
    const auto first=Frame(a.Family);
    int changed=0;
    for(int i=0;i<Hz*2;++i){
        const int tick=a.Family.tick;
        host.Advance();
        if(tick!=a.Family.tick)++changed;
    }
    assert(changed==GetDefault<UDreamSettings>()->FamilySnapshotHz*2);
    assert(a.FamilyPeers.Num()==3 && !a.FamilyPeers[0].bot && !a.FamilyPeers[1].bot && a.FamilyPeers[2].bot);
    assert(a.FamilyPeers[0].id!=a.SeatId && a.FamilyPeers[1].id!=a.SeatId);
    const auto latest=Frame(a.Family);
    auto next=a.Family;
    Step(next,{Right,1});
    auto future=Frame(next);
    auto damaged=future;damaged[5]^=8;
    a.ClientFamilyFrame(a.FamilyRun,first);
    a.ClientFamilyFrame(a.FamilyRun,damaged);
    a.ClientFamilyFrame(b.FamilyRun,future);
    auto wrong=next;wrong.route=1;
    a.ClientFamilyFrame(a.FamilyRun,Frame(wrong));
    assert(Frame(a.Family)==latest);
    GetDefault<UDreamSettings>()->VisibleRivals=1;
    host.Advance(4);
    assert(a.FamilyPeers.Num()==1 && !a.FamilyPeers[0].bot);
    const int old=a.FamilyRun;
    Forfeit(a);Launch(a);
    a.ClientFamilyFrame(old,future);
    assert(!a.Family.tick && !a.FamilyPeers.Num());
    assert(host.StartRaid(*host.Seat(&a),*host.Seat(&c))==false);
    Forfeit(a);a.CloseFamily();
    assert(host.StartRaid(*host.Seat(&a),*host.Seat(&c)));
    const int held=c.SeatId;
    host.Logout(&c);
    assert(host.Seats.FindChecked(held).bHoldingDefence && !host.Seats.FindChecked(held).FamilyId);
    a.RetreatRaid();
    assert(!host.Seats.Contains(held) && !DreamTown::FamilyTotal(host.db.towns.at("carl")));
    std::puts("PASS independent same-course ghosts, cap, snapshot rate, corrupt/old frames, incoming defence and held-seat logout.");
}
void Bots(){
    Host host;
    host.AddBots(16);
    auto* settings=GetDefault<UDreamSettings>();
    settings->FamilyBotCount=0;
    host.Advance(Hz*2);
    for(auto& row:host.Seats)assert(!row.Value.FamilyId);
    settings->FamilyBotCount=4;
    settings->bEnableRanked=false;
    int peak=0,furthest=0;
    std::set<int> visited;
    for(int i=0;i<Hz*140;++i){
        host.Advance();
        int count=0;
        for(auto& row:host.Seats){
            const auto& s=row.Value;
            if(!s.FamilyId)continue;
            ++count;
            assert(!s.MidwayId && !s.RaidId && !s.Rival && Active(s.Family));
            assert(DreamTown::FamilyUnlocked(s.Town,s.Family.route));
            visited.insert(row.Key);
            furthest=std::max(furthest,s.Family.route);
        }
        assert(count<=4);
        peak=std::max(peak,count);
        if(i%Hz==0){
            auto& bot=host.Seats.FindChecked(1);
            const auto before=bot.Run.age;
            host.Simulate(1.f/30.f);
            if(bot.FamilyId)assert(before==bot.Run.age);
        }
    }
    int finishers=0;
    for(auto& row:host.Seats){
        auto& t=row.Value.Town;
        assert(DreamTown::Valid(t));
        if(t.familyStars[0]){++finishers;assert(t.tickets>=30 && t.familyBest[0]>0 && t.familyTicks[0]>0);}
    }
    assert(peak==4 && visited.size()==16 && finishers==16 && furthest>=1);
    std::puts("PASS rotating real bot runs, route progression, paused dreams, active cap, zero override and server-star payouts.");
}
}
int main(){
    using namespace FamilyTests;
    Career();Authority();Peers();Bots();
}
"""
compile_and_run("family_host",src)
