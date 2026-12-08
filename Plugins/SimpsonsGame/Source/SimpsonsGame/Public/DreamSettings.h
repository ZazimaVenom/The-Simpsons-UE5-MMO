#pragma once
#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "DreamSettings.generated.h"

UCLASS(Config=Game, DefaultConfig, meta=(DisplayName="The Simpsons NXT"))
class SIMPSONSGAME_API UDreamSettings final : public UDeveloperSettings
{
    GENERATED_BODY()
public:
    virtual FName GetCategoryName() const override { return TEXT("Game"); }
    UPROPERTY(Config, EditAnywhere, Category="Neighbourhood")
    bool bEnableTownRaids = true;
    UPROPERTY(Config, EditAnywhere, Category="Neighbourhood")
    bool bBotsMayInvadePlayers = true;
    UPROPERTY(Config, EditAnywhere, Category="Neighbourhood", meta=(ClampMin=1,ClampMax=100))
    int32 InvasionRP = 20;
    // Maximum duration of a live battle. Deploy within the first 20 seconds.
    UPROPERTY(Config, EditAnywhere, Category="Neighbourhood", meta=(ClampMin=60,ClampMax=120,Units="s"))
    int32 InvasionSeconds = 100;
    // Real seconds between automated rival contests across the whole server.
    UPROPERTY(Config, EditAnywhere, Category="Neighbourhood", meta=(ClampMin=2,ClampMax=600))
    int32 BotInvasionSeconds = 8;
    UPROPERTY(Config, EditAnywhere, Category="Neighbourhood", meta=(ClampMin=2,ClampMax=300))
    int32 BotManagementSeconds = 12;
    // Give a player time to settle in after joining or being targeted by a bot.
    UPROPERTY(Config, EditAnywhere, Category="Neighbourhood", meta=(ClampMin=30,ClampMax=86400))
    int32 BotGraceSeconds = 300;
    UPROPERTY(Config, EditAnywhere, Category="Neighbourhood", meta=(ClampMin=75,ClampMax=3600))
    int32 RepeatRaidSeconds = 300;
    // Each registered town also adds one resource base or frontier outpost.
    UPROPERTY(Config, EditAnywhere, Category="Planet", meta=(ClampMin=1,ClampMax=20))
    int32 PlanetClaimLimit = 5;
    UPROPERTY(Config, EditAnywhere, Category="Planet", meta=(ClampMin=30,ClampMax=3600))
    int32 PlanetProtectionSeconds = 180;
    UPROPERTY(Config, EditAnywhere, Category="Planet", meta=(ClampMin=1,ClampMax=600))
    int32 PlanetBotSeconds = 2;
    UPROPERTY(Config, EditAnywhere, Category="Krustyland")
    bool bEnableMidway = true;
    // How long to wait before offering a new batch of bots a free game.
    UPROPERTY(Config, EditAnywhere, Category="Krustyland", meta=(ClampMin=1,ClampMax=300))
    int32 MidwayBotSeconds = 3;
    // Set to zero to reserve the midway for players.
    UPROPERTY(Config, EditAnywhere, Category="Krustyland", meta=(ClampMin=0,ClampMax=32))
    int32 MidwayBotBatch = 4;
    UPROPERTY(Config, EditAnywhere, Category="Krustyland", meta=(ClampMin=5,ClampMax=20))
    int32 MidwaySnapshotHz = 10;
    UPROPERTY(Config, EditAnywhere, Category="Springfield After Dark")
    bool bEnableAfterDark = true;
    // Delay between batches of new challengers from the existing bot pool.
    UPROPERTY(Config, EditAnywhere, Category="Springfield After Dark", meta=(ClampMin=1,ClampMax=300))
    int32 NightBotSeconds = 5;
    // Zero reserves After Dark for human players.
    UPROPERTY(Config, EditAnywhere, Category="Springfield After Dark", meta=(ClampMin=0,ClampMax=32))
    int32 NightBotBatch = 2;
    // Only public frames are sampled. Scoring always runs at 20 Hz.
    UPROPERTY(Config, EditAnywhere, Category="Springfield After Dark", meta=(ClampMin=5,ClampMax=20))
    int32 NightSnapshotHz = 12;
    UPROPERTY(Config, EditAnywhere, Category="Family Road Trip")
    bool bEnableFamilyTrip = true;
    UPROPERTY(Config, EditAnywhere, Category="Family Road Trip", meta=(ClampMin=5,ClampMax=20))
    int32 FamilySnapshotHz = 12;
    // Maximum concurrent family runners drawn from the existing bot population.
    UPROPERTY(Config, EditAnywhere, Category="Family Road Trip", meta=(ClampMin=0,ClampMax=128))
    int32 FamilyBotCount = 20;
    // The public or LAN destination clients dial. Listen hosts bind local interfaces.
    UPROPERTY(Config, EditAnywhere, Category="Network")
    FString ServerAddress = TEXT("127.0.0.1");
    UPROPERTY(Config, EditAnywhere, Category="Network", meta=(ClampMin=1,ClampMax=65535))
    int32 Port = 7779;
    UPROPERTY(Config, EditAnywhere, Category="Network", meta=(ClampMin=1,ClampMax=512))
    int32 PlayerLimit = 100;
    UPROPERTY(Config, EditAnywhere, Category="Network", meta=(ClampMin=5,ClampMax=30))
    int32 SnapshotHz = 12;
    UPROPERTY(Config, EditAnywhere, Category="Network", meta=(ClampMin=1,ClampMax=48))
    int32 VisibleRivals = 16;
    UPROPERTY(Config, EditAnywhere, Category="Accounts")
    bool bAllowNewAccounts = true;
    UPROPERTY(Config, EditAnywhere, Category="Accounts", meta=(ClampMin=60,ClampMax=86400))
    int32 AutosaveSeconds = 3600;
    UPROPERTY(Config, EditAnywhere, Category="Rivals", meta=(ClampMin=0,ClampMax=10000))
    int32 BotCount = 1000;
    UPROPERTY(Config, EditAnywhere, Category="Rivals")
    bool bEnableRanked = true;
    UPROPERTY(Config, EditAnywhere, Category="Rivals", meta=(ClampMin=1,ClampMax=100))
    int32 RPPerWin = 20;
    UPROPERTY(Config, EditAnywhere, Category="Rivals", meta=(ClampMin=0,ClampMax=120))
    float BotMatchWait = 7.f;
    UPROPERTY(Config, EditAnywhere, Category="Rivals", meta=(ClampMin=1,ClampMax=300))
    float BotBattleSeconds = 12.f;
    UPROPERTY(Config, EditAnywhere, Category="Rivals", meta=(ClampMin=30,ClampMax=600))
    float BattleTimeout = 180.f;
    UPROPERTY(Config, EditAnywhere, Category="Dreams")
    bool bEnableReplay = true;
    // Use scrolling panoramas and individual cartoon rooms. Turn off to show compact, still HD scenes.
    UPROPERTY(Config, EditAnywhere, Category="Dreams", meta=(DisplayName="Panoramas and individual dream rooms"))
    bool bRemasteredBackgrounds = true;
    // Time to read a side-level result before returning home. Set zero to wait for input.
    UPROPERTY(Config, EditAnywhere, Category="Dreams", meta=(ClampMin=0,ClampMax=120))
    int32 ReturnToTownSeconds = 10;
    UPROPERTY(Config, EditAnywhere, Category="Audio", meta=(ClampMin=0,ClampMax=1))
    float MusicVolume = 0.55f;
    UPROPERTY(Config, EditAnywhere, Category="Audio", meta=(ClampMin=0,ClampMax=1))
    float EffectsVolume = 0.70f;
    // Prefer licensed TV recordings supplied by the project owner. Missing cues fall back individually.
    UPROPERTY(Config, EditAnywhere, Category="Audio", meta=(DisplayName="Use Broadcast Audio Pack"))
    bool bUseBroadcastAudio = false;
    UPROPERTY(Config, EditAnywhere, Category="Audio", meta=(ClampMin=0,ClampMax=1))
    float VoiceVolume = 0.85f;
    // Use the original game music on the opening screen instead of the NXT score.
    UPROPERTY(Config, EditAnywhere, Category="Audio")
    bool bClassicMenuMusic = false;
    UPROPERTY(Config, EditAnywhere, Category="Presentation")
    bool bAnimateMenu = true;
};
