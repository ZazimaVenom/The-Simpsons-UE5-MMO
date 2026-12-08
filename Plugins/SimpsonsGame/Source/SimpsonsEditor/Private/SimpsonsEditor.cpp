#include "CoreMinimal.h"
#include "AssetImportTask.h"
#include "AssetToolsModule.h"
#include "DreamHost.h"
#include "DreamScenery.h"
#include "NxtSound.h"
#include "Editor.h"
#include "Engine/Texture2D.h"
#include "Engine/TextureDefines.h"
#include "Engine/World.h"
#include "Factories/MaterialFactoryNew.h"
#include "Factories/WorldFactory.h"
#include "FileHelpers.h"
#include "Framework/Commands/UIAction.h"
#include "GameFramework/PlayerStart.h"
#include "GameFramework/WorldSettings.h"
#include "GameMapsSettings.h"
#include "HAL/FileManager.h"
#include "IAssetTools.h"
#include "Materials/Material.h"
#include "Materials/MaterialExpression.h"
#include "MaterialExpressionIO.h"
#include "Materials/MaterialExpressionMultiply.h"
#include "Materials/MaterialExpressionTextureSampleParameter2D.h"
#include "Materials/MaterialExpressionVectorParameter.h"
#include "Misc/AutomationTest.h"
#include "Misc/MessageDialog.h"
#include "Misc/PackageName.h"
#include "Misc/Paths.h"
#include "Misc/ScopedSlowTask.h"
#include "Modules/ModuleManager.h"
#include "Sound/SoundWave.h"
#include "Styling/AppStyle.h"
#include "ToolMenus.h"
#include "UObject/Package.h"
#include "UObject/SavePackage.h"
#include "UObject/StrongObjectPtrTemplates.h"
#include "UObject/SoftObjectPath.h"
#include "UObject/UObjectGlobals.h"

#define LOCTEXT_NAMESPACE "SimpsonsEditor"
DEFINE_LOG_CATEGORY_STATIC(LogSimpsonsSetup, Log, All);

namespace SimpsonsSetup
{
    const TCHAR* const ArtDir = TEXT("/Game/Simpsons/Art");
    const TCHAR* const SoundDir = TEXT("/Game/Simpsons/Audio");
    const TCHAR* const MapsDir = TEXT("/Game/Simpsons/Maps");
    const TCHAR* const MenuPath = TEXT("/Game/Simpsons/Maps/MainMenu.MainMenu");
    const TCHAR* const WhitePath = TEXT("/Game/Simpsons/Art/White.White");

    struct FSourceItem
    {
        FString File;
        FString Name;
        FString Folder;
        bool bImage;
        FString Package() const { return Folder / Name; }
        FString ObjectPath() const { return Package() + TEXT(".") + Name; }
    };

    static TextureFilter ArtFilter(const FString& Name)
    {
        return Name == TEXT("White") ? TF_Nearest : TF_Bilinear;
    }

    struct FReelAsset { const TCHAR* Stem; int32 Width, Height; };
    static constexpr FReelAsset ReelAssets[] = {
#include "DreamReelAssets.inl"
        {TEXT("Crew_Cast"),2048,1792},
        {TEXT("Crew_Green"),1774,887},
        {TEXT("Night_Icons"),2048,1280},
        {TEXT("Night_Plow"),1254,1254},
        {TEXT("Night_Sky"),1254,1254},
        {TEXT("Night_Space"),1254,1254},
    };
    static const FReelAsset* ReelSpec(const FString& Name)
    {
        for (const FReelAsset& Spec : ReelAssets)
            if (Name.Equals(Spec.Stem,ESearchCase::CaseSensitive)) return &Spec;
        return nullptr;
    }

    static bool Loops(const FString& Name)
    {
        // Victory, loss and opening stings are short cues in the original music bank.
        if (NxtSound::Loop(TCHAR_TO_UTF8(*Name))) return true;
        return Name.StartsWith(TEXT("Music_")) && Name != TEXT("Music_B01_06") &&
            Name != TEXT("Music_B01_07") && Name != TEXT("Music_B04_00");
    }

