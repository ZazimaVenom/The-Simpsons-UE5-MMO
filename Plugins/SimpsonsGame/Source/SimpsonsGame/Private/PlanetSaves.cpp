#include "DreamHost.h"
#include "DreamPlanet.h"

#include "Dom/JsonObject.h"
#include "Dom/JsonValue.h"
#include "HAL/FileManager.h"
#include "Misc/Crc.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
#include "Misc/Paths.h"
#include "Policies/CondensedJsonPrintPolicy.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"

#if PLATFORM_WINDOWS
#include "Windows/WindowsHWrapper.h"
#endif

// The ledger stores durable town identities and settled land claims. Seat ids,
// running battles, client requests and stream cursors are session-local.
namespace SpringfieldLedger
{
constexpr int32 Format=1;
enum class ERead : uint8 { Missing, Valid, Broken, Newer };

static FString Path()
{
    return FPaths::ProjectSavedDir()/TEXT("SaveGames")/TEXT("SpringfieldPlanet.json");
}

static bool IsTownName(const FString& Name)
{
    if (Name.Len()<3 || Name.Len()>20 || !Name.Equals(Name.ToLower(),ESearchCase::CaseSensitive)) return false;
    if (!Name.StartsWith(TEXT("bot_"))) return UDreamAccounts::ValidName(Name);
    // Mirror LoadBots. Avoid accepting a player alias or a bot id with an
    // alternative spelling, even for currently inactive bots.
    if (Name.Len()!=8 && Name.Len()!=9) return false;
    int32 Id=0;
    for (int32 I=4;I<Name.Len();++I)
    {
        if (Name[I]<TEXT('0') || Name[I]>TEXT('9')) return false;
        Id=10*Id+(Name[I]-TEXT('0'));
    }
    return Id>=1 && Id<=10000 && Name.Equals(FString::Printf(TEXT("bot_%04d"),Id),ESearchCase::CaseSensitive);
}

static bool Number(const FJsonObject& Obj,const TCHAR* Key,int32 Low,int32 High,int32& Out)
{
    double V=0;
    // Check the type before TryGetNumberField, which also accepts numeric strings.
    if (!Obj.HasTypedField<EJson::Number>(Key) || !Obj.TryGetNumberField(Key,V) ||
        !(V>=Low && V<=High) || V!=double(int32(V))) return false;
    Out=int32(V);
    return true;
}

static bool ValidLot(const FPlanetLot& Lot,int32 Count)
{
    return IsTownName(Lot.Name) && Lot.bBot==Lot.Name.StartsWith(TEXT("bot_")) &&
        Lot.Owner>=0 && Lot.Owner<=Count && Lot.Protection>=0 && Lot.Protection<=86400 &&
        Lot.Version>=1 && Lot.Version<=2000000000 && Lot.YieldSeconds>=0 && Lot.YieldSeconds<=59;
}

static uint32 HashRow(uint32 Previous,const FPlanetLot& Lot)
{
    // Canonical text avoids compiler layout, TCHAR width and JSON whitespace
    // dependencies. This is a corruption check, not a source of authority.
    const FString Row=FString::Printf(TEXT("%s|%d|%d|%d|%d|%d\n"),*Lot.Name,int(Lot.bBot),Lot.Owner,Lot.Protection,Lot.Version,Lot.YieldSeconds);
    return FCrc::StrCrc32(*Row,Previous);
}

static bool Encode(const TArray<FPlanetLot>& Lots,FString& Text)
{
    if (Lots.Num()>DreamPlanet::MaxSlots) return false;
    TArray<TSharedPtr<FJsonValue>> Rows;
    Rows.Reserve(Lots.Num());
    TSet<FString> Seen;
    Seen.Reserve(Lots.Num());
    uint32 Sum=0;
    for (const FPlanetLot& Lot:Lots)
    {
        if (!ValidLot(Lot,Lots.Num()) || Seen.Contains(Lot.Name)) return false;
        Seen.Add(Lot.Name);
        auto Row=MakeShared<FJsonObject>();
        Row->SetStringField(TEXT("name"),Lot.Name);
        Row->SetBoolField(TEXT("bot"),Lot.bBot);
        Row->SetNumberField(TEXT("owner"),Lot.Owner);
        Row->SetNumberField(TEXT("protection"),Lot.Protection);
        Row->SetNumberField(TEXT("version"),Lot.Version);
        Row->SetNumberField(TEXT("yieldSeconds"),Lot.YieldSeconds);
        Rows.Add(MakeShared<FJsonValueObject>(Row));
        Sum=HashRow(Sum,Lot);
    }
    auto Root=MakeShared<FJsonObject>();
    Root->SetNumberField(TEXT("format"),Format);
    Root->SetNumberField(TEXT("count"),Lots.Num());
    Root->SetStringField(TEXT("crc"),FString::Printf(TEXT("%08X"),Sum));
    Root->SetArrayField(TEXT("lots"),MoveTemp(Rows));
    Text.Reset();
    auto Writer=TJsonWriterFactory<TCHAR,TCondensedJsonPrintPolicy<TCHAR>>::Create(&Text);
    return FJsonSerializer::Serialize(Root,Writer);
}

static ERead Decode(const FString& Text,TArray<FPlanetLot>& Result)
{
    TSharedPtr<FJsonObject> Root;
    if (!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text),Root) || !Root.IsValid())
        return ERead::Broken;
    double Schema=0;
    if (!Root->HasTypedField<EJson::Number>(TEXT("format")) ||
        !Root->TryGetNumberField(TEXT("format"),Schema)) return ERead::Broken;
    if (Schema>Format) return ERead::Newer;
    const TArray<TSharedPtr<FJsonValue>>* Rows=nullptr;
    int32 Count=0;
    FString Check;
    if (Schema!=Format || !Number(*Root,TEXT("count"),0,DreamPlanet::MaxSlots,Count) ||
        !Root->HasTypedField<EJson::String>(TEXT("crc")) || !Root->TryGetStringField(TEXT("crc"),Check) ||
        !Root->TryGetArrayField(TEXT("lots"),Rows) || !Rows || Rows->Num()!=Count) return ERead::Broken;
    TArray<FPlanetLot> Loaded;
    Loaded.Reserve(Count);
    TSet<FString> Seen;
    Seen.Reserve(Count);
    uint32 Sum=0;
    for (const auto& Entry:*Rows)
    {
        if (!Entry.IsValid() || Entry->Type!=EJson::Object) return ERead::Broken;
        const auto Row=Entry->AsObject();
        FPlanetLot& Lot=Loaded.AddDefaulted_GetRef();
        if (!Row.IsValid() || !Row->HasTypedField<EJson::String>(TEXT("name")) ||
            !Row->TryGetStringField(TEXT("name"),Lot.Name) ||
            !Row->HasTypedField<EJson::Boolean>(TEXT("bot")) || !Row->TryGetBoolField(TEXT("bot"),Lot.bBot) ||
            !Number(*Row,TEXT("owner"),0,Count,Lot.Owner) ||
            !Number(*Row,TEXT("protection"),0,86400,Lot.Protection) ||
            !Number(*Row,TEXT("version"),1,2000000000,Lot.Version) ||
            !Number(*Row,TEXT("yieldSeconds"),0,59,Lot.YieldSeconds) ||
            !ValidLot(Lot,Count) || Seen.Contains(Lot.Name)) return ERead::Broken;
        Seen.Add(Lot.Name);
        Sum=HashRow(Sum,Lot);
    }
    if (!Check.Equals(FString::Printf(TEXT("%08X"),Sum),ESearchCase::CaseSensitive)) return ERead::Broken;
    // A later slot can own a site in an earlier district. Only build the
    // reverse index once every slot and all of its references are checked.
    for (int32 I=0;I<Count;++I)
        if (Loaded[I].Owner) Loaded[Loaded[I].Owner-1].Owned.Add(I+1);
    Result=MoveTemp(Loaded);
    return ERead::Valid;
}

