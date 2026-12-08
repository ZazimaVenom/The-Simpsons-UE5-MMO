#pragma once

#include "CoreMinimal.h"
#include "Engine/GameInstance.h"
#include "Engine/EngineBaseTypes.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/PlayerController.h"
#include "DreamAccounts.h"
#include "DreamSim.h"
#include "DreamTown.h"
#include "DreamRaid.h"
#include "DreamPlanet.h"
#include "DreamMidway.h"
#include "NightSim.h"
#include "FamilyWire.h"
#include "DreamHost.generated.h"

class SWidget;
class ADreamStage;
class UAudioComponent;
class USoundBase;
class UNetDriver;
class ADreamWorldMode;

SIMPSONSGAME_API FString DreamLevelName(int32 Id);

UCLASS()
class SIMPSONSGAME_API UDreamInstance : public UGameInstance
{
    GENERATED_BODY()
public:
    virtual void Init() override;
    virtual void Shutdown() override;
    void ClearSecret();
    FString LoginName, Secret, LastError;
    bool bRegister = false;
    bool bOpeningHost = false;
    bool bSoundtrack=true, bTitleMotion=true;
private:
    void OnFailure(UWorld* World, UNetDriver* Driver, ENetworkFailure::Type Failure, const FString& Message);
    void OnTravel(UWorld* World, ETravelFailure::Type Failure, const FString& Message);
};

UCLASS()
class SIMPSONSGAME_API ADreamMenuMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    ADreamMenuMode();
};

USTRUCT()
struct FTownTarget
{
    GENERATED_BODY()
    UPROPERTY() int32 Id=0;
    UPROPERTY() FString Name;
    UPROPERTY() int32 RP=0;
    UPROPERTY() int32 Shield=0;
    UPROPERTY() int32 Defence=0;
    UPROPERTY() bool bBot=false;
};

// Positive keys identify permanent home slots. Negative keys are outposts.
// Only public markers in the requested neighbourhood are sent to this viewer.
USTRUCT()
struct FPlanetNode
{
    GENERATED_BODY()
    UPROPERTY() int32 Key=0;
    UPROPERTY() int32 Owner=0;
    UPROPERTY() int32 Shield=0;
    UPROPERTY() int32 RP=0;
    UPROPERTY() int32 Version=1;
    UPROPERTY() int32 Level=1;
    UPROPERTY() FString Name;
    UPROPERTY() bool bBot=false;
    UPROPERTY() bool bOnline=false;
    UPROPERTY() bool bBusy=false;
    UPROPERTY() bool bReach=false;
};

struct FDreamGhost
{
    int32 Id = 0;
    float X = 0, Y = 0;
    bool bBot = false, bOpponent = false, bLeft = false;
};

UCLASS()
class SIMPSONSGAME_API ADreamController : public APlayerController
{
    GENERATED_BODY()
public:
    ADreamController();
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    virtual void PlayerTick(float DeltaSeconds) override;

    void Connect(bool bHost, bool bCreate, const FString& Name, const FString& Password);
    // Local presentation options last until the game process exits.
    void TogglePresentation(bool bMusic);
    void MenuSound(bool bConfirm);
    bool bSoundtrack=true, bTitleMotion=true;
    bool bShowToday=false, bNewsWasOpen=false, bParkWasOpen=false;
    // Local journal state. Keyboard navigation queues only the selected page.
    // The host owns all mission objectives, progress and rewards.
    void ShowTownShop(bool bOpen);
    bool bShowShop=false;
    int32 ShopSession=0;
    void ShowCrewGuide(bool bOpen);
    bool bShowCrewGuide=false;
    int32 CrewRequest=-1, CrewPage=3;
    void ShowQuestJournal(bool bOpen);
    void FollowQuest(int32 Destination);
    bool bShowQuests=false;
    int32 QuestSelection=1, QuestPendingAction=-1;
    void GoHome();
    void ResumeAdventure();
    void SelectLevel(int32 Level);
    void QueueBattle();
    void Leave();
    void TogglePanel(int32 Value);
    void RefreshLadder();
    void Reject(const FString& Reason);
    void TownAct(int32 Op,int32 Plot,int32 Arg);
    void VisitTown(int32 Id);
    void BrowseTowns(int32 Page);

