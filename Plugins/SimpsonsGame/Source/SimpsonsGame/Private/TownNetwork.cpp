#include "DreamHost.h"
#include "TodayClock.h"
#include "DreamSettings.h"
#include "TownWire.h"
#include "RaidWire.h"
#include "Engine/World.h"
#include "HAL/PlatformTime.h"

namespace
{
constexpr int32 PageSize=6;
FString ContestKey(const FDreamSeat& A,const FDreamSeat& B)
{
    // Account names cannot contain a slash. Rejoining cannot change a pairing.
    return A.Name < B.Name ? A.Name / B.Name : B.Name / A.Name;
}
int32 RaidStake()
{
    const auto* Config=GetDefault<UDreamSettings>();
    return Config->bEnableRanked && Config->bEnableTownRaids ? FMath::Clamp(Config->InvasionRP,1,100) : 0;
}
bool WriteSnapshot(const DreamTown::Town& Town,TArray<uint8>& Bytes)
{
    TownWire::Packet P;
    if (!P.Encode(Town)) return false;
    Bytes.Append(P.data,P.size);
    return true;
}
}

void ADreamController::VisitTown(int32 Id)
{
    if (bReady && !bShowFamily && Panel==5 && Id>=0) ServerTownView(Id);
}
void ADreamController::BrowseTowns(int32 Page)
{
    if (bReady && !bShowFamily && Panel==5) ServerTownBrowse(FMath::Max(0,Page));
}
void ADreamController::TownAct(int32 Op,int32 Plot,int32 Arg)
{
    if (!bReady || bShowFamily || Panel!=5 || !bTownReady) return;
    const DreamTown::Town& Seen=Op==7 ? RivalTown : Town;
    const int32 K=DreamTown::OpenLot(Seen,Plot) ? Seen.kind[Plot] : 0;
    const int32 L=DreamTown::OpenLot(Seen,Plot) ? Seen.level[Plot] : 0;
    ServerTownAct(Op,Plot,Arg,Op==7 ? RivalId : 0,K,L);
}
void ADreamController::ServerTownView_Implementation(int32 TargetId)
{
    auto* GM=GetWorld()->GetAuthGameMode<ADreamWorldMode>();
    if (auto* S=GM ? GM->Seat(this) : nullptr) GM->ViewTown(*S,TargetId);
}
void ADreamController::ServerTownBrowse_Implementation(int32 Page)
{
    auto* GM=GetWorld()->GetAuthGameMode<ADreamWorldMode>();
    if (auto* S=GM ? GM->Seat(this) : nullptr)
    {
        const double Now=FPlatformTime::Seconds();
        if (!S->bInTown || S->bFamilyOpen || Now-S->LastBrowse<.15) return;
        S->LastBrowse=Now; GM->TownDirectory(*S,Page);
    }
}
void ADreamController::ServerStartStory_Implementation()
{
    auto* GM=GetWorld()->GetAuthGameMode<ADreamWorldMode>();
    if (auto* S=GM ? GM->Seat(this) : nullptr) GM->StartStory(*S);
}
void ADreamController::ServerShop_Implementation(int32 Item,int32 Spot,int32 ExpectedOwned,int32 ExpectedDisplay)
{
    auto* GM=GetWorld()->GetAuthGameMode<ADreamWorldMode>();
    if (auto* S=GM ? GM->Seat(this) : nullptr)
    {
        const double Now=FPlatformTime::Seconds();
        if (Now-S->LastAct<.09) return;
        S->LastAct=Now;
        GM->Exchange(*S,Item,Spot,ExpectedOwned,ExpectedDisplay);
    }
}
void ADreamWorldMode::StartStory(FDreamSeat& S)
{
    if (!S.bInTown || S.bBot || S.Visiting || S.Rival || S.MidwayId || S.FamilyId || S.bFamilyOpen ||
        S.bMidwayOpen || S.bPlanetOpen || !S.Owner.IsValid() || S.Town.questStep) return;
    const auto* Settings=GetDefault<UDreamSettings>();
    if (!DreamTown::BeginStory(S.Town,Settings->bEnableMidway,Settings->bEnableFamilyTrip)) return;
    Persist(S);
    PushTown(S,TEXT("Springfield Stories has begun. Follow the clue at the top of town."));
}
void ADreamWorldMode::Exchange(FDreamSeat& S,int32 Item,int32 Spot,int32 ExpectedOwned,int32 ExpectedDisplay)
{
    if (!S.bInTown || S.bBot || S.Visiting || S.Rival || S.MidwayId || S.FamilyId || S.bFamilyOpen ||
        S.bMidwayOpen || S.bPlanetOpen || !S.Owner.IsValid()) return;
    if (S.RaidId) { PushTown(S,TEXT("The shop reopens when the invasion ends.")); return; }
    const auto Result=DreamTown::Shop(S.Town,Item,Spot,ExpectedOwned,ExpectedDisplay);
    if (Result==DreamTown::ShopResult::Bought || Result==DreamTown::ShopResult::Placed ||
        Result==DreamTown::ShopResult::Stored || Result==DreamTown::ShopResult::Expanded) Persist(S);
    PushTown(S,FString(UTF8_TO_TCHAR(DreamTown::ShopFeedback(Result))));
}
void ADreamController::ServerTownAct_Implementation(int32 Op,int32 Plot,int32 Arg,int32 TargetId,int32 ExpectedKind,int32 ExpectedLevel)
{
    auto* GM=GetWorld()->GetAuthGameMode<ADreamWorldMode>();
    if (auto* S=GM ? GM->Seat(this) : nullptr)
    {
        const double Now=FPlatformTime::Seconds();
        if (Now-S->LastAct<.09) return;
        S->LastAct=Now;
        GM->TownCommand(*S,Op,Plot,Arg,TargetId,ExpectedKind,ExpectedLevel);
    }
}