    static bool Scan(TArray<FSourceItem>& List, FString& Error)
    {
        TSet<FName> Packages;
        Packages.Add(FName(TEXT("/Game/Simpsons/Art/M_Dream")));
        for (const bool bImage : {true, false})
        {
            const FString Root = FPaths::ConvertRelativePathToFull(FPaths::ProjectDir() /
                (bImage ? TEXT("ArtSource") : TEXT("AudioSource")));
            TArray<FString> Files;
            IFileManager::Get().FindFilesRecursive(Files, *Root, bImage ? TEXT("*.png") : TEXT("*.wav"), true, false);
            Files.Sort();
            for (const FString& File : Files)
            {
                FSourceItem Item{File, FPaths::GetBaseFilename(File), bImage ? ArtDir : SoundDir, bImage};
                const FString LongName = Item.Package();
                const FName Key(*LongName);
                if (Packages.Contains(Key) || !FPackageName::IsValidLongPackageName(LongName, false, static_cast<FText*>(nullptr)) ||
                    Item.Name.IsEmpty() || Item.Name.Contains(TEXT(".")))
                {
                    Error = FString::Printf(TEXT("Invalid, duplicate or reserved asset name in %s. Use unique names with letters, digits and underscores."), *File);
                    return false;
                }
                Packages.Add(Key);
                List.Add(MoveTemp(Item));
            }
        }
        auto HasScenery = [&Packages,&Error](const char* Stem)
        {
            const FString SceneName(UTF8_TO_TCHAR(Stem));
            const FString ScenePath=FString(ArtDir) / SceneName;
            if (!Packages.Contains(FName(*ScenePath)))
            {
                Error=FString::Printf(TEXT("Missing remastered backdrop. Restore ArtSource/%s.png from the full source archive."),*SceneName);
                return false;
            }
            return true;
        };
        for (const FReelAsset& Spec : ReelAssets)
        {
            const FString FullPath=FString(ArtDir) / Spec.Stem;
            if (!Packages.Contains(FName(*FullPath)))
            {
                Error=FString::Printf(TEXT("Missing game artwork. Restore ArtSource/%s.png."),Spec.Stem);
                return false;
            }
        }
        for (const char* Stem : DreamScenery::Plates) if (!HasScenery(Stem)) return false;
        for (const char* Stem : DreamScenery::Stones) if (!HasScenery(Stem)) return false;
        for (const TCHAR* Package : {
            TEXT("/Game/Simpsons/Art/Crew_Cast"),
            TEXT("/Game/Simpsons/Art/Crew_Green"),
            TEXT("/Game/Simpsons/Art/Night_Icons"),
            TEXT("/Game/Simpsons/Art/Night_Plow"),
            TEXT("/Game/Simpsons/Art/Night_Sky"),
            TEXT("/Game/Simpsons/Art/Night_Space"),
            TEXT("/Game/Simpsons/Audio/Night_Jazz"),
            TEXT("/Game/Simpsons/Audio/Night_Miss"),
            TEXT("/Game/Simpsons/Audio/Night_Note0"),
            TEXT("/Game/Simpsons/Audio/Night_Note1"),
            TEXT("/Game/Simpsons/Audio/Night_Note2"),
            TEXT("/Game/Simpsons/Audio/Night_Note3"),
            TEXT("/Game/Simpsons/Audio/Night_Theme"),
            TEXT("/Game/Simpsons/Audio/Night_Win"),
            TEXT("/Game/Simpsons/Art/Quest_1"),
            TEXT("/Game/Simpsons/Art/Quest_2"),
            TEXT("/Game/Simpsons/Art/Quest_3"),
            TEXT("/Game/Simpsons/Art/Quest_4"),
            TEXT("/Game/Simpsons/Art/Quest_5"),
            TEXT("/Game/Simpsons/Art/Quest_Clues"),
            TEXT("/Game/Simpsons/Art/Shop_Decor"),
            TEXT("/Game/Simpsons/Art/Trip_Bart"),
            TEXT("/Game/Simpsons/Art/Trip_Homer"),
            TEXT("/Game/Simpsons/Art/Trip_Marge"),
            TEXT("/Game/Simpsons/Art/Trip_Lisa"),
            TEXT("/Game/Simpsons/Art/Trip_Maggie"),
            TEXT("/Game/Simpsons/Art/Trip_Gear"),
            TEXT("/Game/Simpsons/Art/Trip_Landmarks"),
            TEXT("/Game/Simpsons/Art/Trip_School"),
            TEXT("/Game/Simpsons/Art/Trip_Monorail"),
            TEXT("/Game/Simpsons/Art/Trip_Plant"),
            TEXT("/Game/Simpsons/Art/Trip_Pier"),
            TEXT("/Game/Simpsons/Art/Trip_Gorge"),
            TEXT("/Game/Simpsons/Art/Trip_School2"),
            TEXT("/Game/Simpsons/Art/Trip_Monorail2"),
            TEXT("/Game/Simpsons/Art/Trip_Plant2"),
            TEXT("/Game/Simpsons/Art/Trip_Pier2"),
            TEXT("/Game/Simpsons/Art/Trip_Gorge2"),
            TEXT("/Game/Simpsons/Art/NXT_Logo"),
            TEXT("/Game/Simpsons/Art/NXT_Springfield"),
            TEXT("/Game/Simpsons/Art/NXT_Channel6"),
            TEXT("/Game/Simpsons/Audio/NXT_Menu"),
            TEXT("/Game/Simpsons/Audio/NXT_Switch"),
            TEXT("/Game/Simpsons/Audio/NXT_Confirm"),
            TEXT("/Game/Simpsons/Audio/NXT_Welcome")})
        {
            if (!Packages.Contains(FName(Package)))
            {
                Error=FString::Printf(TEXT("Missing NXT source asset for %s. Restore the complete ArtSource and AudioSource folders."),Package);
                return false;
            }
        }
        if (!Packages.Contains(FName(TEXT("/Game/Simpsons/Art/White"))) ||
            !Packages.Contains(FName(TEXT("/Game/Simpsons/Art/Title"))) ||
            !Packages.Contains(FName(TEXT("/Game/Simpsons/Art/PlanetSky"))) ||
            !Packages.Contains(FName(TEXT("/Game/Simpsons/Art/PlanetIcons"))) ||
            !Packages.Contains(FName(TEXT("/Game/Simpsons/Art/Krustyland"))) ||
            !Packages.Contains(FName(TEXT("/Game/Simpsons/Art/MidwayIcons"))) ||
            !Packages.Contains(FName(TEXT("/Game/Simpsons/Art/AdventureProps"))) ||
            !Packages.Contains(FName(TEXT("/Game/Simpsons/Art/DreamAtlas"))) ||
            !Packages.Contains(FName(TEXT("/Game/Simpsons/Art/TownSky"))) ||
            !Packages.Contains(FName(TEXT("/Game/Simpsons/Art/TownBuildings"))) ||
            !Packages.Contains(FName(TEXT("/Game/Simpsons/Audio/Music_B04_01"))))
        {
            Error = TEXT("The source folders are incomplete. Restore ArtSource (including White.png, Title.png, TownBuildings.png, TownSky.png, DreamAtlas.png, PlanetIcons.png, PlanetSky.png, Krustyland.png, MidwayIcons.png and AdventureProps.png) and AudioSource (including Music_B04_01.wav) next to the .uproject.");
            return false;
        }
        return true;
    }

