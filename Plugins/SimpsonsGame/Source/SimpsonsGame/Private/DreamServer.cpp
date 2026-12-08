#include "DreamHost.h"
#include "TodayClock.h"
#include "DreamPackageCheck.h"
#include "DreamSettings.h"
#include "DreamWire.h"
#include "Engine/World.h"
#include "Engine/NetDriver.h"
#include "GameFramework/GameSession.h"
#include "GameFramework/PlayerState.h"
#include "TimerManager.h"

ADreamWorldMode::ADreamWorldMode()
{
    PrimaryActorTick.bCanEverTick=true;
    PrimaryActorTick.bStartWithTickEnabled=true;
    PlayerControllerClass=ADreamController::StaticClass();
    DefaultPawnClass=nullptr;
    HUDClass=nullptr;
    SpectatorClass=nullptr;
}
void ADreamWorldMode::InitGame(const FString& MapName, const FString& Options, FString& Error)
{
    Super::InitGame(MapName,Options,Error);
    if (GameSession) GameSession->MaxPlayers=FMath::Clamp(GetDefault<UDreamSettings>()->PlayerLimit,1,512);
}
void ADreamWorldMode::StartPlay()
{
    UDreamInstance* GI=Cast<UDreamInstance>(GetGameInstance());
    // An offline packaged check must never listen, load player data or run
    // normal checkpoints. This branch is disabled in all editor builds.
    if (DreamPackageCheck::Active())
    {
        DreamPackageCheck::CheckWorld(this,GI);
        Super::StartPlay();
        return;
    }
    const auto* Settings=GetDefault<UDreamSettings>();
    if (GameSession) GameSession->MaxPlayers=FMath::Clamp(Settings->PlayerLimit,1,512);
    if (!GI || !GI->bOpeningHost) BootError=TEXT("Start Host & Play from the main menu.");
    if (BootError.IsEmpty() && GetNetMode()==NM_Standalone)
    {
        FURL Address=GetWorld()->URL;
        Address.Port=Settings->Port;
        Address.Host.Reset();
        Address.AddOption(TEXT("listen"));
        if (!GetWorld()->Listen(Address)) BootError=TEXT("Could not open the configured UDP port.");
        else GetWorld()->URL.Port=Address.Port;
    }
    if (BootError.IsEmpty())
    {
        Accounts=UDreamAccounts::Open(this);
        if (!Accounts) BootError=TEXT("Cannot open host account saves. Restore a valid backup.");
    }
    if (BootError.IsEmpty())
    {
        LoadBots();
        if (!LoadPlanet())
        {
            BootError=TEXT("Cannot restore the Springfield planet. Check the host save and its backup.");
            Super::StartPlay();
            return;
        }
        InitPlanet();
        NextPlanetBot=FPlatformTime::Seconds()+FMath::Clamp(Settings->PlanetBotSeconds,1,600);
        bInitialized=true;
        LastFullSave=LastTownSecond=FPlatformTime::Seconds();
        NextTownRaid=LastTownSecond+FMath::Clamp(Settings->BotInvasionSeconds,2,600);
    }
    Super::StartPlay();
}
void ADreamWorldMode::PreLogin(const FString& Options, const FString& Address, const FUniqueNetIdRepl& UniqueId, FString& Error)
{
    Super::PreLogin(Options,Address,UniqueId,Error);
    if (!Error.IsEmpty()) return;
    if (!bInitialized || !BootError.IsEmpty() || Seats.Num()==Bots) { Error=TEXT("Host unavailable."); return; }
    if (GetWorld()->GetNumPlayerControllers()>=FMath::Clamp(GetDefault<UDreamSettings>()->PlayerLimit,1,512))
        Error=TEXT("The dream world is full.");
}
void ADreamWorldMode::PostLogin(APlayerController* NewPlayer)
{
    Super::PostLogin(NewPlayer);
    if (ADreamController* PC=Cast<ADreamController>(NewPlayer))
        PC->AcceptedAt=FPlatformTime::Seconds();
}
void ADreamController::ServerBeginLogin_Implementation(const FString& Name, bool bCreate)
{
    auto* GM=GetWorld()->GetAuthGameMode<ADreamWorldMode>();
    if (SeatId!=0) return;
    if (!GM)
    {
        ClientMessageDream(TEXT("DreamWorld has the wrong GameMode. Expected DreamWorldMode."),true);
        return;
    }
    const double Now=FPlatformTime::Seconds();
    if (Now-LastBegin<2.0) return;
    LastBegin=Now;
    FString Error;
    if (!GM->BootError.IsEmpty()) Error=GM->BootError;
    else if (!GM->Accounts || !UDreamAccounts::ValidName(Name) || GM->Online(Name))
        Error=TEXT("Invalid or already active account.");
    else if (bCreate && !GetDefault<UDreamSettings>()->bAllowNewAccounts)
        Error=TEXT("Registration is closed on this host.");
    else if (GM->Accounts->Begin(Name,bCreate,Challenge,Error))
    {
        ClientChallenge(Challenge.Name,Challenge.Salt,Challenge.Nonce,bCreate);
        return;
    }
    ClientMessageDream(Error,true);
}
void ADreamController::ServerCompleteLogin_Implementation(const FString& Proof,const FString& Verifier)
{
    auto* GM=GetWorld()->GetAuthGameMode<ADreamWorldMode>();
    if (!GM || !GM->Accounts || SeatId || Challenge.Name.IsEmpty()) return;
    const FString Name=Challenge.Name;
    FString Error;
    if (GM->Full() || Proof.Len()!=64 || Verifier.Len()>208 || GM->Online(Name) ||
        !GM->Accounts->Finish(Challenge,Proof,Verifier,Error))
    {
        Challenge=FDreamChallenge();
        ClientMessageDream(Error.IsEmpty()?TEXT("Sign-in failed."):Error,true);
        return;
    }
    GM->Admit(this,Name);
}
bool ADreamWorldMode::Full() const
{
    return Seats.Num()-Bots >= FMath::Clamp(GetDefault<UDreamSettings>()->PlayerLimit,1,512);
}
bool ADreamWorldMode::Online(const FString& Name) const
{
    for (const auto& Item : Seats)
        if (!Item.Value.bBot && Item.Value.Name.Equals(Name,ESearchCase::IgnoreCase)) return true;
    return false;
}
void ADreamWorldMode::Admit(ADreamController* PC,const FString& Name)
{
    FDreamProfile* P=Accounts->Find(Name);
    if (Full() || !P || PC->SeatId || Online(Name)) { PC->ClientMessageDream(TEXT("Account unavailable."),true); return; }
    DreamTown::Town Restored{};
    if (!Accounts->LoadTown(Name,Restored))
    { PC->ClientMessageDream(TEXT("Unable to restore this neighbourhood. Please check the host save."),true); return; }
    PC->SeatId=NextHuman++;
    FDreamSeat& S=Seats.Add(PC->SeatId);
    S.Name=P->Name; S.Owner=PC; S.Town=Restored;
    DreamTown::TodayOpen(S.Town,SpringfieldClock::Day(),GetDefault<UDreamSettings>()->bEnableMidway);
    S.LastBotAttack=FPlatformTime::Seconds();
    S.Run.id=PC->SeatId; S.Run.rp=P->RP; S.Run.wins=P->Wins; S.Run.losses=P->Losses;
    DreamTown::StoryModes(S.Town,GetDefault<UDreamSettings>()->bEnableMidway,GetDefault<UDreamSettings>()->bEnableFamilyTrip);
    S.Run.unlocks=P->UnlockMask; S.Run.pages=P->Pages; S.Run.best=P->BestScore;
    Dream::Enter(S.Run,0);
    RegisterPlanet(S);
    if (!S.PlanetSlot)
    {
        Seats.Remove(PC->SeatId); PC->SeatId=0;
        PC->ClientMessageDream(TEXT("Cannot allocate a Springfield address. Check the host planet save."),true);
        return;
    }
    if (PC->PlayerState) PC->PlayerState->SetPlayerName(S.Name);
    PC->ClientSignedIn(S.Name);
    ViewTown(S,0);
    SendCounts();
}
FDreamSeat* ADreamWorldMode::Seat(ADreamController* PC)
{
    FDreamSeat* S=Seats.Find(PC->SeatId);
    return S && S->Owner.Get()==PC ? S : nullptr;
}
void ADreamWorldMode::Persist(FDreamSeat& S)
{
    if (S.bBot || !Accounts) return;
    if (auto* P=Accounts->Find(S.Name))
    {
        if (!Accounts->StoreTown(S.Name,S.Town))
            UE_LOG(LogTemp,Error,TEXT("A town failed validation. Previous town data retained."));
        P->RP=S.Run.rp; P->Wins=S.Run.wins; P->Losses=S.Run.losses;
        P->UnlockMask=S.Run.unlocks; P->Pages=S.Run.pages; P->BestScore=S.Run.best;
    }
}
void ADreamWorldMode::Logout(AController* Exiting)
{
    if (auto* PC=Cast<ADreamController>(Exiting))
    {
        if (auto* S=Seat(PC))
        {
            if (FDreamSeat* Other=Seats.Find(S->Rival)) FinishMatch(*S,*Other,Other->Run.id);
            // A disconnected defender may retain a seat until the raid ends.
            // Cancel the unfinished round before retaining that seat.
            S->MidwayId=0; S->bMidwayOpen=false; S->Midway={};
            S->bNightOpen=false; S->NightToken=0; S->NightGame={};
            S->FamilyId=0; S->bFamilyOpen=false; S->Family={}; S->FamilyKeys={};
            if (S->RaidId) LeaveRaid(*S);
            S=Seats.Find(PC->SeatId);
            if (S)
            {
                Persist(*S);
                if (S->PlanetSlot>0 && S->PlanetSlot<=PlanetLots.Num() && PlanetLots[S->PlanetSlot-1].Seat==PC->SeatId)
                    PlanetLots[S->PlanetSlot-1].Seat=0;
            }
            if (bPlanetDirty && !SavePlanet()) UE_LOG(LogTemp,Error,TEXT("Springfield planet logout save failed."));
            if (S && !S->bHoldingDefence) Seats.Remove(PC->SeatId);
            PC->SeatId=0;
            if (Accounts && !Accounts->Flush()) UE_LOG(LogTemp,Error,TEXT("Dream account logout save failed."));
        }
    }
    Super::Logout(Exiting);
}
void ADreamWorldMode::EndPlay(const EEndPlayReason::Type Reason)
{
    if (bInitialized) { SaveAll(); bInitialized=false; }
    Super::EndPlay(Reason);
}
void ADreamController::ServerMoveDream_Implementation(uint8 Bits)
{
    if (!SeatId || Bits>63) return;
    auto* GM=GetWorld()->GetAuthGameMode<ADreamWorldMode>();
    FDreamSeat* S=GM ? GM->Seat(this) : nullptr;
    const double Now=FPlatformTime::Seconds();
    if (!S || S->bInTown || Now-LastInput<0.003) return;
    S->LastMove=LastInput=Now;
    S->Controls.x=float((Bits>>1)&1)-float(Bits&1);
    S->Controls.y=float((Bits>>3)&1)-float((Bits>>2)&1);
    S->bTapJump = S->bTapJump || (Bits&16)!=0;
    S->bTapAction = S->bTapAction || (Bits&32)!=0;
    S->Controls.jump=(Bits&16)!=0;
    S->Controls.action=(Bits&32)!=0;
}
// A small reliable runner snapshot accompanies each change of destination.
// It also seeds saved pages and unlocks before the first adventure frame.
void ADreamWorldMode::SendRoute(FDreamSeat& S,const FString& Message)
{
    ADreamController* PC=S.Owner.Get();
    if (!PC || S.bBot) return;
    DreamWire::Packet Packet;
    Packet.Pack(S.Run,nullptr,0);
    if (!Packet.ok) { PC->ClientMessageDream(TEXT("Could not load this adventure."),true); return; }
    TArray<uint8> Bytes;
    Bytes.Append(Packet.data,Packet.size);
    PC->ClientRoute(Bytes,!S.bInTown,S.bAdventure && !S.Run.outcome && !S.Rival,
        GetDefault<UDreamSettings>()->bEnableReplay,Message);
}
void ADreamController::ServerSelect_Implementation(int32 Level)
{
    auto* GM=GetWorld()->GetAuthGameMode<ADreamWorldMode>();
    FDreamSeat* S=GM ? GM->Seat(this) : nullptr;
    if (!S) return;
    const double Now=FPlatformTime::Seconds();
    if (S->bFamilyOpen || S->FamilyId) { GM->SendRoute(*S,TEXT("Leave the family trip first.")); return; }
    if (S->bNightOpen) { GM->SendRoute(*S,TEXT("Leave After Dark first.")); return; }
    if (S->MidwayId) { GM->SendRoute(*S,TEXT("Finish the midway game first.")); return; }
    if (S->RaidId && S->bAttacking) { GM->SendRoute(*S,TEXT("Finish the invasion first.")); return; }
    if (S->Rival) { GM->SendRoute(*S,TEXT("Finish the ranked race first.")); return; }
    if (Now-LastCommand<0.22) { GM->SendRoute(*S,TEXT("Please wait a moment and try again.")); return; }
    LastCommand=Now;
    if (Level==-1)
    {
        if (!S->bInTown || !S->bAdventure || S->Run.outcome)
        { GM->SendRoute(*S,TEXT("There is no paused adventure. Choose a level on the map.")); return; }
    }
    else
    {
        if (!Dream::CanEnter(S->Run,Level))
        { GM->SendRoute(*S,TEXT("This dream is locked. Discover its door in Windy World.")); return; }
        if (!GetDefault<UDreamSettings>()->bEnableReplay && Level>0 && (S->Run.pages & (1<<(Level-1))))
        { GM->SendRoute(*S,TEXT("This host has disabled replays.")); return; }
        Dream::Enter(S->Run,Level);
        S->bAdventure=true;
    }
    S->Wait=-1; S->Controls={}; S->bTapJump=S->bTapAction=false;
    S->bMidwayOpen=S->bNightOpen=false; S->NightToken=0; S->bPlanetOpen=false; S->bInTown=false; S->Visiting=0; S->LastMove=-1;
    GM->SendRoute(*S);
}
void ADreamController::ServerQueue_Implementation()
{
    auto* GM=GetWorld()->GetAuthGameMode<ADreamWorldMode>();
    auto* S=GM ? GM->Seat(this) : nullptr;
    const double Now=FPlatformTime::Seconds();
    if (!S || !S->bInTown || S->MidwayId || S->bNightOpen || S->bFamilyOpen || S->FamilyId || Now-LastCommand<0.3 || S->Rival) return;
    LastCommand=Now;
    if (S->RaidId) { ClientMessageDream(TEXT("Finish the town invasion before joining a race."),false); return; }
    if (!GetDefault<UDreamSettings>()->bEnableRanked)
    { ClientMessageDream(TEXT("Ranked battles are disabled."),false); return; }
    S->Wait=S->Wait>=0 ? -1.f : 0.f;
    ClientMatch(TEXT(""),S->Wait>=0,S->Wait>=0 ? TEXT("Finding a rival…") : TEXT("Left ranked queue."));
}
void ADreamController::ServerBoard_Implementation()
{
    auto* GM=GetWorld()->GetAuthGameMode<ADreamWorldMode>();
    const double Now=FPlatformTime::Seconds();
    if (!GM || !GM->Seat(this) || Now-LastBoard<1.0) return;
    LastBoard=Now;
    GM->SendBoard(this);
}
void ADreamWorldMode::SendBoard(ADreamController* PC)
{
    struct FRow { FString Name; int32 RP, Wins, Losses; };
    TArray<FRow> Board;
    for (auto& Item:Seats)
    {
        auto& S=Item.Value;
        if (S.bBot) Board.Add(FRow{S.Name,S.Run.rp,S.Run.wins,S.Run.losses});
        else Persist(S);
    }
    for (const auto& P:Accounts->Profiles()) Board.Add(FRow{P.Name,P.RP,P.Wins,P.Losses});
    Board.Sort([](const FRow& A,const FRow& B)
    {
        return A.RP==B.RP ? (A.Wins==B.Wins ? A.Name<B.Name : A.Wins>B.Wins) : A.RP>B.RP;
    });
    const FDreamSeat* User=Seat(PC);
    TArray<FString> Rows;
    for (int32 I=0; I<Board.Num(); ++I)
    {
        const FRow& R=Board[I];
        if (I<50 || (User && User->Name==R.Name))
            Rows.Add(FString::Printf(TEXT("%3d  %-20s  %d RP    %d W / %d L"),I+1,*R.Name,R.RP,R.Wins,R.Losses));
    }
    PC->ClientBoard(Rows);
}
void ADreamWorldMode::SendCounts()
{
    TArray<int32> Counts;
    Counts.Init(0,Dream::LevelCount);
    for (const auto& Item:Seats) if (Item.Value.bBot && !Item.Value.MidwayId && !Item.Value.FamilyId) ++Counts[Item.Value.Run.level];
    for (const auto& Item:Seats) if (auto* PC=Item.Value.Owner.Get()) PC->ClientCensus(Counts);
}
void ADreamWorldMode::Pair(FDreamSeat& A,FDreamSeat& B)
{
    int32 Shared=A.Run.unlocks & B.Run.unlocks & 511;
    int32 Track=(MatchNo++ % 9);
    for (int32 I=0;I<9 && !(Shared & (1<<Track));++I) Track=(Track+1)%9;
    auto Start=[Track](FDreamSeat& S,FDreamSeat& Other)
    {
        S.Before=S.Run;
        S.bReturnToTown=S.bInTown;
        S.bMidwayOpen=S.bNightOpen=false; S.NightToken=0; S.bPlanetOpen=false; S.bInTown=false; S.Visiting=0;
        S.Rival=Other.Run.id; S.MatchTime=0; S.Wait=-1;
        S.Controls={}; S.bTapJump=S.bTapAction=false;
        Dream::RaceStart(S.Run,Track);
        if (auto* PC=S.Owner.Get()) PC->ClientMatch(Other.Name,false,TEXT("Race to the goal. Use action close to your rival."));
    };
    Start(A,B); Start(B,A);
}
void ADreamWorldMode::FinishMatch(FDreamSeat& A,FDreamSeat& B,int32 Winner)
{
    A.Run=A.Before; B.Run=B.Before;
    const int32 Stakes=FMath::Clamp(GetDefault<UDreamSettings>()->RPPerWin,1,100);
    if (Winner==A.Run.id) Dream::Rank(A.Run,B.Run,Stakes);
    else if (Winner==B.Run.id) Dream::Rank(B.Run,A.Run,Stakes);
    for (FDreamSeat* S : {&A,&B})
    {
        S->bInTown=S->bReturnToTown; S->bReturnToTown=false;
        S->Rival=0; S->Controls={}; S->bTapJump=S->bTapAction=false; S->MatchTime=0;
        Persist(*S);
        if (auto* PC=S->Owner.Get())
        {
            const FString Result=FString::Printf(TEXT("%s   •   %d RP"),Winner==0?TEXT("Draw"):Winner==S->Run.id?TEXT("Victory"):TEXT("Defeat"),S->Run.rp);
            PC->ClientMatch(TEXT(""),false,Result);
            if (S->bInTown)
            {
                SendRoute(*S,Result);
                PushTown(*S,Result);
            }
        }
    }
}
void ADreamWorldMode::Schedule(float Dt)
{
    const auto* Settings=GetDefault<UDreamSettings>();
    if (!Settings->bEnableRanked) return;
    FDreamSeat* Waiting=nullptr;
    for (auto& Item:Seats)
    {
        FDreamSeat& S=Item.Value;
        if (S.bBot || S.Rival || S.RaidId || S.MidwayId || S.FamilyId || S.bFamilyOpen || S.Wait<0) continue;
        S.Wait+=Dt;
        if (Waiting) { Pair(*Waiting,S); Waiting=nullptr; }
        else Waiting=&S;
    }
    if (Waiting && Waiting->Wait>=Settings->BotMatchWait)
    {
        FDreamSeat* Best=nullptr;
        for (auto& Item:Seats)
        {
            FDreamSeat& B=Item.Value;
            if (!B.bBot || B.Rival || B.RaidId || B.MidwayId || B.FamilyId) continue;
            if (!Best || FMath::Abs(B.Run.rp-Waiting->Run.rp)<FMath::Abs(Best->Run.rp-Waiting->Run.rp)) Best=&B;
        }
        if (Best) Pair(*Waiting,*Best);
    }
    BotTime+=Dt;
    if (BotTime>=FMath::Max(1.f,Settings->BotBattleSeconds) && Bots>=2)
    {
        BotTime=0;
        FDreamSeat* A=nullptr;
        for (int32 I=0;I<Bots;++I)
        {
            FDreamSeat* B=Seats.Find(NextBot);
            NextBot=NextBot%Bots+1;
            if (!B || B->Rival || B->RaidId || B->MidwayId || B->FamilyId) continue;
            if (A) { Pair(*A,*B); break; }
            A=B;
        }
    }
}
void ADreamWorldMode::Simulate(float Dt)
{
    Schedule(Dt);
    const int32 Today=SpringfieldClock::Day();
    const bool bParkOpen=GetDefault<UDreamSettings>()->bEnableMidway;
    auto RecordPoints=[Today,bParkOpen](FDreamSeat& Runner,int32 Before)
    {
        // Count only score generated by this simulation step. A new run,
        // restore, death or observer snapshot cannot re-submit an old score.
        if (Runner.Run.score<=Before) return;
        DreamTown::TodayOpen(Runner.Town,Today,bParkOpen);
        DreamTown::TodayAdvance(Runner.Town,1,Runner.Run.score-Before);
        DreamTown::StoryPoints(Runner.Town,Runner.Run.score-Before);
    };
    const double Now=FPlatformTime::Seconds();
    const float Timeout=FMath::Clamp(GetDefault<UDreamSettings>()->BattleTimeout,30.f,600.f);
    int32 Population[Dream::LevelCount]{};
    for (const auto& Entry:Seats) if (Entry.Value.bBot)
        ++Population[Entry.Value.Rival ? Entry.Value.Before.level : Entry.Value.Run.level];
    const int32 ZoneLimit=(Bots+8)/9+1;
    const auto Input=[Now](FDreamSeat& S)
    {
        if (S.bBot) return Dream::Bot(S.Run);
        Dream::Input In=S.Controls;
        In.jump = In.jump || S.bTapJump;
        In.action = In.action || S.bTapAction;
        S.bTapAction=S.bTapJump=false;
        return Now-S.LastMove>0.45 ? Dream::Input{} : In;
    };
    for (auto& Item:Seats)
    {
        auto& S=Item.Value;
        if (S.Rival)
        {
            if (Item.Key>S.Rival) continue;
            FDreamSeat* Other=Seats.Find(S.Rival);
            if (!Other) continue;
            auto& B=*Other;
            S.MatchTime+=Dt;
            const int32 FirstScore=S.Run.score, SecondScore=B.Run.score;
            Dream::DuoStep(S.Run,Input(S),B.Run,Input(B),Dt);
            RecordPoints(S,FirstScore);
            RecordPoints(B,SecondScore);
            if (S.Run.outcome || B.Run.outcome || S.MatchTime>=Timeout)
            {
                const auto Value=[](const Dream::Runner& R)->int64
                { return int64(R.outcome)*1000000000LL+int64(R.progress)*100000LL+R.score; };
                int64 D=Value(S.Run)-Value(B.Run);
                FinishMatch(S,B,D>0?S.Run.id:D<0?B.Run.id:0);
            }
            continue;
        }
        if (S.bInTown || S.MidwayId || S.FamilyId) continue;
        if (S.Rest>0) { S.Rest=FMath::Max(0.f,S.Rest-Dt); continue; }
        if (S.Run.outcome)
        {
            if (S.bBot)
            {
                const int32 To=Dream::NextBotLevel(S.Run);
                if (Population[To]>=ZoneLimit) continue;
                --Population[S.Run.level]; ++Population[To];
                Dream::Enter(S.Run,To);
                S.Rest=.25f+float((S.Run.id*13)%32)*.04f;
            }
            continue;
        }
        if (S.bBot && S.Run.level==0 && S.Run.doorLeft && Population[1]>=ZoneLimit) continue;
        const int32 OldLevel=S.Run.level;
        const int32 OldScore=S.Run.score;
        const bool bAtDoors=S.Run.doorLeft!=0;
        Dream::Step(S.Run,Input(S),Dt);
        RecordPoints(S,OldScore);
        // The duel branch above never enters this path. The opening hub
        // awards on landing only, even if a runner pauses at the doors.
        const bool bNewDoors=!bAtDoors && S.Run.level==0 && S.Run.doorLeft!=0;
        if (!S.Run.race && (bNewDoors || (S.Run.level>0 && S.Run.outcome>0)))
        {
            static_assert(DreamTown::ReelCount==Dream::LevelCount);
            const int32 Previous=S.Town.reelBest[S.Run.level];
            const int32 Prize=DreamTown::ReelFinish(S.Town,S.Run.level,S.Run.score);
            if (bNewDoors) Persist(S);
            if (auto* PC=S.Owner.Get(); PC && Prize>=0 && S.Run.score>Previous && !S.bBot)
            {
                const int32 Total=DreamTown::ReelTotal(S.Town);
                const FString Receipt=Prize ?
                    FString::Printf(TEXT("Dream Reels   %d/27   +%d tickets"),Total,Prize) :
                    FString::Printf(TEXT("Dream Reels   New best   %d"),S.Run.score);
                PC->ClientMessageDream(Receipt,false);
            }
        }
        if (S.bBot && S.Run.level!=OldLevel)
        { --Population[OldLevel]; ++Population[S.Run.level]; }
        if (S.Run.outcome)
        {
            Persist(S);
            if (S.bBot) S.Rest=2.f;
        }
    }
    // Match co-operative action pulses without an all-pairs bot scan.
    // Real players get priority when two humans are close together.
    for (auto& Item:Seats)
    {
        FDreamSeat& S=Item.Value;
        if (S.bBot || S.bInTown || S.Rival || S.Run.pulse>0 || S.Run.cooldown<=0 || S.Run.outcome) continue;
        for (int32 Pass=0;Pass<2 && S.Run.pulse<=0;++Pass)
        {
            for (auto& Candidate:Seats)
            {
                if (Candidate.Value.bInTown || Candidate.Value.MidwayId || Candidate.Value.FamilyId || Candidate.Value.bBot!=(Pass==1) || Candidate.Value.Rival) continue;
                if (Dream::Assist(S.Run,Candidate.Value.Run)) break;
            }
        }
    }
}
void ADreamWorldMode::Tick(float Dt)
{
    Super::Tick(Dt);
    if (!bInitialized) return;
    const auto* Settings=GetDefault<UDreamSettings>();
    TickTowns(FPlatformTime::Seconds());
    TickRaids(Dt);
    TickMidway(Dt);
    TickFamily(Dt);
    Accumulator+=FMath::Min(Dt,.25f);
    constexpr float Fixed=1.f/30.f;
    while (Accumulator>=Fixed) { Simulate(Fixed); Accumulator-=Fixed; }
    FrameTime+=Dt; CensusTime+=Dt;
    const float Interval=1.f/FMath::Clamp(Settings->SnapshotHz,5,30);
    if (FrameTime>=Interval) { FrameTime=FMath::Fmod(FrameTime,Interval); SendFrames(); }
    if (CensusTime>=2.f)
    {
        CensusTime=0; SendCounts();
        TArray<ADreamController*> Idle;
        for (auto It=GetWorld()->GetPlayerControllerIterator();It;++It)
        {
            auto* PC=Cast<ADreamController>(It->Get());
            if (PC && !PC->IsLocalController() && PC->SeatId==0 && FPlatformTime::Seconds()-PC->AcceptedAt>30)
                Idle.Add(PC);
        }
        for (auto* PC:Idle) if (GameSession) GameSession->KickPlayer(PC,FText::FromString(TEXT("Login timeout.")));
    }
    if (FPlatformTime::Seconds()-LastFullSave>=FMath::Clamp(Settings->AutosaveSeconds,60,86400))
    {
        LastFullSave=FPlatformTime::Seconds();
        SaveAll();
    }
}