static ERead Read(const FString& File,TArray<FPlanetLot>& Result)
{
    IFileManager& Files=IFileManager::Get();
    if (!Files.FileExists(*File)) return Files.DirectoryExists(*File) ? ERead::Broken : ERead::Missing;
    const int64 Size=Files.FileSize(*File);
    if (Size<=0 || Size>int64(DreamPlanet::MaxSlots)*160+65536) return ERead::Broken;
    FString Text;
    if (!FFileHelper::LoadFileToString(Text,*File)) return ERead::Broken;
    return Decode(Text,Result);
}

// The two names are always in the same SaveGames directory. Windows is the
// shipping platform. Publish with a single replacing rename there so that a
// failed attempt cannot first delete the file the host was relying on.
static bool Publish(const FString& Temp,const FString& File)
{
    IFileManager& Files=IFileManager::Get();
#if PLATFORM_WINDOWS
    const FString Source=Files.ConvertToAbsolutePathForExternalAppForWrite(*Temp);
    const FString Target=Files.ConvertToAbsolutePathForExternalAppForWrite(*File);
    return ::MoveFileExW(*Source,*Target,MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)!=0;
#else
    return Files.Move(*File,*Temp,true,false,false,true);
#endif
}

static bool Restore(const FString& File,TArray<FPlanetLot>& Lots,bool& bRecovered)
{
    bRecovered=false;
    const ERead Primary=Read(File,Lots);
    if (Primary==ERead::Valid) return true;
    if (Primary==ERead::Newer) return false;
    const ERead Backup=Read(File+TEXT(".bak"),Lots);
    if (Backup==ERead::Valid) { bRecovered=true; return true; }
    if (Primary!=ERead::Missing || Backup!=ERead::Missing) return false;
    // An upgrade from a pre-planet save or a new world starts with no slots.
    Lots.Reset();
    return true;
}

