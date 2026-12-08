#include "DreamAccounts.h"

#include "DreamProofCore.h"
#include "DreamPackageCheck.h"
#include "Misc/Guid.h"
#include "DreamTown.h"
#include "Misc/Crc.h"
#include "Containers/StringConv.h"
#include "GameFramework/Actor.h"
#include "HAL/PlatformTime.h"
#include "Kismet/GameplayStatics.h"

#if PLATFORM_WINDOWS
#include "Windows/WindowsHWrapper.h"
#include "Windows/AllowWindowsPlatformTypes.h"
#include <bcrypt.h>
#include "Windows/HideWindowsPlatformTypes.h"
#endif

DEFINE_LOG_CATEGORY_STATIC(LogDreamAccounts, Log, All);

namespace DreamAuth
{
constexpr int32 CurrentFormat = 9;
constexpr int32 NonceDigits = 64;
constexpr int32 PublicDigits = 144;
constexpr int32 RegistrationDigits = PublicDigits + NonceDigits;
using PublicKey = std::array<std::uint8_t, 72>;

static FString Slot(int32 Index,const FGuid& Group)
{
    if (Group.IsValid())
        return FString(TEXT("SimpsonsBuildCheck_"))+Group.ToString(EGuidFormats::Digits)+(Index==0 ? TEXT("_A") : TEXT("_B"));
    return Index == 0 ? TEXT("SimpsonAccounts_A") : TEXT("SimpsonAccounts_B");
}

static bool CanHost(const AActor* Actor)
{
    return IsInGameThread() && IsValid(Actor) && Actor->HasAuthority() &&
           Actor->GetWorld() != nullptr && Actor->GetNetMode() != NM_Client;
}

// TownData is an ordered, checked integer vector. Never write object padding or
// depend on an engine/compiler's native struct layout for persistent game state.
static bool WriteTown(const DreamTown::Town& In, TArray<int32>& Data)
{
    if (In.nightScoutSeat || !DreamTown::Valid(In)) return false;
    DreamTown::Town Copy = In;
    Data.Reset(DreamTown::FieldCount);
    DreamTown::Fields(Copy, [&Data](int& Value){ Data.Add(Value); });
    return Data.Num() == DreamTown::FieldCount;
}

static bool ReadTown(const TArray<int32>& Data, DreamTown::Town& Out, int32 Format=CurrentFormat)
{
    return DreamTown::RestoreFields(Out,Format,Data.Num(),[&Data](int Index,int& Value)
    {
        Value=Data[Index];
        return true;
    });
}

static bool FirstTown(FDreamAccountRecord& Record)
{
    if (!Record.TownData.IsEmpty()) return false;
    DreamTown::Town Initial{};
    // The account name is already canonical lowercase. Do not seed from a session ID.
    const int32 Seed = 1 + int32(FCrc::StrCrc32(*Record.Profile.Name) % 1000000u);
    DreamTown::Start(Initial, Seed);
    return WriteTown(Initial, Record.TownData);
}

static bool MigrateTown(FDreamAccountRecord& Record, int32 Format)
{
    if (Format==1) return FirstTown(Record);
    DreamTown::Town Existing{};
    return Format>=2 && Format<CurrentFormat && ReadTown(Record.TownData,Existing,Format) && WriteTown(Existing,Record.TownData);
}

static int32 Nibble(TCHAR Ch)
{
    if (Ch >= TEXT('0') && Ch <= TEXT('9')) return Ch - TEXT('0');
    if (Ch >= TEXT('A') && Ch <= TEXT('F')) return Ch - TEXT('A') + 10;
    return -1;
}

template<std::size_t Size>
static bool Decode(const FString& Hex, std::array<std::uint8_t, Size>& Out)
{
    if (Hex.Len() != int32(Size * 2)) return false;
    for (int32 Index = 0; Index < int32(Size); ++Index)
    {
        const int32 Hi = Nibble(Hex[2 * Index]);
        const int32 Lo = Nibble(Hex[2 * Index + 1]);
        if (Hi < 0 || Lo < 0) return false;
        Out[Index] = uint8(Hi * 16 + Lo);
    }
    return true;
}

template<std::size_t Size>
static FString Encode(const std::array<std::uint8_t, Size>& Data)
{
    static constexpr TCHAR Alphabet[] = TEXT("0123456789ABCDEF");
    FString Out;
    Out.Reserve(int32(Size * 2));
    for (const uint8 Item : Data)
    {
        Out.AppendChar(Alphabet[Item >> 4]);
        Out.AppendChar(Alphabet[Item & 15]);
    }
    return Out;
}

static std::string Message(const FString& Name, bool bCreate, const FString& Salt,
                           const FString& Nonce, const FString& ClientPublic)
{
    return DreamProof::Transcript(TCHAR_TO_UTF8(*Name), bCreate, TCHAR_TO_UTF8(*Salt),
                                  TCHAR_TO_UTF8(*Nonce), TCHAR_TO_UTF8(*ClientPublic));
}

#if PLATFORM_WINDOWS
struct FCng
{
    static bool Digest(const uint8* Data, unsigned long Length, const uint8* Key, DreamProof::Bytes& Output)
    {
        BCRYPT_ALG_HANDLE Provider = nullptr;
        BCRYPT_HASH_HANDLE State = nullptr;
        if (BCryptOpenAlgorithmProvider(&Provider, BCRYPT_SHA256_ALGORITHM, nullptr,
                                        Key ? BCRYPT_ALG_HANDLE_HMAC_FLAG : 0) < 0)
            return false;
        const bool bOk = BCryptCreateHash(Provider, &State, nullptr, 0, const_cast<uint8*>(Key),
                                           Key ? 32 : 0, 0) >= 0 &&
                         BCryptHashData(State, const_cast<uint8*>(Data), Length, 0) >= 0 &&
                         BCryptFinishHash(State, Output.data(), 32, 0) >= 0;
        if (State) BCryptDestroyHash(State);
        BCryptCloseAlgorithmProvider(Provider, 0);
        return bOk;
    }