void ADreamController::ClientTownState_Implementation(const TArray<uint8>& Home,const TArray<uint8>& Visit,int32 TargetId,
    const FString& TargetName,const FString& Feedback,int32 Rating,int32 VictoryCount,int32 DefeatCount,int32 Stake)
{
    if (!bReady || (Panel!=1 && Panel!=2 && Panel!=5)) return;
    DreamTown::Town Own{},Away{};
    if (!TownWire::Decode(Home.GetData(),Home.Num(),Own) || TargetId<0 ||
        (TargetId && !TownWire::Decode(Visit.GetData(),Visit.Num(),Away)))
    {
        TownNotice=TEXT("Could not synchronise the neighbourhood. Reopen Town.");
        return;
    }
    const bool bShopReturn=bShowShop && RivalId!=0 && !TargetId;
    if (bShowShop && bTownReady && !TargetId && !bShopReturn)
    {
        if (Own.shopOwned!=Town.shopOwned || Own.expansion>Town.expansion) PlayCue(TEXT("NXT_Confirm"));
        else if (Own.shopDisplay!=Town.shopDisplay) PlayCue(TEXT("NXT_Switch"));
    }
    if (bTownReady && Panel==5 && !TargetId && !RivalId && !bShowRaid &&
        !bShowMidway && !bShowFamily && !bShowPlanet && !bShowShop)
    {
        for (int32 R=0;R<DreamTown::Roles;++R)
        {
            if (Town.training[R]>0 && !Own.training[R] && Own.crew[R]>Town.crew[R])
            {
                PlayCue(TEXT("NXT_Confirm"));
                TownNotice=FString::Printf(TEXT("%s joined the crew!"),UTF8_TO_TCHAR(DreamTown::CrewName(R)));
                break;
            }
        }
    }
    if (TargetId!=RivalId) SelectedPlot=-1;
    Town=Own; RivalTown=Away; RivalId=TargetId; RivalName=TargetName;
    Self.rp=Rating; Self.wins=VictoryCount; Self.losses=DefeatCount;
    bTownReady=true; TownStake=Stake; bTownRaids=Stake>0;
    if (!Feedback.IsEmpty() && !bShopReturn) TownNotice=Feedback;
    ++TownRevision;
}
void ADreamController::ClientTownDirectory_Implementation(const TArray<FTownTarget>& Rows,int32 Page,int32 Pages)
{
    if (!bReady || (Panel!=1 && Panel!=2 && Panel!=5)) return;
    TownTargets=Rows; TargetPage=Page; TargetPages=Pages;
    ++TownRevision;
}
void ADreamWorldMode::ViewTown(FDreamSeat& S,int32 TargetId)
{
    ADreamController* PC=S.Owner.Get();
    if (!PC || S.bBot) return;
    // Only an accepted ServerSelect command can resume or start an adventure.
    if (TargetId<0 || S.MidwayId || S.bNightOpen || S.FamilyId || S.bFamilyOpen) return;
    if (S.Rival)
    {
        PC->ClientMatch(Seats.FindChecked(S.Rival).Name,false,TEXT("Finish the race to open your town."));
        return;
    }
    if (!S.bInTown && TargetId!=0) return;
    const double Now=FPlatformTime::Seconds();
    if (S.bInTown && TargetId==0 && !S.Visiting) return;
    if (S.bInTown && TargetId>0 && Now-S.LastView<.1) return;
    if (TargetId>0) S.LastView=Now;
    const bool bEnter=!S.bInTown;
    S.bInTown=true;
    S.Controls={}; S.bTapJump=S.bTapAction=false;
    if (bEnter)
    {
        S.Wait=-1;
        SendRoute(S);
    }
    if (TargetId==S.Run.id || (TargetId && !Seats.Contains(TargetId)))
    {
        S.Visiting=0;
        PushTown(S,TEXT("That neighbour is unavailable. Choose another town."));
        if (Now-S.LastBrowse>=.15) { S.LastBrowse=Now; TownDirectory(S,S.DirectoryPage); }
        return;
    }
    S.Visiting=TargetId;
    if (bEnter && S.Run.outcome)
        PushTown(S,S.Run.outcome>0 ? TEXT("Homework recovered! Explore the world map for your next adventure.") : TEXT("Back home. Open the world map to try again."));
    else if (bEnter && !S.bAdventure)
        PushTown(S,TEXT("Welcome home! Choose a lot to build or open the world map with L."));
    else
        PushTown(S,TargetId ? TEXT("Select a building to see its defences.") : TEXT("Select a lot to build or manage it."));
    if (bEnter && Now-S.LastBrowse>=.15) { S.LastBrowse=Now; TownDirectory(S,0); }
}