static bool Commit(const FString& File,const TArray<FPlanetLot>& Lots)
{
    FString Text;
    if (!Encode(Lots,Text)) return false;
    IFileManager& Files=IFileManager::Get();
    Files.MakeDirectory(*FPaths::GetPath(File),true);
    const FString Temp=File+TEXT(".tmp"), Backup=File+TEXT(".bak");
    TArray<FPlanetLot> Check;
    const ERead Primary=Read(File,Check);
    if (Primary==ERead::Newer) return false;
    const ERead Previous=Read(Backup,Check);
    if (Previous==ERead::Newer || (Primary!=ERead::Valid && Previous!=ERead::Valid &&
        (Primary!=ERead::Missing || Previous!=ERead::Missing))) return false;
    if (!FFileHelper::SaveStringToFile(Text,*Temp,FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM) ||
        Read(Temp,Check)!=ERead::Valid || Check.Num()!=Lots.Num()) return false;
    if (Primary==ERead::Valid || Previous!=ERead::Valid)
    {
        // Establish a recovery copy on the very first write as well. Never
        // copy a rejected primary on top of the only known good backup.
        const FString Staging=Backup+TEXT(".tmp");
        const FString& From=Primary==ERead::Valid ? File : Temp;
        if (Files.Copy(*Staging,*From,true,false)!=COPY_OK || Read(Staging,Check)!=ERead::Valid ||
            !Publish(Staging,Backup)) return false;
    }
    if (Primary==ERead::Broken)
    {
        FString Rejected=File+TEXT(".rejected");
        if (Files.FileExists(*Rejected)) Rejected+=TEXT(".")+FGuid::NewGuid().ToString();
        if (Files.Copy(*Rejected,*File,false,false)!=COPY_OK) return false;
    }
    return Publish(Temp,File);
}
} // namespace SpringfieldLedger

bool ADreamWorldMode::LoadPlanet()
{
    if (!HasAuthority() || GetNetMode()==NM_Client) return false;
    bool bRecovered=false;
    if (!SpringfieldLedger::Restore(SpringfieldLedger::Path(),PlanetLots,bRecovered))
    {
        bPlanetWritable=false;
        UE_LOG(LogTemp,Error,TEXT("Cannot load SpringfieldPlanet.json. Keep the current files and restore a compatible host backup."));
        return false;
    }
    PlanetNames.Reset();
    PlanetNames.Reserve(PlanetLots.Num());
    for (int32 I=0;I<PlanetLots.Num();++I) PlanetNames.Add(PlanetLots[I].Name,I+1);
    bPlanetWritable=true;
    bPlanetDirty=bRecovered;
    if (bRecovered) UE_LOG(LogTemp,Warning,TEXT("Recovered the previous Springfield planet snapshot."));
    return true;
}