    static bool Hash(const DreamProof::Bytes& Data, DreamProof::Bytes& Out)
    {
        return Digest(Data.data(), 32, nullptr, Out);
    }

    static bool Hmac(const DreamProof::Bytes& Key, std::string_view Input, DreamProof::Bytes& Out)
    {
        return Digest(reinterpret_cast<const uint8*>(Input.data()), static_cast<unsigned long>(Input.size()),
                      Key.data(), Out);
    }

    static bool Pbkdf2(std::string_view Password, const DreamProof::Salt& Salt, std::uint64_t Rounds,
                       DreamProof::Bytes& Out)
    {
        BCRYPT_ALG_HANDLE Provider = nullptr;
        if (BCryptOpenAlgorithmProvider(&Provider, BCRYPT_SHA256_ALGORITHM, nullptr,
                                        BCRYPT_ALG_HANDLE_HMAC_FLAG) < 0)
            return false;
        const bool bOk = BCryptDeriveKeyPBKDF2(Provider, reinterpret_cast<uint8*>(const_cast<char*>(Password.data())),
            static_cast<unsigned long>(Password.size()), const_cast<uint8*>(Salt.data()), 16, Rounds,
            Out.data(), 32, 0) >= 0;
        BCryptCloseAlgorithmProvider(Provider, 0);
        return bOk;
    }
};
#endif
}

struct FDreamEphemeral
{
#if PLATFORM_WINDOWS
    BCRYPT_ALG_HANDLE Provider = nullptr;
    BCRYPT_KEY_HANDLE Key = nullptr;
    FDreamEphemeral() = default;
    FDreamEphemeral(const FDreamEphemeral&) = delete;
    FDreamEphemeral& operator=(const FDreamEphemeral&) = delete;
    ~FDreamEphemeral()
    {
        if (Key) BCryptDestroyKey(Key);
        if (Provider) BCryptCloseAlgorithmProvider(Provider, 0);
    }

    bool Generate(FString& Public)
    {
        DreamAuth::PublicKey Blob{};
        unsigned long Written = 0;
        if (BCryptOpenAlgorithmProvider(&Provider, BCRYPT_ECDH_P256_ALGORITHM, nullptr, 0) < 0 ||
            BCryptGenerateKeyPair(Provider, &Key, 256, 0) < 0 ||
            BCryptFinalizeKeyPair(Key, 0) < 0 ||
            BCryptExportKey(Key, nullptr, BCRYPT_ECCPUBLIC_BLOB, Blob.data(), 72, &Written, 0) < 0 ||
            Written != 72) return false;
        Public = DreamAuth::Encode(Blob);
        return true;
    }

