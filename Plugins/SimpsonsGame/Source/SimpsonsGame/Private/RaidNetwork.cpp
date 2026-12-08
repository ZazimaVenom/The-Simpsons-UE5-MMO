#include "DreamHost.h"
#include "RaidWire.h"
#include "Engine/World.h"
#include "HAL/PlatformTime.h"

void ADreamController::DeployRaid(int32 Gate)
{
    if (!bShowRaid || bRaidDefender || bConfirmRetreat || !DreamRaid::Active(Raid)) return;
    const int32 N=FMath::Min(RaidAmount,DreamRaid::Available(Raid,RaidRole));
    if (N<1) { RaidNotice=TEXT("Choose a crew with recruits in reserve."); return; }
    ServerRaidOrder(RaidId,1,RaidRole,Gate,N);
}
void ADreamController::FocusRaid(int32 Plot)
{
    if (!bShowRaid || bRaidDefender || bConfirmRetreat || !DreamRaid::Active(Raid)) return;
    ServerRaidOrder(RaidId,2,Plot,0,0);
}
void ADreamController::RetreatRaid()
{
    if (bShowRaid && !bRaidDefender && DreamRaid::Active(Raid))
        ServerRaidOrder(RaidId,3,0,0,0);
}
void ADreamController::WatchRaid()
{
    if (!bReady || bShowFamily || !RaidId || !bRaidDefender || bTravelPending || bConfirmLeave || !Opponent.IsEmpty()) return;
    // Pausing uses the same host route as the atlas, so the runner cannot be
    // hurt while its owner is looking at the defence.
    if (Panel==0) GoHome();
    bShowRaid=true;
    bConfirmRetreat=false;
}
void ADreamController::CloseRaid(bool bRivals)
{
    if (!bShowRaid) return;
    if (DreamRaid::Active(Raid) && !bRaidDefender) { bConfirmRetreat=true; return; }
    bShowRaid=false;
    bConfirmRetreat=false;
    if (!bRaidDefender && DreamRaid::Ended(Raid)) RaidId=0;
    if (!bRaidDefender || bRivals)
    {
        Panel=5;
        SelectedPlot=-1;
        if (RivalId) VisitTown(0);
        RivalId=0; RivalName.Reset();
        bOpenRivals=bRivals;
        if (!bRivals && (Raid.capture || bShowPlanet))
        {
            bShowPlanet=true;
            PlanetScoutKey=PlanetScoutVersion=0;
            RefreshPlanet();
        }
        else if (bShowPlanet) ClosePlanet();
    }
}

void ADreamController::ClientRaidBegin_Implementation(int32 Id,const FString& Attacker,const FString& Defender,
    bool bDefending,int32 Stake,const TArray<uint8>& Bytes)
{
    DreamRaid::State Initial{};
    if (!bReady || Id<=0 || !RaidWire::Decode(Bytes.GetData(),Bytes.Num(),Initial) || !DreamRaid::Active(Initial)) return;
    Raid=Initial;
    RaidId=Id; RaidAttacker=Attacker; RaidDefender=Defender; RaidStakeRP=Stake;
    bRaidDefender=bDefending; bConfirmRetreat=false; bRaidWon=false;
    bQueued=false; bOpenRivals=false; RaidLoot=RaidRP=0;
    RaidRole=0; RaidAmount=1;
    for (int32 I=0;I<DreamTown::Roles;++I) if (DreamRaid::Available(Raid,I)>0) { RaidRole=I; break; }
    RaidNotice.Reset();
    bShowRaid=!bDefending;
    if (!bDefending)
    {
        Panel=5; bConfirmLeave=false; bTravelPending=false;
        SelectedPlot=-1; RivalId=0; RivalName.Reset();
        if (Raid.capture) bShowPlanet=true;
    }
    else
    {
        TownNotice=FString::Printf(TEXT("%s is invading! Press V to watch."),*Attacker);
        Notice=MapNotice=TownNotice;
    }
    PlayCue(TEXT("Sfx_B00_23"));
}
void ADreamController::ClientRaidFrame_Implementation(int32 Id,const TArray<uint8>& Bytes)
{
    // An old unreliable frame must never reopen a result or rewind a newer tick.
    if (!bReady || !Id || Id!=RaidId || !DreamRaid::Active(Raid)) return;
    DreamRaid::State Next{};
    if (!RaidWire::Decode(Bytes.GetData(),Bytes.Num(),Next) || !DreamRaid::Active(Next) || Next.tick<=Raid.tick) return;
    if (bShowRaid && Next.broken>Raid.broken) PlayCue(TEXT("Sfx_B03_07"));
    else if (bShowRaid && (Next.sent>Raid.sent || Next.rally>Raid.rally)) PlayCue(TEXT("Sfx_B00_23"));
    if (Next.sent>Raid.sent || Next.rally>Raid.rally) RaidNotice.Reset();
    Raid=Next;
}
void ADreamController::ClientRaidEnd_Implementation(int32 Id,const TArray<uint8>& Bytes,bool bWon,
    int32 DeltaRP,int32 Prize,const FString& Message)
{
    if (!bReady || Id!=RaidId || !Id || !DreamRaid::Active(Raid)) return;
    bConfirmRetreat=false;
    DreamRaid::State Final{};
    if (!RaidWire::Decode(Bytes.GetData(),Bytes.Num(),Final) || !DreamRaid::Ended(Final))
    {
        RaidId=0; bShowRaid=false; Raid={};
        TownNotice=Notice=Message;
        return;
    }
    Raid=Final;
    RaidNotice=TownNotice=MapNotice=Notice=Message;
    bRaidWon=bWon; RaidLoot=Prize; RaidRP=DeltaRP;
    if (Panel==2) RefreshLadder();
    if (bShowRaid) PlayCue(bWon ? TEXT("Music_B01_06") : TEXT("Sfx_B03_07"));
}