    static FString DiskPath(const FString& Package, bool bMap = false)
    {
        return FPackageName::LongPackageNameToFilename(Package, bMap ?
            FPackageName::GetMapPackageExtension() : FPackageName::GetAssetPackageExtension());
    }

    static bool Write(UObject* Object, FString& Error)
    {
        UPackage* Package = Object->GetOutermost();
        const FString File = DiskPath(Package->GetName(), Object->IsA<UWorld>());
        IFileManager::Get().MakeDirectory(*FPaths::GetPath(File), true);
        Object->MarkPackageDirty();
        FSavePackageArgs Args;
        Args.TopLevelFlags = RF_Public | RF_Standalone;
        Args.SaveFlags = SAVE_NoError;
        if (!UPackage::SavePackage(Package, Object, *File, Args) || IFileManager::Get().FileSize(*File) <= 0)
        {
            Error = FString::Printf(TEXT("Could not save %s. Check disk space and write permissions. Save or discard the pending package, then run setup again."), *File);
            return false;
        }
        return true;
    }

    // Never replace an open, unsaved asset, a redirector or a different object type.
    static bool Import(IAssetTools& Tools, const FSourceItem& Item, bool bRefresh, int32& Imported, FString& Error)
    {
        const FString Package = Item.Package();
        const FString Path = Item.ObjectPath();
        const UPackage* InMemory = FindPackage(nullptr, *Package);
        const bool bExists = FPackageName::DoesPackageExist(Package);
        if (InMemory && (InMemory->IsDirty() || !bExists))
        {
            Error = TEXT("Save or discard pending changes to ") + Package + TEXT(" before running setup.");
            return false;
        }
        UClass* Expected = Item.bImage ? UTexture2D::StaticClass() : USoundWave::StaticClass();
        if (bExists)
        {
            UObject* Prior = LoadObject<UObject>(nullptr, *Path);
            if (!Prior || !Prior->IsA(Expected) || Prior->GetPathName() != Path)
            {
                Error = TEXT("A different asset or redirector already occupies ") + Package;
                return false;
            }
            if (!bRefresh)
            {
                // Upgrade an existing low-resolution installation in place.
                // Leave same-sized custom art, audio and maps alone.
                const UTexture2D* Old = Cast<UTexture2D>(Prior);
                const FReelAsset* Spec = Old ? ReelSpec(Item.Name) : nullptr;
                if (!Old || (!Spec && Item.Name != TEXT("AdventureProps"))) return true;
                if ((!Spec || (Old->Source.GetSizeX() == Spec->Width && Old->Source.GetSizeY() == Spec->Height)) &&
                    Old->Filter == ArtFilter(Item.Name)) return true;
                bRefresh=true;
            }
        }

        // Import synchronously. A strong reference protects the task while a factory pumps events.
        TStrongObjectPtr<UAssetImportTask> Task(NewObject<UAssetImportTask>());
        Task->Filename = Item.File;
        Task->DestinationPath = Item.Folder;
        Task->DestinationName = Item.Name;
        Task->bAutomated = true;
        Task->bAsync = false;
        Task->bReplaceExisting = bRefresh;
        Task->bReplaceExistingSettings = false;
        Task->bSave = false;
        TArray<UAssetImportTask*> Tasks;
        Tasks.Add(Task.Get());
        Tools.ImportAssetTasks(Tasks);
        UObject* Asset = nullptr;
        for (UObject* Candidate : Task->GetObjects())
        {
            if (Candidate && Candidate->IsA(Expected) && Candidate->GetPathName() == Path)
            {
                Asset = Candidate;
                break;
            }
        }
        if (!Asset)
        {
            Error = FString::Printf(TEXT("No matching imported asset for %s at %s. Check the Output Log for the importer error."), *Item.File, *Path);
            return false;
        }
        Asset->PreEditChange(nullptr);
        if (UTexture2D* Image = Cast<UTexture2D>(Asset))
        {
            Image->Filter = ArtFilter(Item.Name);
            Image->LODGroup = TEXTUREGROUP_Pixels2D;
            Image->MipGenSettings = TMGS_NoMipmaps;
            Image->CompressionSettings = TC_EditorIcon;
            Image->SRGB = true;
            Image->NeverStream = true;
            Image->VirtualTextureStreaming = false;
            Image->AddressX = TA_Clamp;
            Image->AddressY = TA_Clamp;
        }
        else
        {
            CastChecked<USoundWave>(Asset)->bLooping = Loops(Item.Name);
        }
        Asset->PostEditChange();
        if (!Write(Asset, Error))
        {
            return false;
        }
        ++Imported;
        return true;
    }