    void OpenFamily();
    void CloseFamily();
    void FamilyCommand(int32 Op,int32 Value=0);
    void TickFamilyInput(float Dt);
    bool bShowFamily=false, bFamilyBusy=false, bFamilyConfirm=false;
    int32 FamilySelection=0, FamilyHero=0, FamilyRun=0, FamilyEarned=0, FamilyPreviousStars=0;
    FamilySim::State Family{};
    TArray<FamilyWire::Ghost> FamilyPeers;
    FString FamilyNotice;
    UFUNCTION(Server, Reliable) void ServerStartStory();
    UFUNCTION(Server, Reliable) void ServerShop(int32 Item,int32 Spot,int32 ExpectedOwned,int32 ExpectedDisplay);
    UFUNCTION(Server, Reliable) void ServerFamily(int32 Op,int32 Route,int32 Hero,int32 RunId);
    UFUNCTION(Server, Reliable) void ServerFamilyInput(int32 RunId,int32 Sequence,uint8 Bits,int32 Hero);
    UFUNCTION(Server, Unreliable) void ServerFamilyPulse(int32 RunId,int32 Sequence);
    UFUNCTION(Client, Reliable) void ClientFamilyState(int32 RunId,int32 Tickets,const FString& Message,const TArray<uint8>& Bytes);
    UFUNCTION(Client, Unreliable) void ClientFamilyFrame(int32 RunId,const TArray<uint8>& Bytes);

    void OpenNight();
    void CloseNight();
    void NightCommand(int32 Op,int32 Value=0);
    void TickNightInput();
    bool bShowNight=false, bNightBusy=false, bNightConfirm=false;
    int32 NightSelection=0, NightRun=0, NightEarned=0, NightSequence=0, NightToken=0;
    AfterDark::State NightGame{};
    FString NightNotice;
    int32 NightLeaders[7]{};
    FString NightChampions[7];

    void OpenMidway();
    void CloseMidway();
    void MidwayCommand(int32 Op,int32 Value=0);
    void TickMidwayInput();
    bool bShowMidway=false, bMidwayBusy=false, bMidwayConfirm=false;
    int32 MidwaySelection=0, MidwayRun=0, MidwayEarned=0;
    DreamMidway::State Midway{};
    FString MidwayNotice;
    int32 MidwayLeaders[3]{};
    FString MidwayChampions[3];
    UFUNCTION(Server, Reliable) void ServerMidway(int32 Op,int32 Value,int32 RunId);
    UFUNCTION(Client, Reliable) void ClientMidwayState(int32 RunId,int32 Tickets,const FString& Message,const TArray<uint8>& Bytes);
    UFUNCTION(Client, Unreliable) void ClientMidwayFrame(int32 RunId,const TArray<uint8>& Bytes);
    UFUNCTION(Client, Reliable) void ClientMidwayLeaders(const TArray<int32>& Scores,const TArray<FString>& Names);

    void OpenPlanet();
    void ClosePlanet();
    void MovePlanet(int32 Q,int32 R);
    void SelectPlanet(int32 Key);
    const FPlanetNode* FindNode(int32 Key) const;
    void RefreshPlanet();
    void PlanetAction(int32 Op);
    void TickPlanetInput(float Dt);
    TArray<FPlanetNode> PlanetNodes;
    int32 PlanetQ=0, PlanetR=0, PlanetSelection=0, PlanetHome=0, PlanetCount=0;
    int32 PlanetFilter=0, PlanetRevision=0, PlanetIncome=0, PlanetDonuts=0, PlanetLimit=5;
    int32 PlanetScoutKey=0, PlanetScoutVersion=0;
    float PlanetZoom=1.f, PlanetKeyTime=0.f;
    double NextPlanetQuery=-1;
    bool bShowPlanet=false, bPlanetCaptures=true, bPlanetPending=false, bPlanetTyping=false;
    FString PlanetNotice;
    DreamTown::Town PlanetScout{};
    TArray<int32> PlanetOwned, PlanetBookmarks;
    UFUNCTION(Server, Reliable) void ServerPlanetView(int32 Q,int32 R);
    UFUNCTION(Server, Reliable) void ServerPlanetAction(int32 Op,int32 Key,int32 ExpectedVersion);
    UFUNCTION(Client, Reliable) void ClientPlanetView(int32 Q,int32 R,int32 HomeSlot,int32 Population,int32 Limit,bool bCaptures,const TArray<int32>& Owned,const TArray<FPlanetNode>& Nodes);
    UFUNCTION(Client, Reliable) void ClientPlanetNotice(const FString& Message);
    UFUNCTION(Client, Reliable) void ClientPlanetScout(int32 Key,const TArray<uint8>& Bytes);
    UFUNCTION(Client, Reliable) void ClientPlanetFocus(int32 Key);

