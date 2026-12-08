#include "DreamHost.h"
#include "TodayClock.h"
#include "DreamSettings.h"
#include "DreamPlanet.h"
#include "RaidWire.h"
#include "HAL/PlatformTime.h"

namespace
{
// A post is defended by its resident crew. It never borrows the account's
// main town, cash, ranked runner or connection, even if the owner is online.
bool PlanetBotMayChallenge(const FDreamSeat* Defender,bool bHuman,const UDreamSettings& Settings,double Now)
{
    return !bHuman || (Settings.bBotsMayInvadePlayers &&
        (!Defender || Now-Defender->LastBotAttack>=FMath::Clamp(Settings.BotGraceSeconds,30,86400)));
}
}

bool ADreamWorldMode::StartCapture(FDreamSeat& A,int32 Site,int32 ExpectedVersion)
{
    const auto* Config=GetDefault<UDreamSettings>();
    auto Reject=[&A](const FString& Message)
    {
        if (auto* PC=A.Owner.Get()) PC->ClientPlanetNotice(Message);
        return false;
    };
    if (!bPlanetWritable) return Reject(TEXT("Captures are paused until the host restores the planet save."));
    if (!Config->bEnableTownRaids) return Reject(TEXT("This host has disabled invasions."));
    if (!A.bBot && (!A.bInTown || !A.Owner.IsValid())) return false;
    if (A.MidwayId || A.FamilyId || A.bFamilyOpen || A.Rival || A.RaidId) return Reject(TEXT("Finish your current battle first."));
    if (Site<=0 || Site>PlanetLots.Num() || A.PlanetSlot<=0 || A.PlanetSlot>PlanetLots.Num())
        return Reject(TEXT("That territory is unavailable."));
    const auto& Home=PlanetLots[A.PlanetSlot-1];
    if (Home.Seat!=A.Run.id) return Reject(TEXT("Your town is still joining the planet."));
    auto& Post=PlanetLots[Site-1];
    if (Post.Version!=ExpectedVersion) return Reject(TEXT("Ownership changed. Scout the post again."));
    if (Post.Owner==A.PlanetSlot) return Reject(TEXT("This outpost already belongs to you."));
    if (Post.Battle) return Reject(TEXT("Another crew is already fighting here."));
    if (Post.Protection>0) return Reject(TEXT("This outpost is shielded."));
    if (Home.Owned.Num()>=FMath::Clamp(Config->PlanetClaimLimit,1,20))
        return Reject(TEXT("You have reached the host's territory limit."));
    if (!CanReach(A.PlanetSlot,Site)) return Reject(TEXT("Take a closer outpost to extend your reach."));
    if (Post.Owner<0 || Post.Owner>PlanetLots.Num()) return false;
    const double Now=FPlatformTime::Seconds();
    FDreamSeat* OriginalOwner=nullptr;
    if (A.bBot && Post.Owner)
    {
        const auto& Previous=PlanetLots[Post.Owner-1];
        OriginalOwner=Seats.Find(Previous.Seat);
        if (!PlanetBotMayChallenge(OriginalOwner,!Previous.bBot,*Config,Now)) return false;
    }
    FDreamBattle Battle;
    DreamPlanet::Garrison(Site,Battle.Fort);
    const int32 Error=DreamRaid::BeginCapture(Battle.State,A.Town,Battle.Fort,Config->InvasionSeconds);
    if (Error) return Reject(FString(UTF8_TO_TCHAR(DreamRaid::Message(Error))));
    TArray<uint8> Bytes;
    if (!A.bBot)
    {
        RaidWire::Packet Packet;
        if (!Packet.Encode(Battle.State)) return Reject(TEXT("Could not open the outpost battle."));
        Bytes.Append(Packet.data,Packet.size);
    }
    // Keep the same encounter namespace as town raids. All locks are held
    // before invoking a listen-host callback that may send an immediate order.
    while (Battles.Contains(NextRaidId)) NextRaidId=NextRaidId>=2000000000 ? 1 : NextRaidId+1;
    Battle.Id=NextRaidId;
    NextRaidId=NextRaidId>=2000000000 ? 1 : NextRaidId+1;
    Battle.Site=Site; Battle.PreviousOwner=Post.Owner; Battle.Attacker=A.Run.id;
    Battles.Add(Battle.Id,Battle);
    Post.Battle=A.RaidId=Battle.Id;
    A.bAttacking=true; A.Wait=-1; A.LastRaidInput=-100; A.Visiting=0;
    if (OriginalOwner && !OriginalOwner->bBot) OriginalOwner->LastBotAttack=Now;
    if (auto* PC=A.Owner.Get())
        PC->ClientRaidBegin(Battle.Id,A.Name,FString(UTF8_TO_TCHAR(DreamPlanet::Name(Site))),false,0,Bytes);
    return true;
}