void ADreamWorldMode::PushTown(FDreamSeat& S,const FString& Feedback)
{
    ADreamController* PC=S.Owner.Get();
    if (!PC || !S.bInTown) return;
    TArray<uint8> Own,Away;
    if (!WriteSnapshot(S.Town,Own)) return;
    FString Message=Feedback,TargetName;
    if (S.Visiting)
    {
        if (const auto* B=Seats.Find(S.Visiting))
        {
            TargetName=B->Name;
            DreamTown::Town Public=B->Town;
            // Scouts need the layout and deployed crew for defence forecasts.
            // Keep private wallet balances, training and career figures at home.
            Public.cash=Public.donuts=Public.bank=Public.box=Public.clock=Public.cooldown=0;
            DreamTown::ClearMidway(Public);
            DreamTown::ClearToday(Public);
            DreamTown::ClearFamily(Public);
            DreamTown::ClearQuests(Public);
            DreamTown::ClearReels(Public);
            DreamTown::ClearNight(Public);
            Public.raids=Public.holds=Public.victories=Public.losses=Public.defeats=0;
            for (int& Time:Public.training) Time=0;
            const double* Until=RecentRaids.Find(ContestKey(S,*B));
            if (Until) Public.shield=FMath::Max(Public.shield,FMath::CeilToInt(float(*Until-FPlatformTime::Seconds())));
            if (B->Rival || B->RaidId) Public.shield=FMath::Max(Public.shield,1);
            if (!WriteSnapshot(Public,Away)) return;
        }
        else
        {
            S.Visiting=0;
            Message=TEXT("That neighbour left the game. You're back home.");
        }
    }
    PC->ClientTownState(Own,Away,S.Visiting,TargetName,Message,S.Run.rp,S.Run.wins,S.Run.losses,RaidStake());
}

