#include "DreamHost.h"
#include "TodayClock.h"
#include "DreamSettings.h"
#include "MidwayWire.h"
#include "NightWire.h"
#include "Engine/World.h"
#include "HAL/PlatformTime.h"
#include "InputCoreTypes.h"

namespace
{
bool EncodeNight(const AfterDark::State& State,TArray<uint8>& Bytes)
{
    NightWire::Packet Packet;
    if (!Packet.Encode(State)) return false;
    Bytes.Append(Packet.data,Packet.size);
    return true;
}
void NightReply(ADreamController* PC,int32 Token,const FString& Message)
{
    TArray<uint8> Tag;
    Tag.Add(NightWire::Version);
    PC->ClientMidwayState(Token>0 ? 0 : -1,Token,Message,Tag);
}
bool EncodeMidway(const DreamMidway::State& State,TArray<uint8>& Bytes)
{
    MidwayWire::Packet Packet;
    if (!Packet.Encode(State)) return false;
    Bytes.Append(Packet.data,Packet.size);
    return true;
}
}

void ADreamController::OpenNight()
{
    if (!bReady || Panel!=5 || !bTownReady || bShowFamily || bShowMidway || bShowPlanet ||
        bShowRaid || bTravelPending || bConfirmLeave || bShowShop || bShowQuests || bShowToday ||
        !Opponent.IsEmpty()) return;
    if (bQueued) { TownNotice=TEXT("Leave the race queue to play After Dark."); return; }
    if (RivalId) GoHome();
    bShowMidway=bShowNight=bNightBusy=true;
    bNightConfirm=bMidwayBusy=bMidwayConfirm=false;
    NightRun=NightEarned=NightToken=NightSequence=0;
    NightGame={};
    NightNotice.Reset();
    for (int32 I=0;I<AfterDark::Games;++I)
    {
        NightLeaders[I]=0;
        NightChampions[I].Reset();
    }
    ServerMidway(10,0,0);
    PlayCue(TEXT("NXT_Switch"));
}

void ADreamController::CloseNight()
{
    if (!bShowNight || bNightBusy) return;
    if (AfterDark::Active(NightGame)) { bNightConfirm=true; return; }
    ServerMidway(17,0,NightToken);
    bShowMidway=bShowNight=bNightConfirm=false;
    NightRun=NightEarned=NightToken=NightSequence=0;
    NightGame={};
    PlayCue(TEXT("NXT_Switch"));
}

void ADreamController::NightCommand(int32 Op,int32 Value)
{
    if (!bReady || !bShowNight || !bShowMidway || bNightBusy) return;
    if (Op==6 && AfterDark::Ended(NightGame))
    {
        NightRun=NightEarned=0;
        NightGame={};
        NightNotice.Reset();
        return;
    }
    if (Op==1 && !AfterDark::Active(NightGame) && NightToken>0 && AfterDark::IsGame(Value))
    {
        NightSelection=Value;
        NightNotice.Reset();
        bNightBusy=true;
        ServerMidway(11,Value,NightToken);
        return;
    }
    if (!NightRun || !AfterDark::Active(NightGame)) return;
    if (Op==3)
    {
        bNightBusy=true;
        ServerMidway(13,0,NightRun);
        return;
    }
    if (Op!=2 || bNightConfirm || Value<0 || Value>3 || (AfterDark::Mode(NightGame)==0 && Value==3) ||
        NightSequence>=65535) return;
    // The input references a displayed frame. The server never rewinds to
    // that frame, and rejects old keys from a previous act of the marathon.
    const int32 Tap=(++NightSequence<<13) | (NightGame.tick<<2) | Value;
    PlayCue(FString::Printf(TEXT("Night_Note%d"),Value));
    ServerMidway(12,Tap,NightRun);
}

