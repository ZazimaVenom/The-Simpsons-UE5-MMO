#include "DreamHost.h"
#include "DreamSettings.h"
#include "TodayClock.h"
#include "Engine/World.h"
#include "HAL/PlatformTime.h"
#include "InputCoreTypes.h"

namespace
{
static_assert(DreamTown::FamilyCourses==FamilySim::Routes && DreamTown::FamilyMaxTicks==FamilySim::Duration &&
              DreamTown::FamilyMaxScore==FamilySim::MaxScore);
bool WriteFamily(const FamilyWire::View& View,TArray<uint8>& Bytes)
{
    FamilyWire::Packet Packet;
    if (!Packet.Encode(View)) return false;
    Bytes.Append(Packet.data,Packet.size);
    return true;
}

// A quick press and release can arrive together between simulation ticks.
// Preserve the edge and, for a second press, insert a release before the tap.
FamilySim::Input ReadFamilyKeys(FDreamSeat& S,double Now)
{
    if (S.bBot) return FamilySim::Bot(S.Family);
    if (Now-S.LastFamilyInput>.45)
    {
        // A later keepalive may resume movement, but cannot manufacture
        // another jump or special from an expired key-down edge.
        S.FamilyTaps=0;
        S.FamilyKeys.bits&=FamilySim::Left|FamilySim::Right;
        S.FamilyKeys.hero=-1;
        return {};
    }
    FamilySim::Input In=S.FamilyKeys;
    const int32 Release=S.Family.held&S.FamilyTaps;
    In.bits=(In.bits|S.FamilyTaps)&~Release;
    S.FamilyTaps=Release;
    S.FamilyKeys.hero=-1;
    return In;
}
void WriteFamilyPeers(FamilyWire::View& View,const FDreamSeat& Self,const TArray<const FDreamSeat*>& Runners,int32 Limit)
{
    int32 Dist[FamilyWire::MaxGhosts]{};
    const int32 Camera=FamilySim::CameraX(Self.Family);
    for (const auto* Other:Runners)
    {
        const auto& R=Other->Family;
        if (Other==&Self || R.x<Camera-80 || R.x>Camera+1360) continue;
        // Prefer nearby players, then fill unused slots with local bots.
        const int32 D=FMath::Abs(R.x-Self.Family.x)+(Other->bBot ? 2000 : 0);
        if (View.count==Limit && D>=Dist[Limit-1]) continue;
        int32 At=FMath::Min(View.count,Limit-1);
        while (At>0 && D<Dist[At-1])
        {
            Dist[At]=Dist[At-1];
            View.peers[At]=View.peers[At-1];
            --At;
        }
        Dist[At]=D;
        View.peers[At]={Other->Run.id,R.hero,R.x,R.y,R.vx,R.vy,R.face,R.active,R.floor,Other->bBot};
        View.count=FMath::Min(View.count+1,Limit);
    }
}
}