    template <typename T>
    static T* MakeNode(UMaterial* Material, int32 X, int32 Y)
    {
        T* Node = NewObject<T>(Material, NAME_None, RF_Transactional);
        Node->Material = Material;
        Node->MaterialExpressionEditorX = X;
        Node->MaterialExpressionEditorY = Y;
        Node->UpdateMaterialExpressionGuid(true, false);
        Node->UpdateParameterGuid(true, false);
        Material->GetExpressionCollection().AddExpression(Node);
        return Node;
    }

    static bool CheckMaterial(const UMaterial* Material);

    static bool CreateMaterial(IAssetTools& Tools, FString& Error)
    {
        const FString Package = FString(ArtDir) / TEXT("M_Dream");
        if (FPackageName::DoesPackageExist(Package))
        {
            UMaterial* Prior = LoadObject<UMaterial>(nullptr, *(Package + TEXT(".M_Dream")));
            if (Prior && Prior->GetPathName() == Package + TEXT(".M_Dream") &&
                CheckMaterial(Prior) && !Prior->GetOutermost()->IsDirty())
            {
                return true;
            }
            Error = TEXT("M_Dream is unsaved or its Art, Tint or unlit shading no longer matches the game. Save or move it and rerun setup.");
            return false;
        }
        UTexture2D* White = LoadObject<UTexture2D>(nullptr, WhitePath);
        if (!White || FindPackage(nullptr, *Package))
        {
            Error = TEXT("Could not load White, or M_Dream has unsaved changes. Check the Content Browser.");
            return false;
        }
        UMaterial* Material = Cast<UMaterial>(Tools.CreateAsset(TEXT("M_Dream"), ArtDir,
            UMaterial::StaticClass(), NewObject<UMaterialFactoryNew>(), NAME_None, false));
        if (!Material)
        {
            Error = TEXT("Unable to create the sprite material M_Dream.");
            return false;
        }
        Material->PreEditChange(nullptr);
        Material->SetShadingModel(MSM_Unlit);
        Material->BlendMode = BLEND_Masked;
        Material->TwoSided = true;
        auto* Art = MakeNode<UMaterialExpressionTextureSampleParameter2D>(Material, -650, -180);
        Art->ParameterName = TEXT("Art");
        Art->Texture = White;
        Art->SamplerType = SAMPLERTYPE_Color;
        auto* Tint = MakeNode<UMaterialExpressionVectorParameter>(Material, -650, 170);
        Tint->ParameterName = TEXT("Tint");
        Tint->DefaultValue = FLinearColor::White;
        auto* Multiply = MakeNode<UMaterialExpressionMultiply>(Material, -310, -100);
        Multiply->A.Connect(0, Art);
        Multiply->B.Connect(0, Tint);
        Material->GetEditorOnlyData()->EmissiveColor.Connect(0, Multiply);
        // Texture sample outputs are RGB, R, G, B, A and RGBA.
        Material->GetEditorOnlyData()->OpacityMask.Connect(4, Art);
        Material->PostEditChange();
        if (!CheckMaterial(Material))
        {
            Error = TEXT("The sprite material failed its graph check. Inspect M_Dream before saving.");
            return false;
        }
        return Write(Material, Error);
    }