void ADreamController::TickNightInput()
{
    if (bNightBusy) return;
    const bool bBack=WasInputKeyJustPressed(EKeys::Escape) || WasInputKeyJustPressed(EKeys::Y) ||
        WasInputKeyJustPressed(EKeys::T);
    if (bNightConfirm)
    {
        if (bBack) bNightConfirm=false;
        else if (WasInputKeyJustPressed(EKeys::Enter)) NightCommand(3);
        return;
    }
    if (bBack) { CloseNight(); return; }
    if (AfterDark::Active(NightGame))
    {
        const int32 Mode=AfterDark::Mode(NightGame);
        if (WasInputKeyJustPressed(EKeys::One)) NightCommand(2,0);
        else if (WasInputKeyJustPressed(EKeys::Two)) NightCommand(2,1);
        else if (WasInputKeyJustPressed(EKeys::Three)) NightCommand(2,2);
        else if (WasInputKeyJustPressed(EKeys::Four)) NightCommand(2,3);
        else if (WasInputKeyJustPressed(EKeys::Left)) NightCommand(2,0);
        else if (WasInputKeyJustPressed(EKeys::Up)) NightCommand(2,Mode==4 ? 2 : Mode==0 ? 0 : 1);
        else if (WasInputKeyJustPressed(EKeys::Down)) NightCommand(2,Mode==4 ? 3 : Mode==0 ? 1 : 2);
        else if (WasInputKeyJustPressed(EKeys::Right)) NightCommand(2,Mode==4 ? 1 : Mode==0 ? 2 : 3);
        return;
    }
    if (WasInputKeyJustPressed(EKeys::Enter)) { NightCommand(1,NightSelection); return; }
    const int32 Direction=WasInputKeyJustPressed(EKeys::Left) ? -1 : WasInputKeyJustPressed(EKeys::Right) ? 1 : 0;
    if (!Direction) return;
    if (NightRun) NightCommand(6);
    NightSelection=(NightSelection+Direction+AfterDark::Games)%AfterDark::Games;
    PlayCue(TEXT("NXT_Switch"));
}

void ADreamController::OpenMidway()
{
    if (!bReady || Panel!=5 || bShowFamily || bShowMidway || bShowPlanet || bShowRaid || bTravelPending ||
        bConfirmLeave || !Opponent.IsEmpty() || !bTownReady) return;
    if (bQueued) { TownNotice=TEXT("Leave the ranked queue before visiting Krustyland."); return; }
    if (RivalId) GoHome();
    bMidwayConfirm=false;
    bShowMidway=bMidwayBusy=true;
    MidwayRun=MidwayEarned=0;
    Midway={};
    MidwayNotice.Reset();
    ServerMidway(0,0,0);
    PlayCue(TEXT("Sfx_B00_23"));
}

void ADreamController::CloseMidway()
{
    if (bShowNight || !bShowMidway || bMidwayBusy || DreamMidway::Active(Midway)) return;
    bShowMidway=false;
    MidwayRun=MidwayEarned=0;
    Midway={};
    ServerMidway(7,0,0);
    PlayCue(TEXT("Sfx_B00_23"));
}

void ADreamController::MidwayCommand(int32 Op,int32 Value)
{
    if (bShowNight || !bReady || !bShowMidway || bMidwayBusy) return;
    if (Op==6 && DreamMidway::Ended(Midway))
    {
        MidwayRun=MidwayEarned=0;
        Midway={};
        MidwayNotice.Reset();
        return;
    }
    if (Op==2 || Op==3)
    {
        if (!MidwayRun || !DreamMidway::Active(Midway)) return;
        if (Op==2 && !DreamMidway::IsLane(Value)) return;
        bMidwayBusy=Op==3;
        ServerMidway(Op,Value,MidwayRun);
        return;
    }
    if (MidwayRun || (Op!=1 && Op!=4 && Op!=5)) return;
    if (Op==5 ? (Value<0 || Value>1) : !DreamMidway::IsGame(Value)) return;
    MidwayNotice.Reset();
    bMidwayBusy=true;
    // A stale shop click cannot spend tickets twice after the balance changes.
    ServerMidway(Op,Value,Op==1 ? 0 : DreamTown::TodayBalance(Town));
}

