#include "DreamHost.h"
#include "DreamSettings.h"
#include "DreamTown.h"
#include "Dom/JsonObject.h"
#include "Dom/JsonValue.h"
#include "Serialization/JsonReader.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"
#include "Policies/CondensedJsonPrintPolicy.h"
#include <type_traits>

namespace
{
FString BotPath()
{
    return FPaths::ProjectSavedDir()/TEXT("SaveGames")/TEXT("PlayerBots.json");
}

constexpr int32 BotSaveFormat = 2;

bool PutBotTown(FJsonObject& Obj, const DreamTown::Town& In)
{
    if (!DreamTown::Valid(In)) return false;
    DreamTown::Town Copy=In;
    TArray<TSharedPtr<FJsonValue>> Data;
    Data.Reserve(DreamTown::FieldCount);
    DreamTown::Fields(Copy,[&Data](int& Value){ Data.Add(MakeShared<FJsonValueNumber>(double(Value))); });
    if (Data.Num()!=DreamTown::FieldCount) return false;
    Obj.SetArrayField(TEXT("town"),MoveTemp(Data));
    return true;
}

bool GetBotTown(const FJsonObject& Obj, int32 Format, int32 Id, DreamTown::Town& Out)
{
    DreamTown::Town Checked{};
    if (Format==1)
    {
        // Only v0.1.0's original snapshot may legitimately lack town data.
        if (Obj.HasField(TEXT("town"))) return false;
        DreamTown::Start(Checked,Id);
    }
    else
    {
        const TArray<TSharedPtr<FJsonValue>>* Data=nullptr;
        if (Format!=BotSaveFormat || !Obj.TryGetArrayField(TEXT("town"),Data) ||
            !Data || Data->Num()!=DreamTown::FieldCount) return false;
        bool bValid=true;
        int32 Index=0;
        DreamTown::Fields(Checked,[&](int& Value)
        {
            const auto& Item=(*Data)[Index++];
            double N=0;
            if (!Item.IsValid() || Item->Type!=EJson::Number || !Item->TryGetNumber(N) ||
                !(N>=0 && N<=1000000000.0) || N!=double(int32(N))) { bValid=false; return; }
            Value=int32(N);
        });
        if (!bValid || Index!=Data->Num()) return false;
    }
    if (!DreamTown::Valid(Checked)) return false;
    Out=Checked;
    return true;
}

bool Restore(const FString& File, TArray<FDreamSeat>& Result, bool* Newer=nullptr)
{
    if (Newer) *Newer=false;
    if (IFileManager::Get().FileSize(*File)>32000000) return false;
    FString Text;
    TSharedPtr<FJsonObject> Root;
    if (!FFileHelper::LoadFileToString(Text,*File) ||
        !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text),Root) || !Root.IsValid()) return false;
    const TArray<TSharedPtr<FJsonValue>>* Rows=nullptr;
    double Version=0, Expected=0;
    if (!Root->HasTypedField<EJson::Number>(TEXT("format")) ||
        !Root->TryGetNumberField(TEXT("format"),Version)) return false;
    if (Version>BotSaveFormat && Newer) *Newer=true;
    if ((Version!=1 && Version!=BotSaveFormat) || !Root->HasTypedField<EJson::Number>(TEXT("count")) ||
        !Root->TryGetNumberField(TEXT("count"),Expected) || !(Expected>=0 && Expected<=10000) ||
        !Root->TryGetArrayField(TEXT("bots"),Rows) || !Rows || double(Rows->Num())!=Expected) return false;
    const int32 Format=int32(Version), Count=Rows->Num();
    TArray<FDreamSeat> Temp;
    Temp.Reserve(Count);
    for (const auto& Row : *Rows)
    {
        if (!Row.IsValid() || Row->Type!=EJson::Object) return false;
        const TSharedPtr<FJsonObject> Obj=Row->AsObject();
        if (!Obj.IsValid()) return false;
        auto& S=Temp.AddDefaulted_GetRef();
        bool bValid=true;
        Dream::Fields(S.Run,[&](const char* Key, auto& Value)
        {
            using T=std::remove_reference_t<decltype(Value)>;
            double N=0;
            const FString FieldName(UTF8_TO_TCHAR(Key));
            if (!Obj->TryGetNumberField(FieldName,N) || !FMath::IsFinite(N) ||
                N < -1000000000.0 || N > 1000000000.0) { bValid=false; return; }
            if constexpr (std::is_integral_v<T>) if (double(int32(N))!=N) { bValid=false; return; }
            if constexpr (std::is_same_v<T,bool>) if (N!=0 && N!=1) { bValid=false; return; }
            Value=static_cast<T>(N);
        });
        double Rest=0;
        if (!bValid || !Dream::Valid(S.Run) || !S.Run.bot || S.Run.id!=Temp.Num() || S.Run.race ||
            !Obj->TryGetNumberField(TEXT("rest"),Rest) || !(Rest>=0 && Rest<=30)) return false;
        if (!GetBotTown(*Obj,Format,S.Run.id,S.Town)) return false;
        S.Rest=float(Rest);
    }
    Result=MoveTemp(Temp);
    return true;
}
}