void ADreamWorldMode::FinishCapture(int32 Id)
{
    auto* Match=Battles.Find(Id);
    if (!Match || !Match->Site || !DreamRaid::Ended(Match->State)) return;
    const int32 Site=Match->Site;
    auto* A=Seats.Find(Match->Attacker);
    auto* Post=Site>0 && Site<=PlanetLots.Num() ? &PlanetLots[Site-1] : nullptr;
    const bool bHeld=Post && Post->Battle==Id;
    if (bHeld) Post->Battle=0;
    if (!A || A->RaidId!=Id)
    {
        Battles.Remove(Id);
        return;
    }
    const int32 Before=A->Town.cash;
    const bool bValid=bHeld && Match->State.capture && Post->Owner==Match->PreviousOwner &&
        A->PlanetSlot>0 && A->PlanetSlot<=PlanetLots.Num() &&
        PlanetLots[A->PlanetSlot-1].Seat==A->Run.id;
    DreamTown::Result Result{};
    if (bValid) Result=DreamRaid::Settle(Match->State,A->Town,Match->Fort);
    else Result.error=DreamTown::BadTown;
    const bool bWon=!Result.error && Result.won;
    A->RaidId=0; A->bAttacking=false;
    // Clear the battle before callbacks, so duplicate orders or disconnect
    // delivery cannot settle twice. The authoritative final frame is retained.
    TArray<uint8> Bytes;
    if (A->Owner.IsValid())
    {
        RaidWire::Packet Packet;
        if (Packet.Encode(Match->State)) Bytes.Append(Packet.data,Packet.size);
    }
    Battles.Remove(Id);
    if (bWon)
    {
        ClaimSite(Site,A->PlanetSlot);
        DreamTown::TodayOpen(A->Town,SpringfieldClock::Day(),GetDefault<UDreamSettings>()->bEnableMidway);
        DreamTown::TodayVictory(A->Town);
    }
    if (!Result.error) Persist(*A);
    if (auto* PC=A->Owner.Get())
    {
        const FString Summary=Result.error ? FString(TEXT("Territory changed. No capture recorded.")) :
            FString::Printf(TEXT("%s   /   %s"),UTF8_TO_TCHAR(DreamPlanet::Name(Site)),
                bWon ? TEXT("Captured! Income now flows to your town.") : TEXT("The garrison held."));
        PushTown(*A,Summary);
        PC->ClientRaidEnd(Id,Bytes,bWon,0,A->Town.cash-Before,Summary);
        PushPlanet(*A);
    }
}

// Territorial competition has its own staggered budget. A busy bot cannot
// race, raid a town and capture a post simultaneously. Inspect only hexes in
// range of this bot's holdings, never the entire planet on a planner tick.
void ADreamWorldMode::BotCapture(double Now)
{
    const auto* Config=GetDefault<UDreamSettings>();
    if (!bPlanetWritable || Bots<1 || !PlanetLots.Num() || Now<NextPlanetBot || !Config->bEnableTownRaids) return;
    NextPlanetBot=Now+FMath::Clamp(Config->PlanetBotSeconds,1,600);
    int32 Openings=FMath::Clamp((Bots+249)/250,1,8);
    const int32 MaxChecks=FMath::Min(Bots,Openings*10);
    for (int32 Attempt=0;Attempt<MaxChecks && Openings>0;++Attempt)
    {
        FDreamSeat* A=Seats.Find(PlanetBotCursor);
        PlanetBotCursor=PlanetBotCursor%Bots+1;
        if (!A || !A->bBot || A->MidwayId || A->FamilyId || A->Rival || A->RaidId || A->Town.cooldown || DreamTown::Total(A->Town)<3 ||
            A->PlanetSlot<=0 || A->PlanetSlot>PlanetLots.Num()) continue;
        const auto& Home=PlanetLots[A->PlanetSlot-1];
        if (Home.Owned.Num()>=FMath::Clamp(Config->PlanetClaimLimit,1,20)) continue;
        PlanetBotTurn=PlanetBotTurn>=1000000000 ? 1 : PlanetBotTurn+1;
        const bool bChallenge=PlanetBotTurn%3==0;
        const int32 Strength=DreamTown::Total(A->Town);
        const int32 TierGoal=Strength<8 ? 1 : Strength<12 ? 2 : 3;
        int32 Best=0,Score=-100000;
        auto Search=[&](DreamPlanet::Hex Origin,int32 Range)
        {
            for (int32 DQ=-Range;DQ<=Range;++DQ)
                for (int32 DR=FMath::Max(-Range,-Range-DQ);DR<=FMath::Min(Range,Range-DQ);++DR)
                {
                    const DreamPlanet::Hex Tile{Origin.q+DQ,Origin.r+DR};
                    const int32 Site=DreamPlanet::SiteAt(Tile);
                    if (Site<=0 || Site>PlanetLots.Num()) continue;
                    const auto& Post=PlanetLots[Site-1];
                    if (Post.Protection || Post.Battle || Post.Owner==A->PlanetSlot ||
                        Post.Owner<0 || Post.Owner>PlanetLots.Num()) continue;
                    if (Post.Owner)
                    {
                        const auto& OwnerLot=PlanetLots[Post.Owner-1];
                        if (!PlanetBotMayChallenge(Seats.Find(OwnerLot.Seat),!OwnerLot.bBot,*Config,Now)) continue;
                    }
                    const int32 Tier=DreamPlanet::Tier(Site);
                    const int32 Jitter=int32(DreamTown::Mix(uint32(Site)^uint32(PlanetBotTurn))%19u);
                    const int32 Value=((Post.Owner>0)==bChallenge ? 36 : 0)+Jitter+
                        DreamPlanet::Cash(Site)/4+DreamPlanet::Donuts(Site)*5-
                        DreamPlanet::Distance(Origin,Tile)*3-65*FMath::Max(0,Tier-TierGoal);
                    if (Value>Score) { Best=Site; Score=Value; }
                }
        };
        Search(DreamPlanet::Home(A->PlanetSlot),DreamPlanet::HomeReach);
        for (int32 Owned:Home.Owned) Search(DreamPlanet::Site(Owned),DreamPlanet::Reach(Owned));
        if (Best && StartCapture(*A,Best,PlanetLots[Best-1].Version)) --Openings;
    }
}