void ADreamController::TickMidwayInput()
{
    if (bShowNight) { TickNightInput(); return; }
    if (bMidwayBusy) return;
    if (DreamMidway::Active(Midway))
    {
        if (bMidwayConfirm) return;
        if (WasInputKeyJustPressed(EKeys::One)) MidwayCommand(2,0);
        else if (WasInputKeyJustPressed(EKeys::Two)) MidwayCommand(2,1);
        else if (WasInputKeyJustPressed(EKeys::Three)) MidwayCommand(2,2);
        return;
    }
    if (WasInputKeyJustPressed(EKeys::Escape) || WasInputKeyJustPressed(EKeys::K)) CloseMidway();
    else if (WasInputKeyJustPressed(EKeys::Enter)) MidwayCommand(MidwayRun ? 6 : 1,MidwaySelection);
    else if (!MidwayRun && WasInputKeyJustPressed(EKeys::Left)) MidwaySelection=(MidwaySelection+2)%3;
    else if (!MidwayRun && WasInputKeyJustPressed(EKeys::Right)) MidwaySelection=(MidwaySelection+1)%3;
}

void ADreamController::ServerMidway_Implementation(int32 Op,int32 Value,int32 RunId)
{
    auto* GM=GetWorld()->GetAuthGameMode<ADreamWorldMode>();
    if (auto* S=GM ? GM->Seat(this) : nullptr) GM->MidwayOrder(*S,Op,Value,RunId);
}

void ADreamController::ClientMidwayState_Implementation(int32 RunId,int32 Tickets,const FString& Message,const TArray<uint8>& Bytes)
{
    if (!bShowMidway) return;
    const bool bNightPacket=Bytes.Num()>0 && Bytes[0]==NightWire::Version;
    if (bNightPacket!=bShowNight) return;
    if (bShowNight)
    {
        // The lobby's reliable one-byte envelope uses Tickets for a
        // single-use start token. Completed rounds carry earned tickets.
        if (RunId<=0)
        {
            if (Bytes.Num()!=1 || (!bNightBusy && RunId==0) || (RunId==0 && Tickets<=0)) return;
            if (RunId<0) { bShowNight=bShowMidway=false; TownNotice=Message; }
            bNightConfirm=bNightBusy=false;
            NightRun=NightEarned=NightSequence=0;
            NightGame={};
            NightToken=RunId<0 ? 0 : Tickets;
            NightNotice=Message;
            return;
        }
        AfterDark::State Frame{};
        if (!NightWire::Decode(Bytes.GetData(),Bytes.Num(),Frame)) return;
        const bool bDone=AfterDark::Ended(Frame);
        if (bDone)
        {
            if (NightRun!=RunId || !AfterDark::Active(NightGame) || NightGame.game!=Frame.game) return;
            NightToken=RunId;
            NightEarned=Tickets;
            if (AfterDark::Stars(Frame)>0) PlayCue(TEXT("Night_Win"));
        }
        else
        {
            if (!bNightBusy || AfterDark::Active(NightGame) || Frame.tick || Frame.game!=NightSelection ||
                RunId==NightToken) return;
            NightEarned=NightSequence=0;
            MusicLevel=-100;
        }
        bNightConfirm=bNightBusy=false;
        NightGame=Frame;
        NightRun=RunId;
        NightNotice=Message;
        UpdateMusic(0);
        return;
    }
    bMidwayConfirm=false;
    if (RunId<=0)
    {
        if (RunId<0) { bShowMidway=false; TownNotice=Message; }
        bMidwayBusy=false;
        MidwayRun=MidwayEarned=0;
        Midway={};
        MidwayNotice=Message;
        return;
    }
    DreamMidway::State Next{};
    if (!MidwayWire::Decode(Bytes.GetData(),Bytes.Num(),Next)) return;
    const bool bFinish=DreamMidway::Ended(Next);
    if (bFinish ? (RunId!=MidwayRun || !DreamMidway::Active(Midway)) : (MidwayRun || Next.tick!=0)) return;
    Midway=Next;
    MidwaySelection=Next.game;
    MidwayRun=RunId;
    MidwayEarned=bFinish ? Tickets : 0;
    MidwayNotice=Message;
    bMidwayBusy=false;
    PlayCue(bFinish && Tickets>0 ? TEXT("Music_B01_06") : TEXT("Sfx_B00_23"));
}