bool ADreamWorldMode::SavePlanet()
{
    if (!HasAuthority() || GetNetMode()==NM_Client || !bPlanetWritable) return false;
    if (!bPlanetDirty) return true;
    if (!SpringfieldLedger::Commit(SpringfieldLedger::Path(),PlanetLots))
    {
        UE_LOG(LogTemp,Error,TEXT("Planet save failed. Check the host SaveGames folder, disk space and backup versions."));
        return false;
    }
    bPlanetDirty=false;
    return true;
}

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDreamPlanetLedgerTest,"TheSimpsonsUE5.Planet.Ledger",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FDreamPlanetLedgerTest::RunTest(const FString&)
{
    using namespace SpringfieldLedger;
    TArray<FPlanetLot> Lots;
    Lots.SetNum(3);
    Lots[0].Name=TEXT("bot_0001"); Lots[0].bBot=true;
    Lots[1].Name=TEXT("lisa_91");
    Lots[2].Name=TEXT("bot_10000"); Lots[2].bBot=true;
    Lots[0].Owner=2; Lots[0].Version=22; Lots[0].Protection=75; Lots[0].YieldSeconds=59;
    Lots[2].Owner=2; Lots[2].Version=2000000000; Lots[2].Protection=86400;
    Lots[0].Seat=123; Lots[2].Battle=51;
    FString Text;
    TArray<FPlanetLot> Checked;
    if (!TestTrue(TEXT("Encode active and inactive slots"),Encode(Lots,Text)) ||
        !TestTrue(TEXT("Parse complete ledger"),Decode(Text,Checked)==ERead::Valid && Checked.Num()==3)) return false;
    TestTrue(TEXT("Stable identities"),Checked[0].Name==Lots[0].Name && Checked[1].Name==Lots[1].Name &&
        Checked[2].Name==Lots[2].Name && Checked[0].bBot && !Checked[1].bBot && Checked[2].bBot);
    TestTrue(TEXT("Protection and version"),Checked[0].Owner==2 && Checked[0].Version==22 &&
        Checked[0].Protection==75 && Checked[0].YieldSeconds==59 && Checked[2].Version==2000000000 && Checked[2].Protection==86400);
    TestTrue(TEXT("Reverse ownership rebuilt after loading"),Checked[1].Owned.Num()==2 &&
        Checked[1].Owned[0]==1 && Checked[1].Owned[1]==3 && Checked[0].Owned.Num()==0);
    TestTrue(TEXT("Active seats and fights never restored"),Checked[0].Seat==0 && Checked[2].Battle==0);
    TestTrue(TEXT("Changed identity fails checksum"),
        Decode(Text.Replace(TEXT("lisa_91"),TEXT("lisa_92")),Checked)==ERead::Broken && Checked[1].Name==Lots[1].Name);
    TestTrue(TEXT("Fractional ownership rejected"),
        Decode(Text.Replace(TEXT("\"owner\":2"),TEXT("\"owner\":1.5")),Checked)==ERead::Broken);
    auto Invalid=Lots;
    Invalid[1].Name=TEXT("bot_0001"); Invalid[1].bBot=true;
    TestFalse(TEXT("Duplicate permanent slots rejected"),Encode(Invalid,Text));
    Invalid=Lots; Invalid[1].Name=TEXT("bot_1"); Invalid[1].bBot=true;
    TestFalse(TEXT("Reject noncanonical bot ids"),Encode(Invalid,Text));
    Invalid=Lots; Invalid[1].Owner=4;
    TestFalse(TEXT("Reject ownership outside the ledger"),Encode(Invalid,Text));
    Invalid=Lots; Invalid[1].Protection=86401;
    TestFalse(TEXT("Reject protection outside the supported interval"),Encode(Invalid,Text));

    Invalid=Lots; Invalid[1].YieldSeconds=60;
    TestFalse(TEXT("Reject a whole pending minute"),Encode(Invalid,Text));

    // Verify actual file replacement and rollback in an isolated directory.
    const FString Directory=FPaths::ProjectSavedDir()/TEXT("Automation")/FGuid::NewGuid().ToString();
    const FString File=Directory/TEXT("ledger.json");
    auto DiskTest=[&]()
    {
        bool bRecovered=false;
        if (!TestTrue(TEXT("Fresh planet"),Restore(File,Checked,bRecovered) && !bRecovered && Checked.Num()==0)) return false;
        if (!TestTrue(TEXT("First checkpoint"),Commit(File,Lots))) return false;
        Lots[0].Owner=3;
        if (!TestTrue(TEXT("Second checkpoint"),Commit(File,Lots))) return false;
        if (!TestTrue(TEXT("Newest ownership"),Restore(File,Checked,bRecovered) && !bRecovered &&
            Checked.Num()==3 && Checked[0].Owner==3)) return false;
        if (!FFileHelper::SaveStringToFile(TEXT("{"),*File)) return false;
        if (!TestTrue(TEXT("Bad primary falls back"),Restore(File,Checked,bRecovered) && bRecovered &&
            Checked.Num()==3 && Checked[0].Owner==2)) return false;
        if (!TestTrue(TEXT("Repair keeps the broken primary"),Commit(File,Checked) &&
            IFileManager::Get().FileExists(*(File+TEXT(".rejected"))))) return false;
        if (!FFileHelper::SaveStringToFile(TEXT("{\"format\":2}"),*File)) return false;
        if (!TestTrue(TEXT("Newer format retained"),!Restore(File,Checked,bRecovered) && !Commit(File,Lots))) return false;
        if (!FFileHelper::SaveStringToFile(TEXT("{"),*File) ||
            !FFileHelper::SaveStringToFile(TEXT("{"),*(File+TEXT(".bak")))) return false;
        return TestTrue(TEXT("Cannot replace two invalid files"),!Restore(File,Checked,bRecovered) && !Commit(File,Lots));
    };
    const bool bPassed=DiskTest();
    IFileManager::Get().DeleteDirectory(*Directory,false,true);
    return bPassed;
}
#endif
