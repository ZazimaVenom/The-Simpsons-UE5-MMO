"""Exercise the production controller, seat, frame and menu handoff in memory.

This adapter maps UFUNCTION calls to their C++ implementation synchronously,
as on a listen host. It supplies test accounts, keystrokes and a monotonic clock.
It does not create UE widgets, launch a net driver or touch an actual save.
"""
from test_driver import compile_and_run
from host_adapter import src

src += r"""
constexpr float dt=1.f/30.f;
struct Fixture{
    UDreamAccounts db;
    ADreamWorldMode gm{};
    ADreamController a{},b{};
    Fixture(){
        *GetDefault<UDreamSettings>()=UDreamSettings{};
        gm.Accounts=&db;
        gm.Seats.reserve(3);
        db.Create("fresh",1,0);
        db.Create("returning",511,5);
        a.host=b.host=&gm;
        a.Panel=b.Panel=3;
        gm.Admit(&a,"fresh");
        gm.Admit(&b,"returning");
        assert(gm.Seats.Num()==2 && gm.Seat(&a)!=gm.Seat(&b));
    }
    void Step(int n){
        for(int i=0;i<n;++i){
            FPlatformTime::now+=dt;
            gm.Simulate(dt);
            gm.SendFrames();
        }
    }
};
void Tap(ADreamController& pc,EKeys::Key key){
    FPlatformTime::now+=.5;
    pc.key=key;pc.PlayerTick(dt);pc.key=EKeys::None;
}

using Fields=std::vector<double>;
Fields Snapshot(Dream::Runner run){
    Fields values;
    Dream::Fields(run,[&](const char*,auto& v){values.push_back(double(v));});
    return values;
}
void Home(Fixture& f,ADreamController& pc){
    const auto* s=f.gm.Seat(&pc);
    assert(s && s->bInTown && !s->Rival && pc.bReady && pc.bTownReady);
    assert(pc.Panel==5 && !pc.bTravelPending && pc.RivalId==0);
    assert(pc.Self.id==pc.SeatId && pc.Self.rp==s->Run.rp && pc.Self.pages==s->Run.pages);
    assert(pc.Self.unlocks==s->Run.unlocks && pc.Self.best==s->Run.best);
    assert(DreamTown::Valid(pc.Town) && pc.Town.cash==s->Town.cash);
}
void Play(Fixture& f,ADreamController& pc,int level){
    const auto* s=f.gm.Seat(&pc);
    assert(s && !s->bInTown && s->bAdventure && !s->Rival && !s->Visiting);
    assert(pc.Panel==0 && !pc.bTravelPending && pc.Opponent.IsEmpty());
    assert(pc.Self.level==level && Snapshot(pc.Self)==Snapshot(s->Run));
}
void LoginAndMap(){
    Fixture f;
    auto& a=f.a; auto& b=f.b;
    Home(f,a); Home(f,b);
    assert(!a.bCanResume && !b.bCanResume && b.Self.pages==5 && b.Self.best==570);
    assert(b.Self.rp==1170 && b.Self.unlocks==511 && a.Self.unlocks==1);
    assert(a.BotCounts.Num()==Dream::LevelCount && !f.gm.Seat(&a)->bAdventure);
    const auto paused=Snapshot(f.gm.Seat(&a)->Run);
    a.ResumeAdventure();
    a.ServerTownView(-1); // An old client must not open an implicit adventure.
    f.Step(30);
    Home(f,a);
    Tap(a,EKeys::L);
    assert(a.Panel==1 && f.gm.Seat(&a)->bInTown);
    Tap(a,EKeys::D);
    assert(a.MapTab==0 && a.MapSelection==0);
    f.Step(30);
    for(int invalid:{8,-2,9,2147483647,-1}){
        FPlatformTime::now+=1;
        a.ServerSelect(invalid);
        f.Step(5);
        assert(a.Panel==1 && !a.bTravelPending && !a.bCanResume && f.gm.Seat(&a)->bInTown);
        assert(Snapshot(f.gm.Seat(&a)->Run)==paused);
    }
    Tap(a,EKeys::L);Home(f,a);
    Tap(a,EKeys::L);Tap(a,EKeys::Escape);Home(f,a);
    Tap(a,EKeys::Tab);
    assert(a.Panel==2 && a.Ladder.Num()==2);
    Tap(a,EKeys::Escape);Home(f,a);
    f.Step(10);
    assert(Snapshot(f.gm.Seat(&a)->Run)==paused);
    std::puts("PASS town-first sign-in, existing progress, map key, ladder and denied travel without runner drift.");
}
void TabsAndResults(){
    Fixture f;
    auto& a=f.a;auto& b=f.b;
    a.bConfirmLeave=true;
    Tap(a,EKeys::L);
    assert(a.Panel==5 && a.bConfirmLeave);
    Tap(a,EKeys::Escape);
    assert(!a.bConfirmLeave);
    Tap(a,EKeys::L);
    using namespace WorldAtlas;
    unsigned visited=0;
    assert(TabCount==5);
    for(int tab=1;tab<TabCount;++tab){
        SelectTab(a,tab);
        assert(a.MapTab==tab && a.MapSelection>=First[tab] && a.MapSelection<=Last[tab]);
        for(int i=First[tab];i<=Last[tab];++i){
            assert(i>=0 && i<Dream::LevelCount && !(visited&(1u<<i)));
            visited|=1u<<i;
            assert(CanPlay(a,i)==(i==0));
            if(i){
                a.MapSelection=i;
                StartLevel(a);
                assert(a.Panel==1 && !a.bTravelPending && !f.gm.Seat(&a)->bAdventure);
            }
        }
    }
    assert(visited==511 && First[0]==0 && Last[0]==8);
    SelectTab(a,TabCount);
    assert(a.MapTab==0 && a.MapSelection==8);
    SelectTab(a,-1);
    assert(a.MapTab==TabCount-1);
    SelectTab(a,1);
    a.bTravelPending=true;
    StartLevel(a);
    assert(a.Panel==1 && a.bTravelPending && !f.gm.Seat(&a)->bAdventure);
    a.bTravelPending=false;
    StartLevel(a);Play(f,a,0);
    Tap(b,EKeys::L);
    SelectTab(b,2);
    b.MapSelection=2;
    StartLevel(b);Play(f,b,2);
    auto& runner=f.gm.Seat(&b)->Run;
    Dream::Detail::Win(runner);
    f.gm.SendFrames();
    Tap(b,EKeys::L);
    assert(b.Panel==1 && b.MapSelection==2 && b.Self.pages==7 && !b.bCanResume);
    SelectTab(b,3);
    StartLevel(b);Play(f,b,4);
    runner.outcome=-1;runner.hp=0;
    f.gm.SendFrames();
    assert(b.ReturnDelay==10);
    for(int i=0;i<99;++i){
        FPlatformTime::now+=.1;
        b.PlayerTick(.1f);
        assert(b.Panel==0);
    }
    FPlatformTime::now+=.2;
    b.PlayerTick(.2f);
    Home(f,b);
    assert(!b.bCanResume);
    std::puts("PASS five filters, all destinations, disabled launches, sign-out modal and ten-second return to town.");
}
void Keyboard(){
    Fixture f;
    auto& a=f.a;auto& b=f.b;
    Tap(a,EKeys::L);
    assert(a.MapTab==0 && a.MapSelection==0);
    Tap(a,EKeys::Q);
    assert(a.MapTab==4 && a.MapSelection==7);
    Tap(a,EKeys::Left);assert(a.MapSelection==8);
    Tap(a,EKeys::Right);assert(a.MapSelection==7);
    Tap(a,EKeys::Enter);assert(a.Panel==1 && !a.bTravelPending);
    Tap(a,EKeys::E);assert(a.MapTab==0 && a.MapSelection==7);
    Tap(a,EKeys::E);assert(a.MapTab==1 && a.MapSelection==0);
    Tap(a,EKeys::Left);assert(a.MapSelection==0);
    Tap(a,EKeys::Enter);Play(f,a,0);
    Tap(b,EKeys::L);
    Tap(b,EKeys::E);Tap(b,EKeys::E);
    assert(b.MapTab==2 && b.MapSelection==1);
    b.bReplayAllowed=false;
    Tap(b,EKeys::Enter);
    assert(b.Panel==1 && !b.bTravelPending && !f.gm.Seat(&b)->bAdventure);
    Tap(b,EKeys::Right);assert(b.MapSelection==2);
    Tap(b,EKeys::Enter);Play(f,b,2);
    std::puts("PASS Q/E tab wrap, left/right pin wrap, Enter launches and locked/replay-disabled selections.");
}
void LaunchAndResume(){
    Fixture f;
    auto& a=f.a; auto& b=f.b;
    Tap(a,EKeys::L);
    a.SelectLevel(0);Play(f,a,0);
    Tap(a,EKeys::D);f.Step(5);
    assert(a.Self.x>32 && a.Self.age>0);
    const auto before=Snapshot(a.Self);
    Tap(a,EKeys::L);
    assert(a.Panel==1 && a.bCanResume && f.gm.Seat(&a)->bInTown);
    Tap(b,EKeys::L);
    b.SelectLevel(5);Play(f,b,5);
    f.Step(12);
    assert(b.Self.age>0 && Snapshot(f.gm.Seat(&a)->Run)==before);
    a.ServerMoveDream(2);
    // A pre-pause adventure datagram may arrive after a reliable town message.
    DreamWire::Packet stale;
    auto old=a.Self;old.age=0;old.x=13;
    stale.Pack(old,nullptr,0);
    TArray<uint8> delayed;delayed.Append(stale.data,stale.size);
    a.ClientFrame(delayed);
    assert(a.Panel==1 && Snapshot(a.Self)==before);
    f.Step(3);
    assert(Snapshot(f.gm.Seat(&a)->Run)==before);
    Tap(a,EKeys::Escape);Home(f,a);
    a.ResumeAdventure();Play(f,a,0);
    assert(Snapshot(a.Self)==before);
    Tap(a,EKeys::T);Home(f,a);
    assert(a.bCanResume && Snapshot(a.Self)==before);
    a.VisitTown(b.SeatId);
    assert(a.RivalId==b.SeatId);
    Tap(a,EKeys::L);
    assert(a.Panel==1);
    f.Step(12);
    a.ResumeAdventure();Play(f,a,0);
    assert(Snapshot(a.Self)==before);
    Tap(a,EKeys::Escape);Home(f,a);
    Tap(b,EKeys::T);Home(f,b);
    std::puts("PASS launch and exact resume after map, rival visit or town. Other runners remain active.");
}
void UnlockAndPopulation(){
    Fixture f;
    auto& pc=f.a;
    auto& run=f.gm.Seat(&pc)->Run;
    Tap(pc,EKeys::L);pc.SelectLevel(0);
    Dream::Detail::Doors(run);
    const int next=run.doorLeft;
    assert(next>0 && !Dream::CanEnter(run,next));
    f.Step(26);
    Tap(pc,EKeys::A);f.Step(1);
    assert(pc.Self.level==next && Dream::CanEnter(pc.Self,next));
    Tap(pc,EKeys::L);
    assert(pc.MapSelection==next && WorldAtlas::CanPlay(pc,next));
    auto& bot=f.gm.Seats.Add(1);
    f.gm.Bots=1;
    bot.bBot=true;bot.Run.bot=true;bot.Run.id=1;
    Dream::Enter(bot.Run,next);
    f.gm.SendCounts();
    assert(pc.BotCounts[next]==1 && f.b.BotCounts[next]==1);
    Dream::Enter(bot.Run,0);
    f.gm.SendCounts();
    assert(pc.BotCounts[next]==0 && pc.BotCounts[0]==1);
    assert(pc.MapSelection==next && pc.Panel==1);
    WorldAtlas::StartLevel(pc);Play(f,pc,next);
    std::puts("PASS Windy World door unlock and live per-level population without resetting map selection.");
}
void ReplayAndResults(){
    Fixture f;
    auto& b=f.b;
    auto& runner=f.gm.Seat(&b)->Run;
    GetDefault<UDreamSettings>()->bEnableReplay=false;
    Tap(b,EKeys::L);
    b.ServerSelect(1); // A completed stage must be checked again on the host.
    assert(b.Panel==1 && !b.bReplayAllowed && !b.bTravelPending && f.gm.Seat(&b)->bInTown);
    FPlatformTime::now+=1;
    b.SelectLevel(2);Play(f,b,2);
    Dream::Detail::Win(runner);
    f.gm.SendFrames();
    assert(b.Self.outcome==1 && b.Self.pages==7);
    b.ReturnDelay=0;
    const double command=b.LastCommand;
    Tap(b,EKeys::R);
    assert(b.LastCommand==command && !b.bTravelPending && b.Self.outcome==1);
    for(int i=0;i<150;++i){
        FPlatformTime::now+=.1;
        b.PlayerTick(.1f);
    }
    assert(b.Panel==0 && b.Self.outcome==1);
    Tap(b,EKeys::Enter);Home(f,b);
    assert(b.Self.pages==7 && !b.bCanResume);
    GetDefault<UDreamSettings>()->bEnableReplay=true;
    Tap(b,EKeys::L);b.ServerSelect(2);Play(f,b,2);
    assert(!b.Self.outcome && b.bReplayAllowed);
    runner.outcome=-1;runner.hp=0;
    f.gm.SendFrames();
    Tap(b,EKeys::R);Play(f,b,2);
    assert(!b.Self.outcome && b.Self.hp>0);
    for(int level=0;level<Dream::LevelCount;++level){
        Tap(b,EKeys::L);b.SelectLevel(level);Play(f,b,level);
        assert(b.Self.pages==7);
    }
    b.ReturnDelay=2;
    runner.outcome=-1;runner.hp=0;
    f.gm.SendFrames();
    for(int i=0;i<7;++i)b.PlayerTick(.25f);
    assert(b.Panel==0);
    b.PlayerTick(.25f);Home(f,b);
    std::puts("PASS host replay policy, all nine destinations, retry, timed and manual return settings.");
}
void QueueAndReturn(){
    Fixture f;
    auto& a=f.a;auto& b=f.b;
    Tap(a,EKeys::L);a.SelectLevel(0);
    Tap(a,EKeys::D);f.Step(8);
    Tap(a,EKeys::T);Home(f,a);
    const auto prior=a.Self;
    Tap(a,EKeys::Tab);a.QueueBattle();
    assert(a.bQueued && f.gm.Seat(&a)->Wait>=0);
    f.gm.PushTown(*f.gm.Seat(&a));
    assert(a.bQueued);
    FPlatformTime::now+=.5;a.QueueBattle();
    assert(!a.bQueued && f.gm.Seat(&a)->Wait<0);
    FPlatformTime::now+=.5;a.QueueBattle();
    assert(a.bQueued && f.gm.Seat(&a)->Wait>=0);
    f.Step(5);
    assert(Snapshot(f.gm.Seat(&a)->Run)==Snapshot(prior));
    Tap(b,EKeys::Tab);b.QueueBattle();
    f.Step(1);
    auto& seat=*f.gm.Seat(&a);auto& other=*f.gm.Seat(&b);
    assert(seat.Rival==b.SeatId && other.Rival==a.SeatId && !seat.bInTown && !other.bInTown);
    assert(!a.bQueued && !b.bQueued && a.Panel==0 && b.Panel==0 && a.Self.race && b.Self.race);
    Tap(a,EKeys::T);Tap(b,EKeys::L);
    const auto race=Snapshot(a.Self);
    DreamWire::Packet packet;
    packet.Pack(prior,nullptr,0);
    TArray<uint8> stale;stale.Append(packet.data,packet.size);
    a.ClientFrame(stale);
    a.ServerSelect(0); // Delayed launch crossed the match assignment.
    assert(Snapshot(a.Self)==race && !a.bTravelPending && a.Self.race);
    assert(a.Panel==0 && b.Panel==0 && !seat.bInTown && !other.bInTown);
    f.gm.FinishMatch(seat,other,a.SeatId);
    Home(f,a);Home(f,b);
    assert(a.bCanResume && !b.bCanResume && a.Self.rp==1190 && b.Self.rp==1150);
    auto expected=prior;
    expected.rp+=20;expected.wins+=1;
    assert(Snapshot(a.Self)==Snapshot(expected));
    FPlatformTime::now+=1;
    a.ResumeAdventure();Play(f,a,0);
    assert(Snapshot(a.Self)==Snapshot(expected));
    f.gm.Logout(&b);assert(f.gm.Seats.Num()==1 && !b.SeatId && !f.gm.Seat(&b));
    f.gm.Logout(&a);assert(f.gm.Seats.Num()==0 && !a.SeatId && !f.gm.Seat(&a));
    assert(f.db.saves==2 && f.db.accounts.at("fresh").RP==1190);
    std::puts("PASS ranked matchmaking from town, return context, opponent exclusion, RP and seat cleanup.");
}
void DisconnectInRace(){
    Fixture f;
    auto& a=f.a;auto& b=f.b;
    Tap(a,EKeys::Tab); a.QueueBattle();
    Tap(b,EKeys::Tab); b.QueueBattle();
    f.Step(1);
    assert(a.Self.race && b.Self.race);
    f.gm.Logout(&a);
    Home(f,b);
    assert(!a.SeatId && !f.gm.Seat(&a) && f.gm.Seats.Num()==1);
    assert(f.db.saves==1 && f.db.accounts.at("fresh").RP==1150);
    assert(f.db.accounts.at("returning").RP==1190 && b.Self.rp==1190);
    assert(!f.gm.Seat(&b)->Rival && !b.Self.race && !b.bQueued);
    f.gm.Logout(&a); // duplicate game mode callback cannot double debit
    assert(f.db.saves==1 && b.Self.rp==1190);
    std::puts("PASS disconnect during a live race settles once, persists both ratings and releases the other player.");
}
int main(){
    LoginAndMap();TabsAndResults();Keyboard();LaunchAndResume();UnlockAndPopulation();ReplayAndResults();QueueAndReturn();DisconnectInRace();
    std::puts("PASS production navigation methods with synchronous test adapters. UE rendering, transport and disk I/O excluded.");
}
"""
compile_and_run('navigation', src, optimise=False)