void ADreamWorldMode::TownDirectory(FDreamSeat& S,int32 Page)
{
    ADreamController* PC=S.Owner.Get();
    if (!PC || !S.bInTown) return;
    TArray<const FDreamSeat*> Humans,BotList;
    BotList.Reserve(Bots);
    for (const auto& Item:Seats)
    {
        const auto& B=Item.Value;
        if (&B==&S || B.Rival || B.RaidId || (!B.bBot && !B.Owner.IsValid())) continue;
        (B.bBot ? BotList : Humans).Add(&B);
    }
    const int32 Count=Humans.Num()+BotList.Num();
    const int32 Pages=FMath::Max(1,(Count+PageSize-1)/PageSize);
    S.DirectoryPage=FMath::Clamp(Page,0,Pages-1);
    const int32 First=S.DirectoryPage*PageSize;
    const double Now=FPlatformTime::Seconds();
    TArray<FTownTarget> Rows;
    int32 H=0,B=0;
    for (int32 I=0;I<Count && I<First+PageSize;++I)
    {
        const bool Person=H<Humans.Num() && (B>=BotList.Num() || I%2==0);
        const auto* Other=Person ? Humans[H++] : BotList[B++];
        if (I<First) continue;
        FTownTarget& Row=Rows.AddDefaulted_GetRef();
        Row.Id=Other->Run.id; Row.Name=Other->Name; Row.RP=Other->Run.rp; Row.bBot=Other->bBot;
        Row.Shield=Other->Town.shield;
        if (const double* End=RecentRaids.Find(ContestKey(S,*Other)))
            Row.Shield=FMath::Max(Row.Shield,FMath::CeilToInt(float(*End-Now)));
        Row.Defence=DreamTown::Defence(Other->Town,DreamTown::HQ(Other->Town));
    }
    PC->ClientTownDirectory(Rows,S.DirectoryPage,Pages);
}

void ADreamWorldMode::TownCommand(FDreamSeat& S,int32 Op,int32 Plot,int32 Arg,int32 TargetId,int32 ExpectedKind,int32 ExpectedLevel)
{
    if (!S.bInTown || S.bBot || S.Rival || S.MidwayId || S.bNightOpen || S.FamilyId || S.bFamilyOpen || !S.Owner.IsValid()) return;
    if (S.RaidId)
    { PushTown(S,TEXT("Town changes are locked until the invasion ends.")); return; }
    if (Op==7)
    {
        auto* B=Seats.Find(TargetId);
        if (!B || B==&S || S.Visiting!=TargetId || Arg!=0 || !DreamTown::OpenLot(B->Town,Plot) || !B->Town.kind[Plot])
        { PushTown(S,TEXT("Scout another town and choose a building first.")); return; }
        if (B->Town.kind[Plot]!=ExpectedKind || B->Town.level[Plot]!=ExpectedLevel)
        { PushTown(S,TEXT("The target changed. Check its defences again.")); return; }
        StartRaid(S,*B);
        return;
    }
    if (TargetId || (S.Visiting && Op!=6) || Op<1 || (Op>6 && Op!=DreamTown::RetireOp))
    { PushTown(S,TEXT("Return to your own town to make changes.")); return; }
    if (Op<=4 && (!DreamTown::OpenLot(S.Town,Plot) || ExpectedKind!=S.Town.kind[Plot] || ExpectedLevel!=S.Town.level[Plot]))
    { PushTown(S,TEXT("Check the selected lot and try again.")); return; }
    DreamTown::TodayOpen(S.Town,SpringfieldClock::Day(),GetDefault<UDreamSettings>()->bEnableMidway);
    const int32 Error=DreamTown::Act(S.Town,Op,Plot,Arg);
    if (Error) { PushTown(S,FString(UTF8_TO_TCHAR(DreamTown::Message(Error)))); return; }
    static const TCHAR* Messages[]={TEXT(""),TEXT("New building open!"),TEXT("Upgrade complete."),
        TEXT("Building moved."),TEXT("Building sold."),TEXT("Training started."),TEXT("Earnings collected.")};
    Persist(S);
    PushTown(S,Op==DreamTown::RetireOp ? TEXT("Retired one resident. A crew space is free.") : Messages[Op]);
}

