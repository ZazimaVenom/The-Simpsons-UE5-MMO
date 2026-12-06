#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "DreamAccounts.generated.h"

class AActor;
struct FDreamEphemeral;
namespace DreamTown { struct Town; }

// Only the public projection is used for a ranked table. Never replicate the record.
USTRUCT()
struct SIMPSONSGAME_API FDreamProfile
{
    GENERATED_BODY()

    UPROPERTY(SaveGame) FString Name;
    UPROPERTY(SaveGame) int32 RP = 1000;
    UPROPERTY(SaveGame) int32 Wins = 0;
    UPROPERTY(SaveGame) int32 Losses = 0;
    UPROPERTY(SaveGame) int32 UnlockMask = 1;
    UPROPERTY(SaveGame) int32 Pages = 0;
    UPROPERTY(SaveGame) int32 BestScore = 0;
};

USTRUCT()
struct FDreamAccountRecord
{
    GENERATED_BODY()

    UPROPERTY(SaveGame) FDreamProfile Profile;
    UPROPERTY(SaveGame) FString Salt;
    UPROPERTY(SaveGame) FString StoredKey;
    // Keep town fields private to the host and out of the ranked profile projection.
    UPROPERTY(SaveGame) TArray<int32> TownData;
};

// A single pending challenge per connection. Never serialize or replicate this struct.
struct SIMPSONSGAME_API FDreamChallenge
{
    FString Name;
    FString Salt;
    FString Nonce;
    bool bCreate = false;
    double ExpiresAt = 0;
    TSharedPtr<FDreamEphemeral> Exchange;
};

UCLASS()
class SIMPSONSGAME_API UDreamAccounts final : public USaveGame
{
    GENERATED_BODY()

public:
    static UDreamAccounts* Open(AActor* Host);
    static bool VerifyPackagedLogin(AActor* Host,const FString& Name,const FString& Password,FString& Detail);
    static bool ValidName(const FString& Name);
    static void Wipe(FString& Password);
    static bool MakeProof(const FString& Name, const FString& Password, bool bCreate,
                          const FString& Salt, const FString& Nonce, FString& OutProof, FString& OutVerifier);

    bool Begin(const FString& Name, bool bCreate, FDreamChallenge& Challenge, FString& Error);
    bool Finish(FDreamChallenge& Challenge, const FString& Proof, const FString& Verifier, FString& Error);

    // Reacquire after registration. Insertion can relocate the underlying map.
    FDreamProfile* Find(const FString& Name);
    TArray<FDreamProfile> Profiles() const;
    bool LoadTown(const FString& Name, DreamTown::Town& Out) const;
    bool StoreTown(const FString& Name, const DreamTown::Town& In);
    bool Flush();

private:
    UPROPERTY(SaveGame) TMap<FString, FDreamAccountRecord> Records;
    UPROPERTY(SaveGame) int32 Format = 0;
    UPROPERTY(SaveGame) int64 Revision = 0;

    // Never serialized. Only the offline build check opens a non-default group.
    FGuid SlotGroup;
    static UDreamAccounts* OpenSlots(AActor* Host,const FGuid& Group);
    TWeakObjectPtr<AActor> Authority;
    int32 LastSlot = -1;
    bool CanWrite() const;
    bool IsSane() const;
};