    DreamTown::Town Town{}, RivalTown{};
    FString RivalName, TownNotice;
    TArray<FTownTarget> TownTargets;
    int32 SelectedPlot=-1, RivalId=0, TownRevision=0, TargetPage=0, TargetPages=1, TownStake=20;
    // Local presentation only. The host keeps an independent simulation per match.
    DreamRaid::State Raid{};
    int32 RaidId=0, RaidRole=0, RaidAmount=1, RaidStakeRP=20, RaidLoot=0, RaidRP=0;
    FString RaidAttacker, RaidDefender, RaidNotice;
    bool bShowRaid=false, bRaidDefender=false, bConfirmRetreat=false, bOpenRivals=false;
    void DeployRaid(int32 Gate);
    void FocusRaid(int32 Plot);
    void RetreatRaid();
    void WatchRaid();
    void CloseRaid(bool bRivals=false);
    bool bTownReady=false, bTownRaids=true, bRaidWon=false;
    UFUNCTION(Server, Reliable) void ServerTownView(int32 TargetId);
    UFUNCTION(Server, Reliable) void ServerTownBrowse(int32 Page);
    UFUNCTION(Server, Reliable) void ServerTownAct(int32 Op, int32 Plot, int32 Arg, int32 TargetId, int32 ExpectedKind, int32 ExpectedLevel);
    UFUNCTION(Client, Reliable) void ClientTownState(const TArray<uint8>& Home, const TArray<uint8>& Visit, int32 TargetId, const FString& TargetName, const FString& Feedback, int32 Rating, int32 VictoryCount, int32 DefeatCount, int32 Stake);
    UFUNCTION(Client, Reliable) void ClientTownDirectory(const TArray<FTownTarget>& Rows, int32 Page, int32 Pages);
    UFUNCTION(Server, Reliable) void ServerRaidOrder(int32 Id, int32 Op, int32 Arg, int32 Gate, int32 Amount);
    UFUNCTION(Client, Reliable) void ClientRaidBegin(int32 Id, const FString& Attacker, const FString& Defender, bool bDefending, int32 Stake, const TArray<uint8>& Bytes);
    UFUNCTION(Client, Unreliable) void ClientRaidFrame(int32 Id, const TArray<uint8>& Bytes);
    UFUNCTION(Client, Reliable) void ClientRaidEnd(int32 Id, const TArray<uint8>& Bytes, bool bWon, int32 DeltaRP, int32 Prize, const FString& Message);

    // Panels 5 (town), 1 (atlas) and 2 (ladder) share one paused host seat.
    int32 Panel = 4;
    int32 MapTab=0, MapSelection=0;
    bool bReelGallery=false; // Only controls the local atlas presentation.
    bool bCanResume=false, bReplayAllowed=true, bTravelPending=false, bConfirmLeave=false;
    float ResultSeconds=0.f;
    int32 ReturnDelay=10;
    FString MapNotice;
    UFUNCTION(Client, Reliable) void ClientRoute(const TArray<uint8>& Bytes, bool bPlaying, bool bResumeAvailable, bool bReplay, const FString& Message);
    FString Notice, UserName, Opponent;
    TArray<FString> Ladder;
    TArray<int32> BotCounts;
    Dream::Runner Self{};
    TArray<FDreamGhost> Nearby;
    bool bReady = false, bQueued = false, bConnecting = false;

