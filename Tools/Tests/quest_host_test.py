"""Play Springfield Stories through production commands and simulation.

The host adapter supplies Unreal container types, a controlled clock, in-memory
accounts and synchronous controller delivery. No journal reward or score is
submitted by a client. All game inputs below go through the shipped RPCs.
"""
from host_adapter import src
from test_driver import compile_and_run

src += r"""
namespace StoryTests {
using namespace DreamTown;
struct Host : ADreamWorldMode {
    UDreamAccounts db;
    ADreamController players[5]{};
    Host(){
        *GetDefault<UDreamSettings>()=UDreamSettings{};
        SpringfieldClock::issue=20520;
        FPlatformTime::now+=500;
        Accounts=&db;
        Seats.Reserve(64);
        LastTownSecond=FPlatformTime::now;
        NextTownRaid=NextPlanetBot=NextMidwayBot=NextNightBot=LastTownSecond+100000;
    }
    ADreamController& Join(int n,const FString& name){
        auto& pc=players[n];
        pc.host=this;
        if(!db.Find(name))db.Create(name,1,0);
        Admit(&pc,name);
        assert(pc.bReady && pc.bTownReady && pc.Panel==5 && Seat(&pc));
        return pc;
    }
    void Pass(int seconds){
        FPlatformTime::now+=seconds;
        TickTowns(FPlatformTime::now);
    }
    void Check(ADreamController& pc,int step){
        const auto& t=Seat(&pc)->Town;
        assert(t.questStep==step && pc.Town.questStep==step && Valid(t) && Valid(pc.Town));
        assert(t.questProgress==pc.Town.questProgress && t.questCash==pc.Town.questCash &&
            t.questTickets==pc.Town.questTickets && t.tickets==pc.Town.tickets && t.cash==pc.Town.cash);
    }
};
void TownAction(ADreamController& pc,int op,int plot=0,int arg=0){
    FPlatformTime::now+=.25;
    pc.TownAct(op,plot,arg);
}
void Press(ADreamController& pc,EKeys::Key key){
    FPlatformTime::now+=.25;
    pc.key=key;
    pc.PlayerTick(1.f/30.f);
    pc.key=EKeys::None;
}
void StartStory(Host& host,ADreamController& pc){
    host.Check(pc,0);
    Press(pc,EKeys::Q);
    assert(pc.bShowQuests);
    FPlatformTime::now+=.5;
    Press(pc,EKeys::Enter);
    host.Check(pc,1);
    assert(host.db.towns.at(pc.UserName).questStep==1);
    if(pc.bShowQuests)Press(pc,EKeys::Escape);
    assert(!pc.bShowQuests);
}
void Race(Host& host,ADreamController& pc,int route){
    FPlatformTime::now+=.5;
    Press(pc,EKeys::Q);
    assert(pc.bShowQuests && pc.QuestSelection==pc.Town.questStep);
    Press(pc,EKeys::Enter);
    assert(pc.FamilySelection==route && !pc.bShowQuests);
    assert(pc.bShowFamily && !pc.bFamilyBusy && !pc.FamilyRun);
    pc.FamilyCommand(2,route%FamilySim::Heroes);
    FPlatformTime::now+=.5;
    pc.FamilyCommand(3);
    const int run=pc.FamilyRun;
    FamilySim::State pilot{};
    assert(run>0 && FamilySim::Start(pilot,route,pc.FamilyHero));
    while(FamilySim::Active(pilot)){
        const auto input=FamilySim::Bot(pilot);
        pc.SendFamilyKeys(uint8(input.bits),input.hero);
        if(pilot.tick%4==0)pc.ServerFamilyPulse(run,pc.FamilySequence);
        FamilySim::Step(pilot,input);
        FPlatformTime::now+=1./FamilySim::Hz;
        host.TickFamily(1.f/FamilySim::Hz);
    }
    assert(pc.Family.outcome==1 && pc.Family.route==route && pc.Town.familyStars[route]>0);
    const auto result=pc.Town;
    pc.ServerFamilyInput(run,4096,FamilySim::Jump,-1);
    host.TickFamily(.1f);
    assert(pc.Town.questStep==result.questStep && pc.Town.tickets==result.tickets && pc.Town.cash==result.cash);
    pc.CloseFamily();
    assert(!pc.bShowFamily && pc.Panel==5);
}
void DreamRun(Host& host,ADreamController& pc){
    auto& seat=*host.Seat(&pc);
    const int step=pc.Town.questStep;
    FPlatformTime::now+=.5;
    Press(pc,EKeys::Q);
    Press(pc,EKeys::Enter);
    assert(!pc.bShowQuests && pc.Panel==1 && pc.MapSelection==0);
    Press(pc,EKeys::Enter);
    assert(pc.Panel==0 && !seat.bInTown);
    for(int n=0;n<2200 && seat.Town.questStep==step;++n){
        const auto v=Dream::Bot(seat.Run);
        const int keys=(v.x<0 ? 1 : v.x>0 ? 2 : 0) | (v.y<0 ? 4 : v.y>0 ? 8 : 0) |
            (v.jump?16:0) | (v.action?32:0);
        FPlatformTime::now+=1./30;
        pc.ServerMoveDream(uint8(keys));
        host.Simulate(1.f/30.f);
    }
    pc.ServerTownView(0);
    assert(pc.Panel==5 && pc.Town.questStep>step);
}
void PlayBooth(Host& host,ADreamController& pc,int game){
    FPlatformTime::now+=.5;
    Press(pc,EKeys::Q);
    Press(pc,EKeys::Enter);
    assert(!pc.bShowQuests && pc.MidwaySelection==game);
    assert(pc.bShowMidway && !pc.bMidwayBusy);
    FPlatformTime::now+=.5;
    Press(pc,EKeys::Enter);
    const int run=pc.MidwayRun;
    assert(run>0 && DreamMidway::Active(pc.Midway));
    int last=-1;
    for(int n=0;n<=DreamMidway::Duration+1 && DreamMidway::Active(pc.Midway);++n){
        const auto& state=pc.Midway;
        if(state.tick!=last){
            last=state.tick;
            for(int i=0;i<state.count;++i){
                const auto& piece=state.objects[i];
                if(!DreamMidway::Hittable(piece))continue;
                if(game==1 && (piece.life-piece.age>12 || (state.armed && state.lane==piece.lane)))continue;
                pc.MidwayCommand(2,piece.lane);
                break;
            }
        }
        FPlatformTime::now+=1./DreamMidway::Hz;
        host.TickMidway(1.f/DreamMidway::Hz);
    }
    assert(DreamMidway::Ended(pc.Midway) && pc.Midway.score>0 && pc.Midway.hits>0);
    const auto after=pc.Town;
    for(int i=0;i<5;++i)pc.ServerMidway(2,0,run);
    host.TickMidway(.1f);
    assert(pc.Town.questStep==after.questStep && pc.Town.tickets==after.tickets && pc.Town.cash==after.cash);
    pc.CloseMidway();
    assert(!pc.bShowMidway && pc.Panel==5);
}
int Free(const Town& t){
    for(int i=0;i<Plots;++i)if(!t.kind[i])return i;
    return -1;
}
void Build(Host& host,ADreamController& pc,int kind){
    for(int n=0;n<10 && pc.Town.cash<Cost(kind);++n){host.Pass(30);TownAction(pc,6);}
    const int plot=Free(pc.Town);
    assert(plot>=0 && pc.Town.cash>=Cost(kind));
    TownAction(pc,1,plot,kind);
    assert(pc.Town.kind[plot]==kind);
}
void Career(){
    Host host;
    auto& player=host.Join(0,"simpson");
    auto& friendPC=host.Join(1,"lenny");
    const int opening=player.Town.cash;
    ADreamController spoof{};
    spoof.host=&host;
    spoof.SeatId=player.SeatId;
    spoof.ServerStartStory();
    host.Check(player,0);
    StartStory(host,player);
    assert(player.Town.cash==opening && player.Town.tickets==0);
    player.Town.questStep=QuestCount+1;
    player.Town.questProgress=100;
    player.Town.questCash=MaxCash;
    player.Town.questTickets=MaxTickets;
    player.Town.tickets=MaxTickets;
    player.Town.cash=MaxCash;
    TownAction(player,6);
    host.Check(player,1);
    assert(player.Town.cash==opening && !player.Town.tickets);
    host.Pass(30);
    const int collected=player.Town.bank;
    assert(collected>0);
    TownAction(player,6);
    host.Check(player,2);
    assert(player.Town.cash==opening+collected+Quest(1).cash && player.Town.tickets==Quest(1).tickets);
    const auto paid=player.Town;
    FPlatformTime::now+=.5;
    player.ServerStartStory();
    TownAction(player,6);
    TownAction(player,1,HQ(player.Town),4);
    host.Check(player,2);
    assert(player.Town.cash==paid.cash && player.Town.tickets==paid.tickets);
    Build(host,player,4);
    host.Check(player,3);
    host.Pass(30);
    assert(player.Town.box>=1);
    TownAction(player,6);
    host.Check(player,4);
    TownAction(player,5,0,0);
    host.Check(player,5);
    Race(host,player,0);
    host.Check(player,6);
    host.Check(friendPC,0);
    friendPC.VisitTown(player.SeatId);
    const Town& scout=friendPC.RivalTown;
    assert(friendPC.RivalId==player.SeatId && !scout.questStep && !scout.questProgress &&
        !scout.questCash && !scout.questTickets && !scout.tickets && Grade(scout,4)==1);
    friendPC.GoHome();
    const int cash=player.Town.cash, tickets=player.Town.tickets;
    host.Logout(&player);
    auto& back=host.Join(2,"simpson");
    host.Check(back,6);
    assert(back.Town.cash==cash && back.Town.tickets==tickets && back.Town.familyStars[0]>0);
    std::puts("PASS story opt-in, forged progress and rewards rejected, duplicate protection, first chapter, private scouts and rejoin.");
    Build(host,back,10);
    host.Check(back,7);
    DreamRun(host,back);
    host.Check(back,8);
    Build(host,back,6);
    host.Check(back,9);
    TownAction(back,5,0,1);
    host.Check(back,10);
    Race(host,back,1);
    host.Check(back,11);
    for(int game=0;game<3;++game){
        PlayBooth(host,back,game);
        host.Check(back,12+game);
    }
    Press(back,EKeys::Q);
    Press(back,EKeys::Enter);
    assert(back.bShowMidway && !back.bMidwayBusy && !back.MidwayRun);
    FPlatformTime::now+=.5;
    back.MidwayCommand(4,0);
    assert(back.Town.midLevel[0]==2);
    host.Check(back,15);
    back.CloseMidway();
    PlayBooth(host,back,QuestFor(back.Town).arg);
    host.Check(back,16);
    const int hq=HQ(back.Town);
    if(back.Town.cash<Cost(1,2)){
        host.Pass(300);
        TownAction(back,6);
    }
    TownAction(back,2,hq);
    assert(back.Town.level[hq]==2);
    host.Check(back,17);
    Build(host,back,11);
    host.Check(back,18);
    Build(host,back,7);
    host.Check(back,19);
    Race(host,back,2);
    host.Check(back,20);
    Build(host,back,12);
    host.Check(back,21);
    DreamRun(host,back);
    host.Check(back,22);
    Race(host,back,3);
    host.Check(back,23);
    Build(host,back,13);
    host.Check(back,24);
    Race(host,back,4);
    host.Check(back,25);
    host.Pass(30);
    TownAction(back,6);
    host.Check(back,26);
    const auto finalTown=back.Town;
    assert(finalTown.questCash==0 && finalTown.questTickets==0 && finalTown.questProgress==0);
    Press(back,EKeys::Q);
    Press(back,EKeys::Enter);
    assert(!back.bShowQuests);
    back.ServerStartStory();
    host.Check(back,26);
    assert(back.Town.tickets==finalTown.tickets && back.Town.cash==finalTown.cash);
    host.Logout(&back);
    auto& archive=host.Join(3,"simpson");
    host.Check(archive,26);
    assert(archive.Town.tickets==finalTown.tickets && archive.Town.cash==finalTown.cash);
    host.Check(friendPC,0);
    std::puts("PASS 25 guided story missions from a fresh town with real gameplay, five family courses, two dreams, all booths and an upgrade.");
    std::puts("PASS Q journal routing to family, dreams and park, stale run inputs, completed archive, once-only rewards and second rejoin.");
}
// Reach the ending without triggering a closed feature or editing a save.
void OptionalActivitiesOff(){
    Host host;
    auto* cfg=GetDefault<UDreamSettings>();
    cfg->bEnableFamilyTrip=false;
    cfg->bEnableMidway=false;
    cfg->bEnableReplay=false;
    auto& pc=host.Join(0,"lisa");
    StartStory(host,pc);
    for(int n=0;n<80 && pc.Town.questStep<=QuestCount;++n){
        const int step=pc.Town.questStep;
        const auto& q=QuestFor(pc.Town);
        switch(q.destination){
            case 1:
                host.Pass(Payday);
                TownAction(pc,6);
                break;
            case 2:
                assert(q.arg>=2 && q.arg<=9);
                Build(host,pc,q.arg);
                break;
            case 3:
                host.Pass(Payday);
                TownAction(pc,5,0,q.arg);
                break;
            case 4:
                DreamRun(host,pc);
                break;
            case 7:
                host.Pass(300);
                TownAction(pc,6);
                TownAction(pc,2,HQ(pc.Town));
                break;
            default:assert(false);
        }
        host.Check(pc,pc.Town.questStep);
        assert(pc.Town.questStep>=step && !pc.bShowFamily && !pc.bShowMidway);
    }
    host.Check(pc,QuestCount+1);
    assert(!FamilyTotal(pc.Town));
    for(int count:pc.Town.midPlays)assert(count==0);
    std::puts("PASS full alternate career with Krustyland, Family Road Trip and level replays disabled.");
}
}
int main(){StoryTests::Career(); StoryTests::OptionalActivitiesOff();}
"""
compile_and_run("quest_host",src)