void ADreamController::ClientMidwayFrame_Implementation(int32 RunId,const TArray<uint8>& Bytes)
{
    if (bShowNight)
    {
        if (!bShowMidway || RunId!=NightRun || !AfterDark::Active(NightGame)) return;
        AfterDark::State Frame{};
        if (!NightWire::Decode(Bytes.GetData(),Bytes.Num(),Frame) || !AfterDark::Active(Frame) ||
            Frame.game!=NightGame.game || Frame.tick<=NightGame.tick) return;
        if (Frame.misses>NightGame.misses) PlayCue(TEXT("Night_Miss"));
        if (AfterDark::Mode(Frame)==5 && Frame.data[5] &&
            (AfterDark::Mode(NightGame)!=5 || Frame.data[5]!=NightGame.data[5]))
            PlayCue(FString::Printf(TEXT("Night_Note%d"),Frame.data[5]-1));
        // The second leg starts on a half-bar. Re-anchor the sax track
        // once even if packet loss skipped the exact transition frame.
        const bool bSax=AfterDark::Mode(Frame)==1 && AfterDark::Mode(NightGame)!=1;
        NightGame=Frame;
        if (bSax) { MusicLevel=-100; UpdateMusic(0); }
        return;
    }
    if (!bShowMidway || !RunId || MidwayRun!=RunId || !DreamMidway::Active(Midway)) return;
    DreamMidway::State Next{};
    if (!MidwayWire::Decode(Bytes.GetData(),Bytes.Num(),Next) || !DreamMidway::Active(Next) ||
        Next.game!=Midway.game || Next.tick<=Midway.tick) return;
    if (Next.hits>Midway.hits) PlayCue(TEXT("Sfx_B00_23"));
    else if (Next.misses>Midway.misses) PlayCue(TEXT("Sfx_B03_07"));
    Midway=Next;
}

void ADreamController::ClientMidwayLeaders_Implementation(const TArray<int32>& Scores,const TArray<FString>& Names)
{
    if (!bShowMidway || Names.Num()!=Scores.Num()) return;
    if (bShowNight)
    {
        if (Scores.Num()!=AfterDark::Games) return;
        for (int32 I=0;I<Scores.Num();++I)
        {
            NightLeaders[I]=Scores[I];
            NightChampions[I]=Names[I];
        }
        return;
    }
    if (Scores.Num()!=DreamMidway::Games) return;
    for (int32 I=0;I<Scores.Num();++I)
    {
        MidwayLeaders[I]=Scores[I];
        MidwayChampions[I]=Names[I];
    }
}

void ADreamWorldMode::MidwayScores(ADreamController* PC,bool bNight)
{
    // Sample the online roster and bots only on entry and settlement.
    const int32 Count=bNight ? AfterDark::Games : DreamMidway::Games;
    TArray<int32> Scores;
    TArray<FString> Names;
    for (int32 I=0;I<Count;++I) { Scores.Add(0); Names.Add(FString()); }
    for (const auto& PairItem:Seats)
    {
        const auto& S=PairItem.Value;
        if (!S.bBot && !S.Owner.IsValid()) continue;
        for (int32 I=0;I<Count;++I)
        {
            const int32 Best=bNight ? S.Town.nightBest[I] : S.Town.midBest[I];
            if (Best>Scores[I] || (Best>0 && Best==Scores[I] && S.Name<Names[I]))
            {
                Scores[I]=Best;
                Names[I]=S.Name;
            }
        }
    }
    PC->ClientMidwayLeaders(Scores,Names);
}

