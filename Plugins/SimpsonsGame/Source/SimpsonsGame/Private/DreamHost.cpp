#include "DreamHost.h"
#include "DreamSettings.h"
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
        if (bTravelPending || bConfirmLeave || bShowRaid) return;
        if (!Opponent.IsEmpty())
        { Notice=TEXT("Finish the ranked race to return to Springfield."); return; }
        // Neither closing the atlas nor closing the ladder can launch a run.
        if (Value==0 || Value==Panel) Value=5;
        if (Value!=1 && Value!=2 && Value!=5) return;
        const int32 Previous=Panel;
        if (Previous!=Value) PlayCue(TEXT("Sfx_B00_23"));
        Panel=Value;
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
void ADreamController::GoHome()
{
    if (bReady) TogglePanel(5);
}
void ADreamController::ResumeAdventure()
{
    if (!bReady || Panel==0 || !bCanResume || bConfirmLeave || bTravelPending || !Opponent.IsEmpty()) return;
    bTravelPending=true;
    ServerSelect(-1);
}
void ADreamController::SelectLevel(int32 Level)
{
    if (!bReady || bTravelPending || bConfirmLeave || !Opponent.IsEmpty() || Level<0 || Level>=Dream::LevelCount) return;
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
        bShowPlanet=bPlanetPending=false;
        Panel=0;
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
void ADreamController::QueueBattle() { if (bReady) ServerQueue(); }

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
        }
        Sent=0; SinceSent=1.f;
        UpdateMusic(0);
        return;
    }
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
    bConfirmLeave=false; bQueued=false; MapTab=0; MapSelection=0;
    Notice=TEXT("Welcome to Springfield! Press L to explore the world map.");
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
void ADreamController::PlayCue(const FString& Cue)
{
    if (USoundBase* Sound=LoadCue(Cue))
        UGameplayStatics::PlaySound2D(this,Sound,GetDefault<UDreamSettings>()->EffectsVolume);
}
void ADreamController::UpdateMusic(int32 Level)
{
    if (Level>8 || Level < -1) return;
    const int32 Variation=(Level==4 ? FMath::Clamp(Self.aux,0,5) : Level==0 && Panel==0 && Self.hp<=2 ? 1 : 0);
    const int32 Key=Level+10*Variation;
    if (MusicLevel==Key) return;
    MusicLevel=Key;
    if (IsValid(Music)) Music->FadeOut(.18f,0);
    static const TCHAR* Tracks[] = {TEXT("Music_B04_01"),TEXT("Music_B03_00"),TEXT("Music_B00_01"),
        TEXT("Music_B02_00"),TEXT("Music_B02_00"),TEXT("Music_B01_00"),TEXT("Music_B01_08"),
        TEXT("Music_B01_08"),TEXT("Music_B00_00"),TEXT("Music_B00_00")};
    const FString Cue=Variation ? FString::Printf(TEXT("Music_B%02d_%02d"),Level==4?1:3,Variation)
                                : FString(Tracks[Level+1]);
    if (USoundBase* Track=LoadCue(Cue))
        Music=UGameplayStatics::SpawnSound2D(this,Track,GetDefault<UDreamSettings>()->MusicVolume);
}