    bool Agree(const FString& Peer, DreamProof::Bytes& Out) const
    {
        DreamAuth::PublicKey Blob{};
        BCRYPT_ECCKEY_BLOB Header{};
        if (!Key || !DreamAuth::Decode(Peer, Blob)) return false;
        FMemory::Memcpy(&Header, Blob.data(), sizeof(Header));
        if (Header.dwMagic != BCRYPT_ECDH_PUBLIC_P256_MAGIC || Header.cbKey != 32) return false;
        BCRYPT_KEY_HANDLE Other = nullptr;
        BCRYPT_SECRET_HANDLE Secret = nullptr;
        if (BCryptImportKeyPair(Provider, nullptr, BCRYPT_ECCPUBLIC_BLOB, &Other, Blob.data(), 72, 0) < 0)
            return false;
        wchar_t HashName[] = BCRYPT_SHA256_ALGORITHM;
        BCryptBuffer Parameter{};
        Parameter.BufferType = KDF_HASH_ALGORITHM;
        Parameter.cbBuffer = sizeof(HashName);
        Parameter.pvBuffer = HashName;
        BCryptBufferDesc Parameters{};
        Parameters.ulVersion = BCRYPTBUFFER_VERSION;
        Parameters.cBuffers = 1;
        Parameters.pBuffers = &Parameter;
        unsigned long Written = 0;
        const bool bOk = BCryptSecretAgreement(Key, Other, &Secret, 0) >= 0 &&
                         BCryptDeriveKey(Secret, BCRYPT_KDF_HASH, &Parameters, Out.data(), 32, &Written, 0) >= 0 &&
                         Written == 32;
        if (Secret) BCryptDestroySecret(Secret);
        BCryptDestroyKey(Other);
        return bOk;
    }
#endif
};

bool UDreamAccounts::CanWrite() const
{
    return DreamAuth::CanHost(Authority.Get());
}

bool UDreamAccounts::ValidName(const FString& Name)
{
    if (Name.Len() < 3 || Name.Len() > 20 || Name.StartsWith(TEXT("bot_"), ESearchCase::IgnoreCase))
        return false;
    for (int32 Index = 0; Index < Name.Len(); ++Index)
    {
        const TCHAR Ch = Name[Index];
        if (!((Ch >= TEXT('a') && Ch <= TEXT('z')) || (Ch >= TEXT('A') && Ch <= TEXT('Z')) ||
              (Ch >= TEXT('0') && Ch <= TEXT('9')) || Ch == TEXT('_')))
            return false;
    }
    return true;
}

void UDreamAccounts::Wipe(FString& Password)
{
    DreamProof::WipeMemory(Password.GetCharArray().GetData(), Password.GetCharArray().Num() * sizeof(TCHAR));
    Password.Empty();
}

bool UDreamAccounts::MakeProof(const FString& Name, const FString& Password, bool bCreate,
                               const FString& Salt, const FString& Nonce, FString& OutProof, FString& OutVerifier)
{
    OutProof.Reset();
    OutVerifier.Reset();
#if PLATFORM_WINDOWS
    using namespace DreamAuth;
    DreamProof::Salt SaltData{};
    DreamProof::Bytes RandomNonce{}, Proof{};
    if (!ValidName(Name) || Password.Len() < 8 || Password.Len() > 128 ||
        Nonce.Len() != (bCreate ? RegistrationDigits : NonceDigits) ||
        !Decode(Salt, SaltData) || !Decode(Nonce.Left(NonceDigits), RandomNonce))
        return false;

    FString ClientPublic;
    DreamProof::Secret Agreement, StoredKey;
    if (bCreate)
    {
        FDreamEphemeral Client;
        if (!Client.Generate(ClientPublic) || !Client.Agree(Nonce.Mid(NonceDigits), Agreement.Value))
            return false;
    }
    const std::string Context = Message(Name.ToLower(), bCreate, Salt, Nonce, ClientPublic);
    FTCHARToUTF8 Utf8(*Password, Password.Len());
    const std::string_view PasswordBytes(reinterpret_cast<const char*>(Utf8.Get()), Utf8.Length());
    const bool bOk = DreamProof::Prove<FCng>(PasswordBytes, SaltData, Context, Proof, StoredKey.Value);
    DreamProof::WipeMemory(const_cast<void*>(static_cast<const void*>(Utf8.Get())), Utf8.Length());
    if (!bOk) return false;

    if (bCreate)
    {
        DreamProof::Bytes Envelope{};
        if (!DreamProof::Wrap<FCng>(Agreement.Value, Context, StoredKey.Value, Envelope)) return false;
        OutVerifier = ClientPublic + Encode(Envelope);
    }
    OutProof = Encode(Proof);
    return true;
#else
    return false;
#endif
}