    // The authority does not consult the client's UI flags or local snapshot.
    int32 SeatId = 0;
    FDreamChallenge Challenge;
    double AcceptedAt = 0, LastBegin = -100, LastCommand = -100, LastBoard = -100;
    double LastInput = -1;
    UFUNCTION(Client, Reliable) void ClientMessageDream(const FString& Message, bool bDisconnect);
    UFUNCTION(Client, Reliable) void ClientSignedIn(const FString& Name);
    UFUNCTION(Client, Reliable) void ClientChallenge(const FString& Name, const FString& Salt, const FString& Nonce, bool bCreate);
    UFUNCTION(Client, Reliable) void ClientBoard(const TArray<FString>& Rows);
    UFUNCTION(Client, Reliable) void ClientCensus(const TArray<int32>& Counts);
    UFUNCTION(Client, Reliable) void ClientMatch(const FString& Rival, bool bWaiting, const FString& Message);
    UFUNCTION(Client, Unreliable) void ClientFrame(const TArray<uint8>& Bytes);
    UFUNCTION(Server, Reliable) void ServerBeginLogin(const FString& Name, bool bCreate);
    UFUNCTION(Server, Reliable) void ServerCompleteLogin(const FString& Proof, const FString& Verifier);
    UFUNCTION(Server, Reliable) void ServerSelect(int32 Level);
    UFUNCTION(Server, Reliable) void ServerQueue();
    UFUNCTION(Server, Reliable) void ServerBoard();
    UFUNCTION(Server, Unreliable) void ServerMoveDream(uint8 Bits);
private:
    void ResetFamilyRun();
    void SendFamilyKeys(uint8 Bits,int32 Hero=-1);
    uint8 FamilySent=0;
    int32 FamilySequence=0;
    float FamilyPulseTime=0.f;
    TSharedPtr<SWidget> Screen;
    UPROPERTY(Transient) TObjectPtr<ADreamStage> Stage;
    UPROPERTY(Transient) TObjectPtr<UAudioComponent> Music;
    UPROPERTY(Transient) TMap<FString,TObjectPtr<USoundBase>> Sounds;
    void UpdateMusic(int32 Level);
    void PlayCue(const FString& Cue);
    USoundBase* LoadCue(const FString& Cue);
    bool bOnMenu = true, bLeaving = false;
    uint8 Sent = 0;
    float SinceSent = 0;
    int32 MusicLevel = -100;
    double ConnectingSince = 0;
};

struct FDreamSeat
{
    Dream::Runner Run{}, Before{};
    Dream::Input Controls{};
    TWeakObjectPtr<ADreamController> Owner;
    FString Name;
    FamilySim::State Family{};
    FamilySim::Input FamilyKeys{};
    int32 FamilyId=0, FamilySequence=0, FamilyTaps=0;
    bool bFamilyOpen=false;
    double LastFamilyInput=-10, LastFamilyOpen=-10, LastFamilyStart=-1000;
    DreamMidway::State Midway{};
    AfterDark::State NightGame{};
    bool bNightOpen=false;
    int32 NightToken=0, LastNightSeq=0;
    double LastNight=-1000, LastNightOpen=-10;
    int32 MidwayId=0;
    bool bMidwayOpen=false;
    double LastMidway=-1000, LastMidwayOpen=-10;
    int32 Rival = 0;
    int32 PlanetSlot=0, PlanetQ=0, PlanetR=0, PlanetScout=0, PlanetScoutVersion=0;
    bool bPlanetOpen=false, bPlanetPending=false;
    double LastPlanetView=-10, LastPlanetAction=-10;
    uint32 PlanetHash=0;
    float Rest = 0, MatchTime = 0, Wait = -1;
    bool bBot = false, bTapJump = false, bTapAction = false;
    double LastMove = -1;
    DreamTown::Town Town{};
    bool bInTown=false, bAdventure=false, bReturnToTown=false;
    int32 Visiting=0, DirectoryPage=0, RaidId=0;
    bool bAttacking=false, bHoldingDefence=false;
    double LastRaidInput=-100;
    double LastView=-10, LastBrowse=-10, LastAct=-10, LastBotAttack=-1000000;
};

struct FPlanetLot
{
    FString Name;
    bool bBot=false;
    int32 Seat=0, Owner=0, Protection=0, Battle=0, Version=1, YieldSeconds=0;
    TArray<int32> Owned;
};

struct FDreamBattle
{
    DreamTown::Town Fort{};
    int32 Site=0, PreviousOwner=0;
    DreamRaid::State State{};
    int32 Id=0, Attacker=0, Defender=0, Stake=0;
};