void ADreamWorldMode::StartMidway(FDreamSeat& S,int32 Game)
{
    if (S.MidwayId || S.FamilyId || S.bFamilyOpen || !DreamMidway::Begin(S.Midway,Game,uint32(FMath::Rand()))) return;
    S.MidwayId=NextMidwayId;
    NextMidwayId=NextMidwayId>=2000000000 ? 1 : NextMidwayId+1;
}

void ADreamWorldMode::MidwayOrder(FDreamSeat& S,int32 Op,int32 Value,int32 RunId)
{
    ADreamController* PC=S.Owner.Get();
    if (!PC || S.bBot) return;
    if (Op>=10) { NightOrder(S,Op,Value,RunId); return; }
    if (S.bNightOpen) return;
    const auto Reply=[PC,Op](const FString& Message)
    {
        PC->ClientMidwayState(Op==0 && !Message.IsEmpty() ? -1 : 0,0,Message,TArray<uint8>());
    };
    // Only an input for this seat's current round can affect the simulation.
    // Do this before checking raids so an incoming defence cannot strand a round.
    if (S.MidwayId)
    {
        if (RunId!=S.MidwayId) return;
        if (Op==2) DreamMidway::Act(S.Midway,Value);
        else if (Op==3)
        {
            S.MidwayId=0;
            S.Midway={};
            Reply(TEXT("Round ended early. No tickets spent or awarded."));
        }
        return;
    }
    if (Op==7) { S.bMidwayOpen=false; return; }
    if (Op!=0 && Op!=1 && Op!=4 && Op!=5) return;
    const double Now=FPlatformTime::Seconds();
    double& Last=Op==0 ? S.LastMidwayOpen : S.LastMidway;
    if (Now-Last<.10) { Reply(TEXT("Try again in a moment.")); return; }
    Last=Now;
    if (!GetDefault<UDreamSettings>()->bEnableMidway)
    { Reply(TEXT("This host has closed Krustyland.")); return; }
    if (S.bFamilyOpen || S.FamilyId || !S.bInTown || S.Visiting || S.Rival || S.Wait>=0 || S.bPlanetOpen)
    { Reply(TEXT("Return home and leave the race queue first.")); return; }
    if (Op==0)
    {
        S.bMidwayOpen=true;
        MidwayScores(PC);
        Reply(FString());
        return;
    }
    if (!S.bMidwayOpen) { Reply(TEXT("Reopen Krustyland from town.")); return; }
    if (S.RaidId) { Reply(TEXT("Wait for the invasion to finish.")); return; }
    if (Op==1)
    {
        if (RunId || !DreamMidway::IsGame(Value)) { Reply(TEXT("Choose a booth.")); return; }
        StartMidway(S,Value);
        TArray<uint8> Bytes;
        if (!S.MidwayId || !EncodeMidway(S.Midway,Bytes))
        {
            S.MidwayId=0;
            S.Midway={};
            Reply(TEXT("Could not open this booth."));
            return;
        }
        PC->ClientMidwayState(S.MidwayId,0,FString(),Bytes);
        return;
    }
    if (RunId!=DreamTown::TodayBalance(S.Town)) { PushTown(S); Reply(TEXT("Balance updated. Try again.")); return; }
    const int32 Error=Op==4 ? DreamTown::MidwayUpgrade(S.Town,Value) : DreamTown::MidwayTrade(S.Town,Value);
    if (Error) { Reply(FString(UTF8_TO_TCHAR(DreamTown::Message(Error)))); return; }
    Persist(S);
    PushTown(S);
    Reply(Op==4 ? TEXT("Booth upgraded! Earn more tickets.") :
        (Value ? TEXT("Collected 5 donuts!") : TEXT("Collected $150!")));
}