void ADreamController::ResetFamilyRun()
{
    bFamilyBusy=bFamilyConfirm=false;
    FamilyRun=FamilyPreviousStars=FamilyEarned=FamilySequence=0;
    FamilySent=0;
    FamilyPulseTime=0.f;
    Family={};
    FamilyNotice.Reset();
    FamilyPeers.Reset();
}
void ADreamController::OpenFamily()
{
    if (!bReady || Panel!=5 || bShowFamily || bShowPlanet || bShowRaid || bShowMidway ||
        bTravelPending || bConfirmLeave || !Opponent.IsEmpty() || !bTownReady) return;
    if (bQueued) { TownNotice=TEXT("Leave the ranked queue before taking a road trip."); return; }
    if (RivalId) GoHome();
    ResetFamilyRun();
    bShowToday=false;
    bShowFamily=bFamilyBusy=true;
    FamilySelection=0;
    while (DreamTown::FamilyUnlocked(Town,FamilySelection+1)) ++FamilySelection;
    ServerFamily(0,0,0,0);
    PlayCue(TEXT("Sfx_B00_23"));
}
void ADreamController::CloseFamily()
{
    if (!bShowFamily || bFamilyBusy || FamilySim::Active(Family)) return;
    bShowFamily=false;
    ResetFamilyRun();
    ServerFamily(3,0,0,0);
    PlayCue(TEXT("Sfx_B00_23"));
}
void ADreamController::SendFamilyKeys(uint8 Bits,int32 Hero)
{
    if (!FamilyRun || !FamilySim::Active(Family) || (Bits==FamilySent && Hero<0)) return;
    FamilySent=Bits;
    FamilyPulseTime=0.f;
    ServerFamilyInput(FamilyRun,++FamilySequence,Bits,Hero);
}
void ADreamController::FamilyCommand(int32 Op,int32 Value)
{
    if (!bReady || !bShowFamily || bFamilyBusy) return;
    const bool bRunning=FamilySim::Active(Family);
    if (Op==7 && bRunning)
    {
        bFamilyConfirm=!bFamilyConfirm;
        if (bFamilyConfirm) SendFamilyKeys(0);
        return;
    }
    if (Op==8 && bRunning && bFamilyConfirm)
    {
        bFamilyBusy=true;
        ServerFamily(2,0,0,FamilyRun);
        return;
    }
    if (bFamilyConfirm) return;
    if (Op==2 && FamilySim::IsHero(Value))
    {
        if (bRunning) SendFamilyKeys(FamilySent,Value);
        else FamilyHero=Value;
        return;
    }
    if (bRunning) return;
    if (Op==1 && !FamilyRun && FamilySim::IsRoute(Value))
    {
        FamilySelection=Value;
        FamilyNotice.Reset();
        return;
    }
    if (Op==4 && FamilySim::Ended(Family)) { ResetFamilyRun(); return; }
    const bool bNext=Op==6 && Family.outcome==1 && FamilySim::IsRoute(Family.route+1);
    if (!bNext && !(Op==3 && !FamilyRun) && !(Op==5 && FamilySim::Ended(Family))) return;
    const int32 Route=bNext ? Family.route+1 : FamilySelection;
    if (!DreamTown::FamilyUnlocked(Town,Route))
    { FamilyNotice=TEXT("Finish the previous stop to unlock this course."); return; }
    ResetFamilyRun();
    FamilySelection=Route;
    bFamilyBusy=true;
    ServerFamily(1,Route,FamilyHero,0);
}
void ADreamController::TickFamilyInput(float Dt)
{
    if (bFamilyBusy) return;
    if (WasInputKeyJustPressed(EKeys::Escape))
    {
        if (FamilySim::Active(Family)) FamilyCommand(7);
        else if (FamilyRun) FamilyCommand(4);
        else CloseFamily();
        return;
    }
    if (bFamilyConfirm)
    {
        if (WasInputKeyJustPressed(EKeys::Enter)) FamilyCommand(8);
        return;
    }
    if (FamilySim::Ended(Family))
    {
        if (WasInputKeyJustPressed(EKeys::R)) FamilyCommand(5);
        else if (WasInputKeyJustPressed(EKeys::Enter))
            FamilyCommand(Family.outcome<0 ? 5 : FamilySim::IsRoute(Family.route+1) ? 6 : 4);
        return;
    }
    if (WasInputKeyJustPressed(EKeys::One)) FamilyCommand(2,0);
    else if (WasInputKeyJustPressed(EKeys::Two)) FamilyCommand(2,1);
    else if (WasInputKeyJustPressed(EKeys::Three)) FamilyCommand(2,2);
    else if (WasInputKeyJustPressed(EKeys::Four)) FamilyCommand(2,3);
    else if (WasInputKeyJustPressed(EKeys::Five)) FamilyCommand(2,4);
    if (!FamilyRun)
    {
        if (WasInputKeyJustPressed(EKeys::F)) CloseFamily();
        else if (WasInputKeyJustPressed(EKeys::Enter)) FamilyCommand(3);
        else if (WasInputKeyJustPressed(EKeys::Left) || WasInputKeyJustPressed(EKeys::A))
            FamilyCommand(1,(FamilySelection+FamilySim::Routes-1)%FamilySim::Routes);
        else if (WasInputKeyJustPressed(EKeys::Right) || WasInputKeyJustPressed(EKeys::D))
            FamilyCommand(1,(FamilySelection+1)%FamilySim::Routes);
        return;
    }
    uint8 Bits=0;
    if (IsInputKeyDown(EKeys::Left) || IsInputKeyDown(EKeys::A)) Bits|=FamilySim::Left;
    if (IsInputKeyDown(EKeys::Right) || IsInputKeyDown(EKeys::D)) Bits|=FamilySim::Right;
    if (IsInputKeyDown(EKeys::SpaceBar) || WasInputKeyJustPressed(EKeys::SpaceBar) ||
        IsInputKeyDown(EKeys::W) || WasInputKeyJustPressed(EKeys::W) ||
        IsInputKeyDown(EKeys::Up) || WasInputKeyJustPressed(EKeys::Up)) Bits|=FamilySim::Jump;
    if (IsInputKeyDown(EKeys::J) || WasInputKeyJustPressed(EKeys::J)) Bits|=FamilySim::Power;
    FamilyPulseTime+=Dt;
    if (Bits!=FamilySent) SendFamilyKeys(Bits);
    else if (Bits && FamilyPulseTime>=.15f)
    {
        FamilyPulseTime=0.f;
        ServerFamilyPulse(FamilyRun,FamilySequence);
    }
}