bool UDreamAccounts::Begin(const FString& Name, bool bCreate, FDreamChallenge& Challenge, FString& Error)
{
    Challenge = FDreamChallenge{};
    Error = TEXT("Account service unavailable.");
    if (!CanWrite()) return false;
    if (!ValidName(Name))
    {
        Error = TEXT("Use 3-20 letters, digits or underscores. Bot_ is reserved.");
        return false;
    }
#if PLATFORM_WINDOWS
    using namespace DreamAuth;
    FDreamChallenge Next;
    Next.Name = Name.ToLower();
    Next.bCreate = bCreate;
    const FDreamAccountRecord* Existing = Records.Find(Next.Name);
    if (bCreate && Existing)
    {
        Error = TEXT("That name is taken. Choose Log In or try another name.");
        return false;
    }

    DreamProof::Bytes Nonce{};
    if (BCryptGenRandom(nullptr, Nonce.data(), 32, BCRYPT_USE_SYSTEM_PREFERRED_RNG) < 0) return false;
    Next.Nonce = Encode(Nonce);
    if (!Existing)
    {
        DreamProof::Salt Salt{};
        if (BCryptGenRandom(nullptr, Salt.data(), 16, BCRYPT_USE_SYSTEM_PREFERRED_RNG) < 0) return false;
        Next.Salt = Encode(Salt);
    }
    else Next.Salt = Existing->Salt;

    if (bCreate)
    {
        FString PublicKeyHex;
        Next.Exchange = MakeShared<FDreamEphemeral>();
        if (!Next.Exchange->Generate(PublicKeyHex)) return false;
        Next.Nonce += PublicKeyHex;
    }
    Next.ExpiresAt = FPlatformTime::Seconds() + 30.0;
    Challenge = MoveTemp(Next);
    Error.Reset();
    return true;
#else
    return false;
#endif
}

bool UDreamAccounts::Finish(FDreamChallenge& Challenge, const FString& Proof, const FString& Verifier, FString& Error)
{
    FDreamChallenge Pending = MoveTemp(Challenge);
    Challenge = FDreamChallenge{};
    Error = TEXT("Login failed or expired. Please try again.");
#if PLATFORM_WINDOWS
    using namespace DreamAuth;
    if (!CanWrite() || !ValidName(Pending.Name) || FPlatformTime::Seconds() > Pending.ExpiresAt ||
        Verifier.Len() != (Pending.bCreate ? RegistrationDigits : 0))
        return false;
    DreamProof::Bytes ProofData{};
    if (!Decode(Proof, ProofData)) return false;
    const FDreamAccountRecord* Existing = Records.Find(Pending.Name);
    FString ClientPublic;
    if (Pending.bCreate)
    {
        if (Existing || !Pending.Exchange.IsValid()) return false;
        ClientPublic = Verifier.Left(PublicDigits);
    }
    else if (!Existing || !Existing->Salt.Equals(Pending.Salt, ESearchCase::CaseSensitive)) return false;

    const std::string Context = Message(Pending.Name, Pending.bCreate, Pending.Salt, Pending.Nonce, ClientPublic);
    DreamProof::Secret StoredKey;
    if (Pending.bCreate)
    {
        DreamProof::Secret Agreement;
        DreamProof::Bytes Wrapped{};
        if (!Decode(Verifier.Mid(PublicDigits), Wrapped) || !Pending.Exchange->Agree(ClientPublic, Agreement.Value) ||
            !DreamProof::Wrap<FCng>(Agreement.Value, Context, Wrapped, StoredKey.Value))
            return false;
    }
    else if (!Decode(Existing->StoredKey, StoredKey.Value)) return false;

    if (!DreamProof::Verify<FCng>(ProofData, StoredKey.Value, Context)) return false;
    if (Pending.bCreate)
    {
        FDreamAccountRecord Record;
        Record.Salt = Pending.Salt;
        Record.StoredKey = Encode(StoredKey.Value);
        Record.Profile.Name = Pending.Name;
        if (!FirstTown(Record))
        {
            Error = TEXT("Could not initialize your neighbourhood.");
            return false;
        }
        Records.Add(Pending.Name, MoveTemp(Record));
        if (!Flush())
        {
            Records.Remove(Pending.Name);
            Error = TEXT("Account save failed. Ask the host to check its save directory.");
            return false;
        }
    }
    Error.Reset();
    return true;
#else
    return false;
#endif
}

FDreamProfile* UDreamAccounts::Find(const FString& Name)
{
    if (!CanWrite() || !ValidName(Name)) return nullptr;
    FDreamAccountRecord* Match = Records.Find(Name.ToLower());
    return Match ? &Match->Profile : nullptr;
}

bool UDreamAccounts::LoadTown(const FString& Name, DreamTown::Town& Out) const
{
    if (!CanWrite() || !ValidName(Name)) return false;
    const FDreamAccountRecord* Record = Records.Find(Name.ToLower());
    return Record && DreamAuth::ReadTown(Record->TownData, Out);
}

bool UDreamAccounts::StoreTown(const FString& Name, const DreamTown::Town& In)
{
    if (!CanWrite() || !ValidName(Name)) return false;
    FDreamAccountRecord* Record = Records.Find(Name.ToLower());
    return Record && DreamAuth::WriteTown(In, Record->TownData);
}

TArray<FDreamProfile> UDreamAccounts::Profiles() const
{
    TArray<FDreamProfile> Result;
    if (CanWrite())
    {
        Result.Reserve(Records.Num());
        for (const auto& Pair : Records) Result.Add(Pair.Value.Profile);
    }
    return Result;
}