    static bool CreateMap(IAssetTools& Tools, const FString& Name, UClass* Mode, FString& Error)
    {
        const FString Package = FString(MapsDir) / Name;
        if (FPackageName::DoesPackageExist(Package))
        {
            const FString Path = Package + TEXT(".") + Name;
            UWorld* Existing = LoadObject<UWorld>(nullptr, *Path);
            if (Existing && Existing->GetPathName() == Path && Existing->GetWorldSettings() &&
                Existing->GetWorldSettings()->DefaultGameMode.Get() == Mode && !Existing->GetOutermost()->IsDirty())
            {
                return true;
            }
            Error = FString::Printf(TEXT("Preserved existing %s. Verify the map, set its GameMode Override to %s, save it and rerun setup."), *Package, *Mode->GetName());
            return false;
        }
        if (FindPackage(nullptr, *Package))
        {
            Error = TEXT("An unsaved package already occupies ") + Package;
            return false;
        }

        UWorldFactory* Factory = NewObject<UWorldFactory>();
        Factory->WorldType = EWorldType::Inactive;
        Factory->bInformEngineOfWorld = false;
        Factory->bCreateWorldPartition = false;
        Factory->bEnableWorldPartitionStreaming = false;
        UWorld* World = Cast<UWorld>(Tools.CreateAsset(Name, MapsDir, UWorld::StaticClass(), Factory, NAME_None, false));
        FActorSpawnParameters Spawn;
        Spawn.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
        if (!World || !World->GetWorldSettings() || !World->SpawnActor<APlayerStart>(Spawn))
        {
            Error = TEXT("Unable to initialize ") + Package;
            return false;
        }
        World->GetOutermost()->SetPackageFlags(PKG_ContainsMap);
        World->GetWorldSettings()->DefaultGameMode = Mode;
        return Write(World, Error);
    }

    static bool Setup(IAssetTools& Tools, const TArray<FSourceItem>& List, bool bRefresh, int32& Imported, FString& Error)
    {
        FScopedSlowTask Progress(static_cast<float>(List.Num() + 4), LOCTEXT("SetupProgress", "Setting up The Simpsons NXT"));
        Progress.MakeDialog(true);
        for (const FSourceItem& Item : List)
        {
            Progress.EnterProgressFrame(1.f, FText::FromString(Item.Name));
            if (Progress.ShouldCancel())
            {
                Error = TEXT("Import stopped. Saved assets will be reused when you run setup again.");
                return false;
            }
            if (!Import(Tools, Item, bRefresh, Imported, Error))
            {
                return false;
            }
        }
        Progress.EnterProgressFrame(1.f, LOCTEXT("BuildArt", "Building the unlit sprite material"));
        if (!CreateMaterial(Tools, Error)) return false;
        Progress.EnterProgressFrame(1.f, LOCTEXT("BuildMenu", "Preparing MainMenu"));
        if (!CreateMap(Tools, TEXT("MainMenu"), ADreamMenuMode::StaticClass(), Error)) return false;
        Progress.EnterProgressFrame(1.f, LOCTEXT("BuildWorld", "Preparing DreamWorld"));
        if (!CreateMap(Tools, TEXT("DreamWorld"), ADreamWorldMode::StaticClass(), Error)) return false;

        Progress.EnterProgressFrame(1.f, LOCTEXT("Configure", "Configuring startup maps"));
        UGameMapsSettings* Settings = GetMutableDefault<UGameMapsSettings>();
        Settings->EditorStartupMap = FSoftObjectPath(MenuPath);
        Settings->GameInstanceClass = FSoftClassPath(UDreamInstance::StaticClass());
        UGameMapsSettings::SetGameDefaultMap(MenuPath);
        if (!Settings->TryUpdateDefaultConfigFile(FString(), true))
        {
            Error = TEXT("Maps are saved, but Config/DefaultEngine.ini could not be updated. Make it writable and run setup again.");
            return false;
        }
        return true;
    }