void ADreamController::ServerFamily_Implementation(int32 Op,int32 Route,int32 Hero,int32 RunId)
{
    auto* GM=GetWorld()->GetAuthGameMode<ADreamWorldMode>();
    if (auto* S=GM ? GM->Seat(this) : nullptr) GM->FamilyOrder(*S,Op,Route,Hero,RunId);
}
void ADreamController::ServerFamilyInput_Implementation(int32 RunId,int32 Sequence,uint8 Bits,int32 Hero)
{
    if (RunId<=0 || Sequence<1 || Sequence>1000000 || Bits>15 || (Hero!=-1 && !FamilySim::IsHero(Hero))) return;
    auto* GM=GetWorld()->GetAuthGameMode<ADreamWorldMode>();
    auto* S=GM ? GM->Seat(this) : nullptr;
    if (!S || S->bBot || RunId!=S->FamilyId || Sequence!=S->FamilySequence+1) return;
    S->FamilySequence=Sequence;
    S->FamilyTaps|=(Bits&~S->FamilyKeys.bits)&(FamilySim::Jump|FamilySim::Power);
    S->FamilyKeys.bits=Bits;
    if (Hero!=-1) S->FamilyKeys.hero=Hero;
    S->LastFamilyInput=FPlatformTime::Seconds();
}
void ADreamController::ServerFamilyPulse_Implementation(int32 RunId,int32 Sequence)
{
    if (RunId<=0 || Sequence<1) return;
    auto* GM=GetWorld()->GetAuthGameMode<ADreamWorldMode>();
    auto* S=GM ? GM->Seat(this) : nullptr;
    if (S && !S->bBot && RunId==S->FamilyId && Sequence==S->FamilySequence)
        S->LastFamilyInput=FPlatformTime::Seconds();
}
void ADreamController::ClientFamilyState_Implementation(int32 RunId,int32 Tickets,const FString& Message,const TArray<uint8>& Bytes)
{
    if (!bShowFamily) return;
    if (RunId<=0)
    {
        ResetFamilyRun();
        if (RunId<0) { bShowFamily=false; TownNotice=Message; }
        else FamilyNotice=Message;
        return;
    }
    if (FamilyRun ? FamilyRun!=RunId : !bFamilyBusy) return;
    FamilyWire::View View;
    if (!FamilyWire::Decode(Bytes.GetData(),Bytes.Num(),View))
    {
        // Never leave the player trapped behind a loading screen if the
        // reliable opening or closing packet has an incompatible schema.
        bShowFamily=false;
        ResetFamilyRun();
        ServerFamily(2,0,0,RunId);
        ServerFamily(3,0,0,0);
        TownNotice=TEXT("Could not read this course. Check that both games use the same build.");
        return;
    }
    const auto& Next=View.state;
    const bool bEnd=FamilySim::Ended(Next);
    if (Next.route!=FamilySelection) return;
    if (bEnd)
    {
        if (FamilyRun!=RunId || !FamilySim::Active(Family) || Next.tick<=Family.tick) return;
        FamilyEarned=Tickets;
    }
    else
    {
        if (!bFamilyBusy || FamilyRun || Next.tick!=0) return;
        FamilyPreviousStars=Town.familyStars[Next.route];
        FamilyRun=RunId;
    }
    bFamilyBusy=bFamilyConfirm=false;
    Family=Next;
    FamilyHero=Next.hero;
    FamilyNotice=Message;
    FamilyPeers.Reset();
    PlayCue(!bEnd ? TEXT("NXT_Adventure") : Next.outcome>0 ? TEXT("Music_B01_06") : TEXT("Sfx_B03_07"));
}
void ADreamController::ClientFamilyFrame_Implementation(int32 RunId,const TArray<uint8>& Bytes)
{
    if (!bShowFamily || FamilyRun!=RunId || !FamilySim::Active(Family)) return;
    FamilyWire::View View;
    if (!FamilyWire::Decode(Bytes.GetData(),Bytes.Num(),View)) return;
    const auto& Next=View.state;
    if (!FamilySim::Active(Next) || Next.route!=Family.route || Next.tick<=Family.tick) return;
    if (Next.hp<Family.hp) PlayCue(TEXT("Sfx_B03_05"));
    else if (Next.checkpoint>Family.checkpoint || Next.hero!=Family.hero) PlayCue(TEXT("Sfx_B00_23"));
    else if (Next.mask!=Family.mask) PlayCue(TEXT("Sfx_B03_09"));
    else if (Next.active>Family.active) PlayCue(TEXT("Sfx_B00_17"));
    else if (Next.vy<0 && Family.vy>=0) PlayCue(TEXT("Sfx_B03_00"));
    Family=Next;
    FamilyHero=Next.hero;
    FamilyPeers.Reset(View.count);
    if (View.count) FamilyPeers.Append(View.peers,View.count);
}

