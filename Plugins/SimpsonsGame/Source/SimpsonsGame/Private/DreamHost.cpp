#include "DreamHost.h"
#include "DreamSettings.h"
#include "NxtSound.h"
#include "DreamStage.h"
#include "DreamUI.h"
#include "WorldMapUI.h"
#include "DreamWire.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Engine/GameViewportClient.h"
#include "Engine/NetDriver.h"
#include "GameFramework/GameSession.h"
#include "GameFramework/PlayerState.h"
#include "Components/AudioComponent.h"
#include "Sound/SoundBase.h"
#include "Kismet/GameplayStatics.h"
#include "DreamPackageCheck.h"
#include "Interfaces/IPv4/IPv4Address.h"
#include "Widgets/SWidget.h"
#include "TimerManager.h"

namespace
{
constexpr auto MenuMap = TEXT("/Game/Simpsons/Maps/MainMenu");
constexpr auto PlayMap = TEXT("/Game/Simpsons/Maps/DreamWorld");
}
FString DreamLevelName(int32 Id)
{
    return Id >= 0 && Id < 9 ? FString(UTF8_TO_TCHAR(Dream::Name(Id))) : FString(TEXT("Unknown"));
}
void UDreamInstance::Init()
{
    Super::Init();
    bTitleMotion=GetDefault<UDreamSettings>()->bAnimateMenu;
    if (GEngine)
    {
        GEngine->OnNetworkFailure().AddUObject(this, &UDreamInstance::OnFailure);
        GEngine->OnTravelFailure().AddUObject(this, &UDreamInstance::OnTravel);
    }
}
void UDreamInstance::ClearSecret()
{
    UDreamAccounts::Wipe(Secret);
    bOpeningHost = false;
    bRegister = false;
}
void UDreamInstance::Shutdown()
{
    ClearSecret();
    if (GEngine)
    {
        GEngine->OnNetworkFailure().RemoveAll(this);
        GEngine->OnTravelFailure().RemoveAll(this);
    }
    Super::Shutdown();
}
void UDreamInstance::OnFailure(UWorld* World, UNetDriver* Driver, ENetworkFailure::Type, const FString& Message)
{
    if (World && (World->GetGameInstance()!=this || World->GetNetMode()==NM_ListenServer)) return;
    if (LastError.IsEmpty()) LastError = Message.IsEmpty() ? TEXT("Could not reach the host.") : Message.Left(150);
    ClearSecret();
    if (auto* PC=Cast<ADreamController>(GetFirstLocalPlayerController()))
    {
        PC->bConnecting = false;
        PC->Notice = LastError;
    }
}
void UDreamInstance::OnTravel(UWorld* World, ETravelFailure::Type, const FString& Message)
{
    if (World && World->GetGameInstance()!=this) return;
    const FString Detail=Message.IsEmpty() ? FString(TEXT("Level travel failed.")) : Message.Left(120);
    const FString Reason=bOpeningHost
        ? FString(TEXT("Could not open DreamWorld. "))+Detail
        : FString(TEXT("Could not load the destination. "))+Detail;
    if (DreamPackageCheck::Active()) { DreamPackageCheck::Finish(false,Reason); return; }
    OnFailure(World,nullptr,ENetworkFailure::FailureReceived,Reason);
}
ADreamMenuMode::ADreamMenuMode()
{
    PlayerControllerClass = ADreamController::StaticClass();
    DefaultPawnClass = nullptr;
    HUDClass = nullptr;
    SpectatorClass = nullptr;
}
ADreamController::ADreamController()
{
    bAutoManageActiveCameraTarget = false;
}
void ADreamController::BeginPlay()
{
    Super::BeginPlay();
    if (!IsLocalController()) return;
    UDreamInstance* GI=Cast<UDreamInstance>(GetGameInstance());
    if (!GI)
    {
        Notice=TEXT("Game instance is misconfigured. Expected SimpsonsGame.DreamInstance.");
        if (DreamPackageCheck::Active()) DreamPackageCheck::Finish(false,Notice);
        else if (UGameViewportClient* View=GetWorld()->GetGameViewport())
        {
            bOnMenu=true;
            Screen=MakeDreamUI(this,true);
            View->AddViewportWidgetContent(Screen.ToSharedRef(),10);
            TogglePanel(4);
        }
        return;
    }
    ReturnDelay=FMath::Clamp(GetDefault<UDreamSettings>()->ReturnToTownSeconds,0,120);
    bOnMenu = !GetWorld()->GetMapName().EndsWith(TEXT("DreamWorld"));
    Panel = bOnMenu ? 4 : 3;
    bConnecting = !bOnMenu;
    ConnectingSince = FPlatformTime::Seconds();
    bSoundtrack=GI->bSoundtrack;
    bTitleMotion=GI->bTitleMotion;
    UserName = GI->LoginName;
    Notice = GI->LastError;
    GI->LastError.Reset();
    // The packaged check goes through the same Connect and OpenLevel path.
    // WorldMode performs the isolated account round-trip after travel.
    if (DreamPackageCheck::Active())
    {
        if (!bOnMenu)
        {
            if (!GetWorld()->GetAuthGameMode<ADreamWorldMode>())
                DreamPackageCheck::Finish(false,TEXT("DreamWorld is missing its DreamWorldMode override."));
            return;
        }
        if (!GetWorld()->GetMapName().EndsWith(TEXT("MainMenu")) ||
            !GetWorld()->GetAuthGameMode<ADreamMenuMode>() || GI->bOpeningHost || !Notice.IsEmpty())
        {
            DreamPackageCheck::Finish(false,Notice.IsEmpty() ?
                FString(TEXT("Expected MainMenu with DreamMenuMode before travel.")) : Notice);
            return;
        }
        GetWorldTimerManager().SetTimerForNextTick(FTimerDelegate::CreateWeakLambda(this,[this]()
        {
            Connect(true,true,TEXT("BuildCheck"),FGuid::NewGuid().ToString());
            if (!bConnecting) DreamPackageCheck::Finish(false,Notice);
        }));
        return;
    }
    if (UGameViewportClient* View=GetWorld()->GetGameViewport())
    {
        Screen=MakeDreamUI(this,bOnMenu);
        View->AddViewportWidgetContent(Screen.ToSharedRef(),10);
    }
    TogglePanel(Panel);
    if (bOnMenu)
    {
        GI->ClearSecret();
        UpdateMusic(-1);
        return;
    }
    Stage=GetWorld()->SpawnActor<ADreamStage>();
    if (Stage) SetViewTarget(Stage);
    // Wait until the client's controller channel and the host's StartPlay are ready.
    GetWorldTimerManager().SetTimerForNextTick(FTimerDelegate::CreateWeakLambda(this,[this]()
    {
        UDreamInstance* Pending=Cast<UDreamInstance>(GetGameInstance());
        if (!Pending || Pending->Secret.IsEmpty())
        {
            if (const auto* Mode=GetWorld()->GetAuthGameMode<ADreamWorldMode>(); Mode && !Mode->BootError.IsEmpty())
            { Reject(Mode->BootError); return; }
            if (Pending && !Pending->LastError.IsEmpty()) { Reject(Pending->LastError); return; }
            Reject(TEXT("Use the main menu to sign in."));
            return;
        }
        ServerBeginLogin(Pending->LoginName, Pending->bRegister);
    }));
}
void ADreamController::EndPlay(const EEndPlayReason::Type Reason)
{
    if (Screen.IsValid())
    {
        if (GetWorld() && GetWorld()->GetGameViewport())
            GetWorld()->GetGameViewport()->RemoveViewportWidgetContent(Screen.ToSharedRef());
        Screen.Reset();
    }
    if (IsValid(Music)) Music->Stop();
    if (IsValid(Stage)) Stage->Destroy();
    Super::EndPlay(Reason);
}
void ADreamController::Connect(bool bHost, bool bCreate, const FString& Name, const FString& Password)
{
    if (!bOnMenu || bConnecting || !IsLocalController()) return;
    UDreamInstance* GI=Cast<UDreamInstance>(GetGameInstance());
    const auto* Settings=GetDefault<UDreamSettings>();
    FIPv4Address IP;
    if (!GI)
    { Notice=TEXT("Game instance is misconfigured. Expected SimpsonsGame.DreamInstance."); return; }
    // A cooked map can live entirely in IoStore. Let UE resolve the long
    // package name during travel. A remote join needs only the configured endpoint.
    if (!FIPv4Address::Parse(Settings->ServerAddress,IP) || Settings->Port<1 || Settings->Port>65535)
    { Notice=TEXT("Check the server IPv4 address and UDP port in Project Settings."); return; }
    if (!UDreamAccounts::ValidName(Name) || Password.Len()<8 || Password.Len()>128)
    { Notice=TEXT("Check your account name and password length."); return; }
    GI->ClearSecret();
    GI->LastError.Reset();
    GI->LoginName=Name.ToLower();
    GI->Secret=Password;
    GI->bRegister=bCreate;
    GI->bOpeningHost=bHost;
    bConnecting=true;
    ConnectingSince=FPlatformTime::Seconds();
    Notice=bHost ? TEXT("Opening Springfield…") : TEXT("Connecting to the host…");
    if (bHost)
        UGameplayStatics::OpenLevel(this,FName(PlayMap),true);
    else
        ClientTravel(FString::Printf(TEXT("%s:%d"),*IP.ToString(),Settings->Port),TRAVEL_Absolute);
}
void ADreamController::Leave()
{
    if (bLeaving) return;
    bLeaving=true;
    if (HasAuthority())
        if (auto* GM=GetWorld()->GetAuthGameMode<ADreamWorldMode>()) GM->SaveAll();
    if (auto* GI=Cast<UDreamInstance>(GetGameInstance())) GI->ClearSecret();
    UGameplayStatics::OpenLevel(this,FName(MenuMap),true);
}
void ADreamController::Reject(const FString& Reason)
{
    if (auto* GI=Cast<UDreamInstance>(GetGameInstance())) GI->LastError=Reason;
    Leave();
}
void ADreamController::TogglePanel(int32 Value)
{
    if (bReady)
    {
        if (bTravelPending || bConfirmLeave || bShowRaid || bShowMidway || bShowFamily) return;
        if (!Opponent.IsEmpty())
        { Notice=TEXT("Finish the ranked race to return to Springfield."); return; }
        // Neither closing the atlas nor closing the ladder can launch a run.
        if (Value==0 || Value==Panel) Value=5;
        if (Value!=1 && Value!=2 && Value!=5) return;
        const int32 Previous=Panel;
        if (Previous!=Value) PlayCue(TEXT("Sfx_B00_23"));
        Panel=Value;
        if (Panel!=5) { ShowQuestJournal(false); ShowTownShop(false); ShowCrewGuide(false); }
        bConfirmLeave=false;
        MapNotice.Reset();
        if (Previous==0)
        {
            // Freeze the display locally while the reliable host update is in flight.
            bTravelPending=true;
            bTownReady=false;
            bCanResume=false;
            ResultSeconds=0.f;
            MapSelection=Self.level; MapTab=0;
            RivalId=0; RivalName.Reset(); SelectedPlot=-1;
            TargetPage=0; TargetPages=1; TownTargets.Reset(); TownNotice.Reset();
            ServerTownView(0);
        }
        else if (RivalId) ServerTownView(0);
        if (Panel==2) RefreshLadder();
    }
    else Panel=Value;
    bShowMouseCursor=true;
    SetInputMode(FInputModeGameAndUI().SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock).SetHideCursorDuringCapture(false));
}
void ADreamController::ShowCrewGuide(bool bOpen)
{
    if (bOpen && (!bReady || Panel!=5 || !bTownReady || bConfirmLeave || bTravelPending ||
        bShowRaid || bShowPlanet || bShowMidway || bShowFamily || !Opponent.IsEmpty())) return;
    bShowCrewGuide=bOpen;
    if (!bOpen) return;
    bShowToday=bNewsWasOpen=false;
    ShowQuestJournal(false);
    ShowTownShop(false);
    CrewRequest=-1;
    if (!DreamTown::IsRole(CrewPage)) CrewPage=3;
    if (RivalId) VisitTown(0);
    PlayCue(TEXT("NXT_Switch"));
}
void ADreamController::ShowTownShop(bool bOpen)
{
    if (bOpen && (!bReady || Panel!=5 || !bTownReady || bConfirmLeave || bTravelPending ||
        bShowRaid || bShowPlanet || bShowMidway || bShowFamily || !Opponent.IsEmpty())) return;
    if (bOpen)
    {
        bShowCrewGuide=false;
        ShopSession=(ShopSession+1)%1000000;
    }
    bShowShop=bOpen;
    if (bOpen)
    {
        ShowQuestJournal(false);
        bShowToday=bNewsWasOpen=false;
        TownNotice.Reset();
        if (RivalId) VisitTown(0);
        PlayCue(TEXT("NXT_Switch"));
    }
}
void ADreamController::ShowQuestJournal(bool bOpen)
{
    if (bOpen && (!bReady || Panel!=5 || !bTownReady || bConfirmLeave || bTravelPending ||
        bShowRaid || bShowPlanet || bShowMidway || bShowFamily || !Opponent.IsEmpty())) return;
    if (bOpen) bShowCrewGuide=false;
    bShowQuests=bOpen;
    QuestPendingAction=-1;
    if (bOpen)
    {
        ShowTownShop(false);
        bShowToday=bNewsWasOpen=false;
        QuestSelection=FMath::Clamp(Town.questStep,1,DreamTown::QuestCount);
        PlayCue(TEXT("NXT_Switch"));
    }
}
void ADreamController::FollowQuest(int32 Destination)
{
    if (!bShowQuests) return;
    if (Destination<0) { ShowQuestJournal(false); return; }
    if (!bReady || Panel!=5 || !bTownReady || bTravelPending || bConfirmLeave ||
        bShowRaid || bShowPlanet || bShowMidway || bShowFamily || !Opponent.IsEmpty()) return;
    const int32 Step=Town.questStep;
    if (Step>DreamTown::QuestCount || QuestSelection!=FMath::Max(1,Step)) return;
    if (!Step)
    {
        if (Destination!=0) return;
        // Both requests share the same reliable controller channel.
        if (RivalId) VisitTown(0);
        ServerStartStory();
        return;
    }
    const auto& Mission=DreamTown::QuestFor(Town);
    if (Destination!=Mission.destination) return;
    const int32 Focus=Mission.arg;
    ShowQuestJournal(false);
    switch (Destination)
    {
        case 4:
            MapTab=0;
            MapSelection=Focus>=0 && Focus<Dream::LevelCount && (Self.unlocks & (1<<Focus)) ? Focus : 0;
            TogglePanel(1);
            break;
        case 5:
            OpenMidway();
            if (bShowMidway && DreamMidway::IsGame(Focus)) MidwaySelection=Focus;
            break;
        case 6:
            OpenFamily();
            if (bShowFamily && DreamTown::FamilyUnlocked(Town,Focus)) FamilySelection=Focus;
            break;
        case 9: OpenPlanet(); break;
        case 10: bShowToday=true; break;
        default:
            // A selected lot or crew tab belongs to the town widget. Wait
            // for the home snapshot before pointing at the owner's buildings.
            QuestPendingAction=Step;
            if (RivalId) VisitTown(0);
            break;
    }
}
void ADreamController::GoHome()
{
    if (bReady) TogglePanel(5);
}
void ADreamController::ResumeAdventure()
{
    if (!bReady || Panel==0 || !bCanResume || bShowFamily || bShowNight || bConfirmLeave || bTravelPending || !Opponent.IsEmpty()) return;
    bTravelPending=true;
    ServerSelect(-1);
}
void ADreamController::SelectLevel(int32 Level)
{
    if (!bReady || bTravelPending || bConfirmLeave || bShowFamily || bShowNight || !Opponent.IsEmpty() || Level<0 || Level>=Dream::LevelCount) return;
    bTravelPending=true;
    MapNotice.Reset();
    ServerSelect(Level);
}
void ADreamController::ClientRoute_Implementation(const TArray<uint8>& Bytes,bool bPlaying,bool bResumeAvailable,bool bReplay,const FString& Message)
{
    if (!bReady) return;
    bTravelPending=false;
    DreamWire::Reader Reader{Bytes.GetData(),Bytes.Num()};
    Dream::Runner State{};
    DreamWire::Ghost Others[DreamWire::MaxGhosts];
    int32 Count=0;
    if (!Reader.Unpack(State,Others,Count) || Count!=0)
    {
        Reject(TEXT("Could not load your adventure. Please reconnect to the host."));
        return;
    }
    Self=State;
    Nearby.Reset();
    bReplayAllowed=bReplay;
    bCanResume=!bPlaying && bResumeAvailable;
    bConfirmLeave=false;
    ResultSeconds=0.f;
    if (bPlaying)
    {
        ShowQuestJournal(false);
        ShowTownShop(false);
        bShowMidway=bMidwayBusy=false; MidwayRun=0;
        bShowNight=bNightBusy=bNightConfirm=false; NightRun=NightToken=0; NightGame={};
        bShowFamily=false; ResetFamilyRun();
        bShowPlanet=bPlanetPending=false;
        Panel=0;
        PlayCue(TEXT("NXT_Adventure"));
        bTownReady=false; bQueued=false;
        RivalId=0; RivalName.Reset(); SelectedPlot=-1;
        Sent=0; SinceSent=1.f;
    }
    else
    {
        if (Panel!=1 && Panel!=2) Panel=5;
        if (!bTownReady) { MapSelection=Self.level; MapTab=0; }
    }
    MapNotice=Message;
    if (!Message.IsEmpty()) { Notice=Message; TownNotice=Message; }
}
void ADreamController::RefreshLadder() { if (bReady) ServerBoard(); }
void ADreamController::QueueBattle() { if (bReady && !bShowFamily && !bShowNight) ServerQueue(); }