static bool WriteRaid(const DreamRaid::State& State,TArray<uint8>& Bytes)
{
    RaidWire::Packet Packet;
    if (!Packet.Encode(State)) return false;
    Bytes.Append(Packet.data,Packet.size);
    return true;
}

bool ADreamWorldMode::StartRaid(FDreamSeat& A,FDreamSeat& B)
{
    const int32 Stake=RaidStake();
    if (!Stake || &A==&B || A.MidwayId || A.FamilyId || A.bFamilyOpen || A.Rival || B.Rival || A.RaidId || B.RaidId ||
        (!A.bBot && (!A.Owner.IsValid() || !A.bInTown)) || (!B.bBot && !B.Owner.IsValid()))
    { PushTown(A,TEXT("Invasions are disabled or one town is already competing.")); return false; }
    const auto* Config=GetDefault<UDreamSettings>();
    const double Now=FPlatformTime::Seconds();
    if (A.bBot && !B.bBot && (!Config->bBotsMayInvadePlayers ||
        Now-B.LastBotAttack<FMath::Clamp(Config->BotGraceSeconds,30,86400))) return false;
    const FString Key=ContestKey(A,B);
    if (const double* Lock=RecentRaids.Find(Key))
        if (*Lock>Now) { PushTown(A,TEXT("These two towns are on a truce.")); return false; }
    FDreamBattle Battle;
    const int32 Error=DreamRaid::Begin(Battle.State,A.Town,B.Town,Config->InvasionSeconds);
    if (Error) { PushTown(A,FString(UTF8_TO_TCHAR(DreamRaid::Message(Error)))); return false; }
    TArray<uint8> Bytes;
    if ((!A.bBot || !B.bBot) && !WriteRaid(Battle.State,Bytes))
    { PushTown(A,TEXT("Unable to open the battlefield.")); return false; }
    // Reserve both seats before notifying a local listen-host controller.
    while (Battles.Contains(NextRaidId)) NextRaidId=NextRaidId>=2000000000 ? 1 : NextRaidId+1;
    Battle.Id=NextRaidId;
    NextRaidId=NextRaidId>=2000000000 ? 1 : NextRaidId+1;
    Battle.Attacker=A.Run.id; Battle.Defender=B.Run.id; Battle.Stake=Stake;
    Battles.Add(Battle.Id,Battle);
    A.RaidId=B.RaidId=Battle.Id;
    A.bAttacking=true; B.bAttacking=false;
    A.Wait=B.Wait=-1;
    A.LastRaidInput=-100;
    A.Visiting=0;
    if (A.bBot && !B.bBot) B.LastBotAttack=Now;
    if (auto* PC=A.Owner.Get()) PC->ClientRaidBegin(Battle.Id,A.Name,B.Name,false,Stake,Bytes);
    if (auto* PC=B.Owner.Get()) PC->ClientRaidBegin(Battle.Id,A.Name,B.Name,true,Stake,Bytes);
    return true;
}