void ADreamWorldMode::BotMidway(double Now)
{
    const auto* Config=GetDefault<UDreamSettings>();
    if (!Config->bEnableMidway || !Bots || Now<NextMidwayBot) return;
    NextMidwayBot=Now+FMath::Clamp(Config->MidwayBotSeconds,1,300);
    int32 Left=FMath::Clamp(Config->MidwayBotBatch,0,32);
    // Leave rivals available for ranked races and invasions on small hosts.
    if (!Left) return;
    int32 Free=FMath::Max(1,Bots/3);
    for (const auto& Item:Seats) if (Item.Value.bBot && Item.Value.MidwayId) --Free;
    Left=FMath::Min(Left,Free);
    for (int32 I=0;I<Bots && Left>0;++I)
    {
        auto* S=Seats.Find(MidwayCursor);
        MidwayCursor=MidwayCursor%Bots+1;
        if (!S || !S->bBot || S->Rival || S->RaidId || S->MidwayId || S->FamilyId || S->Wait>=0 || Now-S->LastMidway<90.0) continue;
        int32 Game=S->Run.id%3;
        for (int32 G=0;G<3;++G)
            if (S->Town.midPlays[G]<S->Town.midPlays[Game]) Game=G;
        if (DreamTown::StoryActive(S->Town) && DreamTown::QuestFor(S->Town).task==DreamTown::StoryTask::Booth)
            Game=DreamTown::QuestFor(S->Town).arg;
        StartMidway(*S,Game);
        if (S->MidwayId) { S->LastMidway=Now; --Left; }
    }
}

void ADreamWorldMode::TickMidway(float Dt)
{
    constexpr float Fixed=1.f/DreamMidway::Hz;
    MidwayTime+=FMath::Clamp(Dt,0.f,.5f);
    const int32 Rate=FMath::Clamp(GetDefault<UDreamSettings>()->MidwaySnapshotHz,5,DreamMidway::Hz);
    const auto* Config=GetDefault<UDreamSettings>();
    const int32 NightRate=Config->bEnableAfterDark ? FMath::Clamp(Config->NightSnapshotHz,5,AfterDark::Hz) : 0;
    while (MidwayTime>=Fixed)
    {
        MidwayTime-=Fixed;
        for (auto& PairItem:Seats)
        {
            auto& S=PairItem.Value;
            if (!S.MidwayId) continue;
            if (S.bNightOpen) { StepNight(S,NightRate); continue; }
            auto& Game=S.Midway;
            if (S.bBot)
            {
                const int32 Lane=DreamMidway::Bot(Game,55+S.Run.id%45);
                if (Lane>=0) DreamMidway::Act(Game,Lane);
            }
            DreamMidway::Step(Game);
            ADreamController* PC=S.Owner.Get();
            if (!DreamMidway::Ended(Game))
            {
                if (!PC || (Game.tick*Rate/DreamMidway::Hz)==((Game.tick-1)*Rate/DreamMidway::Hz)) continue;
                TArray<uint8> Bytes;
                if (EncodeMidway(Game,Bytes)) PC->ClientMidwayFrame(S.MidwayId,Bytes);
                continue;
            }
            const int32 FinishedId=S.MidwayId;
            S.MidwayId=0;
            DreamTown::TodayOpen(S.Town,SpringfieldClock::Day(),GetDefault<UDreamSettings>()->bEnableMidway);
            const int32 Reward=DreamTown::MidwayFinish(S.Town,Game.game,Game.score,DreamMidway::Stars(Game),Game.bestCombo);
            DreamTown::StoryPark(S.Town,Game.game,Game.score,Game.hits);
            if (S.bBot) { DreamTown::MidwayBotShop(S.Town,FMath::Rand()); continue; }
            Persist(S);
            if (!PC) continue;
            PushTown(S);
            MidwayScores(PC);
            TArray<uint8> Bytes;
            if (EncodeMidway(Game,Bytes)) PC->ClientMidwayState(FinishedId,Reward,FString(),Bytes);
            else PC->ClientMidwayState(0,0,TEXT("Round saved. Reopen the booth to see your record."),Bytes);
        }
    }
}

