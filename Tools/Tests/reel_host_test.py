"""Drive production RPCs and host simulation for private Dream Reels awards."""
from host_adapter import src
from test_driver import compile_and_run

src += r"""
namespace DreamReelHostTest {
using namespace DreamTown;
constexpr float StepTime=1.f/30.f;
struct Host : ADreamWorldMode {
    UDreamAccounts db;
    ADreamController controllers[4]{};
    Host(){
        *GetDefault<UDreamSettings>()=UDreamSettings{};
        SpringfieldClock::issue=20520;
        FPlatformTime::now+=500;
        Accounts=&db;
        Seats.Reserve(24);
        LastTownSecond=FPlatformTime::now;
        NextTownRaid=NextPlanetBot=NextMidwayBot=NextNightBot=LastTownSecond+100000;
    }
    ADreamController& Join(int i,const FString& name){
        ADreamController& pc=controllers[i];
        pc.host=this;
        if(!db.Find(name))db.Create(name,511,0);
        Admit(&pc,name);
        assert(pc.bReady && pc.bTownReady && pc.Panel==5 && Seat(&pc));
        return pc;
    }
    void Press(ADreamController& pc){
        const auto v=Dream::Bot(Seat(&pc)->Run);
        const int keys=(v.x<0 ? 1 : v.x>0 ? 2 : 0) | (v.y<0 ? 4 : v.y>0 ? 8 : 0) |
            (v.jump?16:0) | (v.action?32:0);
        pc.ServerMoveDream(uint8(keys));
    }
    void Frame(){Simulate(StepTime);SendFrames();}
    void Launch(ADreamController& pc,int level){
        FPlatformTime::now+=.5;
        pc.ServerSelect(level);
        assert(pc.Panel==0 && pc.Self.level==level && !Seat(&pc)->bInTown);
    }
    void Finish(ADreamController& pc){
        for(int tick=0;tick<9002 && !pc.Self.doorLeft && !pc.Self.outcome;++tick){
            FPlatformTime::now+=StepTime;
            Press(pc);
            Frame();
        }
        assert(pc.Self.doorLeft || pc.Self.outcome);
    }
};
void Career(){
    Host h;
    auto& pc=h.Join(0,"bart");
    auto& watch=h.Join(1,"lisa");
    auto& seat=*h.Seat(&pc);
    int total=0;
    for(int level=0;level<ReelCount;++level){
        h.Launch(pc,level);
        pc.Notice.Reset();
        // Client display values are never used for any host decision.
        pc.Town.reelBest[level]=ReelMaxScore;
        pc.Self.score=ReelMaxScore;
        h.Finish(pc);
        if(pc.Self.outcome<0){
            assert(!seat.Town.reelBest[level]);
            h.Launch(pc,level);
            h.Finish(pc);
        }
        assert(!level ? pc.Self.doorLeft : pc.Self.outcome>0);
        const int score=pc.Self.score;
        const int stars=ReelStars(level,score);
        total+=stars;
        assert(stars>0 && seat.Town.reelBest[level]==score && ReelTotal(seat.Town)==total);
        assert(h.db.towns.at("bart").reelBest[level]==score);
        assert(pc.Notice.Contains(FString::Printf("Dream Reels   %d/27   +%d tickets",total,stars*5)));
        const int tickets=seat.Town.tickets;
        for(int i=0;i<45;++i){FPlatformTime::now+=StepTime;h.Frame();}
        assert(seat.Town.tickets==tickets && pc.Self.score==score);
        pc.TogglePanel(1);
        assert(pc.Panel==1 && pc.Town.reelBest[level]==score && pc.Town.tickets==tickets);
        if(!level){
            pc.ResumeAdventure();
            assert(pc.Panel==0 && pc.Self.doorLeft);
            FPlatformTime::now+=StepTime;h.Frame();
            assert(pc.Self.score==score && seat.Town.tickets==tickets);
            pc.TogglePanel(1);
        }
        if(level==2){
            // An identical run and a direct retry must not award extra tickets.
            for(int n=0;n<2;++n){
                h.Launch(pc,level);pc.Notice.Reset();h.Finish(pc);
                assert(pc.Self.score==score && !pc.Notice.Contains("Dream Reels"));
                assert(seat.Town.tickets==tickets && ReelTotal(seat.Town)==total);
            }
            pc.TogglePanel(1);
        }
    }
    assert(total>=9 && seat.Run.pages==255);
    watch.VisitTown(pc.SeatId);
    assert(watch.RivalId==pc.SeatId && !ReelTotal(watch.RivalTown) && !watch.RivalTown.reelPending);
    const auto final=pc.Town;
    h.Logout(&pc);
    auto& again=h.Join(2,"bart");
    assert(ReelTotal(again.Town)==total && again.Town.tickets==final.tickets);
    for(int i=0;i<ReelCount;++i)assert(again.Town.reelBest[i]==final.reelBest[i]);
    GetDefault<UDreamSettings>()->bEnableReplay=false;
    FPlatformTime::now+=.5;again.ServerSelect(1);
    assert(again.Panel==5 && !again.bReplayAllowed && again.Town.tickets==final.tickets);
    std::puts("PASS host-only Dream Reels on all nine stages, pause at doors, duplicate retry, map, scout privacy, replay lock and rejoin.");
}
void Ranked(){
    Host h;
    auto& a=h.Join(0,"homer");
    auto& b=h.Join(1,"marge");
    auto& first=*h.Seat(&a);
    auto& second=*h.Seat(&b);
    h.MatchNo=2;
    h.Pair(first,second);
    assert(first.Run.race && second.Run.race);
    for(int i=0;i<1800 && first.Rival;++i){
        FPlatformTime::now+=StepTime;
        h.Press(a);h.Press(b);
        h.Frame();
    }
    assert(!first.Rival && !second.Rival && !ReelTotal(first.Town) && !ReelTotal(second.Town));
    assert(first.Town.todayProgress[1] && second.Town.todayProgress[1]);
    h.Launch(a,4);
    // Let a clock expire or take damage without an input. Neither awards.
    for(int i=0;i<9002 && !a.Self.outcome;++i){FPlatformTime::now+=StepTime;h.Frame();}
    assert(a.Self.outcome==-1 && !ReelTotal(first.Town));
    std::puts("PASS incomplete adventures and ranked races leave personal reels untouched.");
}
void Bots(){
    Host h;
    GetDefault<UDreamSettings>()->bEnableRanked=false;
    h.Bots=9;
    for(int id=1;id<=9;++id){
        auto& s=h.Seats.Add(id);
        s.bBot=s.Run.bot=true;s.Run.id=id;
        Start(s.Town,id);
        Dream::Enter(s.Run,id-1);
    }
    for(int i=0;i<30*900;++i){
        FPlatformTime::now+=StepTime;
        h.Simulate(StepTime);
    }
    for(int id=1;id<=9;++id){
        const auto& t=h.Seats.FindChecked(id).Town;
        assert(Valid(t) && ReelTotal(t)>=9 && t.tickets==ReelTotal(t)*5+TodayReward(1));
        for(int score:t.reelBest)assert(score>0);
    }
    std::puts("PASS bots earn the same nine private reel records and single-payment star rewards across repeated runs.");
}
}
int main(){DreamReelHostTest::Career(); DreamReelHostTest::Ranked(); DreamReelHostTest::Bots();}
"""
compile_and_run("reel_host",src,optimise=False)