UCLASS()
class SIMPSONSGAME_API ADreamWorldMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    ADreamWorldMode();
    virtual bool AllowPausing(APlayerController* PC) override { return false; }
    virtual void InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage) override;
    virtual void StartPlay() override;
    virtual void Tick(float DeltaSeconds) override;
    virtual void PostLogin(APlayerController* NewPlayer) override;
    virtual void Logout(AController* Exiting) override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    virtual void PreLogin(const FString& Options, const FString& Address, const FUniqueNetIdRepl& UniqueId, FString& ErrorMessage) override;
    void Admit(ADreamController* PC, const FString& Name);
    bool Full() const;
    bool Online(const FString& Name) const;
    void SendBoard(ADreamController* PC);
    void SendCounts();
    void Persist(FDreamSeat& S);
    void SaveAll();
    void SendRoute(FDreamSeat& S,const FString& Message=FString());
    void ViewTown(FDreamSeat& S,int32 TargetId);
    void TownDirectory(FDreamSeat& S,int32 Page);
    void StartStory(FDreamSeat& S);
    void Exchange(FDreamSeat& S,int32 Item,int32 Spot,int32 ExpectedOwned,int32 ExpectedDisplay);
    void TownCommand(FDreamSeat& S,int32 Op,int32 Plot,int32 Arg,int32 TargetId,int32 ExpectedKind,int32 ExpectedLevel);
    void FamilyOrder(FDreamSeat& S,int32 Op,int32 Route,int32 Hero,int32 RunId);
    void MidwayOrder(FDreamSeat& S,int32 Op,int32 Value,int32 RunId);
    void PlanetView(FDreamSeat& S,int32 Q,int32 R);
    void PlanetCommand(FDreamSeat& S,int32 Op,int32 Key,int32 ExpectedVersion);
    void RaidOrder(FDreamSeat& S,int32 Id,int32 Op,int32 Arg,int32 Gate,int32 Amount);
    FDreamSeat* Seat(ADreamController* PC);
    UPROPERTY(Transient) TObjectPtr<UDreamAccounts> Accounts;
    FString BootError;
private:
    TMap<int32,FDreamSeat> Seats;
    TArray<FDreamSeat> Inactive;
    int32 NextHuman = 20001, Bots = 0, NextBot = 1, MatchNo = 0;
    float Accumulator = 0, FrameTime = 0, CensusTime = 0, BotTime = 0;
    double LastFullSave = 0;
    bool bInitialized = false, bCanWriteBots = true;
    void Simulate(float StepSeconds);
    void Schedule(float StepSeconds);
    void Pair(FDreamSeat& A, FDreamSeat& B);
    void FinishMatch(FDreamSeat& A, FDreamSeat& B, int32 Winner);
    void SendFrames();
    void LoadBots();
    bool SaveBots();
    void PushTown(FDreamSeat& S,const FString& Feedback=FString());
    void TickTowns(double Now);
    void TickFamily(float Dt);
    void BotFamily(double Now);
    bool BeginFamily(FDreamSeat& S,int32 Route,int32 Hero);
    int32 NextFamilyId=1, FamilyCursor=1, FamilyBotTurn=0;
    float FamilyTime=0.f;
    double NextFamilyBot=0;
    void TickMidway(float Dt);
    void BotMidway(double Now);
    void MidwayScores(ADreamController* PC,bool bNight=false);
    void NightOrder(FDreamSeat& S,int32 Op,int32 Value,int32 RunId);
    void StartNight(FDreamSeat& S,int32 Game);
    void StepNight(FDreamSeat& S,int32 Rate);
    void BotNight(double Now);
    int32 NightCursor=1;
    double NextNightBot=0;
    void StartMidway(FDreamSeat& S,int32 Game);
    int32 NextMidwayId=1, MidwayCursor=1;
    float MidwayTime=0;
    double NextMidwayBot=0;
    void BotRaid(double Now);
    TArray<FPlanetLot> PlanetLots;
    TMap<FString,int32> PlanetNames;
    bool bPlanetWritable=true, bPlanetDirty=false;
    int32 PlanetBotCursor=1, PlanetBotTurn=0;
    double NextPlanetBot=0;
    bool LoadPlanet();
    bool SavePlanet();
    void InitPlanet();
    void RegisterPlanet(FDreamSeat& S);
    void TickPlanet(int32 Seconds);
    void PushPlanet(FDreamSeat& S);
    bool CanReach(int32 Slot,int32 Site) const;
    void ClaimSite(int32 Site,int32 Slot);
    bool StartCapture(FDreamSeat& A,int32 Site,int32 ExpectedVersion);
    void FinishCapture(int32 Id);
    void BotCapture(double Now);
    TMap<int32,FDreamBattle> Battles;
    int32 NextRaidId=1;
    float RaidTime=0;
    bool StartRaid(FDreamSeat& A,FDreamSeat& B);
    void TickRaids(float Dt);
    void FinishRaid(int32 Id);
    void LeaveRaid(FDreamSeat& S);
    TMap<FString,double> RecentRaids;
    double LastTownSecond=0, NextTownRaid=0;
    int32 BotRaidCursor=1, TownTime=0, BotRaidTurn=0;
};