void ADreamWorldMode::StartNight(FDreamSeat& S,int32 Game)
{
    if (S.MidwayId || S.FamilyId || S.bFamilyOpen || S.Rival || S.RaidId || S.Wait>=0 ||
        !AfterDark::Begin(S.NightGame,Game,uint32(FMath::Rand()))) return;
    S.bNightOpen=true;
    S.LastNightSeq=0;
    S.MidwayId=NextMidwayId;
    NextMidwayId=NextMidwayId>=2000000000 ? 1 : NextMidwayId+1;
}

void ADreamWorldMode::NightOrder(FDreamSeat& S,int32 Op,int32 Value,int32 RunId)
{
    ADreamController* PC=S.Owner.Get();
    if (!PC || S.bBot) return;
    if (S.MidwayId)
    {
        if (!S.bNightOpen || RunId!=S.MidwayId) return;
        if (Op==13 && !Value)
        {
            S.NightToken=S.MidwayId;
            S.MidwayId=0;
            S.NightGame={};
            NightReply(PC,S.NightToken,TEXT("Round cancelled. Your records are safe."));
            return;
        }
        if (Op!=12 || Value<0 || Value>0x1fffffff || !GetDefault<UDreamSettings>()->bEnableAfterDark) return;
        const int32 Sequence=Value>>13;
        const int32 Seen=(Value>>2)&2047;
        auto& Game=S.NightGame;
        if (Sequence!=S.LastNightSeq+1 || Seen>Game.tick) return;
        S.LastNightSeq=Sequence;
        // Consume stale reliable inputs to preserve sequence continuity,
        // but never apply them to a later act or award retroactive points.
        if (Game.tick-Seen>12 || (Game.game==AfterDark::Marathon &&
            Seen/AfterDark::ActTicks!=AfterDark::Mode(Game))) return;
        AfterDark::Act(Game,Value&3);
        return;
    }
    if (Op==17 && S.bNightOpen && !Value && RunId==S.NightToken)
    {
        S.bMidwayOpen=S.bNightOpen=false;
        S.NightToken=0;
        S.NightGame={};
        return;
    }
    if (Op==10)
    {
        if (Value || RunId || S.bMidwayOpen || S.bNightOpen) return;
    }
    else if (Op!=11 || !S.bMidwayOpen || !S.bNightOpen || RunId<=0 || RunId!=S.NightToken) return;
    const auto Deny=[&](const FString& Reason)
    {
        S.bMidwayOpen=S.bNightOpen=false;
        S.NightToken=0;
        NightReply(PC,0,Reason);
    };
    const double Now=FPlatformTime::Seconds();
    double& Last=Op==10 ? S.LastNightOpen : S.LastNight;
    if (Now-Last<.10)
    {
        NightReply(PC,S.NightToken,TEXT("Try again in a moment."));
        return;
    }
    Last=Now;
    if (!GetDefault<UDreamSettings>()->bEnableAfterDark)
    { Deny(TEXT("This host has closed Springfield After Dark.")); return; }
    if (S.bFamilyOpen || S.FamilyId || !S.bInTown || S.Visiting || S.Rival || S.Wait>=0 || S.bPlanetOpen)
    { Deny(TEXT("Return home and leave the race queue first.")); return; }
    if (Op==10)
    {
        S.bMidwayOpen=S.bNightOpen=true;
        S.NightToken=NextMidwayId;
        NextMidwayId=NextMidwayId>=2000000000 ? 1 : NextMidwayId+1;
        MidwayScores(PC,true);
        NightReply(PC,S.NightToken,FString());
        return;
    }
    if (S.RaidId) { NightReply(PC,S.NightToken,TEXT("Wait for the invasion to finish.")); return; }
    if (!AfterDark::IsGame(Value)) { NightReply(PC,S.NightToken,TEXT("Choose an event.")); return; }
    StartNight(S,Value);
    TArray<uint8> Bytes;
    if (!S.MidwayId || !EncodeNight(S.NightGame,Bytes))
    {
        S.MidwayId=0;
        S.NightGame={};
        NightReply(PC,S.NightToken,TEXT("Could not start this event."));
        return;
    }
    PC->ClientMidwayState(S.MidwayId,0,FString(),Bytes);
}