    static bool CheckMaterial(const UMaterial* Material)
    {
        if (!Material || !Material->GetEditorOnlyData()) return false;
        const auto* Data = Material->GetEditorOnlyData();
        const auto* Multiply = Cast<UMaterialExpressionMultiply>(Data->EmissiveColor.Expression);
        const auto* Art = Cast<UMaterialExpressionTextureSampleParameter2D>(Data->OpacityMask.Expression);
        const auto* Tint = Multiply ? Cast<UMaterialExpressionVectorParameter>(Multiply->B.Expression) : nullptr;
        return Multiply && Art && Tint && Data->OpacityMask.OutputIndex == 4 &&
            Multiply->A.Expression == Art && Tint->ParameterName == TEXT("Tint") &&
            Art->ParameterName == TEXT("Art") && Art->Texture &&
            Material->TwoSided && Material->BlendMode == BLEND_Masked &&
            Material->GetShadingModels().HasShadingModel(MSM_Unlit);
    }

    static void Run(bool bRefresh)
    {
        if (!GEditor || GEditor->PlayWorld) return;
        if (bRefresh && FMessageDialog::Open(EAppMsgType::YesNo, LOCTEXT("ConfirmRefresh",
            "Replace matching textures and sounds in /Game/Simpsons using the PNG and WAV source files? Existing levels and the material will be preserved.")) != EAppReturnType::Yes)
        {
            return;
        }
        FString Error;
        TArray<FSourceItem> List;
        int32 Imported = 0;
        IAssetTools& Tools = FModuleManager::LoadModuleChecked<FAssetToolsModule>(TEXT("AssetTools")).Get();
        if (!Scan(List, Error) || !Setup(Tools, List, bRefresh, Imported, Error))
        {
            UE_LOG(LogSimpsonsSetup, Error, TEXT("%s"), *Error);
            FMessageDialog::Open(EAppMsgType::Ok, FText::FromString(Error));
            return;
        }
        const UWorld* Active = GEditor->GetEditorWorldContext().World();
        bool bOpened = Active && Active->GetPathName() == MenuPath;
        if (!bOpened && FEditorFileUtils::SaveDirtyPackages(true, true, false, false, false, false))
        {
            bOpened = FEditorFileUtils::LoadMap(DiskPath(FString(MapsDir) / TEXT("MainMenu"), true), false, true);
        }
        const FString Summary = FString::Printf(
            TEXT("The Simpsons NXT\n\n%d assets imported, %d reused. MainMenu and DreamWorld are configured.\n\n%s"),
            Imported, List.Num() - Imported, bOpened ?
            TEXT("Use Play > Standalone Game to test hosting and joining.") :
            TEXT("Open /Game/Simpsons/Maps/MainMenu to begin."));
        UE_LOG(LogSimpsonsSetup, Display, TEXT("%s"), *Summary);
        FMessageDialog::Open(EAppMsgType::Ok, FText::FromString(Summary));
    }
}

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSimpsonsImportedContentTest, "Simpsons.Setup.ImportedContent",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSimpsonsImportedContentTest::RunTest(const FString& Parameters)
{
    using namespace SimpsonsSetup;
    TArray<FSourceItem> List;
    FString Error;
    if (!Scan(List, Error))
    {
        AddError(Error);
        return false;
    }
    for (const FSourceItem& Item : List)
    {
        const FString Path = Item.ObjectPath();
        if (!FPackageName::DoesPackageExist(Item.Package()))
        {
            AddError(TEXT("Missing on disk: ") + Path);
            continue;
        }
        if (Item.bImage)
        {
            const UTexture2D* Image = LoadObject<UTexture2D>(nullptr, *Path);
            TestTrue(Path, Image && Image->Filter == ArtFilter(Item.Name) && Image->CompressionSettings == TC_EditorIcon &&
                Image->MipGenSettings == TMGS_NoMipmaps && Image->SRGB && !Image->VirtualTextureStreaming &&
                Image->AddressX == TA_Clamp && Image->AddressY == TA_Clamp);
            if (const FReelAsset* Spec = ReelSpec(Item.Name))
            {
                TestTrue(Item.Name+TEXT(" imported dimensions and sampling"), Image &&
                    Image->Source.GetSizeX()==Spec->Width && Image->Source.GetSizeY()==Spec->Height &&
                    Image->NeverStream && Image->Filter==ArtFilter(Item.Name));
            }
            if (Image && Item.Name.StartsWith(TEXT("HD_")))
            {
                const int32 SX=Image->Source.GetSizeX(), SY=Image->Source.GetSizeY();
                const bool bTower=Item.Name==TEXT("HD_Tower");
                const bool bPanorama=Item.Name==TEXT("HD_Street") || Item.Name==TEXT("HD_Bartman") ||
                    Item.Name==TEXT("HD_City") || Item.Name.StartsWith(TEXT("HD_Temple"));
                TestTrue(Item.Name+TEXT(" full-resolution artwork and smooth sampling"),
                    FMath::Min(SX,SY)>=700 && FMath::Max(SX,SY)>=1100 &&
                    (!bTower || SY>2*SX) && (!bPanorama || SX>SY) &&
                    Image->Filter==TF_Bilinear && Image->NeverStream);
            }
            if (Image && Item.Name == TEXT("NXT_Logo"))
                TestTrue(TEXT("NXT_Logo dimensions and filter"), Image->Source.GetSizeX()==1859 &&
                    Image->Source.GetSizeY()==846 && Image->Filter==TF_Bilinear);
            if (Image && Item.Name == TEXT("NXT_Springfield"))
                TestTrue(TEXT("NXT_Springfield dimensions and filter"), Image->Source.GetSizeX()==1672 &&
                    Image->Source.GetSizeY()==941 && Image->Filter==TF_Bilinear);
            if (Image && Item.Name == TEXT("NXT_Channel6"))
                TestTrue(TEXT("NXT_Channel6 dimensions and filter"), Image->Source.GetSizeX()==1254 &&
                    Image->Source.GetSizeY()==1254 && Image->Filter==TF_Bilinear);
            if (Image && Item.Name == TEXT("PlanetSky"))
                TestTrue(TEXT("Planet backdrop dimensions"), Image->Source.GetSizeX() == 1586 && Image->Source.GetSizeY() == 992);
            if (Image && Item.Name == TEXT("PlanetIcons"))
                TestTrue(TEXT("Planet atlas matches marker UVs"), Image->Source.GetSizeX() == 1254 && Image->Source.GetSizeY() == 1254);
            if (Image && Item.Name == TEXT("Krustyland"))
                TestTrue(TEXT("Krustyland panorama dimensions and filter"), Image->Source.GetSizeX() == 1672 &&
                    Image->Source.GetSizeY() == 941 && Image->Filter == TF_Bilinear);
            if (Image && Item.Name == TEXT("MidwayIcons"))
                TestTrue(TEXT("Midway icon atlas dimensions and filter"), Image->Source.GetSizeX() == 1254 &&
                    Image->Source.GetSizeY() == 1254 && Image->Filter == TF_Bilinear);
            if (Image && Item.Name == TEXT("AdventureProps"))
                TestTrue(TEXT("Adventure prop atlas dimensions and filter"), Image->Source.GetSizeX() == 1254 &&
                    Image->Source.GetSizeY() == 1254 && Image->Filter == TF_Bilinear);
            if (Image && Item.Name == TEXT("DreamAtlas"))
                TestTrue(TEXT("World map matches its 3:2 layout"), Image->Source.GetSizeX() == 1536 && Image->Source.GetSizeY() == 1024);
            if (Image && Item.Name == TEXT("TownBuildings"))
                TestTrue(TEXT("Town atlas matches the lot UV layout"), Image->Source.GetSizeX() == 1254 && Image->Source.GetSizeY() == 1254);
            if (Image && Item.Name == TEXT("TownSky"))
                TestTrue(TEXT("Town panorama dimensions"), Image->Source.GetSizeX() == 1536 && Image->Source.GetSizeY() == 1024);
        }
        else
        {
            USoundWave* Sound = LoadObject<USoundWave>(nullptr, *Path);
            TestTrue(Path, Sound && Sound->GetDuration() > 0.f &&
                static_cast<bool>(Sound->bLooping) == Loops(Item.Name));
        }
    }
    TestTrue(TEXT("Sprite material graph and parameters"), CheckMaterial(
        LoadObject<UMaterial>(nullptr, TEXT("/Game/Simpsons/Art/M_Dream.M_Dream"))));
    const auto CheckMap = [this](const TCHAR* Path, UClass* Mode)
    {
        const UWorld* Map = LoadObject<UWorld>(nullptr, Path);
        TestTrue(Path, Map && Map->GetWorldSettings() && Map->GetWorldSettings()->DefaultGameMode.Get() == Mode);
    };
    CheckMap(MenuPath, ADreamMenuMode::StaticClass());
    CheckMap(TEXT("/Game/Simpsons/Maps/DreamWorld.DreamWorld"), ADreamWorldMode::StaticClass());
    const UGameMapsSettings* Settings = GetDefault<UGameMapsSettings>();
    TestTrue(TEXT("Editor opens MainMenu"), Settings->EditorStartupMap.ToString() == MenuPath);
    TestTrue(TEXT("Game opens MainMenu"), UGameMapsSettings::GetGameDefaultMap(EDefaultMapRequestType::Client).StartsWith(TEXT("/Game/Simpsons/Maps/MainMenu")));
    TestTrue(TEXT("Game instance"), Settings->GameInstanceClass.ToString() == UDreamInstance::StaticClass()->GetPathName());
    return true;
}
#endif