bool ADreamWorldMode::BeginFamily(FDreamSeat& S,int32 Route,int32 Hero)
{
    if (S.FamilyId || S.MidwayId || S.Rival || S.RaidId || S.Wait>=0 ||
        !DreamTown::FamilyUnlocked(S.Town,Route) || !FamilySim::Start(S.Family,Route,Hero)) return false;
    S.FamilyId=NextFamilyId;
    NextFamilyId=NextFamilyId>=2000000000 ? 1 : NextFamilyId+1;
    S.FamilyKeys={}; S.FamilySequence=S.FamilyTaps=0;
    S.LastFamilyInput=S.LastFamilyStart=FPlatformTime::Seconds();
    return true;
}
void ADreamWorldMode::FamilyOrder(FDreamSeat& S,int32 Op,int32 Route,int32 Hero,int32 RunId)
{
    auto* PC=S.Owner.Get();
    if (!PC || S.bBot) return;
    const auto Reply=[PC,Op](const FString& Message)
    {
        PC->ClientFamilyState(Op==0 && !Message.IsEmpty() ? -1 : 0,0,Message,TArray<uint8>());
    };
    if (S.FamilyId)
    {
        if (Op!=2 || RunId!=S.FamilyId) return;
        S.FamilyId=0; S.Family={}; S.FamilyKeys={};
        PushTown(S);
        Reply(TEXT("Trip ended. Your previous records are safe."));
        return;
    }
    if (Op==3) { S.bFamilyOpen=false; return; }
    if ((Op!=0 && Op!=1) || RunId!=0) return;
    const double Now=FPlatformTime::Seconds();
    if (Now-(Op==0 ? S.LastFamilyOpen : S.LastFamilyStart)<.1)
    { Reply(TEXT("Please wait a moment and try again.")); return; }
    if (!GetDefault<UDreamSettings>()->bEnableFamilyTrip)
    { Reply(TEXT("Family Road Trip is closed on this host.")); return; }
    if (!S.bInTown || S.Visiting || S.Rival || S.Wait>=0 || S.bPlanetOpen || S.bMidwayOpen || S.MidwayId)
    { Reply(TEXT("Return home and leave the race queue first.")); return; }
    if (Op==0)
    {
        S.bFamilyOpen=true;
        S.LastFamilyOpen=Now;
        Reply(FString());
        return;
    }
    if (!S.bFamilyOpen) { Reply(TEXT("Open Family Road Trip from town.")); return; }
    if (S.RaidId) { Reply(TEXT("Wait for the invasion to finish.")); return; }
    if (!FamilySim::IsHero(Hero) || !DreamTown::FamilyUnlocked(S.Town,Route))
    { Reply(TEXT("Choose a family member and an unlocked stop.")); return; }
    if (!BeginFamily(S,Route,Hero)) { Reply(TEXT("Could not start this trip.")); return; }
    TArray<uint8> Bytes;
    if (!WriteFamily({S.Family},Bytes))
    {
        S.FamilyId=0; S.Family={};
        Reply(TEXT("Could not load this course."));
        return;
    }
    PC->ClientFamilyState(S.FamilyId,0,FString(),Bytes);
}