void ADreamWorldMode::BotNight(double Now)
{
    const auto* Config=GetDefault<UDreamSettings>();
    if (!Config->bEnableAfterDark || !Bots || Now<NextNightBot) return;
    NextNightBot=Now+FMath::Clamp(Config->NightBotSeconds,1,300);
    int32 Left=FMath::Clamp(Config->NightBotBatch,0,32);
    if (!Left) return;
    // After Dark may fill at most half of the shared arcade allocation.
    // Reserve the rest for regular booths, races and neighbourhood play.
    int32 Free=FMath::Max(1,Bots/3), NightFree=FMath::Max(1,Bots/6);
    for (const auto& Item:Seats)
    {
        const auto& S=Item.Value;
        if (!S.bBot || !S.MidwayId) continue;
        --Free;
        if (S.bNightOpen) --NightFree;
    }
    Left=FMath::Min(Left,FMath::Min(Free,NightFree));
    for (int32 I=0;I<Bots && Left>0;++I)
    {
        auto* S=Seats.Find(NightCursor);
        NightCursor=NightCursor%Bots+1;
        if (!S || !S->bBot || S->Rival || S->RaidId || S->MidwayId || S->FamilyId ||
            S->bFamilyOpen || S->Wait>=0 || Now-S->LastNight<120.0 || Now-S->LastMidway<45.0) continue;
        int32 Game=S->Run.id%AfterDark::Games;
        for (int32 G=0;G<AfterDark::Games;++G)
            if (S->Town.nightPlays[G]<S->Town.nightPlays[Game]) Game=G;
        StartNight(*S,Game);
        if (S->MidwayId) { S->LastNight=Now; --Left; }
    }
}

void ADreamWorldMode::StepNight(FDreamSeat& S,int32 Rate)
{
    ADreamController* PC=S.Owner.Get();
    auto& Game=S.NightGame;
    if (!Rate || (!S.bBot && !PC))
    {
        S.MidwayId=S.NightToken=0;
        S.bMidwayOpen=S.bNightOpen=false;
        Game={};
        if (PC) NightReply(PC,0,TEXT("This host has closed Springfield After Dark."));
        return;
    }
    if (S.bBot)
    {
        const int32 Key=AfterDark::Bot(Game,55+S.Run.id%46);
        if (Key>=0) AfterDark::Act(Game,Key);
    }
    AfterDark::Step(Game);
    if (!AfterDark::Ended(Game))
    {
        if (!PC || (Game.tick*Rate/AfterDark::Hz)==((Game.tick-1)*Rate/AfterDark::Hz)) return;
        TArray<uint8> Bytes;
        if (EncodeNight(Game,Bytes)) PC->ClientMidwayFrame(S.MidwayId,Bytes);
        return;
    }
    const int32 FinishedId=S.MidwayId;
    S.MidwayId=0;
    const int32 Reward=DreamTown::NightFinish(S.Town,Game.game,Game.score);
    if (S.bBot) { S.bNightOpen=false; return; }
    S.NightToken=FinishedId;
    if (Reward>=0)
    {
        Persist(S);
        PushTown(S);
        MidwayScores(PC,true);
    }
    TArray<uint8> Bytes;
    if (Reward>=0 && EncodeNight(Game,Bytes))
        PC->ClientMidwayState(FinishedId,Reward,FString(),Bytes);
    else
    {
        S.bMidwayOpen=S.bNightOpen=false;
        S.NightToken=0;
        NightReply(PC,0,Reward<0 ? TEXT("Could not save this result. Your previous record was kept.") :
            TEXT("Round saved. Reopen After Dark to see your record."));
    }
}