bool UDreamAccounts::IsSane() const
{
    if (Format != DreamAuth::CurrentFormat || Revision < 1 || Revision >= MAX_int64) return false;
    for (const auto& Pair : Records)
    {
        const FDreamProfile& P = Pair.Value.Profile;
        DreamProof::Salt Salt{};
        DreamProof::Secret Stored;
        DreamTown::Town CheckedTown{};
        if (!DreamAuth::ReadTown(Pair.Value.TownData, CheckedTown) || !ValidName(P.Name) || !P.Name.Equals(P.Name.ToLower(), ESearchCase::CaseSensitive) ||
            !P.Name.Equals(Pair.Key, ESearchCase::CaseSensitive) ||
            !DreamAuth::Decode(Pair.Value.Salt, Salt) || !DreamAuth::Decode(Pair.Value.StoredKey, Stored.Value) ||
            P.RP < 0 || P.RP > 1000000000 || P.Wins < 0 || P.Wins > 1000000000 ||
            P.Losses < 0 || P.Losses > 1000000000 || P.BestScore < 0 || P.BestScore > 1000000000 ||
            (P.UnlockMask & 1) == 0 || (P.UnlockMask & ~0x1ff) != 0 || (P.Pages & ~0xff) != 0)
            return false;
    }
    return true;
}

UDreamAccounts* UDreamAccounts::Open(AActor* Host)
{
    return OpenSlots(Host,FGuid());
}

UDreamAccounts* UDreamAccounts::OpenSlots(AActor* Host,const FGuid& Group)
{
    using namespace DreamAuth;
    if (!CanHost(Host)) return nullptr;
#if PLATFORM_WINDOWS
    UDreamAccounts* Newest = nullptr;
    bool bFoundFile = false;
    for (int32 Index = 0; Index < 2; ++Index)
    {
        const FString AccountSlot=Slot(Index,Group);
        if (!UGameplayStatics::DoesSaveGameExist(AccountSlot, 0)) continue;
        bFoundFile = true;
        TArray<uint8> Data;
        DreamProof::Bytes Digest{};
        // Check integrity before handing the file to the UE object deserializer.
        if (!UGameplayStatics::LoadDataFromSlot(Data, AccountSlot, 0) || Data.Num() <= 32 ||
            !FCng::Digest(Data.GetData(), Data.Num() - 32, nullptr, Digest) ||
            FMemory::Memcmp(Digest.data(), Data.GetData() + Data.Num() - 32, 32) != 0)
        {
            UE_LOG(LogDreamAccounts, Warning, TEXT("Skipped damaged account slot %s"), *AccountSlot);
            continue;
        }
        Data.SetNum(Data.Num() - 32);
        UDreamAccounts* Loaded = Cast<UDreamAccounts>(UGameplayStatics::LoadGameFromMemory(Data));
        if (Loaded && Loaded->Format > CurrentFormat)
        {
            UE_LOG(LogDreamAccounts, Error, TEXT("A newer account format exists in %s. Refusing to overwrite it."), *AccountSlot);
            return nullptr;
        }
        if (Loaded && Loaded->Format>=1 && Loaded->Format<CurrentFormat)
        {
            // Only legacy payloads may have no town. Upgrade in memory and retain
            // the source slot until the next A/B checkpoint succeeds.
            bool bMigrated = true;
            for (auto& Pair : Loaded->Records)
            {
                if (!MigrateTown(Pair.Value,Loaded->Format)) { bMigrated = false; break; }
            }
            if (bMigrated) Loaded->Format = CurrentFormat;
        }
        if (!Loaded || !Loaded->IsSane())
        {
            UE_LOG(LogDreamAccounts, Warning, TEXT("Skipped incompatible account slot %s"), *AccountSlot);
            continue;
        }
        if (!Newest || Newest->Revision < Loaded->Revision)
        {
            Newest = Loaded;
            Newest->LastSlot = Index;
        }
    }
    if (!Newest)
    {
        if (bFoundFile)
        {
            UE_LOG(LogDreamAccounts, Error, TEXT("No valid account save. Refusing to overwrite existing files."));
            return nullptr;
        }
        Newest = NewObject<UDreamAccounts>();
        Newest->Format = CurrentFormat;
    }
    Newest->SlotGroup = Group;
    Newest->Authority = Host;
    return Newest;
#else
    UE_LOG(LogDreamAccounts, Error, TEXT("Account storage requires the Windows CNG provider."));
    return nullptr;
#endif
}