void ADreamController::ServerRaidOrder_Implementation(int32 Id,int32 Op,int32 Arg,int32 Gate,int32 Amount)
{
    auto* GM=GetWorld()->GetAuthGameMode<ADreamWorldMode>();
    if (auto* S=GM ? GM->Seat(this) : nullptr) GM->RaidOrder(*S,Id,Op,Arg,Gate,Amount);
}
void ADreamWorldMode::RaidOrder(FDreamSeat& S,int32 Id,int32 Op,int32 Arg,int32 Gate,int32 Amount)
{
    if (!Id || Id!=S.RaidId || !S.bAttacking || S.bBot || !S.bInTown || !S.Owner.IsValid()) return;
    FDreamBattle* Match=Battles.Find(Id);
    if (!Match || Match->Attacker!=S.Run.id || !DreamRaid::Active(Match->State)) return;
    if (Op==3)
    {
        DreamRaid::Withdraw(Match->State);
        FinishRaid(Id);
        return;
    }
    const double Now=FPlatformTime::Seconds();
    if (Now-S.LastRaidInput<.06) return;
    S.LastRaidInput=Now;
    int32 Error=DreamTown::BadCommand;
    if (Op==1 && Amount>=1 && Amount<=DreamRaid::MaxWave) Error=DreamRaid::Deploy(Match->State,Arg,Gate,Amount);
    else if (Op==2) Error=DreamRaid::Rally(Match->State,Arg);
    if (Error) S.Owner->ClientMessageDream(FString(UTF8_TO_TCHAR(DreamRaid::Message(Error))),false);
}
void ADreamWorldMode::LeaveRaid(FDreamSeat& S)
{
    FDreamBattle* Match=Battles.Find(S.RaidId);
    if (!Match) { S.RaidId=0; S.bAttacking=false; return; }
    S.Owner=nullptr;
    if (S.bAttacking)
    {
        DreamRaid::Withdraw(Match->State);
        FinishRaid(S.RaidId);
    }
    else
    {
        // Keep the account reserved only until this battle settles. A disconnect
        // cannot erase a defence or force a result on the still-playing attacker.
        S.bHoldingDefence=true;
        S.bInTown=true; S.Visiting=0; S.Controls={};
    }
}
void ADreamWorldMode::TickRaids(float Dt)
{
    if (!Battles.Num()) { RaidTime=0; return; }
    constexpr float StepSeconds=1.f/DreamRaid::Hz;
    RaidTime+=FMath::Clamp(Dt,0.f,.5f);
    TArray<int32> Finished;
    while (RaidTime>=StepSeconds)
    {
        RaidTime-=StepSeconds;
        for (auto& Item:Battles)
        {
            FDreamBattle& Match=Item.Value;
            FDreamSeat* A=Seats.Find(Match.Attacker);
            FDreamSeat* B=Match.Site ? nullptr : Seats.Find(Match.Defender);
            if (!A || (!Match.Site && !B)) DreamRaid::Withdraw(Match.State);
            else
            {
                if (A->bBot) DreamRaid::Bot(Match.State);
                DreamRaid::Step(Match.State);
            }
            if (!DreamRaid::Active(Match.State)) { Finished.Add(Match.Id); continue; }
            // One compact complete frame for both participants. No traffic for
            // bot-only battles, and no dependency on a previously delivered delta.
            if (Match.State.tick%2 || !A || (!A->Owner.IsValid() && (!B || !B->Owner.IsValid()))) continue;
            RaidWire::Packet Packet;
            if (!Packet.Encode(Match.State)) continue;
            TArray<uint8> Bytes;
            Bytes.Append(Packet.data,Packet.size);
            if (auto* PC=A->Owner.Get()) PC->ClientRaidFrame(Match.Id,Bytes);
            if (B) if (auto* PC=B->Owner.Get()) PC->ClientRaidFrame(Match.Id,Bytes);
        }
        for (int32 Id:Finished) FinishRaid(Id);
        Finished.Reset();
    }
}
