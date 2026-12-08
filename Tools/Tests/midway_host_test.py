"""Play Krustyland through the actual controller and host RPC implementations.

The host adapter substitutes UE containers, synchronous RPC delivery, account
storage and a controllable clock. The human test driver uses only visible
prompts and keys. Neither the score nor the outcome is injected into a run.
"""
from host_adapter import src
from test_driver import compile_and_run

src += r"""
namespace MidwayTests {
using namespace DreamMidway;
using Fields=std::vector<int>;
Fields Snapshot(DreamTown::Town town){
    Fields fields;
    DreamTown::Fields(town,[&](int& value){fields.push_back(value);});
    assert(fields.size()==DreamTown::FieldCount);
    return fields;
}
struct Host:ADreamWorldMode {
    UDreamAccounts db;
    std::array<ADreamController,4> people{};
    Host(){
        FPlatformTime::now+=500;
        *GetDefault<UDreamSettings>()=UDreamSettings{};
        Accounts=&db;
        Seats.Reserve(1100);
        LastTownSecond=FPlatformTime::now;
        NextPlanetBot=NextTownRaid=LastTownSecond+100000;
    }
    ADreamController& Join(int index,const FString& name){
        auto& pc=people.at(index);
        pc.host=this;
        if(!db.Find(name))db.Create(name,1,0);
        Admit(&pc,name);
        assert(pc.bReady && pc.bTownReady && pc.Panel==5 && Seat(&pc));
        assert(!pc.bShowMidway && !pc.MidwayRun);
        return pc;
    }
    void Advance(int ticks=1){
        for(int i=0;i<ticks;++i){
            FPlatformTime::now+=1.0/Hz;
            TickMidway(1.f/Hz);
        }
    }
};
void Press(ADreamController& pc,EKeys::Key key){
    pc.key=key;
    pc.PlayerTick(1.f/Hz);
    pc.key=EKeys::None;
}
void Tap(ADreamController& pc,EKeys::Key key){
    FPlatformTime::now+=.5;
    Press(pc,key);
}
void Command(ADreamController& pc,int op,int value=0){
    FPlatformTime::now+=.5;
    pc.MidwayCommand(op,value);
}
void Enter(ADreamController& pc){
    Tap(pc,EKeys::K);
    assert(pc.bShowMidway && !pc.bMidwayBusy && !pc.MidwayRun && pc.Panel==5);
}
void BeginGame(ADreamController& pc,int game){
    assert(pc.bShowMidway && !pc.bMidwayBusy && !pc.MidwayRun);
    for(int i=0;i<Games && pc.MidwaySelection!=game;++i)Tap(pc,EKeys::Right);
    assert(pc.MidwaySelection==game);
    Tap(pc,EKeys::Enter);
    assert(pc.MidwayRun>0 && pc.bShowMidway && !pc.bMidwayBusy);
    assert(Active(pc.Midway) && pc.Midway.game==game && Valid(pc.Midway));
}
// No access to the server's clock, RNG, future waves or hidden cooldowns.
// Ignore duplicate snapshots. Aim for the oldest visible donut before it lands.
struct Driver {
    int last=-1;
    void Input(ADreamController& pc){
        const auto& state=pc.Midway;
        if(!Active(state) || last==state.tick)return;
        assert(Valid(state) && last<state.tick);
        last=state.tick;
        for(int i=0;i<state.count;++i){
            const auto& piece=state.objects[i];
            if(!Hittable(piece))continue;
            if(state.game==1 && (piece.life-piece.age>12 || (state.armed && state.lane==piece.lane)))continue;
            constexpr EKeys::Key keys[3]={EKeys::One,EKeys::Two,EKeys::Three};
            Press(pc,keys[piece.lane]);
            return;
        }
    }
};
int Play(Host& host,ADreamController& pc,int game,bool idle=false){
    const auto before=host.Seat(&pc)->Town;
    const auto rating=pc.Self.rp;
    BeginGame(pc,game);
    const int run=pc.MidwayRun;
    Driver driver;
    int ticks=0;
    for(;ticks<Duration+Hz && !Ended(pc.Midway);++ticks){
        if(!idle)driver.Input(pc);
        host.Advance();
        assert(pc.bShowMidway && pc.MidwayRun==run);
        if(ticks<Duration-2)assert(Snapshot(host.Seat(&pc)->Town)==Snapshot(before));
    }
    assert(ticks>=Duration && ticks<=Duration+1 && Ended(pc.Midway) && Valid(pc.Midway));
    assert(!pc.bMidwayBusy && pc.Self.rp==rating);
    const int score=Score(pc.Midway),stars=Stars(pc.Midway);
    if(idle)assert(!score && !stars && !pc.MidwayEarned && pc.Midway.hits==0);
    else assert(score>=Target(game,3) && stars==3 && pc.Midway.hits>0);
    auto expected=before;
    int paid=DreamTown::MidwayFinish(expected,game,score,stars,pc.Midway.bestCombo);
    assert(pc.MidwayEarned==paid && (idle ? paid==0 : paid>0));
    assert(Snapshot(pc.Town)==Snapshot(expected));
    assert(Snapshot(host.Seat(&pc)->Town)==Snapshot(expected));
    assert(Snapshot(host.db.towns.at(pc.UserName))==Snapshot(expected));
    host.Advance(Hz);
    assert(Snapshot(pc.Town)==Snapshot(expected) && pc.MidwayRun==run);
    Tap(pc,EKeys::Enter);
    assert(pc.bShowMidway && !pc.MidwayRun && !pc.bMidwayBusy);
    return run;
}
void Career(){
    Host host;
    auto& pc=host.Join(0,"bart");
    Enter(pc);
    Tap(pc,EKeys::Right);
    assert(pc.MidwaySelection==1);
    Tap(pc,EKeys::Left);
    assert(!pc.MidwaySelection);
    const auto fresh=Snapshot(pc.Town);
    Command(pc,4,0);
    Command(pc,5,1);
    assert(!pc.bMidwayBusy && Snapshot(pc.Town)==fresh && Snapshot(host.Seat(&pc)->Town)==fresh);
    std::set<int> runs;
    for(int game=0;game<Games;++game){
        assert(runs.insert(Play(host,pc,game)).second);
        const int high=pc.Town.midBest[game];
        assert(high>0 && pc.Town.midStars[game]==3);
        assert(runs.insert(Play(host,pc,game,true)).second);
        assert(pc.Town.midPlays[game]==2 && pc.Town.midStars[game]==3 && pc.Town.midBest[game]==high);
    }
    const int earned=pc.Town.tickets;
    assert(earned>=40);
    Command(pc,4,0);
    assert(pc.Town.midLevel[0]==2 && pc.Town.tickets==earned-40);
    Play(host,pc,0);
    assert(pc.Town.tickets==earned-40+30);
    Play(host,pc,0);
    const auto wallet=pc.Town;
    Command(pc,5,0);
    assert(pc.Town.tickets==wallet.tickets-30 && pc.Town.cash==wallet.cash+150);
    Command(pc,5,1);
    assert(pc.Town.tickets==wallet.tickets-75 && pc.Town.donuts==wallet.donuts+5);
    auto saved=Snapshot(pc.Town);
    Tap(pc,EKeys::Escape);
    assert(!pc.bShowMidway && pc.Panel==5);
    host.Logout(&pc);
    auto& back=host.Join(1,"bart");
    assert(Snapshot(back.Town)==saved && back.Self.rp==1170 && host.db.saves>0);
    Enter(back);
    for(int game=0;game<Games;++game){
        assert(back.MidwayChampions[game]=="bart" && back.MidwayLeaders[game]==back.Town.midBest[game]);
    }
    Tap(back,EKeys::K);
    assert(!back.bShowMidway && back.Panel==5);
    std::puts("PASS three full keyboard games, idle/replay, single settlement, upgrade, trades, champions and rejoin.");
}
"""
src += r"""
void Direct(ADreamController& pc,int op,int value,int id){
    FPlatformTime::now+=.25;
    pc.ServerMidway(op,value,id);
}
void Authority(){
    Host host;
    auto& pc=host.Join(0,"nelson");
    auto& other=host.Join(1,"ralph");
    auto& seat=*host.Seat(&pc);
    const auto fresh=Snapshot(seat.Town);
    ADreamController impostor{};
    impostor.host=&host;
    impostor.SeatId=pc.SeatId;
    Direct(impostor,0,0,0);
    Direct(impostor,1,0,0);
    assert(!seat.bMidwayOpen && !seat.MidwayId);
    GetDefault<UDreamSettings>()->bEnableMidway=false;
    Tap(pc,EKeys::K);
    Direct(pc,1,0,0);
    assert(!seat.bMidwayOpen && !seat.MidwayId && !pc.bMidwayBusy);
    GetDefault<UDreamSettings>()->bEnableMidway=true;
    assert(!pc.bShowMidway && !pc.TownNotice.IsEmpty());
    Enter(pc);
    for(int value:{INT_MIN,-1,Games,INT_MAX}){
        Direct(pc,1,value,0);
        Direct(pc,4,value,seat.Town.tickets);
        Direct(pc,5,value,seat.Town.tickets);
        assert(!seat.MidwayId && Snapshot(seat.Town)==fresh && !pc.bMidwayBusy);
    }
    for(int op:{INT_MIN,-1,8,INT_MAX}){
        Direct(pc,op,0,0);
        assert(!seat.MidwayId && Snapshot(seat.Town)==fresh && !pc.bMidwayBusy);
    }
    BeginGame(pc,0);
    const int run=pc.MidwayRun;
    assert(run==seat.MidwayId && seat.bMidwayOpen);
    for(auto key:{EKeys::Escape,EKeys::K,EKeys::P,EKeys::Tab,EKeys::L,EKeys::T}){
        Tap(pc,key);
        assert(pc.bShowMidway && pc.Panel==5 && pc.MidwayRun==run);
    }
    pc.ServerSelect(0);
    FPlatformTime::now+=.5;
    pc.ServerQueue();
    pc.ServerPlanetView(0,0);
    pc.ServerTownAct(1,0,4,0,0,0);
    assert(seat.Wait<0 && seat.bInTown && !seat.bPlanetOpen && !seat.Rival);
    assert(Snapshot(seat.Town)==fresh && seat.MidwayId==run);
    Direct(pc,1,1,0);
    Direct(pc,3,0,run+1);
    Direct(other,3,0,run);
    Direct(pc,7,0,0);
    assert(seat.MidwayId==run && seat.Midway.game==0 && pc.bShowMidway);
    host.Advance(Hz);
    assert(seat.Midway.count>0 && !seat.Midway.hits && !seat.Midway.misses);
    int lane=seat.Midway.objects[0].lane;
    Direct(pc,2,INT_MAX,run);
    Direct(pc,2,-1,run);
    Direct(pc,2,lane,run+1);
    Direct(other,2,lane,run);
    assert(!seat.Midway.hits && !seat.Midway.misses && !seat.Midway.score);
    Direct(pc,2,lane,run);
    assert(seat.Midway.hits==1 && seat.Midway.score>0);
    const int score=seat.Midway.score;
    for(int i=0;i<100;++i)pc.ServerMidway(2,i%3,run);
    assert(seat.Midway.score==score && !seat.Midway.misses);
    Command(pc,3);
    assert(!seat.MidwayId && !pc.MidwayRun && !pc.bMidwayBusy && pc.bShowMidway);
    host.Advance(Duration+4);
    assert(Snapshot(seat.Town)==fresh && Snapshot(pc.Town)==fresh);
    BeginGame(pc,1);
    const int next=pc.MidwayRun;
    assert(next>0 && next!=run);
    Direct(pc,3,0,run);
    Direct(pc,2,0,run);
    assert(seat.MidwayId==next && !seat.Midway.armed);
    host.Advance(Hz);
    host.Logout(&pc);
    host.Advance(Duration);
    auto& back=host.Join(2,"nelson");
    assert(!host.Seat(&back)->MidwayId && Snapshot(back.Town)==fresh);
    std::puts("PASS disabled park, wrong owner, spoofed actions, exclusivity, burst input, forfeit and disconnect.");
}
void Defence(){
    for(bool leave:{false,true}){
        Host host;
        auto& target=host.Join(0,"marge");
        auto& sender=host.Join(1,"homer");
        Enter(target);
        BeginGame(target,0);
        Driver driver;
        for(int i=0;i<Duration-Hz*5;++i){driver.Input(target);host.Advance();}
        assert(Stars(target.Midway)>0 && !target.Town.tickets);
        auto* a=host.Seat(&target);
        auto* b=host.Seat(&sender);
        assert(!host.StartRaid(*a,*b));
        assert(host.StartRaid(*b,*a));
        assert(target.bRaidDefender && !target.bShowRaid && target.bShowMidway);
        const int id=target.SeatId;
        if(leave){
            host.Logout(&target);
            assert(host.Seats.FindChecked(id).bHoldingDefence);
        }
        for(int i=0;i<Hz*6;++i){
            if(!leave)driver.Input(target);
            host.Advance();
            host.TickRaids(1.f/Hz);
        }
        auto& held=host.Seats.FindChecked(id);
        assert(!held.MidwayId && held.RaidId && !held.bAttacking);
        if(leave)assert(!DreamTown::HasMidway(held.Town));
        else assert(Ended(target.Midway) && target.Town.tickets>0 && target.Town.midPlays[0]==1);
        sender.RetreatRaid();
        assert(!host.Battles.Num());
        const auto& saved=host.db.towns.at("marge");
        assert(saved.holds==1);
        if(leave)assert(!host.Seats.Contains(id) && !DreamTown::HasMidway(saved));
        else assert(saved.midPlays[0]==1 && saved.tickets==target.MidwayEarned);
    }
    std::puts("PASS round during an incoming raid, simultaneous settlement and held-defender logout without payout.");
}
void Trades(){
    Host host;
    host.db.Create("maggie",1,0);
    host.db.towns.at("maggie").tickets=350;
    auto& pc=host.Join(0,"maggie");
    auto& seat=*host.Seat(&pc);
    Enter(pc);
    Command(pc,4,1);
    assert(pc.Town.tickets==310 && pc.Town.midLevel[1]==2);
    Direct(pc,4,1,350);
    assert(seat.Town.tickets==310 && seat.Town.midLevel[1]==2);
    Command(pc,4,1);
    assert(pc.Town.tickets==225 && pc.Town.midLevel[1]==3);
    const auto dollars=seat.Town.cash;
    Direct(pc,4,1,225);
    assert(seat.Town.tickets==225);
    Command(pc,5,0);
    assert(pc.Town.cash==dollars+150 && pc.Town.tickets==195);
    Direct(pc,5,0,225);
    assert(seat.Town.cash==dollars+150 && seat.Town.tickets==195);
    Command(pc,5,1);
    assert(pc.Town.tickets==150);
    const auto before=Snapshot(seat.Town);
    BeginGame(pc,2);
    Direct(pc,4,2,150);
    Direct(pc,5,1,150);
    assert(Snapshot(seat.Town)==before && pc.MidwayRun==seat.MidwayId);
    Command(pc,3);
    assert(Snapshot(seat.Town)==before && Snapshot(pc.Town)==before);
    assert(Snapshot(host.db.towns.at("maggie"))==before);
    std::puts("PASS maximum booth level, duplicate purchase rejection, stale balances and run-time store lock.");
}
void Concurrent(){
    Host host;
    auto& a=host.Join(0,"lisa");
    auto& b=host.Join(1,"martin");
    Enter(a);Enter(b);
    BeginGame(a,2);
    BeginGame(b,1);
    const int left=a.MidwayRun,right=b.MidwayRun;
    Driver driver;
    for(int i=0;i<Duration+1;++i){
        driver.Input(a);
        host.Advance();
        assert(a.MidwayRun==left && b.MidwayRun==right);
        assert(a.Midway.game==2 && b.Midway.game==1);
    }
    assert(Ended(a.Midway) && Ended(b.Midway) && Stars(a.Midway)==3 && !Stars(b.Midway));
    assert(a.MidwayEarned>0 && a.Town.tickets==a.MidwayEarned && !b.Town.tickets);
    assert(a.Town.midPlays[2]==1 && !a.Town.midPlays[1] && b.Town.midPlays[1]==1 && !b.Town.midPlays[2]);
    assert(!host.Seat(&a)->MidwayId && !host.Seat(&b)->MidwayId);
    auto reward=Snapshot(a.Town);
    Direct(a,3,0,left);
    Direct(a,2,1,left);
    assert(Snapshot(host.Seat(&a)->Town)==reward);
    Tap(b,EKeys::Enter);
    Tap(b,EKeys::K);
    Enter(b);
    assert(b.MidwayLeaders[2]==a.Town.midBest[2] && b.MidwayChampions[2]=="lisa");
    assert(!b.Town.tickets && !b.Town.midBest[2]);
    std::puts("PASS simultaneous runs, per-owner payouts, post-finish commands and shared high scores.");
}
"""
src += r"""
TArray<uint8> Frame(const State& state){
    MidwayWire::Packet packet;
    assert(packet.Encode(state));
    TArray<uint8> bytes;
    bytes.Append(packet.data,packet.size);
    return bytes;
}
void Network(){
    Host host;
    auto& pc=host.Join(0,"moe");
    Enter(pc);
    BeginGame(pc,1);
    const int run=pc.MidwayRun;
    auto& seat=*host.Seat(&pc);
    const auto start=Frame(pc.Midway);
    int changed=0;
    for(int i=0;i<Hz*4;++i){
        const int tick=pc.Midway.tick;
        host.Advance();
        if(pc.Midway.tick!=tick)++changed;
    }
    const auto hz=GetDefault<UDreamSettings>()->MidwaySnapshotHz;
    assert(changed>=(hz-1)*4 && changed<=hz*4+1);
    const auto current=Frame(pc.Midway);
    assert(pc.Midway.tick>0 && pc.Midway.tick<=seat.Midway.tick);
    State ahead=seat.Midway;
    for(int i=0;i<Hz;++i)assert(Step(ahead));
    auto future=Frame(ahead),corrupt=future;
    corrupt.back()^=0x40;
    State other{};
    assert(Begin(other,0,327));
    while(other.tick<ahead.tick)assert(Step(other));
    pc.ClientMidwayFrame(run,Frame(other));
    assert(Frame(pc.Midway)==current);
    pc.ClientMidwayFrame(run,start);
    pc.ClientMidwayFrame(run,corrupt);
    pc.ClientMidwayFrame(run+1,future);
    assert(Frame(pc.Midway)==current && !pc.MidwayEarned);
    host.Advance(Duration);
    assert(Ended(pc.Midway) && !pc.MidwayEarned);
    const auto end=Frame(pc.Midway);
    pc.ClientMidwayFrame(run,current);
    assert(Frame(pc.Midway)==end && pc.MidwayRun==run);
    Command(pc,6);
    BeginGame(pc,1);
    pc.ClientMidwayFrame(run,future);
    assert(pc.Midway.tick==0 && pc.MidwayRun!=run);
    std::printf("PASS %d visible frames in four seconds, stale/corrupt drops and terminal report ordering.\n",changed);
}
void Clocks(){
    for(int fps:{30,60,120}){
        for(int requested:{0,5,7,13,20,INT_MAX}){
            Host host;
            GetDefault<UDreamSettings>()->MidwaySnapshotHz=requested;
            auto& pc=host.Join(0,"apu");
            Enter(pc);
            BeginGame(pc,0);
            int updates=0,frames=0;
            const int rate=std::clamp(requested,5,20);
            for(;frames<=30*fps+1 && !Ended(pc.Midway);++frames){
                const int tick=pc.Midway.tick;
                FPlatformTime::now+=1./fps;
                host.TickMidway(1.f/fps);
                if(pc.Midway.tick!=tick)++updates;
            }
            assert(Ended(pc.Midway) && frames>=30*fps && frames<=30*fps+1);
            assert(updates==30*rate && pc.Town.midPlays[0]==1 && !pc.Town.tickets);
        }
    }
    std::puts("PASS 30, 60 and 120 Hz hosts, exact 30-second rounds and configurable 5–20 Hz snapshots.");
}
std::vector<double> Adventure(Dream::Runner runner){
    std::vector<double> fields;
    Dream::Fields(runner,[&](const char*,auto& value){fields.push_back(double(value));});
    return fields;
}
void Census(){
    Host host;
    auto& watcher=host.Join(0,"observer");
    watcher.SelectLevel(0);
    assert(!watcher.Panel);
    host.Bots=1;
    auto& bot=host.Seats.Add(1);
    bot.bBot=bot.Run.bot=true;
    bot.Run.id=1;
    bot.Name="bot_0001";
    DreamTown::Start(bot.Town,1);
    Dream::Enter(bot.Run,0);
    auto check=[&](int expected){
        host.SendCounts();
        host.SendFrames();
        assert(watcher.BotCounts[0]==expected && watcher.Nearby.Num()==expected);
    };
    check(1);
    host.BotMidway(FPlatformTime::now);
    check(0);
    host.Advance(Duration);
    check(1);
    std::puts("PASS active arcade bots leave and rejoin the adventure census and nearby sprites.");
}
void Bots(){
    Host host;
    constexpr int count=12;
    host.Bots=count;
    for(int i=1;i<=count;++i){
        auto& s=host.Seats.Add(i);
        s.bBot=s.Run.bot=true;
        s.Run.id=i;
        s.Name=FString::Printf("bot_%04d",i);
        DreamTown::Start(s.Town,i);
        Dream::Enter(s.Run,i%Dream::LevelCount);
    }
    host.InitPlanet();
    auto* settings=GetDefault<UDreamSettings>();
    settings->bEnableRanked=false;
    settings->MidwayBotBatch=0;
    host.BotMidway(FPlatformTime::now);
    for(const auto& row:host.Seats)assert(!row.Value.MidwayId);
    settings->MidwayBotBatch=32; // greater than the available one-third cap
    std::map<int,double> starts;
    int seen=0;
    std::set<int> winners;
    for(int batch=0;batch<15;++batch){
        FPlatformTime::now+=settings->MidwayBotSeconds+1;
        host.NextMidwayBot=0;
        host.BotMidway(FPlatformTime::now);
        host.BotMidway(FPlatformTime::now+settings->MidwayBotSeconds);
        host.NextMidwayBot=FPlatformTime::now+100000;
        std::map<int,int> playing;
        for(auto& row:host.Seats){
            auto& s=row.Value;
            if(!s.MidwayId)continue;
            assert(Active(s.Midway) && s.bBot && !s.Rival && !s.RaidId);
            const int game=s.Midway.game;
            if(starts.count(row.Key))assert(FPlatformTime::now-starts[row.Key]>=90.);
            starts[row.Key]=FPlatformTime::now;
            playing[row.Key]=game;
            seen|=1<<game;
            const auto paused=Adventure(s.Run);
            host.Simulate(1.f/30.f);
            assert(Adventure(s.Run)==paused);
        }
        assert(playing.size()==4);
        host.Advance(Duration+2);
        for(const auto& [id,game]:playing){
            auto& seat=host.Seats.FindChecked(id);
            assert(!seat.MidwayId && DreamTown::Valid(seat.Town) && seat.Town.midPlays[game]>0);
            if(seat.Town.midStars[game])winners.insert(id);
        }
    }
    int plays=0,upgrades=0;
    for(const auto& row:host.Seats){
        const auto& town=row.Value.Town;
        for(int game=0;game<Games;++game){
            plays+=town.midPlays[game];
            upgrades+=town.midLevel[game]-1;
        }
    }
    assert(starts.size()==count && seen==7 && plays==60 && winners.size()>=count/2 && upgrades>0);
    std::printf("PASS %d live bot rounds, all three booths, paused adventures, %d upgrades.\n",plays,upgrades);
}
}
int main(){
    using namespace MidwayTests;
    Career();
    Authority();
    Defence();
    Trades();
    Concurrent();
    Network();
    Clocks();
    Census();
    Bots();
}
"""
compile_and_run("midway_host",src)