class FSimpsonsEditorModule final : public IModuleInterface
{
public:
    virtual void StartupModule() override
    {
        if (!IsRunningCommandlet())
        {
            UToolMenus::RegisterStartupCallback(FSimpleMulticastDelegate::FDelegate::CreateRaw(this, &FSimpsonsEditorModule::AddMenus));
        }
    }

    virtual void ShutdownModule() override
    {
        if (!IsRunningCommandlet())
        {
            UToolMenus::UnRegisterStartupCallback(this);
            UToolMenus::UnregisterOwner(this);
        }
    }

private:
    void AddMenus()
    {
        FToolMenuOwnerScoped Owner(this);
        const FSlateIcon Icon(FAppStyle::GetAppStyleSetName(), TEXT("Icons.Import"));
        const FCanExecuteAction CanRun = FCanExecuteAction::CreateLambda([] { return GEditor && !GEditor->PlayWorld; });
        const FUIAction ImportAction(FExecuteAction::CreateStatic(&SimpsonsSetup::Run, false), CanRun);
        const FUIAction RefreshAction(FExecuteAction::CreateStatic(&SimpsonsSetup::Run, true), CanRun);
        const FText Help = LOCTEXT("SetupHelp", "Import missing files, upgrade older adventure sprites, build the sprite material and both maps, then open MainMenu.");
        UToolMenu* Toolbar = UToolMenus::Get()->ExtendMenu(TEXT("LevelEditor.LevelEditorToolBar.PlayToolBar"));
        Toolbar->FindOrAddSection(TEXT("SimpsonsUE5")).AddEntry(FToolMenuEntry::InitToolBarButton(
            TEXT("SimpsonsSetup"), ImportAction, LOCTEXT("SetupButton", "Simpsons Setup"), Help, Icon));
        UToolMenu* Menu = UToolMenus::Get()->ExtendMenu(TEXT("LevelEditor.MainMenu.Tools"));
        FToolMenuSection& Section = Menu->FindOrAddSection(TEXT("SimpsonsUE5"), LOCTEXT("ToolsTitle", "The Simpsons NXT"));
        Section.AddMenuEntry(TEXT("SimpsonsSetup"), LOCTEXT("SetupTitle", "Import Assets and Set Up Game"), Help, Icon, ImportAction);
        Section.AddMenuEntry(TEXT("SimpsonsRefresh"), LOCTEXT("RefreshTitle", "Refresh Artwork and Audio"),
            LOCTEXT("RefreshHelp", "Import source file changes and replace matching textures and sounds."), Icon, RefreshAction);
    }
};

IMPLEMENT_MODULE(FSimpsonsEditorModule, SimpsonsEditor)
#undef LOCTEXT_NAMESPACE