void ADreamWorldMode::FinishRaid(int32 Id)
{
    FDreamBattle* Battle=Battles.Find(Id);
    if (!Battle || !DreamRaid::Ended(Battle->State)) return;
    if (Battle->Site) { FinishCapture(Id); return; }
    FDreamSeat* Sender=Seats.Find(Battle->Attacker);
    FDreamSeat* Target=Seats.Find(Battle->Defender);
    if (!Sender || !Target || Sender->RaidId!=Id || Target->RaidId!=Id)
    {
        // A stale match must never apply to a seat reused by another match.
        for (auto* S:{Sender,Target})
            if (S && S->RaidId==Id) { S->RaidId=0; S->bAttacking=false; }
        Battles.Remove(Id);
        return;
    }
    FDreamSeat& A=*Sender;
    FDreamSeat& B=*Target;
    const int32 Previous=A.Run.rp,OldDefenceRP=B.Run.rp;
    const int32 CashA=A.Town.cash,CashB=B.Town.cash,BankB=B.Town.bank;
    const auto Result=DreamRaid::Settle(Battle->State,A.Town,B.Town);
    const bool Won=Result.won!=0;
    if (!Result.error)
    {
        const auto* Config=GetDefault<UDreamSettings>();
        RecentRaids.Add(ContestKey(A,B),FPlatformTime::Seconds()+FMath::Clamp(Config->RepeatRaidSeconds,75,3600));
        if (Won)
        {
            DreamTown::TodayOpen(A.Town,SpringfieldClock::Day(),Config->bEnableMidway);
            DreamTown::TodayVictory(A.Town);
            Dream::Rank(A.Run,B.Run,Battle->Stake);
        }
        else Dream::Rank(B.Run,A.Run,Battle->Stake);
        Persist(A); Persist(B);
    }
    A.RaidId=B.RaidId=0;
    A.bAttacking=B.bAttacking=false;
    const bool bRelease=B.bHoldingDefence;
    const int32 TargetId=B.Run.id;
    if (A.Owner.IsValid() || B.Owner.IsValid())
    {
        TArray<uint8> Bytes;
        WriteRaid(Battle->State,Bytes);
        auto Report=[this,&Bytes,Id,&Result](FDreamSeat& S,const FString& Other,bool bSuccess,int32 Change,int32 Cash)
        {
            auto* PC=S.Owner.Get();
            if (!PC) return;
            const FString Summary=Result.error ? FString(TEXT("Battle cancelled. No rating change.")) :
                FString::Printf(TEXT("%s against %s   %+d RP"),bSuccess ? TEXT("Victory") : TEXT("Defeat"),*Other,Change);
            PushTown(S,Summary);
            PC->ClientRaidEnd(Id,Bytes,bSuccess && !Result.error,Change,Cash,Summary);
        };
        Report(A,B.Name,Won,A.Run.rp-Previous,A.Town.cash-CashA);
        Report(B,A.Name,!Won,B.Run.rp-OldDefenceRP,B.Town.cash-CashB+B.Town.bank-BankB);
    }
    Battles.Remove(Id);
    if (bRelease)
    {
        Seats.Remove(TargetId);
        if (Accounts && !Accounts->Flush()) UE_LOG(LogTemp,Error,TEXT("Deferred town defence save failed."));
    }
}