void ADreamWorldMode::BotFamily(double Now)
{
    if (!Bots || Now<NextFamilyBot) return;
    NextFamilyBot=Now+1.;
    const auto* Settings=GetDefault<UDreamSettings>();
    if (!Settings->bEnableFamilyTrip) return;
    int32 Free=FMath::Clamp(Settings->FamilyBotCount,0,FMath::Min(Bots,128));
    if (!Free) return;
    for (const auto& Item:Seats) if (Item.Value.bBot && Item.Value.FamilyId) --Free;
    // Alternate a fresh seat with a returning family. On large servers this
    // lets later courses fill before every bot has toured the school.
    const auto Available=[Now](const FDreamSeat& S)
    {
        return S.bBot && !S.Rival && !S.RaidId && !S.MidwayId && !S.FamilyId &&
            S.Wait<0 && Now-S.LastFamilyStart>=45.;
    };
    for (int32 Slot=0;Slot<2 && Free>0;++Slot)
    {
        FDreamSeat* S=nullptr;
        if (FamilyBotTurn%2)
        {
            int32 Best=0;
            for (auto& Item:Seats)
            {
                auto& Candidate=Item.Value;
                if (!Candidate.Town.familyStars[0] || !Available(Candidate)) continue;
                const int32 Stars=DreamTown::FamilyTotal(Candidate.Town);
                if (Stars>Best && Stars<3*FamilySim::Routes) { S=&Candidate; Best=Stars; }
            }
        }
        for (int32 I=0;!S && I<Bots;++I)
        {
            auto* Candidate=Seats.Find(FamilyCursor);
            FamilyCursor=FamilyCursor%Bots+1;
            if (Candidate && Available(*Candidate)) S=Candidate;
        }
        if (!S) break;
        int32 Route=0;
        while (Route<FamilySim::Routes && S->Town.familyStars[Route]) ++Route;
        // Revisit a low-star route first, then rotate through completed stops.
        if (Route==FamilySim::Routes)
        {
            Route=FamilySim::IsRoute(S->Family.route) ? (S->Family.route+1)%FamilySim::Routes :
                S->Run.id%FamilySim::Routes;
            for (int32 J=0;J<FamilySim::Routes;++J)
                if (S->Town.familyStars[J]<S->Town.familyStars[Route]) Route=J;
        }
        if (BeginFamily(*S,Route,(S->Run.id+Route+FamilyBotTurn/FamilySim::Heroes)%FamilySim::Heroes))
        {
            --Free;
            FamilyBotTurn=(FamilyBotTurn+1)%100000;
        }
    }
}

void ADreamWorldMode::TickFamily(float Dt)
{
    const double Now=FPlatformTime::Seconds();
    BotFamily(Now);
    constexpr float Fixed=1.f/FamilySim::Hz;
    FamilyTime+=FMath::Clamp(Dt,0.f,.5f);
    const auto* Settings=GetDefault<UDreamSettings>();
    const int32 Rate=FMath::Clamp(Settings->FamilySnapshotHz,5,20);
    const int32 Limit=FMath::Clamp(Settings->VisibleRivals,1,FamilyWire::MaxGhosts);
    while (FamilyTime>=Fixed)
    {
        FamilyTime-=Fixed;
        TArray<const FDreamSeat*> Courses[FamilySim::Routes];
        for (auto& PairItem:Seats)
        {
            auto& S=PairItem.Value;
            if (!S.FamilyId) continue;
            auto& Game=S.Family;
            FamilySim::Step(Game,ReadFamilyKeys(S,Now));
            if (!FamilySim::Ended(Game))
            {
                Courses[Game.route].Add(&S);
                continue;
            }
            // Clear the authoritative run before publishing either the result or
            // the owner's wallet. A late input or forfeit cannot settle it again.
            const int32 Finished=S.FamilyId;
            S.FamilyId=0;
            int32 Reward=0;
            if (Game.outcome>0)
            {
                DreamTown::TodayOpen(S.Town,SpringfieldClock::Day(),Settings->bEnableMidway);
                Reward=DreamTown::FamilyFinish(S.Town,Game.route,FamilySim::Stars(Game),Game.score,Game.tick);
                if (Reward>=0) DreamTown::TodayAdvance(S.Town,1,Game.score);
                if (!S.bBot) Persist(S);
            }
            if (S.bBot) continue;
            if (auto* PC=S.Owner.Get())
            {
                PushTown(S);
                TArray<uint8> Bytes;
                if (Reward<0) PC->ClientFamilyState(0,0,TEXT("Record could not be saved. Check the host town save."),Bytes);
                else if (WriteFamily({Game},Bytes)) PC->ClientFamilyState(Finished,Reward,FString(),Bytes);
                else PC->ClientFamilyState(0,0,TEXT("Course finished. Reopen the map to see your record."),Bytes);
            }
        }
        // Group once per fixed step. No all-pairs search across idle towns,
        // old dreams or unrelated courses, even with thousands of bots.
        for (const auto& Group:Courses)
        {
            for (const auto* S:Group)
            {
                auto* PC=S->Owner.Get();
                const auto& Game=S->Family;
                if (!PC || (Game.tick*Rate/FamilySim::Hz)==((Game.tick-1)*Rate/FamilySim::Hz)) continue;
                FamilyWire::View View{Game};
                WriteFamilyPeers(View,*S,Group,Limit);
                TArray<uint8> Bytes;
                if (WriteFamily(View,Bytes)) PC->ClientFamilyFrame(S->FamilyId,Bytes);
            }
        }
    }
}