void ADreamController::PlayerTick(float Dt)
{
    Super::PlayerTick(Dt);
    if (!IsLocalController() || bLeaving) return;
    if (!bReady)
    {
        if (bConnecting && FPlatformTime::Seconds()-ConnectingSince>35)
        {
            if (!bOnMenu) Reject(TEXT("Sign-in timed out."));
            else
            {
                bConnecting=false;
                if (auto* GI=Cast<UDreamInstance>(GetGameInstance())) GI->ClearSecret();
                Notice=TEXT("Connection timed out.");
            }
        }
        return;
    }
    const bool bCanWatch=Panel==5 && !bShowRaid && !bShowPlanet && !bShowMidway && !bShowFamily &&
        !bConfirmLeave && !bTravelPending && bTownReady;
    if (!bCanWatch)
    {
        bShowCrewGuide=false;
        bShowToday=false;
        if (bShowQuests) ShowQuestJournal(false);
        if (bShowShop) ShowTownShop(false);
    }
    else if (WasInputKeyJustPressed(EKeys::C))
    {
        ShowCrewGuide(!bShowCrewGuide);
        return;
    }
    else if (bShowCrewGuide)
    {
        if (WasInputKeyJustPressed(EKeys::Escape) || WasInputKeyJustPressed(EKeys::T)) ShowCrewGuide(false);
        else if (WasInputKeyJustPressed(EKeys::B)) ShowTownShop(true);
        else if (WasInputKeyJustPressed(EKeys::V) && bRaidDefender && RaidId)
        { ShowCrewGuide(false); WatchRaid(); }
        else if (WasInputKeyJustPressed(EKeys::Left)) CrewPage=(CrewPage+DreamTown::Roles-1)%DreamTown::Roles;
        else if (WasInputKeyJustPressed(EKeys::Right)) CrewPage=(CrewPage+1)%DreamTown::Roles;
        else if (WasInputKeyJustPressed(EKeys::Enter) && !RivalId)
        { CrewRequest=CrewPage; ShowCrewGuide(false); }
        Sent=0; SinceSent=1.f;
        UpdateMusic(0);
        return;
    }
    else if (WasInputKeyJustPressed(EKeys::B))
    {
        ShowTownShop(!bShowShop);
        return;
    }
    else if (WasInputKeyJustPressed(EKeys::Q))
    {
        ShowQuestJournal(!bShowQuests);
        return;
    }
    else if (WasInputKeyJustPressed(EKeys::N))
    {
        if (bShowQuests) ShowQuestJournal(false);
        if (bShowShop) ShowTownShop(false);
        bShowToday=!bShowToday;
    }
    else if (bShowShop)
    {
        if (WasInputKeyJustPressed(EKeys::Escape) || WasInputKeyJustPressed(EKeys::T))
            ShowTownShop(false);
        else if (WasInputKeyJustPressed(EKeys::V) && bRaidDefender && RaidId)
        {
            ShowTownShop(false);
            WatchRaid();
        }
        Sent=0; SinceSent=1.f;
        UpdateMusic(0);
        return;
    }
    else if (bShowQuests)
    {
        // Keep the journal modal. Its arrow keys must never change the dreams
        // tab, and Enter must never launch a second activity behind the page.
        if (WasInputKeyJustPressed(EKeys::Escape) || WasInputKeyJustPressed(EKeys::T))
            ShowQuestJournal(false);
        else if (WasInputKeyJustPressed(EKeys::V) && bRaidDefender && RaidId)
        {
            ShowQuestJournal(false);
            WatchRaid();
        }
        else if (WasInputKeyJustPressed(EKeys::Left) || WasInputKeyJustPressed(EKeys::Right))
        {
            const int32 Shift=WasInputKeyJustPressed(EKeys::Left) ? -1 : 1;
            QuestSelection=1+(QuestSelection-1+Shift+DreamTown::QuestCount)%DreamTown::QuestCount;
            QuestPendingAction=-1;
            PlayCue(TEXT("NXT_Switch"));
        }
        else if (WasInputKeyJustPressed(EKeys::Enter))
        {
            if (Town.questStep>DreamTown::QuestCount) ShowQuestJournal(false);
            else if (QuestSelection!=FMath::Max(1,Town.questStep)) QuestSelection=FMath::Max(1,Town.questStep);
            else FollowQuest(Town.questStep ? DreamTown::QuestFor(Town).destination : 0);
        }
        Sent=0; SinceSent=1.f;
        UpdateMusic(0);
        return;
    }
    else if (bShowToday && (WasInputKeyJustPressed(EKeys::Escape) || WasInputKeyJustPressed(EKeys::T)))
    {
        bShowToday=false;
        bNewsWasOpen=false;
        return;
    }
    if (bShowToday && !bNewsWasOpen) PlayCue(TEXT("NXT_News"));
    if (bShowMidway && !bShowNight && !bParkWasOpen) PlayCue(TEXT("NXT_Park"));
    bNewsWasOpen=bShowToday;
    bParkWasOpen=bShowMidway;
    if (bShowRaid)
    {
        if (WasInputKeyJustPressed(EKeys::Escape))
        {
            if (bRaidDefender || DreamRaid::Ended(Raid)) CloseRaid();
            else bConfirmRetreat=!bConfirmRetreat;
        }
        else if (!bConfirmRetreat && !bRaidDefender && DreamRaid::Active(Raid))
        {
            if (WasInputKeyJustPressed(EKeys::One)) RaidRole=0;
            else if (WasInputKeyJustPressed(EKeys::Two)) RaidRole=1;
            else if (WasInputKeyJustPressed(EKeys::Three)) RaidRole=2;
            else if (WasInputKeyJustPressed(EKeys::Four)) RaidRole=3;
            else if (WasInputKeyJustPressed(EKeys::Five)) RaidRole=4;
            else if (WasInputKeyJustPressed(EKeys::Six)) RaidRole=5;
            else if (WasInputKeyJustPressed(EKeys::Seven)) RaidRole=6;
            else if (WasInputKeyJustPressed(EKeys::Eight)) RaidRole=7;
            else if (WasInputKeyJustPressed(EKeys::Nine)) RaidRole=8;
            else if (WasInputKeyJustPressed(EKeys::Zero)) RaidRole=9;
        }
        Sent=0; SinceSent=1.f;
        UpdateMusic(0);
        return;
    }
    if (bShowFamily)
    {
        TickFamilyInput(Dt);
        Sent=0; SinceSent=1.f;
        UpdateMusic(FamilyRun ? 1+FamilySelection%8 : 0);
        return;
    }
    if (WasInputKeyJustPressed(EKeys::F) && Panel==5 && !bShowPlanet && !bShowMidway)
    { OpenFamily(); if (bShowFamily) return; }
    if (bShowMidway)
    {
        TickMidwayInput();
        Sent=0; SinceSent=1.f;
        UpdateMusic(MidwayRun ? 7 : 0);
        return;
    }
    if (WasInputKeyJustPressed(EKeys::Y) && Panel==5 && !bShowPlanet) { OpenNight(); if (bShowNight) return; }
    if (WasInputKeyJustPressed(EKeys::K) && Panel==5 && !bShowPlanet) { OpenMidway(); if (bShowMidway) return; }
    if (WasInputKeyJustPressed(EKeys::V) && bRaidDefender && RaidId)
    {
        WatchRaid();
        if (bShowRaid) return;
    }
    if (bShowPlanet)
    {
        TickPlanetInput(Dt);
        Sent=0; SinceSent=1.f;
        UpdateMusic(0);
        return;
    }
    if (WasInputKeyJustPressed(EKeys::P)) { OpenPlanet(); if (bShowPlanet) return; }
    if (Panel==5 && bConfirmLeave)
    {
        if (WasInputKeyJustPressed(EKeys::Escape)) bConfirmLeave=false;
        return;
    }
    if (WasInputKeyJustPressed(EKeys::T)) GoHome();
    else if (WasInputKeyJustPressed(EKeys::L)) TogglePanel(1);
    else if (WasInputKeyJustPressed(EKeys::Tab)) TogglePanel(2);
    else if (WasInputKeyJustPressed(EKeys::Escape)) GoHome();
    if (Panel==1 && !bTravelPending) HandleWorldMapInput(this);
    else bReelGallery=false;
    if (Panel!=0)
    {
        Sent=0;
        SinceSent=1.f;
        UpdateMusic(0);
        return;
    }
    if (Self.outcome && Opponent.IsEmpty())
    {
        ResultSeconds+=Dt;
        const bool bRetry=bReplayAllowed || Self.level==0 || !(Self.pages & (1<<(Self.level-1)));
        if (bRetry && WasInputKeyJustPressed(EKeys::R)) SelectLevel(Self.level);
        else if (WasInputKeyJustPressed(EKeys::Enter) || (ReturnDelay>0 && ResultSeconds>=ReturnDelay)) GoHome();
        if (Panel!=0) return;
    }
    else ResultSeconds=0.f;
    uint8 Bits=0;
    if (!Panel)
    {
        if (IsInputKeyDown(EKeys::A) || IsInputKeyDown(EKeys::Left)) Bits|=1;
        if (IsInputKeyDown(EKeys::D) || IsInputKeyDown(EKeys::Right)) Bits|=2;
        if (IsInputKeyDown(EKeys::W) || IsInputKeyDown(EKeys::Up)) Bits|=4;
        if (IsInputKeyDown(EKeys::S) || IsInputKeyDown(EKeys::Down)) Bits|=8;
        if (IsInputKeyDown(EKeys::SpaceBar) || WasInputKeyJustPressed(EKeys::SpaceBar)) Bits|=16;
        if (IsInputKeyDown(EKeys::J) || WasInputKeyJustPressed(EKeys::J)) Bits|=32;
    }
    SinceSent+=Dt;
    if (Sent!=Bits || SinceSent>=0.10f)
    {
        Sent=Bits; SinceSent=0; ServerMoveDream(Bits);
    }
    if (IsValid(Stage)) Stage->Present(Self, Nearby, Dt);
    UpdateMusic(Self.level);
}
void ADreamController::ClientMessageDream_Implementation(const FString& Message, bool bDisconnect)
{
    if (bDisconnect) { Reject(Message); return; }
    Notice=Message;
    if (bShowRaid) RaidNotice=Message;
}
void ADreamController::ClientBoard_Implementation(const TArray<FString>& Rows) { Ladder=Rows; }
void ADreamController::ClientCensus_Implementation(const TArray<int32>& Counts) { BotCounts=Counts; }
void ADreamController::ClientMatch_Implementation(const FString& Rival,bool bWaiting,const FString& Message)
{
    const bool bWasRacing=!Opponent.IsEmpty();
    Opponent=Rival; bQueued=bWaiting; Notice=Message;
    if (!Rival.IsEmpty())
    {
        // The player may be reading a previous defence report while queued.
        ShowQuestJournal(false);
        ShowTownShop(false);
        bShowMidway=bMidwayBusy=false; MidwayRun=0;
        bShowNight=bNightBusy=bNightConfirm=false; NightRun=NightToken=0; NightGame={};
        bShowFamily=false; ResetFamilyRun();
        bShowRaid=false; bConfirmRetreat=false; bShowPlanet=false; bPlanetPending=false;
        // A pending launch and a match can cross on the way to the host.
        Panel=0; bTravelPending=false; bConfirmLeave=false; bTownReady=false;
        RivalId=0; RivalName.Reset(); SelectedPlot=-1;
        bCanResume=false; ResultSeconds=0.f; Sent=0; SinceSent=1.f;
        Nearby.Reset();
    }
    else if (bWasRacing)
    {
        TownNotice=Message;
        bTravelPending=false;
    }
}
void ADreamController::ClientSignedIn_Implementation(const FString& Name)
{
    bReady=true; bConnecting=false; UserName=Name;
    // The host opens this seat in Springfield and delivers route + town in order.
    Panel=5; bTownReady=false; bTravelPending=true; bCanResume=false;
    bConfirmLeave=false; bQueued=false; bReelGallery=false; MapTab=0; MapSelection=0;
    ShowQuestJournal(false);
    ShowTownShop(false);
    Notice=TEXT("Press Q for Springfield Stories or N for Channel 6.");
    PlayCue(TEXT("NXT_Welcome"));
}
void ADreamController::ClientChallenge_Implementation(const FString& Name,const FString& Salt,const FString& Nonce,bool bCreate)
{
    UDreamInstance* GI=Cast<UDreamInstance>(GetGameInstance());
    FString Proof,Verifier;
    const bool OK=GI && !bReady && GI->LoginName==Name && GI->bRegister==bCreate &&
        UDreamAccounts::MakeProof(Name,GI->Secret,bCreate,Salt,Nonce,Proof,Verifier);
    if (GI) GI->ClearSecret();
    if (!OK) { Reject(TEXT("Unable to complete sign-in.")); return; }
    ServerCompleteLogin(Proof,Verifier);
    UDreamAccounts::Wipe(Proof);
    UDreamAccounts::Wipe(Verifier);
}
USoundBase* ADreamController::LoadCue(const FString& Cue)
{
    if (const auto* Cached=Sounds.Find(Cue)) return Cached->Get();
    FString Path=FString::Printf(TEXT("/Game/Simpsons/Audio/%s.%s"),*Cue,*Cue);
    USoundBase* Sound=LoadObject<USoundBase>(nullptr,*Path,nullptr,LOAD_NoWarn);
    Sounds.Add(Cue,Sound);
    return Sound;
}
void ADreamController::MenuSound(bool bConfirm)
{
    PlayCue(bConfirm ? TEXT("NXT_Confirm") : TEXT("NXT_Switch"));
}
void ADreamController::TogglePresentation(bool bMusic)
{
    if(!bOnMenu || bConnecting) return;
    if(bMusic)
    {
        bSoundtrack=!bSoundtrack;
        if(IsValid(Music)) Music->Stop();
        Music=nullptr;
        MusicLevel=-100;
        if(bSoundtrack) UpdateMusic(-1);
    }
    else bTitleMotion=!bTitleMotion;
    if(auto* GI=Cast<UDreamInstance>(GetGameInstance()))
    {
        GI->bSoundtrack=bSoundtrack;
        GI->bTitleMotion=bTitleMotion;
    }
    MenuSound(false);
}
void ADreamController::PlayCue(const FString& Cue)
{
    const auto* Settings=GetDefault<UDreamSettings>();
    const auto* Entry=NxtSound::Resolve(TCHAR_TO_UTF8(*Cue));
    USoundBase* Sound=nullptr;
    float Gain=Settings->EffectsVolume;
    if (Entry && Settings->bUseBroadcastAudio)
    {
        Sound=LoadCue(UTF8_TO_TCHAR(Entry->recording));
        if (Sound && Entry->speech) Gain=Settings->VoiceVolume;
    }
    if (!Sound)
    {
        if (Entry && !Entry->fallback[0]) return;
        Sound=Entry ? LoadCue(UTF8_TO_TCHAR(Entry->fallback)) : LoadCue(Cue);
    }
    if (Sound && Gain>0) UGameplayStatics::PlaySound2D(this,Sound,FMath::Clamp(Gain,0.f,1.f));
}
void ADreamController::UpdateMusic(int32 Level)
{
    if (!bSoundtrack || Level>8 || Level < -1) return;
    const auto* Settings=GetDefault<UDreamSettings>();
    const int32 Theme=Settings->bUseBroadcastAudio && !(Level==-1 && Settings->bClassicMenuMusic) ?
        NxtSound::Theme(Level,Panel!=0 && !FamilyRun,bShowMidway) : -1;
    const int32 Variation=(Level==4 ? FMath::Clamp(Self.aux,0,5) : Level==0 && Panel==0 && Self.hp<=2 ? 1 : 0);
    // Keep the lobby loop distinct from the performance track. A new
    // round restarts its downbeat once, including retries without a tick.
    const bool bPerforming=bShowNight && AfterDark::Active(NightGame);
    const int32 Key=bShowNight ? (bPerforming ? -12 : -11) : Level+10*Variation+100*(Theme+1);
    if (MusicLevel==Key) return;
    MusicLevel=Key;
    if (IsValid(Music)) Music->FadeOut(.18f,0);
    static const TCHAR* Tracks[] = {TEXT("Music_B04_01"),TEXT("Music_B03_00"),TEXT("Music_B00_01"),
        TEXT("Music_B02_00"),TEXT("Music_B02_00"),TEXT("Music_B01_00"),TEXT("Music_B01_08"),
        TEXT("Music_B01_08"),TEXT("Music_B00_00"),TEXT("Music_B00_00")};
    const FString Cue=Variation ? FString::Printf(TEXT("Music_B%02d_%02d"),Level==4?1:3,Variation)
                                : FString(Tracks[Level+1]);
    USoundBase* Track=bShowNight ? LoadCue(bPerforming ? TEXT("Night_Jazz") : TEXT("Night_Theme")) : nullptr;
    if (!Track && Theme>=0) Track=LoadCue(UTF8_TO_TCHAR(NxtSound::Themes[Theme]));
    if (!Track && Level==-1 && !Settings->bClassicMenuMusic) Track=LoadCue(TEXT("NXT_Menu"));
    if (!Track) Track=LoadCue(Cue);
    Music=nullptr;
    if (Track) Music=UGameplayStatics::SpawnSound2D(this,Track,FMath::Clamp(Settings->MusicVolume,0.f,1.f));
}