void ADreamWorldMode::BotRaid(double Now)
{
    if (Bots<1 || !RaidStake()) return;
    const auto* Config=GetDefault<UDreamSettings>();
    FDreamSeat* Sender=nullptr;
    for (int32 I=0;I<Bots;++I)
    {
        FDreamSeat* Bot=Seats.Find(BotRaidCursor);
        BotRaidCursor=BotRaidCursor%Bots+1;
        if (!Bot || Bot->Rival || Bot->RaidId || Bot->MidwayId || Bot->FamilyId || Bot->Town.cooldown || DreamTown::Total(Bot->Town)<2) continue;
        Sender=Bot; break;
    }
    if (!Sender) return;
    const bool SeekPlayer=Config->bBotsMayInvadePlayers && ((++BotRaidTurn%5)==0 || Bots==1);
    auto Attempt=[this,Sender](FDreamSeat& D)
    {
        if (&D==Sender || D.Rival || D.RaidId || D.Town.shield) return false;
        return StartRaid(*Sender,D);
    };
    if (SeekPlayer)
    {
        FDreamSeat* Candidate=nullptr;
        int32 Count=0;
        for (auto& Item:Seats)
        {
            auto& D=Item.Value;
            if (D.bBot || D.Rival || D.RaidId || D.Town.shield || !D.Owner.IsValid() ||
                Now-D.LastBotAttack<FMath::Clamp(Config->BotGraceSeconds,30,86400)) continue;
            if (FMath::RandRange(1,++Count)==1) Candidate=&D;
        }
        if (Candidate && Attempt(*Candidate)) return;
    }
    const int32 Offset=FMath::RandRange(0,Bots-1);
    for (int32 I=0;I<FMath::Min(Bots,24);++I)
        if (auto* D=Seats.Find(1+(Offset+I)%Bots))
            if (Attempt(*D)) return;
}

void ADreamWorldMode::TickTowns(double Now)
{
    if (Now-LastTownSecond<1.0) return;
    const int32 Seconds=FMath::Clamp(int32(Now-LastTownSecond),1,86400);
    LastTownSecond+=Seconds;
    TownTime=(TownTime+Seconds)%1000000000;
    const auto* Config=GetDefault<UDreamSettings>();
    const int32 Interval=FMath::Clamp(Config->BotManagementSeconds,2,300);
    const int32 Today=SpringfieldClock::Day();
    for (auto It=RecentRaids.CreateIterator();It;++It)
        if (It.Value()<=Now) It.RemoveCurrent();
    for (auto& Item:Seats)
    {
        auto& S=Item.Value;
        DreamTown::TodayOpen(S.Town,Today,Config->bEnableMidway);
        if (S.bBot && !S.Town.questStep)
            DreamTown::BeginStory(S.Town,Config->bEnableMidway && Config->MidwayBotBatch>0,
                Config->bEnableFamilyTrip && Config->FamilyBotCount>0);
        DreamTown::StoryModes(S.Town,Config->bEnableMidway && (!S.bBot || Config->MidwayBotBatch>0),
            Config->bEnableFamilyTrip && (!S.bBot || Config->FamilyBotCount>0));
        DreamTown::Tick(S.Town,Seconds);
        if (S.bBot && !S.Rival && !S.RaidId && !S.FamilyId && (S.Run.id+TownTime)%Interval==0)
        {
            DreamTown::Bot(S.Town,FMath::Rand());
            DreamTown::ShopBot(S.Town,S.Run.id^TownTime);
        }
    }
    TickPlanet(Seconds);
    if (Now>=NextTownRaid)
    {
        NextTownRaid=Now+FMath::Clamp(Config->BotInvasionSeconds,2,600);
        BotRaid(Now);
    }
    BotCapture(Now);
    // A small roster may have just one shared arcade slot. Alternate
    // first choice every booth-length so coincident batches stay fair.
    constexpr int32 BoothSeconds=DreamMidway::Duration/DreamMidway::Hz;
    if ((TownTime/BoothSeconds)%2==0) { BotNight(Now); BotMidway(Now); }
    else { BotMidway(Now); BotNight(Now); }
    for (auto& Item:Seats)
    {
        auto& S=Item.Value;
        if (!S.bInTown || S.bBot || S.FamilyId) continue;
        PushTown(S);
        if (TownTime%10==0 && !S.Visiting && !S.bMidwayOpen && !S.bFamilyOpen && !S.bPlanetOpen) TownDirectory(S,S.DirectoryPage);
    }
}