void ADreamWorldMode::LoadBots()
{
    if (!HasAuthority() || GetNetMode()==NM_Client) return;
    Bots=FMath::Clamp(GetDefault<UDreamSettings>()->BotCount,0,10000);
    Seats.Reserve(Bots+512);
    TArray<FDreamSeat> Saved;
    const FString File=BotPath(), Backup=File+TEXT(".bak");
    if (IFileManager::Get().FileExists(*File) || IFileManager::Get().FileExists(*Backup))
    {
        bool bFuture=false;
        if (!Restore(File,Saved,&bFuture))
        {
            if (bFuture)
            {
                bCanWriteBots=false;
                UE_LOG(LogTemp,Error,TEXT("Newer player bot format found. Keeping saves untouched and running temporary bots."));
            }
            else if (!Restore(Backup,Saved))
            {
                bCanWriteBots=false;
                UE_LOG(LogTemp,Error,TEXT("Both bot saves are invalid. Running fresh bots in memory. Restore the original files to resume saving."));
            }
            else
            {
                UE_LOG(LogTemp,Warning,TEXT("Loaded the previous player bot snapshot."));
            }
        }
    }
    for (int32 Id=1;Id<=Bots;++Id)
    {
        FDreamSeat& S=Seats.Add(Id);
        if (Saved.IsValidIndex(Id-1)) S=MoveTemp(Saved[Id-1]);
        else
        {
            S.Run.id=Id; S.Run.bot=true;
            DreamTown::Start(S.Town,Id);
            S.Run.unlocks=511;
            Dream::Enter(S.Run,(Id-1)%Dream::LevelCount);
            // Distribute along the opening section using real, legal inputs.
            const int32 Advance=(Id*137)%175;
            for (int32 K=0;K<Advance && !S.Run.outcome;++K)
                Dream::Step(S.Run,Dream::Bot(S.Run),1.f/30.f);
        }
        S.Name=FString::Printf(TEXT("bot_%04d"),Id);
        S.bBot=true;
    }
    // Keep inactive IDs if the host reduces the bot setting, even down to zero.
    for (int32 I=Bots;I<Saved.Num();++I) Inactive.Add(MoveTemp(Saved[I]));
}
bool ADreamWorldMode::SaveBots()
{
    if (!bCanWriteBots || !HasAuthority() || GetNetMode()==NM_Client) return false;
    const FString File=BotPath(), Staging=File+TEXT(".tmp"), Backup=File+TEXT(".bak");
    IFileManager& Files=IFileManager::Get();
    Files.MakeDirectory(*FPaths::GetPath(File),true);
    TSharedRef<FJsonObject> Root=MakeShared<FJsonObject>();
    TArray<TSharedPtr<FJsonValue>> Rows;
    const int32 Total=Bots+Inactive.Num();
    Rows.Reserve(Total);
    for (int32 Id=1;Id<=Total;++Id)
    {
        FDreamSeat& S=Id<=Bots ? Seats.FindChecked(Id) : Inactive[Id-Bots-1];
        // In-progress ranked contests are void on restart. Restore the exact pre-race adventure.
        auto R=S.Rival ? S.Before : S.Run;
        if (!R.bot || R.id!=Id || R.race || !Dream::Valid(R)) return false;
        auto Obj=MakeShared<FJsonObject>();
        Dream::Fields(R,[&](const char* Key,auto& Value){ Obj->SetNumberField(UTF8_TO_TCHAR(Key),double(Value)); });
        Obj->SetNumberField(TEXT("rest"),S.Rest);
        if (!PutBotTown(*Obj,S.Town)) return false;
        Rows.Add(MakeShared<FJsonValueObject>(Obj));
    }
    Root->SetNumberField(TEXT("format"),BotSaveFormat);
    Root->SetNumberField(TEXT("count"),Total);
    Root->SetArrayField(TEXT("bots"),MoveTemp(Rows));
    FString Text;
    auto Writer=TJsonWriterFactory<TCHAR,TCondensedJsonPrintPolicy<TCHAR>>::Create(&Text);
    if (!FJsonSerializer::Serialize(Root,Writer) ||
        !FFileHelper::SaveStringToFile(Text,*Staging,FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM)) return false;
    TArray<FDreamSeat> Check;
    if (!Restore(Staging,Check) || Check.Num()!=Total) return false;
    if (Files.FileExists(*File))
    {
        bool bFuture=false;
        if (Restore(File,Check,&bFuture))
        {
            if (Files.Copy(*Backup,*File,true,false)!=COPY_OK) return false;
        }
        else
        {
            // Preserve rejected data for recovery. Never replace a newer primary.
            if (bFuture) return false;
            const FString Rejected=File+TEXT(".rejected");
            if (Files.FileExists(*Rejected) || Files.Copy(*Rejected,*File,false,false)!=COPY_OK) return false;
        }
    }
    return Files.Move(*File,*Staging,true,false,false,true);
}
void ADreamWorldMode::SaveAll()
{
    if (!bInitialized || !HasAuthority()) return;
    for (auto& Item:Seats) Persist(Item.Value);
    const bool bAccountsOK=Accounts && Accounts->Flush();
    const bool bBotsOK=SaveBots();
    const bool bPlanetOK=SavePlanet();
    if (!bAccountsOK || !bBotsOK || !bPlanetOK)
    {
        UE_LOG(LogTemp,Error,TEXT("Dream save incomplete. Accounts %d, bots %d, planet %d."),int(bAccountsOK),int(bBotsOK),int(bPlanetOK));
        for (auto& Item:Seats) if (auto* PC=Item.Value.Owner.Get())
            if (PC->IsLocalController()) PC->ClientMessageDream(TEXT("Save incomplete. Check disk access and the host log."),false);
    }
}

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDreamBotTownDataTest, "TheSimpsonsUE5.Towns.BotData",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FDreamBotTownDataTest::RunTest(const FString& Parameters)
{
    const TSharedRef<FJsonObject> Row=MakeShared<FJsonObject>();
    DreamTown::Town Old{}, Reloaded{};
    if (!TestTrue(TEXT("Migrate a legacy bot"), GetBotTown(*Row,1,91,Old))) return false;
    TestFalse(TEXT("Do not synthesize missing modern town data"), GetBotTown(*Row,BotSaveFormat,91,Reloaded));
    if (!TestTrue(TEXT("Write valid bot town"), PutBotTown(*Row,Old))) return false;
    TestFalse(TEXT("Reject mixed schema"), GetBotTown(*Row,1,91,Reloaded));
    FString Text;
    auto Writer=TJsonWriterFactory<>::Create(&Text);
    TSharedPtr<FJsonObject> Decoded;
    if (!TestTrue(TEXT("JSON round trip"), FJsonSerializer::Serialize(Row,Writer) &&
        FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text),Decoded) && Decoded.IsValid() &&
        GetBotTown(*Decoded,BotSaveFormat,91,Reloaded))) return false;
    TArray<int32> A,B;
    DreamTown::Fields(Old,[&A](int& N){ A.Add(N); });
    DreamTown::Fields(Reloaded,[&B](int& N){ B.Add(N); });
    TestTrue(TEXT("Preserve every field"), A==B && A.Num()==DreamTown::FieldCount);
    TArray<TSharedPtr<FJsonValue>> Bad=Decoded->GetArrayField(TEXT("town"));
    Bad[0]=MakeShared<FJsonValueNumber>(1.5);
    Decoded->SetArrayField(TEXT("town"),Bad);
    TestFalse(TEXT("Reject fractional data"), GetBotTown(*Decoded,BotSaveFormat,91,Reloaded));
    Bad[0]=MakeShared<FJsonValueNumber>(double(A[0]));
    Bad.SetNum(Bad.Num()-1);
    Decoded->SetArrayField(TEXT("town"),MoveTemp(Bad));
    TestFalse(TEXT("Reject truncated data"), GetBotTown(*Decoded,BotSaveFormat,91,Reloaded));
    return true;
}
#endif
