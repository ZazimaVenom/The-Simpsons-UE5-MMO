"""After Dark through the real host/controller code with an in-memory UE adapter."""
from host_adapter import src
from test_driver import compile_and_run

src+=r"""
namespace NightTests {
using namespace AfterDark;
struct Host:ADreamWorldMode {
    UDreamAccounts db;
    ADreamController clients[4]{};
    Host(){
        FPlatformTime::now+=600;
        *GetDefault<UDreamSettings>()=UDreamSettings{};
        Accounts=&db;
        Seats.Reserve(1100);
        LastTownSecond=FPlatformTime::now;
        NextPlanetBot=NextTownRaid=LastTownSecond+100000;
    }
    ADreamController& Login(int i,const FString& name){
        auto& pc=clients[i];
        pc.host=this;
        if (!db.Find(name)) db.Create(name,1,0);
        Admit(&pc,name);
        assert(pc.bTownReady && pc.bReady && pc.Panel==5 && Seat(&pc));
        return pc;
    }
    void TickGame(int count=1){
        for(int n=0;n<count;++n){
            FPlatformTime::now+=1./Hz;
            TickMidway(1.f/Hz);
        }
    }
};
void KeyDown(ADreamController& pc,EKeys::Key key){
    pc.key=key;
    pc.PlayerTick(1.f/Hz);
    pc.key=EKeys::None;
}
void Open(ADreamController& pc){
    FPlatformTime::now+=.2;
    KeyDown(pc,EKeys::Y);
    assert(pc.bShowNight && pc.bShowMidway && !pc.bNightBusy && !pc.NightRun && pc.NightToken>0);
}
void Start(ADreamController& pc,int game){
    FPlatformTime::now+=.2;
    for(int k=0;k<Games && pc.NightSelection!=game;++k) KeyDown(pc,EKeys::Right);
    KeyDown(pc,EKeys::Enter);
    assert(pc.NightRun>0 && !pc.bNightBusy && pc.NightGame.game==game && Active(pc.NightGame));
}
struct Driver {
    int last=-1,seen[5]{};
    void Play(ADreamController& pc){
        // Remember the on-screen lights. The client does not know the answer.
        auto view=pc.NightGame;
        if (last==view.tick) return;
        assert(Valid(view) && !view.random && !view.lock);
        last=view.tick;
        if(Mode(view)==5){
            const auto* d=view.data;
            if (!d[4] && d[5]){
                const int i=(d[3]-d[2]-8)/18;
                assert(i>=0 && i<5);
                seen[i]=d[5]-1;
            }
            std::copy(seen,seen+5,view.seen);
        }
        const int key=Bot(view,100);
        constexpr EKeys::Key keys[]={EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four};
        if(key>=0) KeyDown(pc,keys[key]);
    }
};
void Career(){
    Host h;
    auto* cfg=GetDefault<UDreamSettings>();
    cfg->bEnableMidway=false;
    cfg->NightSnapshotHz=20;
    auto& pc=h.Login(0,"lisa");
    Open(pc);
    KeyDown(pc,EKeys::Left);assert(pc.NightSelection==Marathon);
    KeyDown(pc,EKeys::Right);assert(!pc.NightSelection);
    const int rp=pc.Self.rp;
    int earned=0;
    for(int game=0;game<Games;++game){
        const int before=pc.Town.nightPlays[game];
        Start(pc,game);
        const int run=pc.NightRun;
        Driver driver;
        for(int tick=0;tick<Duration(game);++tick){
            assert(pc.NightRun==run && pc.NightGame.tick==tick && Active(pc.NightGame));
            assert(pc.Town.nightPlays[game]==before);
            driver.Play(pc);
            h.TickGame();
        }
        const int score=pc.NightGame.score;
        assert(Ended(pc.NightGame) && Stars(pc.NightGame)>0 && pc.NightEarned>0);
        earned+=pc.NightEarned;
        assert(pc.Town.nightBest[game]==score && pc.Town.nightPlays[game]==before+1);
        assert(pc.NightLeaders[game]==score && pc.NightChampions[game]=="lisa");
        assert(h.db.towns.at("lisa").nightBest[game]==score && pc.Self.rp==rp);
        assert(earned==DreamTown::NightTickets(DreamTown::NightTotal(pc.Town)));
        assert(!h.Seat(&pc)->MidwayId && h.Seat(&pc)->bNightOpen);
        h.TickGame(5);
        assert(pc.Town.nightPlays[game]==before+1);
        // The first completed round is replayed immediately from results.
        if (!game){
            KeyDown(pc,EKeys::Enter);
            assert(pc.NightRun!=run && Active(pc.NightGame));
            h.TickGame(Duration(game));
            assert(Ended(pc.NightGame) && pc.NightEarned==0 && pc.NightGame.score==0);
            assert(pc.Town.nightBest[game]==score && pc.Town.nightPlays[game]==before+2);
        }
        pc.NightCommand(6);
        assert(!pc.NightRun && pc.bShowNight && pc.NightToken);
    }
    KeyDown(pc,EKeys::T);
    assert(!pc.bShowNight && !pc.bShowMidway && !h.Seat(&pc)->bMidwayOpen);
    h.Logout(&pc);
    auto& back=h.Login(1,"lisa");
    assert(DreamTown::NightTickets(DreamTown::NightTotal(back.Town))==earned);
    assert(DreamTown::Valid(back.Town));
    std::printf("PASS seven keyboard events, marathon, replay, records, persisted awards (%d tickets), with Midway disabled.\n",earned);
}
void Guards(){
    Host h;
    auto& pc=h.Login(0,"bart");
    auto& seat=*h.Seat(&pc);
    auto* cfg=GetDefault<UDreamSettings>();
    cfg->bEnableAfterDark=false;
    KeyDown(pc,EKeys::Y);
    assert(!pc.bShowNight && !pc.bShowMidway && !seat.bNightOpen && !pc.TownNotice.IsEmpty());
    cfg->bEnableAfterDark=true;
    pc.ShowTownShop(true);
    KeyDown(pc,EKeys::Y);
    assert(!pc.bShowNight && pc.bShowShop);
    pc.ShowTownShop(false);
    Open(pc);
    const int token=pc.NightToken;
    for(int wrong:{-1,7,INT_MIN,INT_MAX}){
        FPlatformTime::now+=.2;
        pc.ServerMidway(11,wrong,token);
        assert(!seat.MidwayId && seat.bNightOpen);
    }
    Start(pc,2);
    const int run=pc.NightRun;
    ADreamController spoof{};
    spoof.host=&h;spoof.SeatId=pc.SeatId;
    spoof.ServerMidway(13,0,run);
    pc.ServerMidway(7,0,0);
    pc.ServerMidway(3,0,run);
    pc.ServerMidway(13,0,run+1);
    pc.ServerMidway(17,0,token);
    pc.ServerMidway(12,INT_MAX,run);
    pc.ServerMidway(12,INT_MIN,run);
    pc.ServerMidway(12,8192+500*4,run);
    pc.ServerMidway(12,8192*3,run);
    pc.ServerMidway(12,8192,run+1);
    for(auto key:{EKeys::K,EKeys::B,EKeys::P,EKeys::F,EKeys::L,EKeys::Tab,EKeys::Q}) KeyDown(pc,key);
    assert(!seat.LastNightSeq && seat.MidwayId==run && !seat.NightGame.score && pc.bShowNight && !pc.bShowFamily);
    pc.NightCommand(2,seat.NightGame.data[4]);
    assert(seat.LastNightSeq==1 && seat.NightGame.data[1]==1);
    h.TickGame(5);
    pc.ServerMidway(12,8192+seat.NightGame.data[5],run);
    assert(seat.LastNightSeq==1 && seat.NightGame.data[1]==1);
    h.TickGame(9);
    pc.ServerMidway(12,2*8192+seat.NightGame.data[5],run);
    assert(seat.LastNightSeq==2 && seat.NightGame.data[1]==1);
    KeyDown(pc,EKeys::Escape);assert(pc.bNightConfirm);
    KeyDown(pc,EKeys::Escape);assert(!pc.bNightConfirm && Active(pc.NightGame));
    KeyDown(pc,EKeys::Y);KeyDown(pc,EKeys::Enter);
    assert(!pc.NightRun && !seat.MidwayId && !pc.Town.nightPlays[2] && pc.bShowNight && pc.NightToken==run);
    pc.ServerMidway(11,2,token);
    assert(!seat.MidwayId);
    Start(pc,Marathon);
    h.TickGame(ActTicks+1);
    const int priorMisses=seat.NightGame.misses;
    pc.ServerMidway(12,8192+(ActTicks-1)*4,pc.NightRun);
    assert(seat.NightGame.misses==priorMisses && seat.LastNightSeq==1);
    cfg->bEnableAfterDark=false;
    h.TickGame();
    assert(!seat.MidwayId && !seat.bNightOpen && !pc.bShowNight && !pc.Town.nightPlays[Marathon]);
    cfg->bEnableAfterDark=true;
    Open(pc);Start(pc,1);
    h.TickGame(30);
    h.Logout(&pc);h.TickGame(Duration(1));
    auto& back=h.Login(1,"bart");
    assert(!h.Seat(&back)->MidwayId && !back.Town.nightPlays[1]);
    Open(back);KeyDown(back,EKeys::Escape);
    assert(!back.bShowNight && !back.bShowMidway);
    std::puts("PASS modal guards, wrong owner, invalid commands, replayed keys, stale tokens, cross-act input, quit and logout.");
}
void Network(){
    for(int hz:{5,12,20}){
        Host h;
        auto& a=h.Login(0,"marge");auto& b=h.Login(1,"homer");
        auto* cfg=GetDefault<UDreamSettings>();cfg->NightSnapshotHz=hz;
        Open(a);Open(b);Start(a,0);Start(b,1);
        const int run=a.NightRun;
        TArray<uint8> old;
        assert(EncodeNight(a.NightGame,old));
        int frames=0;
        for(int tick=0;tick<Hz*3;++tick){
            int prev=a.NightGame.tick;
            h.TickGame();
            if(a.NightGame.tick!=prev) ++frames;
        }
        assert(frames==3*hz);
        h.TickMidway(3.f);
        assert(h.Seat(&a)->NightGame.tick<=3*Hz+Hz/2);
        const int current=a.NightGame.tick;
        auto forward=h.Seat(&a)->NightGame;
        for (int i=0;i<6;++i) Step(forward);
        TArray<uint8> next;assert(EncodeNight(forward,next));
        a.ClientMidwayFrame(run,old);
        a.ClientMidwayFrame(b.NightRun,next);
        auto broken=next;broken[1]^=1;
        a.ClientMidwayFrame(run,broken);
        assert(a.NightGame.tick==current && b.NightGame.game==1);
        a.ClientMidwayFrame(run,next);
        assert(a.NightGame.tick==forward.tick);
        h.TickGame(Duration(0));
        assert(Ended(a.NightGame) && Ended(b.NightGame));
        a.ClientMidwayFrame(run,next);
        assert(Ended(a.NightGame) && a.Town.nightPlays[0]==1 && !a.Town.nightPlays[1]);
    }
    std::puts("PASS two concurrent owners, 5/12/20 Hz snapshots, bounded hitches, reordered, damaged and dropped frames.");
}
void Bots(){
    Host h;h.Bots=42;
    auto* cfg=GetDefault<UDreamSettings>();
    cfg->bEnableMidway=false;
    cfg->NightBotBatch=32;
    for (int i=1;i<=h.Bots;++i){
        auto& seat=h.Seats.Add(i);
        seat.Run.id=i;seat.bBot=seat.Run.bot=true;
        seat.Name=FString::Printf("springfield_%d",i);
        DreamTown::Start(seat.Town,i);Dream::Enter(seat.Run,i%Dream::LevelCount);
    }
    h.InitPlanet();
    auto& pc=h.Login(0,"ned");
    cfg->bEnableAfterDark=false;
    h.BotNight(FPlatformTime::now);
    for(const auto& row:h.Seats) assert(!row.Value.MidwayId);
    cfg->bEnableAfterDark=true;
    cfg->NightBotBatch=0;
    h.BotNight(FPlatformTime::now);
    for(const auto& row:h.Seats) assert(!row.Value.MidwayId);
    cfg->NightBotBatch=32;
    std::set<int> pool;
    for (int wave=0;wave<3;++wave){
        FPlatformTime::now+=6;
        h.BotNight(FPlatformTime::now);
        std::set<int> games;
        int active=0;
        for(const auto& row:h.Seats)if(row.Value.MidwayId){
            ++active;
            assert(row.Value.bBot && row.Value.bNightOpen && !row.Value.RaidId && !row.Value.Rival);
            assert(pool.insert(row.Key).second);
            games.insert(row.Value.NightGame.game);
        }
        assert(active==7 && games.size()==Games);
        h.TickGame(Duration(Marathon));
        for (const auto& row:h.Seats)if(pool.count(row.Key)){
            const auto& seat=row.Value;
            assert(!seat.MidwayId && !seat.bNightOpen && Ended(seat.NightGame));
            assert(seat.NightGame.hits>0 && seat.Town.nightBest[seat.NightGame.game]>0 && DreamTown::Valid(seat.Town));
        }
    }
    Open(pc);
    for(int i=0;i<Games;++i) assert(pc.NightLeaders[i]>0 && pc.NightChampions[i].StartsWith("springfield_"));
    std::puts("PASS 21 real bot rounds across all events, shared cap, rotation, zero batch and bot record board.");
}
void MixedHost(int bots,int seconds){
    // All schedulers at their production defaults. Exercise the tick order
    // from DreamServer.cpp so a green isolated event cannot mask starvation.
    Host h;
    h.Bots=bots;
    const auto* cfg=GetDefault<UDreamSettings>();
    h.NextPlanetBot=FPlatformTime::now+cfg->PlanetBotSeconds;
    h.NextTownRaid=FPlatformTime::now+cfg->BotInvasionSeconds;
    for(int i=1;i<=h.Bots;++i){
        auto& s=h.Seats.Add(i);
        s.bBot=s.Run.bot=true;
        s.Run.id=i;s.Run.unlocks=511;
        s.Name=FString::Printf("bot_%04d",i);
        DreamTown::Start(s.Town,i);
        Dream::Enter(s.Run,i%Dream::LevelCount);
    }
    h.InitPlanet();
    int peak=0;
    for(int t=0;t<seconds*30;++t){
        constexpr float dt=1.f/30.f;
        FPlatformTime::now+=1./30.;
        h.TickTowns(FPlatformTime::now);
        h.TickRaids(dt);
        h.TickMidway(dt);
        h.TickFamily(dt);
        h.Simulate(dt);
        if(t%30==0){
            int active=0;
            for(const auto& row:h.Seats){
                const auto& s=row.Value;
                if(s.bNightOpen){
                    ++active;
                    assert(s.MidwayId && !s.Rival && !s.FamilyId && !s.bAttacking);
                }
            }
            peak=std::max(peak,active);
        }
    }
    int night=0,park=0,family=0,dream=0,daily=0,stories=0,shops=0,races=0,towns=0,sites=0;
    std::set<int> games;
    for(const auto& row:h.Seats){
        const auto& s=row.Value;
        const auto& t=s.Town;
        assert(DreamTown::Valid(t));
        for(int g=0;g<Games;++g)if(t.nightBest[g]>0){night+=t.nightPlays[g];games.insert(g);}
        for(int n:t.midPlays)park+=n;
        family+=DreamTown::FamilyTotal(t)>0;
        dream+=DreamTown::ReelTotal(t)>0;
        daily+=DreamTown::TodayCompleted(t)>0;
        stories+=t.questStep>1;
        shops+=t.shopOwned!=0;
        races+=s.Run.wins+s.Run.losses;
        towns+=t.raids;
        sites+=h.PlanetLots[s.PlanetSlot-1].Owned.Num();
    }
    std::printf("Mixed host, %d bots over %d seconds. Night %d (peak %d), Midway %d, family %d, dreams %d, today %d, stories %d, shop %d, ratings %d, raids %d, sites %d.\n",
        bots,seconds,night,peak,park,family,dream,daily,stories,shops,races,towns,sites);
    std::fflush(stdout);
    assert(night && peak<=36);
    if(bots==1000) assert(games.size()==Games);
    else assert(peak==1);
    assert(park && family && dream && daily && stories && shops && races && towns && sites);
    std::puts("PASS all schedulers progress while After Dark is active.");
}
}
int main(){
    NightTests::Career();
    NightTests::Guards();
    NightTests::Network();
    NightTests::Bots();
    NightTests::MixedHost(1000,180);
    NightTests::MixedHost(5,480);
}
"""
compile_and_run("night_host",src)