// Run synchronously before any listener or live save is opened. Use unique
// A/B names which never resolve to the host account slots, even after reload.
bool UDreamAccounts::VerifyPackagedLogin(AActor* Host,const FString& Name,const FString& Password,FString& Detail)
{
    if (!DreamPackageCheck::Active() || !DreamAuth::CanHost(Host) || Host->GetNetMode()!=NM_Standalone)
    { Detail=TEXT("The build check requires an offline world."); return false; }
    const FGuid Group=FGuid::NewGuid();
    if (!Group.IsValid()) { Detail=TEXT("Could not allocate a test identifier."); return false; }
    const FString SlotA=DreamAuth::Slot(0,Group);
    const FString SlotB=DreamAuth::Slot(1,Group);
    if (UGameplayStatics::DoesSaveGameExist(SlotA,0) || UGameplayStatics::DoesSaveGameExist(SlotB,0))
    { Detail=TEXT("Temporary account slots already exist."); return false; }

    auto Check=[&]() -> bool
    {
        for (int32 Pass=0; Pass<2; ++Pass)
        {
            const bool bCreate=Pass==0;
            UDreamAccounts* Store=OpenSlots(Host,Group);
            if (!Store || Store->SlotGroup!=Group || (bCreate ? Store->Find(Name)!=nullptr : Store->Find(Name)==nullptr))
            { Detail=TEXT("Could not open or reload the temporary account database."); return false; }
            FDreamChallenge Pending;
            if (!Store->Begin(Name,bCreate,Pending,Detail)) return false;
            FString Proof,Verifier;
            const bool bProof=MakeProof(Pending.Name,Password,bCreate,Pending.Salt,Pending.Nonce,Proof,Verifier);
            const bool bOK=bProof && Store->Finish(Pending,Proof,Verifier,Detail);
            Wipe(Proof);
            Wipe(Verifier);
            if (!bProof) Detail=TEXT("Failed to create a Windows account proof.");
            if (!bOK) return false;
            DreamTown::Town Town{};
            if (!Store->LoadTown(Name,Town))
            { Detail=TEXT("The saved starter town did not load."); return false; }
            if (bCreate && (!Store->Flush() || Store->LastSlot!=1))
            { Detail=TEXT("Could not checkpoint the second temporary account slot."); return false; }
            if (!bCreate && Store->LastSlot!=1)
            { Detail=TEXT("The newest temporary account slot could not be restored."); return false; }
        }
        Detail=TEXT("MainMenu DreamWorld Register Save Reload Login Town");
        return true;
    };
    const bool bOK=Check();
    bool bClean=true;
    for (const FString* File : {&SlotA,&SlotB})
        if (UGameplayStatics::DoesSaveGameExist(*File,0) && !UGameplayStatics::DeleteGameInSlot(*File,0))
            bClean=false;
    if (!bClean) { Detail=TEXT("Could not remove temporary build-check saves."); return false; }
    return bOK;
}

bool UDreamAccounts::Flush()
{
#if PLATFORM_WINDOWS
    using namespace DreamAuth;
    if (!CanWrite() || Revision >= MAX_int64 - 1) return false;
    const int32 Target = LastSlot == 0 ? 1 : 0;
    const FString AccountSlot=Slot(Target,SlotGroup);
    ++Revision;
    TArray<uint8> Data;
    TArray<uint8> Check;
    DreamProof::Bytes Digest{};
    bool bSaved = false;
    if (IsSane() && UGameplayStatics::SaveGameToMemory(this, Data) &&
        Data.Num() <= MAX_int32 - 32 && FCng::Digest(Data.GetData(), Data.Num(), nullptr, Digest))
    {
        Data.Append(Digest.data(), 32);
        bSaved = UGameplayStatics::SaveDataToSlot(Data, AccountSlot, 0) &&
                 UGameplayStatics::LoadDataFromSlot(Check, AccountSlot, 0) && Data == Check;
    }
    if (!bSaved)
    {
        --Revision;
        UE_LOG(LogDreamAccounts, Error, TEXT("Account write or readback failed for %s. Previous slot retained."), *AccountSlot);
        return false;
    }
    LastSlot = Target;
    return true;
#else
    return false;
#endif
}

