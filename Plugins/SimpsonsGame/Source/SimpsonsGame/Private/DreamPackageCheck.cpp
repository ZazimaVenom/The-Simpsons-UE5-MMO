#include "DreamPackageCheck.h"

#include "DreamHost.h"
#include "Engine/World.h"
#include "Engine/Texture2D.h"
#include "UObject/UObjectGlobals.h"
#include "HAL/PlatformMisc.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
#include "Misc/Paths.h"

// Verify a freshly staged Win64 executable. Only the child process receives
// the per-run identifier. There is no console command, RPC or public listener.
namespace DreamPackageCheck
{
static FString ReportPath()
{
#if PLATFORM_WINDOWS && !WITH_EDITOR
    const FString Token=FPlatformMisc::GetEnvironmentVariable(TEXT("SIMPSONS_PACKAGE_TEST_ID"));
    const FString Temp=FPlatformMisc::GetEnvironmentVariable(TEXT("TEMP"));
    FGuid Id;
    if (!Temp.IsEmpty() && Token.Len()==32 && FGuid::ParseExact(Token,EGuidFormats::Digits,Id) && Id.IsValid())
        return FPaths::Combine(Temp,TEXT("SimpsonsUE5-")+Id.ToString(EGuidFormats::Digits)+TEXT(".txt"));
#endif
    return FString();
}

static const FString& Report()
{
    static const FString Name=ReportPath();
    return Name;
}

bool Active() { return !Report().IsEmpty(); }

void Finish(bool bPassed,const FString& Detail)
{
    static bool bFinished=false;
    if (!Active() || bFinished) return;
    bFinished=true;
    const FString Message=FString(bPassed ? TEXT("PASS ") : TEXT("FAIL "))+Detail;
    // An absent or incomplete report fails the external check even on exit 0.
    FFileHelper::SaveStringToFile(Message,*Report(),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
    FPlatformMisc::RequestExit(false,TEXT("DreamPackageCheck::Finish"));
}

// Exercise the same cooked object paths used by the native widgets. This
// check only runs in the isolated packaging process, never in normal login.
static bool HasBlockPartyArt()
{
    return LoadObject<UTexture2D>(nullptr,TEXT("/Game/Simpsons/Art/Crew_Cast.Crew_Cast")) &&
           LoadObject<UTexture2D>(nullptr,TEXT("/Game/Simpsons/Art/Crew_Green.Crew_Green"));
}

void CheckWorld(ADreamWorldMode* Mode,UDreamInstance* Instance)
{
    if (!Active()) return;
    if (!Mode || !Mode->GetWorld() || Mode->GetNetMode()!=NM_Standalone ||
        !Mode->GetWorld()->GetMapName().EndsWith(TEXT("DreamWorld")) ||
        !Instance || !Instance->bOpeningHost || !Instance->bRegister || Instance->LoginName!=TEXT("buildcheck") ||
        Instance->Secret.IsEmpty())
    {
        Finish(false,TEXT("DreamWorld did not receive the menu registration request."));
        return;
    }
    if (!HasBlockPartyArt())
    {
        Instance->ClearSecret();
        Finish(false,TEXT("Missing cooked Block Party art. Check Crew_Cast and Crew_Green in the staged build."));
        return;
    }
    FString Detail;
    const bool bPassed=UDreamAccounts::VerifyPackagedLogin(Mode,Instance->LoginName,Instance->Secret,Detail);
    Instance->ClearSecret();
    Finish(bPassed,Detail);
}
}