#if WITH_DEV_AUTOMATION_TESTS && PLATFORM_WINDOWS
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDreamCredentialTest, "TheSimpsonsUE5.Accounts.Credentials",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDreamCredentialTest::RunTest(const FString& Parameters)
{
    using namespace DreamAuth;
    FDreamAccountRecord Legacy;
    Legacy.Profile.Name = TEXT("test_user");
    Legacy.Profile.RP = 1170;
    if (!TestTrue(TEXT("Initialize legacy town"), FirstTown(Legacy))) return false;
    TestEqual(TEXT("Preserve previous RP"), Legacy.Profile.RP, 1170);
    TestFalse(TEXT("Never replace an existing town on migration"), FirstTown(Legacy));
    DreamTown::Town Restored{};
    if (!TestTrue(TEXT("Read packed town"), ReadTown(Legacy.TownData, Restored))) return false;
    TArray<int32> Again;
    TestTrue(TEXT("Town round trip"), WriteTown(Restored, Again) && Again == Legacy.TownData);
    Again.SetNum(Again.Num()-1);
    TestFalse(TEXT("Reject incomplete town"), ReadTown(Again, Restored));
    DreamTown::MidwayFinish(Restored,1,3200,3,38);
    if (!TestTrue(TEXT("Prepare previous release account"),WriteTown(Restored,Legacy.TownData))) return false;
    Legacy.TownData.SetNum(DreamTown::MidwayFieldCount);
    if (!TestTrue(TEXT("Upgrade a format 3 account"),MigrateTown(Legacy,3) &&
        ReadTown(Legacy.TownData,Restored) && Restored.midBest[1]==3200 && !Restored.todayDay)) return false;
    DreamTown::TodayOpen(Restored,20223,true);
    DreamTown::TodayAdvance(Restored,1,1000);
    if (!TestTrue(TEXT("Prepare a format 4 save"),WriteTown(Restored,Legacy.TownData))) return false;
    Legacy.TownData.SetNum(DreamTown::TodaySaveFieldCount);
    if (!TestTrue(TEXT("Preserve paid daily progress on upgrade"),MigrateTown(Legacy,4) &&
        ReadTown(Legacy.TownData,Restored) && DreamTown::TodayCompleted(Restored)==1 &&
        Restored.midBest[1]==3200 && !DreamTown::FamilyTotal(Restored))) return false;
    TestTrue(TEXT("Restore route progress and prevent a second award"),
        DreamTown::FamilyFinish(Restored,0,2,725,1300)==20 && WriteTown(Restored,Legacy.TownData) &&
        ReadTown(Legacy.TownData,Restored) && DreamTown::FamilyUnlocked(Restored,1) &&
        Restored.familyBest[0]==725 && Restored.familyTicks[0]==1300 &&
        DreamTown::FamilyFinish(Restored,0,2,725,1300)==0);
    Legacy.TownData.SetNum(DreamTown::FamilySaveFieldCount);
    if (!TestTrue(TEXT("Keep route records when upgrading a format 5 account"),MigrateTown(Legacy,5) &&
        ReadTown(Legacy.TownData,Restored) && Restored.familyStars[0]==2 &&
        Restored.familyBest[0]==725 && !Restored.questStep)) return false;
    Restored.questStep=1; Restored.shopOwned=0xfff; Restored.shopDisplay=0x743;
    TestTrue(TEXT("Preserve active quest and shop display on an account"),WriteTown(Restored,Legacy.TownData) &&
        ReadTown(Legacy.TownData,Restored) && Restored.questStep==1 &&
        Restored.shopOwned==0xfff && Restored.shopDisplay==0x743);
    Legacy.TownData.SetNum(DreamTown::StorySaveFieldCount);
    if (!TestTrue(TEXT("Keep campaign and lawn when upgrading a format 6 account"),
        MigrateTown(Legacy,6) && ReadTown(Legacy.TownData,Restored) && Restored.questStep==1 &&
        Restored.shopOwned==0xfff && Restored.shopDisplay==0x743 && !DreamTown::ReelTotal(Restored))) return false;
    Restored.reelBest[1]=5825; Restored.reelBest[8]=7750;
    if (!TestTrue(TEXT("Preserve nonconsecutive Dream Reels scores"),
        WriteTown(Restored,Legacy.TownData) && ReadTown(Legacy.TownData,Restored) &&
        Restored.reelBest[1]==5825 && Restored.reelBest[8]==7750 && !Restored.reelBest[0])) return false;
    Legacy.TownData.SetNum(DreamTown::ReelSaveFieldCount);
    if (!TestTrue(TEXT("Format 7 keeps reel records with an empty After Dark ledger"),
        MigrateTown(Legacy,7) && ReadTown(Legacy.TownData,Restored) &&
        Restored.reelBest[1]==5825 && Restored.reelBest[8]==7750 && !DreamTown::NightTotal(Restored))) return false;
    Restored.tickets=DreamTown::MaxTickets;
    const int Top=AfterDark::Target(6,3);
    if (!TestTrue(TEXT("Bank a first marathon win, then reload without paying for it twice"),
        DreamTown::NightFinish(Restored,6,Top)==24 && WriteTown(Restored,Legacy.TownData) &&
        ReadTown(Legacy.TownData,Restored) && Restored.nightBest[6]==Top && Restored.nightPending==24 &&
        DreamTown::NightFinish(Restored,6,Top)==0 && Restored.nightPlays[6]==2)) return false;
    Legacy.TownData.SetNum(DreamTown::NightSaveFieldCount);
    if (!TestTrue(TEXT("A v8 town retains After Dark and starts with no new crew or land"),
        MigrateTown(Legacy,8) && ReadTown(Legacy.TownData,Restored) && Restored.nightBest[6]==Top &&
        Restored.nightPending==24 && !Restored.crew[6] && !Restored.training[7] && !Restored.expansion)) return false;
    Restored.expansion=3;
    Restored.kind[63]=2;
    Restored.level[63]=1;
    Restored.crew[6]=1;
    Restored.training[7]=7;
    if (!TestTrue(TEXT("Save and restore an outer lot, a trained courier and a pending recruit"),
        WriteTown(Restored,Legacy.TownData) && ReadTown(Legacy.TownData,Restored) && Restored.expansion==3 &&
        Restored.kind[63]==2 && Restored.level[63]==1 && Restored.crew[6]==1 && Restored.training[7]==7)) return false;
    Legacy.TownData.SetNum(DreamTown::LegacyFieldCount);
    Legacy.TownData[0]=736;
    const TArray<int32> OriginalTown=Legacy.TownData;
    TestFalse(TEXT("No implicit downgrade of a truncated save"),ReadTown(Legacy.TownData,Restored));
    if (!TestTrue(TEXT("Upgrade a format 2 account"),MigrateTown(Legacy,2) && ReadTown(Legacy.TownData,Restored))) return false;
    TestTrue(TEXT("Keep old town, profile and fresh booths"),Restored.cash==736 && Legacy.Profile.RP==1170 &&
        !DreamTown::HasMidway(Restored));
    Legacy.TownData.SetNum(DreamTown::LegacyFieldCount);
    TestTrue(TEXT("Keep all original fields"),Legacy.TownData==OriginalTown);
    Legacy.TownData.SetNum(DreamTown::LegacyFieldCount-1);
    TestFalse(TEXT("Refuse damaged format 2 town"),MigrateTown(Legacy,2));
    const FString Salt = TEXT("000102030405060708090A0B0C0D0E0F");
    const FString Nonce = Salt + TEXT("101112131415161718191A1B1C1D1E1F");
    FString Proof, Verifier;
    TestTrue(TEXT("Reject reserved bot name"), !UDreamAccounts::ValidName(TEXT("BOT_042")));
    TestTrue(TEXT("Reject a short password"),
        !UDreamAccounts::MakeProof(TEXT("Test_User"), TEXT("short"), false, Salt, Nonce, Proof, Verifier));
    if (!TestTrue(TEXT("Derive challenge proof"),
        UDreamAccounts::MakeProof(TEXT("Test_User"), TEXT("Springfield test 42!"), false,
                                  Salt, Nonce, Proof, Verifier))) return false;
    TestTrue(TEXT("No login envelope"), Verifier.IsEmpty());
    TestEqual(TEXT("PBKDF2 and proof vector"), Proof,
              FString(TEXT("5812CCC4EDE55DB2F917956B362887CAEED32FA042169685BE3C4C2B1EAED3B9")));

    FDreamEphemeral Host;
    FString HostPublic;
    if (!TestTrue(TEXT("Host ephemeral key"), Host.Generate(HostPublic))) return false;
    const FString RegistrationNonce = Nonce + HostPublic;
    if (!TestTrue(TEXT("Registration proof"),
        UDreamAccounts::MakeProof(TEXT("Test_User"), TEXT("Springfield test 42!"), true,
                                  Salt, RegistrationNonce, Proof, Verifier))) return false;
    const FString Peer = Verifier.Left(PublicDigits);
    const std::string Context = Message(TEXT("test_user"), true, Salt, RegistrationNonce, Peer);
    DreamProof::Secret Agreement, Stored;
    DreamProof::Bytes Envelope{}, RawProof{};
    if (!TestTrue(TEXT("Open P-256 envelope"),
        Host.Agree(Peer, Agreement.Value) && Decode(Verifier.Mid(PublicDigits), Envelope) &&
        Decode(Proof, RawProof) && DreamProof::Wrap<FCng>(Agreement.Value, Context, Envelope, Stored.Value)))
        return false;
    TestEqual(TEXT("Verifier vector"), Encode(Stored.Value),
              FString(TEXT("0B145D294C8B3AD8B97024F620BD5BEB90D7E26E4DF2D2F4715030199F1AD135")));
    TestTrue(TEXT("Registration signature"), DreamProof::Verify<FCng>(RawProof, Stored.Value, Context));
    RawProof[21] ^= 1;
    TestFalse(TEXT("Modified proof"), DreamProof::Verify<FCng>(RawProof, Stored.Value, Context));
    return true;
}
#endif
