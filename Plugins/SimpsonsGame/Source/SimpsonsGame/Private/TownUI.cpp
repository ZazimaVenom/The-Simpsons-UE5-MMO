#include "TownUI.h"
#include "DreamRaid.h"
#include "DreamHost.h"
#include "DreamTown.h"
#include "FamilySim.h"
#include "TownMap.h"
#include "CrewArt.h"
#include "TodayUI.h"
#include "QuestUI.h"
#include "ShopUI.h"
#include "Brushes/SlateColorBrush.h"
#include "Engine/Texture2D.h"
#include "HAL/PlatformTime.h"
#include "Styling/CoreStyle.h"
#include "UObject/StrongObjectPtrTemplates.h"
#include "UObject/UObjectGlobals.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScaleBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/SNullWidget.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

namespace TownSlate
{
using FWidget = TSharedRef<SWidget>;
using FAction = TFunction<void()>;
using FRead = TFunction<FString()>;

static FLinearColor C(uint32 Hex)
{
    return FLinearColor::FromSRGBColor(FColor(uint8(Hex >> 16), uint8(Hex >> 8), uint8(Hex)));
}

static const FLinearColor Ink = C(0x0A0E27);
static const FLinearColor Navy = C(0x12193C);
static const FLinearColor Board = C(0x222955);
static const FLinearColor Denim = C(0x344478);
static const FLinearColor Paper = C(0xFFFAE9);
static const FLinearColor Chalk = C(0xC6D5FC);
static const FLinearColor Gold = C(0xFFDA29);
static const FLinearColor Pink = C(0xFF92B6);
static const FLinearColor Mint = C(0x79E8DA);

static FWidget Pad(FLinearColor Color, FMargin Inset, FWidget Child)
{
    return SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush(TEXT("WhiteBrush")))
        .BorderBackgroundColor(Color).Padding(Inset)[Child];
}

static FWidget Fit(FWidget Child, EHorizontalAlignment Align = HAlign_Left)
{
    return SNew(SScaleBox).Stretch(EStretch::ScaleToFit).StretchDirection(EStretchDirection::DownOnly)
        .HAlign(Align).VAlign(VAlign_Center)[Child];
}

static FWidget Caption(const FString& Text, int32 Points, FLinearColor Color, float Wrap = 0.f)
{
    return SNew(STextBlock).Font(FCoreStyle::GetDefaultFontStyle(TEXT("Bold"), Points))
        .ColorAndOpacity(Color).WrapTextAt(Wrap).Text(FText::FromString(Text));
}

static FWidget Read(FRead Fn, int32 Points, FLinearColor Color, float Wrap = 0.f)
{
    return SNew(STextBlock).Font(FCoreStyle::GetDefaultFontStyle(TEXT("Bold"), Points))
        .ColorAndOpacity(Color).WrapTextAt(Wrap)
        .Text_Lambda([Fn=MoveTemp(Fn)](){ return FText::FromString(Fn()); });
}

enum EFace : int32 { Yellow, Rose, Blue, Green, Dark, Carnival, FaceCount };
static FButtonStyle Face(FLinearColor Normal, FLinearColor Hover)
{
    FButtonStyle S;
    S.SetNormal(FSlateColorBrush(Normal));
    S.SetPressed(FSlateColorBrush(Normal * .8f));
    S.SetHovered(FSlateColorBrush(Hover));
    S.SetDisabled(FSlateColorBrush(Denim));
    S.SetNormalPadding(FMargin(0));
    S.SetPressedPadding(FMargin(0, 2, 0, 0));
    return S;
}

// The texture must outlive every brush that references it.
struct FIcon
{
    TStrongObjectPtr<UTexture2D> Texture;
    FSlateBrush Brush;
    void Load(const TCHAR* Name)
    {
        const FString Path=FString::Printf(TEXT("/Game/Simpsons/Art/%s.%s"),Name,Name);
        Texture.Reset(LoadObject<UTexture2D>(nullptr,*Path,nullptr,LOAD_NoWarn));
        if (!Texture.IsValid()) return;
        Brush.SetResourceObject(Texture.Get());
        Brush.SetImageSize(FVector2f(float(Texture->GetSizeX()),float(Texture->GetSizeY())));
        Brush.DrawAs=ESlateBrushDrawType::Image;
    }
    FWidget Show(float Width,float Height) const
    {
        if (!Texture.IsValid()) return SNullWidget::NullWidget;
        return SNew(SBox).WidthOverride(Width).HeightOverride(Height)
            [SNew(SScaleBox).Stretch(EStretch::ScaleToFit)[SNew(SImage).Image(&Brush)]];
    }
};

static FString Money(int32 Amount)
{
    return FString(TEXT("$")) + FText::AsNumber(Amount).ToString();
}
static FString Time(int32 Seconds)
{
    return FString::Printf(TEXT("%d:%02d"),FMath::Max(0,Seconds)/60,FMath::Max(0,Seconds)%60);
}
static FString Building(int32 Kind) { return FString(UTF8_TO_TCHAR(DreamTown::Name(Kind))); }
static FString Role(int32 Type) { return FString(UTF8_TO_TCHAR(DreamTown::CrewName(Type))); }
static FString Reason(int32 Code) { return FString(UTF8_TO_TCHAR(DreamTown::Message(Code))); }
static bool OnGrid(int32 Plot) { return DreamTown::IsPlot(Plot); }

class STownScreen final : public SCompoundWidget
{
public:
    SLATE_BEGIN_ARGS(STownScreen) {}
    SLATE_END_ARGS()

    void Construct(const FArguments&, ADreamController* Controller)
    {
        Owner=Controller;
        Faces[Yellow]=Face(Gold,C(0xFFE979));
        Faces[Rose]=Face(Pink,C(0xFFBDD2));
        Faces[Carnival]=Face(C(0xFFAC72),C(0xFFDBAD));
        Faces[Green]=Face(Mint,C(0xB8FFF3));
        Faces[Blue]=Face(Denim,C(0x465B98));
        Faces[Dark]=Face(Navy,C(0x364478));
        NewCrew.Load();
        Portraits[0].Load(TEXT("Bart"));
        Portraits[1].Load(TEXT("FairyLisa"));
        Portraits[2].Load(TEXT("Germ"));
        Emblem.Load(TEXT("Life"));
        Homework.Load(TEXT("Page"));
        auto Map=MakeTownMap(
            [Weak=Owner]() -> const DreamTown::Town*
            {
                const auto* PC=Weak.Get();
                return PC && PC->bTownReady ? (PC->RivalId ? &PC->RivalTown : &PC->Town) : nullptr;
            },
            [Weak=Owner](){const auto* PC=Weak.Get();return PC ? PC->SelectedPlot : -1;},
            [this](int32 Plot){ SelectPlot(Plot); },
            [Weak=Owner](){const auto* PC=Weak.Get();return PC && PC->RivalId!=0;});
        bArtworkReady=LoadObject<UTexture2D>(nullptr,TEXT("/Game/Simpsons/Art/TownBuildings.TownBuildings"),nullptr,LOAD_NoWarn)!=nullptr &&
            LoadObject<UTexture2D>(nullptr,TEXT("/Game/Simpsons/Art/TownSky.TownSky"),nullptr,LOAD_NoWarn)!=nullptr;
        ChildSlot
        [
            SNew(SOverlay)
            +SOverlay::Slot()
            [
                SNew(SBox).IsEnabled(TAttribute<bool>::CreateLambda([this](){
                    return Owner.IsValid() && !Owner->bConfirmLeave && !Owner->bShowToday && !Owner->bShowQuests && !Owner->bShowShop;
                }))
                .Visibility(TAttribute<EVisibility>::CreateLambda([this](){
                    return Owner.IsValid() && (Owner->bShowToday || Owner->bShowQuests || Owner->bShowShop) ? EVisibility::Collapsed : EVisibility::Visible;
                }))
                [TownLayout(Map)]
            ]
            +SOverlay::Slot()
            [
                SNew(SBox).Visibility(TAttribute<EVisibility>::CreateLambda([this](){
                    return Owner.IsValid() && Owner->bShowToday && !Owner->bShowQuests && !Owner->bShowShop && !Owner->bConfirmLeave ?
                        EVisibility::Visible : EVisibility::Collapsed;
                }))
                [MakeTodayUI(Controller,[this](int32 Destination){OpenStory(Destination);})]
            ]
            +SOverlay::Slot()
            [
                SNew(SBox).Visibility(TAttribute<EVisibility>::CreateLambda([Weak=Owner](){
                    const auto* PC=Weak.Get();
                    return PC && PC->bShowQuests && !PC->bShowShop && !PC->bConfirmLeave ? EVisibility::Visible : EVisibility::Collapsed;
                }))
                [MakeQuestUI(Controller,[Weak=Owner](int32 Destination){
                    if (auto* PC=Weak.Get()) PC->FollowQuest(Destination);
                })]
            ]
            +SOverlay::Slot()
            [
                SNew(SBox).Visibility(TAttribute<EVisibility>::CreateLambda([Weak=Owner](){
                    const auto* PC=Weak.Get();
                    return PC && PC->bShowShop && !PC->bConfirmLeave ? EVisibility::Visible : EVisibility::Collapsed;
                }))
                [MakeShopUI(Controller)]
            ]
            +SOverlay::Slot()
            [
                SNew(SBox).Visibility(TAttribute<EVisibility>::CreateLambda([this](){
                    return Owner.IsValid() && Owner->bConfirmLeave ? EVisibility::Visible : EVisibility::Collapsed;
                }))
                [LeavePrompt()]
            ]
        ];
    }

    FWidget TownLayout(FWidget Map)
    {
        return Pad(Navy,FMargin(16,12),
                SNew(SVerticalBox)
                +SVerticalBox::Slot().AutoHeight()
                [
                    SNew(SBox).HeightOverride(68)[Header()]
                ]
                +SVerticalBox::Slot().AutoHeight().Padding(0,8)
                [
                    SNew(SBox).HeightOverride(568)
                    [
                        SNew(SHorizontalBox)
                        +SHorizontalBox::Slot().AutoWidth()
                        [
                            // Keep the town's aspect ratio and give the story
                            // strip its own row, clear of clicks at every zoom.
                            SNew(SBox).WidthOverride(764)
                            [
                                SNew(SVerticalBox)
                                +SVerticalBox::Slot().AutoHeight().Padding(0,0,0,4)
                                [
                                    SNew(SHorizontalBox)
                                    +SHorizontalBox::Slot().FillWidth(1)[QuestStrip()]
                                    +SHorizontalBox::Slot().AutoWidth().Padding(6,0,0,0)
                                    [
                                        SNew(SBox).WidthOverride(188)
                                        [Button(Fit(Read([Weak=Owner](){
                                            const auto* PC=Weak.Get();
                                            return FString::Printf(TEXT("Y   AFTER DARK    %d/21"),
                                                PC ? DreamTown::NightTotal(PC->Town) : 0);
                                        },12,Ink),HAlign_Center),Rose,40.f,[Weak=Owner](){
                                            if (auto* PC=Weak.Get()) PC->OpenNight();
                                        })]
                                    ]
                                    +SHorizontalBox::Slot().AutoWidth().Padding(6,0,0,0)
                                    [
                                        SNew(SBox).WidthOverride(112)
                                        [Action(TEXT("B   SHOP"),Carnival,40.f,[Weak=Owner](){
                                            if (auto* PC=Weak.Get()) PC->ShowTownShop(true);
                                        },true,13)]
                                    ]
                                ]
                                +SVerticalBox::Slot().FillHeight(1)
                                [Pad(Ink,FMargin(4),SNew(SBox).WidthOverride(756).HeightOverride(516)[Map])]
                            ]
                        ]
                        +SHorizontalBox::Slot().FillWidth(1).Padding(12,0,0,0)
                        [
                            Pad(Ink,FMargin(4),Pad(Board,FMargin(12),
                                SAssignNew(Sidebar,SBox).IsEnabled(TAttribute<bool>::CreateLambda([Weak=Owner](){
                                    const auto* PC=Weak.Get();
                                    return PC && !Locked(*PC);
                                }))))
                        ]
                    ]
                ]
                +SVerticalBox::Slot().FillHeight(1)[Footer()]);
    }

    virtual void Tick(const FGeometry& Geometry,double Now,float Dt) override
    {
        SCompoundWidget::Tick(Geometry,Now,Dt);
        ADreamController* PC=Owner.Get();
        if (!PC || PC->Panel!=5 || !Sidebar.IsValid()) return;
        if (PC->TownNotice!=LastNotice)
        {
            LastNotice=PC->TownNotice;
            if (!LastNotice.IsEmpty()) Tip(LastNotice,7.0);
        }
        const bool bSelectionOpen=DreamTown::OpenLot(PC->RivalId ? PC->RivalTown : PC->Town,PC->SelectedPlot);
        if (PC->bTownReady && (PC->RivalId!=ShownOwner || !bWasReady || !bSelectionOpen))
        {
            const bool Entering=!bWasReady || (!bSelectionOpen && ShownOwner==PC->RivalId);
            ShownOwner=PC->RivalId;
            if (ShownOwner) Page=Rivals;
            else if (bStartedRaid)
            {
                bStartedRaid=false;
                Page=Lots;
            }
            else if (Entering)
            {
                Page=Lots;
                if (PC->TownNotice.IsEmpty()) Tip(TEXT("Pick a vacant lot to build. Select a building to move, upgrade or sell it."),6.0);
            }
            PC->SelectedPlot=ShownOwner ? DreamTown::HQ(PC->RivalTown) : FreeLot(PC->Town);
            if (!OnGrid(PC->SelectedPlot)) PC->SelectedPlot=DreamTown::HQ(PC->Town);
            ResetEdits();
        }
        // Only react to permits earned since this town was first displayed.
        // A login with old records must never change the selected lot.
        if (PC->bTownReady && !PC->RivalId && !PC->bShowFamily && !Locked(*PC))
        {
            int32 Latest=9;
            for (int32 I=10; I<=DreamTown::Kinds; ++I)
                if (DreamTown::Permitted(PC->Town,I)) Latest=I;
            if (LastPermit>=9 && Latest>LastPermit && !DreamTown::Count(PC->Town,Latest))
            {
                Plan(Latest);
                if (FreeLot(PC->Town)>=0)
                    Tip(FString(TEXT("Unlocked "))+Building(Latest)+TEXT(". Pick a vacant lot to build it."),8.0);
                else
                    Tip(FString(TEXT("Unlocked "))+Building(Latest)+TEXT(". Free a lot to build it."),8.0);
            }
            LastPermit=Latest;
        }
        if (PC->bOpenRivals && PC->bTownReady && !PC->RivalId)
        {
            PC->bOpenRivals=false;
            SetPage(Rivals);
        }
        if (PC->bTownReady)
        {
            if (PC->QuestPendingAction>0 && DreamTown::StoryActive(PC->Town))
            {
                const auto& Mission=DreamTown::QuestFor(PC->Town);
                if (Mission.destination==3 && DreamTown::IsRole(Mission.arg)) Trainee=Mission.arg;
            }
            UpdateStory(*PC);
            if (!PC->bShowCrewGuide && DreamTown::IsRole(PC->CrewRequest))
            {
                Trainee=PC->CrewRequest;
                PC->CrewRequest=-1;
                PendingRetire=-1;
                SetPage(Crew);
            }
            if (PendingRetire>=0 && (PendingRetire!=Trainee || Page!=Crew || PC->bShowCrewGuide ||
                PC->bShowShop || PC->bShowToday || PC->bShowQuests || PC->bConfirmLeave || Locked(*PC) ||
                PC->Town.crew[Trainee]!=RetireCount || DreamTown::Total(PC->Town)<=1))
            {
                PendingRetire=-1;
                bDirty=true;
            }
            if (bWasReady && LastExpansion>=0 && PC->Town.expansion>LastExpansion && !PC->RivalId)
            {
                PC->SelectedPlot=(DreamTown::Side+LastExpansion)*(DreamTown::Side+LastExpansion);
                SetPage(Lots);
                Tip(FString::Printf(TEXT("%d lots now open. Select a new plot to build."),DreamTown::Lots(PC->Town)),6.0);
            }
            LastExpansion=PC->Town.expansion;
            for (int32 Id=0; Id<DreamTown::Roles; ++Id)
            {
                if (bWasReady && !PC->RivalId && PC->Town.crew[Id]>LastReady[Id])
                    Tip(FString::Printf(TEXT("Training complete!   %s    /    %d ready"),*Role(Id),PC->Town.crew[Id]),4.5);
                LastReady[Id]=PC->Town.crew[Id];
            }
        }
        if (bDirty || Revision!=PC->TownRevision || bWasReady!=PC->bTownReady)
        {
            Revision=PC->TownRevision;
            // Keep live buttons (and pointer capture) across routine income ticks.
            // Header and footer already read their totals from bound attributes.
            const bool Changed=ContentsChanged(*PC);
            if (bDirty || Changed || bWasReady!=PC->bTownReady) Sidebar->SetContent(Panel(*PC));
            bWasReady=PC->bTownReady; bDirty=false;
        }
    }

private:
    enum EPage : int32 { Lots, Crew, Rivals };
    TWeakObjectPtr<ADreamController> Owner;
    TSharedPtr<SBox> Sidebar;
    FIcon Portraits[3],Emblem,Homework;
    FSpringfieldCrewArt NewCrew;
    int32 Trainee=0, PendingRetire=-1, RetireCount=0;
    int32 LastReady[DreamTown::Roles]{};
    int32 LastExpansion=-1;
    FButtonStyle Faces[FaceCount];
    EPage Page=Lots;
    int32 LastPermit=-1, LastStoryStep=-1;
    FString StoryReward;
    double RewardUntil=0;
    int32 Kind=2, MoveFrom=-1, ShownOwner=-1, Revision=-1;
    bool bStartedRaid=false, bSell=false, bDirty=true, bWasReady=false, bArtworkReady=false;
    FString LocalTip,LastNotice;
    double Until=0;
    TArray<int32> PreviousValues;
    TArray<FString> PreviousNames;

    bool ContentsChanged(const ADreamController& PC)
    {
        TArray<int32> Values;
        Values.Reserve(DreamTown::FieldCount*(PC.RivalId ? 2 : 1)+8);
        const auto Add=[&Values](int Value){Values.Add(Value);};
        Add(PC.SelectedPlot); Add(PC.RivalId); Add(PC.TownStake); Add(PC.bTownRaids?1:0);
        if (Page==Rivals && !PC.RivalId)
        {
            TArray<FString> Names;
            Add(PC.TargetPage); Add(PC.TargetPages);
            Add(PC.Town.victories); Add(PC.Town.losses); Add(PC.Town.holds);
            for (const auto& Target:PC.TownTargets)
            {
                Names.Add(Target.Name); Add(Target.Id); Add(Target.Defence);
                Add(Target.RP); Add(Target.Shield); Add(Target.bBot?1:0);
            }
            if (PreviousValues==Values && PreviousNames==Names) return false;
            PreviousNames=MoveTemp(Names);
            PreviousValues=MoveTemp(Values);
            return true;
        }
        auto Local=PC.Town;
        Local.box=Local.bank=Local.clock=Local.shield=0;
        Local.cooldown=Page==Rivals && Local.cooldown>0 ? 1 : 0;
        for (int& Timer:Local.training) Timer=Timer>0 ? 1 : 0;
        DreamTown::Fields(Local,Add);
        if (PC.RivalId)
        {
            auto Away=PC.RivalTown;
            Away.clock=Away.bank=Away.box=Away.cooldown=0;
            Away.shield=Away.shield>0 ? 1 : 0;
            DreamTown::Fields(Away,Add);
        }
        if (PreviousValues==Values) return false;
        PreviousValues=MoveTemp(Values);
        return true;
    }

    static bool Locked(const ADreamController& PC)
    {
        return DreamRaid::Active(PC.Raid);
    }
    static int32 FreeLot(const DreamTown::Town& Town)
    {
        constexpr int32 Order[25]={12,11,13,7,17,6,8,16,18,10,14,2,22,1,3,5,9,15,19,21,23,0,4,20,24};
        for (int32 N:Order) if (!Town.kind[N]) return N;
        for (int32 N=DreamTown::Plots;N<DreamTown::Lots(Town);++N) if (!Town.kind[N]) return N;
        return -1;
    }
    void Tip(const FString& Text,double Seconds=4.0)
    {
        LocalTip=Text;
        Until=FPlatformTime::Seconds()+Seconds;
    }
    void ResetEdits()
    {
        MoveFrom=-1; bSell=false; bDirty=true;
    }
    void SetPage(EPage NewPage)
    {
        auto* PC=Owner.Get();
        if (!PC) return;
        ResetEdits(); bStartedRaid=false; Page=NewPage;
        if (PC->RivalId) PC->VisitTown(0);
        if (Page==Rivals) PC->BrowseTowns(PC->TargetPage);
    }
    void SelectPlot(int32 Plot)
    {
        auto* PC=Owner.Get();
        if (!bArtworkReady || !PC || !PC->bTownReady || Locked(*PC) || !DreamTown::OpenLot(PC->RivalId ? PC->RivalTown : PC->Town,Plot)) return;
        if (PC->RivalId)
        {
            if (!PC->RivalTown.kind[Plot]) { Tip(TEXT("Choose a building in the rival town.")); return; }
            Page=Rivals;
        }
        else
        {
            Page=Lots;
            if (OnGrid(MoveFrom))
            {
                if (MoveFrom==Plot) { ResetEdits(); Tip(TEXT("Move cancelled.")); return; }
                if (PC->Town.kind[Plot]) { Tip(TEXT("Choose a vacant lot for the move.")); return; }
                PC->TownAct(3,MoveFrom,Plot);
            }
        }
        PC->SelectedPlot=Plot;
        ResetEdits();
    }
    void Plan(int32 NewKind)
    {
        auto* PC=Owner.Get();
        if (!PC || PC->RivalId) return;
        const int32 Plot=FreeLot(PC->Town);
        if (Plot<0)
        {
            Tip(PC->Town.expansion<DreamTown::MaxExpansion ? TEXT("Town full. Open B   SHOP to buy more land.")
                : TEXT("All 64 lots are occupied. Sell a building to free one."));
            return;
        }
        ResetEdits(); Kind=NewKind; Page=Lots; PC->SelectedPlot=Plot;
    }
    void Do(int32 Op,int32 Plot,int32 Arg)
    {
        auto* PC=Owner.Get();
        if (!PC || !PC->bTownReady || Locked(*PC) || ((Op==7)!=(PC->RivalId!=0) && Op!=6)) return;
        if (Op==7) bStartedRaid=true;
        PC->TownAct(Op,Plot,Arg);
        if (Op!=6) ResetEdits();
    }
    FWidget Button(FWidget FaceWidget,EFace Style,float Height,FAction Operation,bool Enabled=true)
    {
        return SNew(SBox).HeightOverride(Height)
        [
            Pad(Ink,FMargin(1,1,1,3),
                SNew(SButton).ButtonStyle(&Faces[Style]).ContentPadding(FMargin(8,0))
                .IsFocusable(false).IsEnabled(Enabled).HAlign(HAlign_Fill).VAlign(VAlign_Center)
                .OnClicked(FOnClicked::CreateLambda([Fn=MoveTemp(Operation)]()
                {
                    Fn();
                    return FReply::Handled();
                }))[FaceWidget])
        ];
    }
    FWidget Action(const FString& Text,EFace Style,float H,FAction Op,bool Enabled=true,int32 Size=13)
    {
        const auto Color=(Style==Blue || Style==Dark || !Enabled) ? Paper : Ink;
        return Button(Fit(Caption(Text,Size,Color),HAlign_Center),Style,H,MoveTemp(Op),Enabled);
    }
    FWidget Stat(const FString& Name,FRead Value,FLinearColor Color)
    {
        return Pad(Board,FMargin(13,6),
            SNew(SVerticalBox)
            +SVerticalBox::Slot().AutoHeight()[Caption(Name,10,Chalk)]
            +SVerticalBox::Slot().FillHeight(1)[Fit(Read(MoveTemp(Value),17,Color))]);
    }
    FWidget LeavePrompt()
    {
        const bool bHost=Owner.IsValid() && Owner->HasAuthority();
        FLinearColor Scrim=Ink;
        Scrim.A=.86f;
        return Pad(Scrim,FMargin(0),
            SNew(SBox).HAlign(HAlign_Center).VAlign(VAlign_Center)
            [
                SNew(SBox).WidthOverride(490)
                [
                    Pad(Ink,FMargin(4),Pad(Board,FMargin(24),
                        SNew(SVerticalBox)
                        +SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
                        [MakeTownBuildingIcon(1,108)]
                        +SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0,8,0,14)
                        [Caption(bHost ? TEXT("Close the host session?") : TEXT("Leave Springfield?"),21,Gold)]
                        +SVerticalBox::Slot().AutoHeight()
                        [Caption(bHost ? TEXT("Everyone will disconnect. The host will save the towns and standings before returning to the main menu.") :
                            TEXT("You will return to the main menu. Your town and adventure progress stay with this host."),14,Paper,426)]
                        +SVerticalBox::Slot().AutoHeight().Padding(0,22,0,0)
                        [
                            SNew(SHorizontalBox)
                            +SHorizontalBox::Slot().FillWidth(1).Padding(0,0,8,0)
                            [Action(TEXT("ESC   STAY"),Blue,50,[this](){
                                if (Owner.IsValid()) Owner->bConfirmLeave=false;
                            })]
                            +SHorizontalBox::Slot().FillWidth(1)
                            [Action(bHost ? TEXT("END SESSION") : TEXT("SIGN OUT"),Rose,50,[this](){
                                auto* PC=Owner.Get();
                                if (!PC || PC->Panel!=5 || !PC->bConfirmLeave) return;
                                PC->bConfirmLeave=false;
                                PC->Leave();
                            })]
                        ]))
                ]
            ]);
    }
    // Progress, queue state and resume availability are bound to the controller.
    // A census or town snapshot never needs to replace the navigation buttons.
    FWidget MapButton()
    {
        return Button(SNew(SHorizontalBox)
            +SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[Homework.Show(24,30)]
            +SHorizontalBox::Slot().FillWidth(1).Padding(8,0,0,0).VAlign(VAlign_Center)
            [
                SNew(SVerticalBox)
                +SVerticalBox::Slot().AutoHeight()[Fit(Caption(TEXT("L   DREAMS"),14,Ink))]
                +SVerticalBox::Slot().AutoHeight().Padding(0,2,0,0)
                [Fit(Read([this](){
                    const auto* PC=Owner.Get();
                    return PC ? FString::Printf(TEXT("%d / 8 homework pages"),Dream::CountPages(PC->Self.pages)) : FString();
                },10,Ink))]
            ],
            Yellow,64,[this](){
                if (Owner.IsValid() && !Owner->bTravelPending) Owner->TogglePanel(1);
            });
    }
    FWidget PlanetButton()
    {
        return Button(SNew(SVerticalBox)
            +SVerticalBox::Slot().AutoHeight()[Fit(Caption(TEXT("P   PLANET"),14,Ink),HAlign_Center)]
            +SVerticalBox::Slot().AutoHeight().Padding(0,2,0,0)
            [Fit(Caption(TEXT("Scout and capture"),10,Ink),HAlign_Center)],
            Green,64,[this](){
                if (Owner.IsValid() && !Owner->bTravelPending) Owner->OpenPlanet();
            });
    }
    FWidget MidwayButton()
    {
        return Button(SNew(SVerticalBox)
            +SVerticalBox::Slot().AutoHeight()[Fit(Caption(TEXT("K   KRUSTYLAND"),13,Ink),HAlign_Center)]
            +SVerticalBox::Slot().AutoHeight().Padding(0,2,0,0)
            [Fit(Read([this](){
                return FString::Printf(TEXT("%d tickets"),Owner.IsValid() ? Owner->Town.tickets : 0);
            },11,Ink),HAlign_Center)],
            Carnival,64,[this](){ if (Owner.IsValid()) Owner->OpenMidway(); });
    }
    FWidget RoadTripButton()
    {
        return Button(SNew(SVerticalBox)
            +SVerticalBox::Slot().AutoHeight()[Fit(Caption(TEXT("F   ROAD TRIP"),13,Ink),HAlign_Center)]
            +SVerticalBox::Slot().AutoHeight().Padding(0,2,0,0)
            [Fit(Read([this](){
                return FString::Printf(TEXT("%d / 30 stars"),Owner.IsValid() ? DreamTown::FamilyTotal(Owner->Town) : 0);
            },11,Ink),HAlign_Center)],
            Green,64,[this](){ if (Owner.IsValid()) Owner->OpenFamily(); });
    }
    FWidget StandingsButton()
    {
        return Button(SNew(SVerticalBox)
            +SVerticalBox::Slot().AutoHeight()[Fit(Caption(TEXT("TAB   LADDER"),13,Ink),HAlign_Center)]
            +SVerticalBox::Slot().AutoHeight().Padding(0,2,0,0)
            [Fit(Read([this](){
                const auto* PC=Owner.Get();
                if (!PC) return FString();
                return PC->bQueued ? FString(TEXT("Finding a rival...")) :
                    FText::AsNumber(PC->Self.rp).ToString()+TEXT(" RP");
            },11,Ink),HAlign_Center)],
            Rose,64,[this](){
                if (Owner.IsValid() && !Owner->bTravelPending) Owner->TogglePanel(2);
            });
    }
    FWidget Header()
    {
        return SNew(SHorizontalBox)
            +SHorizontalBox::Slot().FillWidth(2.55f).Padding(0,0,8,0)
            [
                Pad(Ink,FMargin(12,6),
                    SNew(SHorizontalBox)
                    +SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[Emblem.Show(40,40)]
                    +SHorizontalBox::Slot().FillWidth(1).Padding(12,0,0,0)
                    [
                        SNew(SVerticalBox)
                        +SVerticalBox::Slot().AutoHeight()
                        [
                            Fit(Read([this](){ return Owner.IsValid() && Owner->RivalId ? FString(TEXT("VISITING SPRINGFIELD")) : FString(TEXT("MY SPRINGFIELD")); },11,Mint))
                        ]
                        +SVerticalBox::Slot().FillHeight(1)
                        [
                            Fit(Read([this](){
                                const auto* PC=Owner.Get();
                                return PC ? (PC->RivalId ? PC->RivalName : PC->UserName) : FString();
                            },20,Paper))
                        ]
                    ])
            ]
            +SHorizontalBox::Slot().FillWidth(1.35f).Padding(0,0,6,0)
            [
                Stat(TEXT("CASH"),[this](){return Owner.IsValid()? Money(Owner->Town.cash) : FString();},Mint)
            ]
            +SHorizontalBox::Slot().FillWidth(1.12f).Padding(0,0,6,0)
            [
                Stat(TEXT("DONUTS"),[this](){return Owner.IsValid()? FString::FromInt(Owner->Town.donuts) : FString();},Pink)
            ]
            +SHorizontalBox::Slot().FillWidth(1.08f).Padding(0,0,6,0)
            [
                Stat(TEXT("CREW"),[this](){
                    const auto* PC=Owner.Get();
                    return PC ? FString::Printf(TEXT("%d / %d"),DreamTown::Total(PC->Town),DreamTown::Capacity(PC->Town)) : FString();
                },Paper)
            ]
            +SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(6,0,6,0)
            [SNew(SBox).WidthOverride(119)[PlanetButton()]]
            +SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0,0,6,0)
            [SNew(SBox).WidthOverride(130)[MidwayButton()]]
            +SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0,0,6,0)
            [SNew(SBox).WidthOverride(123)[RoadTripButton()]]
            +SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0,0,6,0)
            [SNew(SBox).WidthOverride(118)[MapButton()]]
            +SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0,0,6,0)
            [SNew(SBox).WidthOverride(110)[StandingsButton()]]
            +SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
            [
                SNew(SBox).WidthOverride(78)[Action(TEXT("LEAVE"),Blue,64,[this](){
                    if (Owner.IsValid()) Owner->bConfirmLeave=true;
                },true,12)]
            ];
    }
    FString FooterText() const
    {
        auto* PC=Owner.Get();
        if (PC && PC->bRaidDefender && Locked(*PC))
            return FString::Printf(TEXT("%s is invading! Town changes are paused until the invasion ends."),*PC->RaidAttacker);
        if (PC && PC->bTravelPending) return TEXT("Waiting for the host to open the adventure...");
        if (Until>FPlatformTime::Seconds()) return LocalTip;
        if (!PC || !PC->bTownReady) return TEXT("Waiting for your neighbourhood...");
        if (OnGrid(MoveFrom)) return TEXT("Select a vacant lot on the map, or click the same building to cancel.");
        if (PC->RivalId) return TEXT("Inspect the buildings, then start an invasion to deploy your crew.");
        if (Page==Rivals) return TEXT("Visit a neighbour to scout their town and plan your invasion.");
        if (Page==Crew) return TEXT("Pick a portrait to train. New recruits walk out into town.");
        if (Page==Lots && FreeLot(PC->Town)<0 && PC->Town.expansion<DreamTown::MaxExpansion)
            return TEXT("All lots occupied. Open B   SHOP to buy more land.");
        return FString::Printf(TEXT("Next payout in %ds     +%s    +%d donuts       |       Town shield    %s"),
            DreamTown::Payday-PC->Town.clock,*Money(DreamTown::Income(PC->Town)),DreamTown::Treats(PC->Town),
            PC->Town.shield>0 ? *Time(PC->Town.shield) : TEXT("Off"));
    }
    void OpenStory(int32 Destination)
    {
        auto* PC=Owner.Get();
        if (!PC || PC->Panel!=5 || !PC->bTownReady || PC->bTravelPending || PC->bConfirmLeave ||
            PC->bShowRaid || PC->bShowPlanet || PC->bShowMidway || PC->bShowFamily) return;
        switch (Destination)
        {
            case 1: SetPage(Crew); break;
            case 2: PC->TogglePanel(1); break;
            case 3: PC->OpenMidway(); break;
            case 4: SetPage(Rivals); break;
            case 5: PC->OpenPlanet(); break;
            default: SetPage(Lots); break;
        }
    }
    void UpdateStory(ADreamController& PC)
    {
        const int32 Step=PC.Town.questStep;
        if (LastStoryStep>=0 && Step>LastStoryStep)
        {
            if (PC.bShowQuests) PC.QuestSelection=FMath::Min(Step,DreamTown::QuestCount);
            // Long-time players may already own several required landmarks.
            // Sum only the missions newly settled in this session.
            const int32 First=FMath::Max(1,LastStoryStep);
            if (Step>First)
            {
                int32 Cash=0, Tickets=0;
                for (int32 I=First; I<Step; ++I)
                {
                    const auto& Completed=DreamTown::Quest(I);
                    Cash+=Completed.cash;
                    Tickets+=Completed.tickets;
                }
                const FString Award=Step==First+1 ? FString(UTF8_TO_TCHAR(DreamTown::Quest(First).title))+TEXT(" complete!")
                    : FString::Printf(TEXT("%d missions complete!"),Step-First);
                StoryReward=FString::Printf(TEXT("%s    +%s    +%d tickets"),*Award,*Money(Cash),Tickets);
                RewardUntil=FPlatformTime::Seconds()+6.0;
                PC.MenuSound(true);
            }
        }
        LastStoryStep=Step;
        if (PC.QuestPendingAction<0 || PC.RivalId) return;
        const int32 Requested=PC.QuestPendingAction;
        PC.QuestPendingAction=-1;
        if (Requested!=Step || Step<1 || Step>DreamTown::QuestCount || PC.bShowQuests || PC.bShowShop || PC.bShowToday ||
            PC.bTravelPending || PC.bConfirmLeave || PC.bShowRaid || PC.bShowPlanet || PC.bShowMidway || PC.bShowFamily) return;
        const auto& Mission=DreamTown::QuestFor(PC.Town);
        if (Locked(PC) && Mission.destination!=8) return;
        switch (Mission.destination)
        {
            case 1:
                SetPage(Lots);
                if (PC.Town.bank || PC.Town.box) Tip(TEXT("Choose COLLECT at the bottom right to take your payout."),7.0);
                else Tip(TEXT("Wait for your next payout, then choose COLLECT at the bottom right."),5.0);
                break;
            case 2:
            {
                const int32 Type=Mission.arg>=2 && Mission.arg<=DreamTown::Kinds ? Mission.arg : 2;
                for (int32 Plot=0; Plot<DreamTown::Lots(PC.Town); ++Plot)
                {
                    if (PC.Town.kind[Plot]!=Type) continue;
                    ResetEdits(); SelectPlot(Plot); return;
                }
                SetPage(Lots); Plan(Type);
                break;
            }
            case 3:
                SetPage(Crew);
                if (DreamTown::IsRole(Mission.arg)) Tip(FString(TEXT("Choose Train under "))+Role(Mission.arg)+TEXT("."),6.0);
                break;
            case 7:
                ResetEdits();
                SelectPlot(DreamTown::HQ(PC.Town));
                break;
            case 8: SetPage(Rivals); break;
            default: break;
        }
    }
    FString StoryHeadline() const
    {
        const auto* PC=Owner.Get();
        if (!PC || !PC->bTownReady) return TEXT("SPRINGFIELD STORIES");
        if (FPlatformTime::Seconds()<RewardUntil) return StoryReward;
        const int32 Step=PC->Town.questStep;
        if (!Step) return TEXT("SPRINGFIELD STORIES     /     A new mystery");
        if (Step>DreamTown::QuestCount) return TEXT("SPRINGFIELD STORIES     /     Case closed!");
        const auto& Mission=DreamTown::QuestFor(PC->Town);
        return FString::Printf(TEXT("%02d    %s    /    %s"),Step,UTF8_TO_TCHAR(Mission.title),UTF8_TO_TCHAR(Mission.speaker));
    }
    FString StoryObjective() const
    {
        const auto* PC=Owner.Get();
        if (!PC || !PC->bTownReady) return TEXT("Waiting for your town...");
        if (!PC->Town.questStep) return TEXT("Help the Simpsons find the missing statue. Press Q to begin.");
        if (PC->Town.questStep>DreamTown::QuestCount) return TEXT("The founder is back! Open the journal to revisit your adventures.");
        const auto& Mission=DreamTown::QuestFor(PC->Town);
        if (Mission.destination==1 && !PC->Town.bank && !PC->Town.box)
            return FString::Printf(TEXT("%s   Next payout in %ds."),UTF8_TO_TCHAR(Mission.objective),
                DreamTown::Payday-PC->Town.clock);
        return FString(UTF8_TO_TCHAR(Mission.objective));
    }
    FString StoryProgress() const
    {
        const auto* PC=Owner.Get();
        if (!PC || !PC->bTownReady || !PC->Town.questStep) return TEXT("START");
        if (PC->Town.questStep>DreamTown::QuestCount)
            return FString::Printf(TEXT("%d / %d"),DreamTown::QuestCount,DreamTown::QuestCount);
        const auto& Mission=DreamTown::QuestFor(PC->Town);
        return FString::Printf(TEXT("%d / %d"),DreamTown::QuestDoneUnits(PC->Town),Mission.goal);
    }
    FWidget QuestStrip()
    {
        return Button(SNew(SHorizontalBox)
            +SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
            [
                SNew(SBox).WidthOverride(94).HeightOverride(28)
                [Pad(Pink,FMargin(6,0),Fit(Caption(TEXT("Q   STORY"),12,Ink),HAlign_Center))]
            ]
            +SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center).Padding(12,0)
            [
                SNew(SVerticalBox)
                +SVerticalBox::Slot().AutoHeight()[Fit(Read([this](){return StoryHeadline();},11,Gold))]
                +SVerticalBox::Slot().AutoHeight()[Fit(Read([this](){return StoryObjective();},11,Paper))]
            ]
            +SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
            [
                SNew(SBox).WidthOverride(72)[Fit(Read([this](){return StoryProgress();},12,Mint),HAlign_Center)]
            ],
            Blue,40.f,[Weak=Owner](){
                if (auto* PC=Weak.Get()) PC->ShowQuestJournal(true);
            });
    }
    FWidget NewsButton()
    {
        return SNew(SBox).WidthOverride(201).Padding(0,0,8,0)
            .IsEnabled(TAttribute<bool>::CreateLambda([Weak=Owner](){
                const auto* PC=Weak.Get();
                return PC && PC->bTownReady && !PC->bTravelPending;
            }))
            [
                Button(Fit(Read([Weak=Owner](){
                    const auto* PC=Weak.Get();
                    if (!PC || !PC->Town.todayDay) return FString(TEXT("N    CHANNEL 6"));
                    return FString::Printf(TEXT("N   CHANNEL 6    %d/3"),DreamTown::TodayCompleted(PC->Town));
                },12,Ink),HAlign_Center),Yellow,44,[Weak=Owner](){
                    auto* PC=Weak.Get();
                    if (PC && PC->Panel==5 && PC->bTownReady && !PC->bTravelPending && !PC->bConfirmLeave &&
                        !PC->bShowRaid && !PC->bShowPlanet && !PC->bShowMidway && !PC->bShowFamily) PC->bShowToday=true;
                })
            ];
    }
    FWidget Footer()
    {
        return SNew(SHorizontalBox)
            +SHorizontalBox::Slot().AutoWidth()[NewsButton()]
            +SHorizontalBox::Slot().FillWidth(1).Padding(0,0,10,0)
            [
                Pad(Board,FMargin(14,3),Fit(Read([this](){return FooterText();},13,Paper)))
            ]
            +SHorizontalBox::Slot().AutoWidth()
            [
                SNew(SBox).WidthOverride(242).Padding(0,0,10,0)
                .Visibility(TAttribute<EVisibility>::CreateLambda([this](){
                    return Owner.IsValid() && Owner->bCanResume ? EVisibility::Visible : EVisibility::Collapsed;
                }))
                [
                    Button(Fit(Read([this](){
                        return Owner.IsValid() ? FString(TEXT("RESUME   "))+DreamLevelName(Owner->Self.level) : FString();
                    },12,Paper),HAlign_Center),Blue,44,[this](){
                        if (Owner.IsValid() && Owner->bCanResume && !Owner->bTravelPending) Owner->ResumeAdventure();
                    })
                ]
            ]
            +SHorizontalBox::Slot().AutoWidth()
            [
                SNew(SBox).WidthOverride(224).Padding(0,0,8,0)
                .Visibility(TAttribute<EVisibility>::CreateLambda([Weak=Owner](){
                    const auto* PC=Weak.Get();
                    return PC && PC->RaidId && PC->bRaidDefender && PC->Raid.phase!=DreamRaid::Idle ? EVisibility::Visible : EVisibility::Collapsed;
                }))
                [
                    Button(Fit(Read([Weak=Owner](){
                        const auto* PC=Weak.Get();
                        return PC && DreamRaid::Active(PC->Raid) ? FString(TEXT("V   WATCH DEFENCE")) : FString(TEXT("V   RAID REPORT"));
                    },12,Ink),HAlign_Center),Rose,44,[Weak=Owner](){if (auto* PC=Weak.Get()) PC->WatchRaid();})
                ]
            ]
            +SHorizontalBox::Slot().AutoWidth()
            [
                SNew(SBox).WidthOverride(314)
                .IsEnabled(TAttribute<bool>::CreateLambda([Weak=Owner](){
                    const auto* PC=Weak.Get();
                    return PC && !Locked(*PC);
                }))
                [
                    Button(Fit(Read([this](){
                        const auto* PC=Owner.Get();
                        return PC ? FString::Printf(TEXT("COLLECT   %s    +%d donuts"),*Money(PC->Town.bank),PC->Town.box) : FString();
                    },13,Ink),HAlign_Center),Green,44,[this](){Do(6,0,0);})
                ]
            ];
    }
    FWidget Tab(EPage Dest,const TCHAR* Name)
    {
        return Action(Name,Page==Dest?Yellow:Blue,46,[this,Dest](){SetPage(Dest);},true,13);
    }
    FWidget Panel(const ADreamController& PC)
    {
        if (!bArtworkReady)
            return SNew(SVerticalBox)
                +SVerticalBox::Slot().AutoHeight().Padding(4,14)[Caption(TEXT("Town artwork missing"),17,Pink)]
                +SVerticalBox::Slot().AutoHeight().Padding(4,0)
                [Caption(TEXT("Close Play and run Simpsons Setup on the editor toolbar. Make sure TownBuildings.png and TownSky.png are in ArtSource, then save and reopen the game."),13,Paper,342)];
        if (!PC.bTownReady)
            return SNew(SBox).HAlign(HAlign_Center).VAlign(VAlign_Center)[Caption(TEXT("Loading Springfield..."),16,Gold)];
        return SNew(SVerticalBox)
            +SVerticalBox::Slot().AutoHeight()
            [
                SNew(SHorizontalBox)
                +SHorizontalBox::Slot().FillWidth(1).Padding(0,0,4,0)[Tab(Lots,TEXT("BUILD"))]
                +SHorizontalBox::Slot().FillWidth(1).Padding(0,0,4,0)[Tab(Crew,TEXT("TRAIN"))]
                +SHorizontalBox::Slot().FillWidth(1)[Tab(Rivals,TEXT("RIVALS"))]
            ]
            +SVerticalBox::Slot().FillHeight(1).Padding(0,10,0,0)
            [
                SNew(SScrollBox)
                +SScrollBox::Slot()[Body(PC)]
            ];
    }
    FWidget Body(const ADreamController& PC)
    {
        if (Page==Rivals)
        {
            if (PC.RivalId) return Scout(PC);
            return Directory(PC);
        }
        if (PC.RivalId) return Caption(TEXT("Heading home..."),14,Mint);
        if (Page==Crew) return Training(PC.Town);
        const int32 Plot=PC.SelectedPlot;
        if (!DreamTown::OpenLot(PC.Town,Plot)) return Caption(TEXT("Choose a lot on the map."),14,Mint);
        return PC.Town.kind[Plot] ? Property(PC.Town,Plot) : Catalogue(PC.Town,Plot);
    }

    static FString BuildingBenefit(const DreamTown::Town& Town,int32 Type)
    {
        FString Info(UTF8_TO_TCHAR(DreamTown::Perk(Type)));
        if (DreamTown::Encore(Town,Type)) Info+=TEXT(" Encore bonus +$6 per level.");
        return Info;
    }
    FWidget Catalogue(const DreamTown::Town& Town,int32 Plot)
    {
        auto Rows=SNew(SVerticalBox);
        const bool bTrip=Kind>=10;
        int32 Earned=0;
        for (int32 I=10; I<=DreamTown::Kinds; ++I) if (DreamTown::Permitted(Town,I)) ++Earned;
        for (int32 I=bTrip ? 10 : 2; I<=(bTrip ? DreamTown::Kinds : 9); ++I)
        {
            const bool Selected=Kind==I;
            const int32 Cost=DreamTown::Cost(I);
            const bool bOpen=DreamTown::Permitted(Town,I);
            const bool bBuilt=bTrip && DreamTown::Count(Town,I)>0;
            const auto Txt=Selected?Ink:bOpen?Paper:Chalk;
            const FString Price=!bOpen ? FString::Printf(TEXT("WIN %02d"),DreamTown::PermitRoute(I)+1) :
                bBuilt ? FString(TEXT("IN TOWN")) : Money(Cost);
            Rows->AddSlot().AutoHeight()
            [
                Button(SNew(SHorizontalBox)
                    +SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[MakeTownBuildingIcon(I,bTrip?39.f:32.f)]
                    +SHorizontalBox::Slot().FillWidth(1).Padding(8,0)[Fit(Caption(Building(I),12,Txt))]
                    +SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
                    [Caption(Price,11,Selected?Ink:!bOpen?Gold:bBuilt || Town.cash>=Cost?Mint:Pink)],
                    Selected?Green:Dark,bTrip?47.f:37.f,[this,I](){Kind=I; bDirty=true;})
            ];
        }
        const int32 SelectedKind=Kind;
        const int32 Cost=DreamTown::Cost(Kind);
        const bool bOpen=DreamTown::Permitted(Town,Kind);
        const bool bBuilt=bTrip && DreamTown::Count(Town,Kind)>0;
        const bool CanBuy=bOpen && !bBuilt && Town.cash>=Cost;
        int32 NextStop=0;
        while (DreamTown::FamilyUnlocked(Town,NextStop+1)) ++NextStop;
        const FString Command=!bOpen ? FString(TEXT("F   PLAY  "))+UTF8_TO_TCHAR(FamilySim::Name(NextStop)) :
            bBuilt ? FString(TEXT("ALREADY IN TOWN")) : CanBuy ? FString::Printf(TEXT("BUILD    %s"),*Money(Cost))
                                    : FString::Printf(TEXT("NEED %s MORE"),*Money(Cost-Town.cash));
        return SNew(SVerticalBox)
            +SVerticalBox::Slot().AutoHeight().Padding(0,0,0,6)
            [
                SNew(SHorizontalBox)
                +SHorizontalBox::Slot().FillWidth(1)[Caption(TEXT("Choose a building"),15,Paper)]
                +SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
                [Caption(FString::Printf(TEXT("LOT %02d / %d"),Plot+1,DreamTown::Lots(Town)),12,Mint)]
            ]
            +SVerticalBox::Slot().AutoHeight().Padding(0,0,0,4)
            [
                SNew(SHorizontalBox)
                +SHorizontalBox::Slot().FillWidth(1).Padding(0,0,3,0)
                [Action(TEXT("SPRINGFIELD"),bTrip?Blue:Yellow,32,[this](){Kind=2; bDirty=true;},true,11)]
                +SHorizontalBox::Slot().FillWidth(1.12f)
                [Action(FString::Printf(TEXT("ROAD TRIP   %d/6"),Earned),bTrip?Yellow:Blue,32,[this](){Kind=10; bDirty=true;},true,11)]
            ]
            +SVerticalBox::Slot().AutoHeight()[Rows]
            +SVerticalBox::Slot().AutoHeight().Padding(0,4,0,6)
            [
                SNew(SBox).HeightOverride(44)
                [Fit(Caption(BuildingBenefit(Town,Kind),12,Chalk,352))]
            ]
            +SVerticalBox::Slot().AutoHeight()
            [Action(Command,bOpen?Yellow:Green,46,[this,Plot,SelectedKind,bOpen](){
                if (!bOpen) { if (Owner.IsValid()) Owner->OpenFamily(); return; }
                Do(1,Plot,SelectedKind);
            },CanBuy || !bOpen,14)];
    }

    FWidget Property(const DreamTown::Town& Town,int32 Plot)
    {
        const int32 Type=Town.kind[Plot], L=Town.level[Plot];
        const int32 UpgradeCost=DreamTown::Cost(Type,L+1);
        DreamTown::Town Sample=Town;
        const int32 UpError=DreamTown::Act(Sample,2,Plot,0);
        Sample=Town;
        const int32 SellError=DreamTown::Act(Sample,4,Plot,0);
        const int32 Refund=DreamTown::SellValue(Town,Plot);
        const bool Moving=OnGrid(MoveFrom);
        const auto Menu=SNew(SVerticalBox)
            +SVerticalBox::Slot().AutoHeight()
            [
                SNew(SHorizontalBox)
                +SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[MakeTownBuildingIcon(Type,93)]
                +SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center).Padding(12,0,0,0)
                [
                    SNew(SVerticalBox)
                    +SVerticalBox::Slot().AutoHeight()
                    [Caption(FString::Printf(TEXT("LOT %02d     LEVEL %d / 3"),Plot+1,L),11,Mint)]
                    +SVerticalBox::Slot().AutoHeight().Padding(0,5,0,0)
                    [Fit(Caption(Building(Type),17,Paper))]
                ]
            ]
            +SVerticalBox::Slot().AutoHeight().Padding(0,6,0,12)
            [Caption(BuildingBenefit(Town,Type),12,Chalk,350)]
            +SVerticalBox::Slot().AutoHeight()
            [
                Pad(Navy,FMargin(12,10),
                    SNew(SVerticalBox)
                    +SVerticalBox::Slot().AutoHeight()
                    [Caption(FString::Printf(TEXT("Lot defence   %d      Power   %d"),DreamTown::Defence(Town,Plot),DreamTown::Power(Town,Plot)),13,Paper)]
                    +SVerticalBox::Slot().AutoHeight().Padding(0,5,0,0)
                    [Fit(Caption(FString::Printf(TEXT("Town storage   %s   /   %d donuts"),*Money(DreamTown::Storage(Town)),DreamTown::BoxSize(Town)),12,Mint))])
            ];
        if (Moving || bSell)
        {
            const FString Question=Moving ? TEXT("Click a vacant lot to move this building at no cost.") :
                FString::Printf(TEXT("Sell %s for %s? The building and its upgrades will be removed."),*Building(Type),*Money(Refund));
            Menu->AddSlot().AutoHeight().Padding(0,18,0,10)[Caption(Question,14,Pink,350)];
            if (!Moving) Menu->AddSlot().AutoHeight().Padding(0,0,0,6)
                [Action(TEXT("CONFIRM SALE"),Rose,48,[this,Plot](){Do(4,Plot,0);},!SellError)];
            Menu->AddSlot().AutoHeight()[Action(TEXT("CANCEL"),Blue,48,[this](){ResetEdits();})];
            return Menu;
        }
        const auto Upgrade=L>=3 ? FString(TEXT("MAXIMUM LEVEL")) :
            FString::Printf(TEXT("UPGRADE TO LEVEL %d    %s"),L+1,*Money(UpgradeCost));
        Menu->AddSlot().AutoHeight().Padding(0,14,0,6)
        [Action(Upgrade,Yellow,50,[this,Plot](){Do(2,Plot,0);},!UpError)];
        if (UpError==DreamTown::HouseFirst)
        {
            Menu->AddSlot().AutoHeight().Padding(0,0,0,7)
            [
                Action(TEXT("GO TO SIMPSONS HOUSE TO UPGRADE"),Green,39,[this](){
                    if (Owner.IsValid()) SelectPlot(DreamTown::HQ(Owner->Town));
                },true,11)
            ];
        }
        else if (UpError && L<3) Menu->AddSlot().AutoHeight().Padding(0,0,0,7)[Caption(Reason(UpError),12,Pink,350)];
        Menu->AddSlot().AutoHeight()
        [
            SNew(SHorizontalBox)
            +SHorizontalBox::Slot().FillWidth(1).Padding(0,0,6,0)
            [Action(TEXT("MOVE"),Blue,44,[this,Plot](){MoveFrom=Plot; bDirty=true;},FreeLot(Town)>=0)]
            +SHorizontalBox::Slot().FillWidth(1)
            [
                Action(Type==1 ? FString(TEXT("HOME")) : FString(TEXT("SELL    "))+Money(Refund),
                    Rose,44,[this](){bSell=true; bDirty=true;},!SellError)
            ]
        ];
        if (SellError && Type!=1)
            Menu->AddSlot().AutoHeight().Padding(0,4,0,0)[Caption(Reason(SellError),11,Pink,352)];
        const bool bCanExpand=FreeLot(Town)<0 && Town.expansion<DreamTown::MaxExpansion;
        Menu->AddSlot().AutoHeight().Padding(0,12,0,0)
        [Action(bCanExpand ? TEXT("B   SHOP    /    EXPAND TOWN") : TEXT("FIND A VACANT LOT"),
            bCanExpand ? Green : Dark,40,[this,bCanExpand](){
                if (bCanExpand) { if (Owner.IsValid()) Owner->ShowTownShop(true); }
                else Plan(Kind);
            },bCanExpand || FreeLot(Town)>=0)];
        return Menu;
    }

    FWidget CrewPortrait(int32 Id,float Size,int32 Frame=0) const
    {
        if (!DreamTown::IsRole(Id)) return SNullWidget::NullWidget;
        if (Id<3) return Portraits[Id].Show(Size,Size);
        const auto* Image=NewCrew.Get(Id,Frame);
        if (!Image) return Portraits[2].Show(Size,Size);
        return SNew(SBox).WidthOverride(Size).HeightOverride(Size)
            [SNew(SScaleBox).Stretch(EStretch::ScaleToFit)[SNew(SImage).Image(Image)]];
    }
    FWidget RosterRow(const DreamTown::Town& Town,int32 First,bool bTraining)
    {
        const auto Row=SNew(SHorizontalBox);
        for (int32 Id=First;Id<First+5;++Id)
        {
            const bool bChosen=bTraining && Id==Trainee;
            const bool bStudying=bTraining && Town.training[Id]>0;
            const bool bMissing=bTraining && !DreamTown::Grade(Town,DreamTown::Required(Id));
            const auto Tone=bChosen ? Ink : Town.crew[Id]>0 ? Paper : Chalk;
            const FString Count=FString::Printf(TEXT("%d ready"),Town.crew[Id]);
            const auto Content=SNew(SVerticalBox)
                +SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
                [CrewPortrait(Id,bTraining ? 41.f : 30.f,bChosen ? 6 : 0)]
                +SVerticalBox::Slot().AutoHeight()
                [Fit(Caption(Role(Id),10,Tone),HAlign_Center)]
                +SVerticalBox::Slot().AutoHeight()
                [Fit(Read([Weak=Owner,Id,bStudying,bMissing,Count](){
                    const auto* PC=Weak.Get();
                    if (PC && bStudying) return Time(PC->Town.training[Id]);
                    if (PC && bMissing && !PC->Town.crew[Id]) return FString(TEXT("Build"));
                    return Count;
                },9,bChosen ? Ink : bStudying ? Gold : bMissing && !Town.crew[Id] ? Pink : Mint),HAlign_Center)];
            if (!bTraining)
            {
                Row->AddSlot().FillWidth(1).Padding(0,0,Id==First+4?0.f:3.f,0)
                [Pad(Navy,FMargin(3,2),Content)];
                continue;
            }
            Row->AddSlot().FillWidth(1).Padding(0,0,Id==First+4?0.f:3.f,0)
            [Button(Content,bChosen ? Yellow : bStudying ? Blue : Dark,79,[this,Id](){
                Trainee=Id;
                PendingRetire=-1;
                bDirty=true;
            })];
        }
        return Row;
    }
    FWidget Training(const DreamTown::Town& Town)
    {
        static_assert(DreamTown::Roles==10);
        const int32 Id=Trainee;
        const int32 Ready=DreamTown::Total(Town), Reserved=DreamTown::Reserved(Town);
        const int32 Capacity=DreamTown::Capacity(Town), Types=DreamTown::CrewDiversity(Town);
        const int32 Need=DreamTown::Required(Id);
        const int32 Count=Town.crew[Id];
        const bool bFull=Reserved>=Capacity;
        const bool bRetiring=PendingRetire==Id && Count==RetireCount && Count>0 && Ready>1;
        auto Sample=Town;
        const int32 Error=DreamTown::Act(Sample,5,0,Id);
        const int32 Donuts=DreamTown::TrainDonuts(Id);
        const FString Fee=FString::Printf(TEXT("%s    /    %d %s    /    %ds"),*Money(DreamTown::TrainCost(Id)),
            Donuts,Donuts==1 ? TEXT("donut"):TEXT("donuts"),DreamTown::TrainTime(Town,Id));
        const auto Rows=SNew(SVerticalBox);
        Rows->AddSlot().AutoHeight().Padding(0,0,0,5)
        [
            SNew(SHorizontalBox)
            +SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center)
            [Fit(Caption(FString::Printf(TEXT("%d ready    %d in class    %d/%d beds"),Ready,Reserved-Ready,Reserved,Capacity),12,Paper))]
            +SHorizontalBox::Slot().AutoWidth().Padding(6,0,0,0)
            [
                SNew(SBox).WidthOverride(136)
                [Action(TEXT("C   CREW GUIDE"),Green,34,[this,Id](){
                    if (auto* PC=Owner.Get()) { PC->CrewPage=Id; PC->ShowCrewGuide(true); }
                },true,11)]
            ]
        ];
        Rows->AddSlot().AutoHeight().Padding(0,0,0,2)[RosterRow(Town,0,true)];
        Rows->AddSlot().AutoHeight().Padding(0,0,0,5)[RosterRow(Town,5,true)];
        Rows->AddSlot().AutoHeight().Padding(0,0,0,5)
        [
            Pad(Navy,FMargin(9,6),
                SNew(SHorizontalBox)
                +SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[CrewPortrait(Id,86,5)]
                +SHorizontalBox::Slot().FillWidth(1).Padding(8,0,0,0)
                [
                    SNew(SVerticalBox)
                    +SVerticalBox::Slot().AutoHeight()
                    [Fit(Caption(Role(Id)+TEXT("   /   ")+UTF8_TO_TCHAR(DreamTown::AbilityName(Id)),13,Gold))]
                    +SVerticalBox::Slot().AutoHeight().Padding(0,3,0,3)
                    [SNew(SBox).HeightOverride(38)[Fit(Caption(UTF8_TO_TCHAR(DreamTown::Specialty(Id)),11,Paper,280.f))]]
                    +SVerticalBox::Slot().AutoHeight()
                    [Fit(Caption(Building(Need),10,Chalk))]
                    +SVerticalBox::Slot().AutoHeight()
                    [Fit(Caption(Fee,10,Mint))]
                ])
        ];
        if (bRetiring)
        {
            const int32 Lost=DreamTown::CrewBonus(Town)-DreamTown::CrewBonusFor(Types-(Count==1?1:0));
            const FString Warning=Lost ? FString::Printf(TEXT("No refund. Payout drops by %s."),*Money(Lost)) :
                FString(TEXT("No refund. Frees one bed."));
            Rows->AddSlot().AutoHeight().Padding(0,0,0,4)
            [Fit(Caption(FString::Printf(TEXT("Retire one from %s?   %s"),*Role(Id),*Warning),11,Pink))];
            Rows->AddSlot().AutoHeight()
            [
                SNew(SHorizontalBox)
                +SHorizontalBox::Slot().FillWidth(1).Padding(0,0,5,0)
                [Action(TEXT("KEEP CREW"),Green,40,[this](){PendingRetire=-1;bDirty=true;},true,11)]
                +SHorizontalBox::Slot().FillWidth(1)
                [Action(TEXT("RETIRE ONE"),Rose,40,[this,Id,Count](){
                    const auto* PC=Owner.Get();
                    if (PC && PendingRetire==Id && Trainee==Id && PC->Town.crew[Id]==Count && Page==Crew)
                        Do(DreamTown::RetireOp,Count,Id);
                    PendingRetire=-1;bDirty=true;
                },true,11)]
            ];
        }
        else
        {
            const bool bVenue=Error==DreamTown::NeedBuilding;
            const bool bAtCap=Error==DreamTown::FullCrew && Capacity>=DreamTown::CrewLimit;
            const bool bHousing=Error==DreamTown::FullCrew && !bAtCap;
            const FString ActionName=bVenue ? FString(TEXT("BUILD   "))+Building(Need) :
                bAtCap ? FString(TEXT("CREW LIMIT    /    RETIRE TO MAKE ROOM")) :
                bHousing ? FString(TEXT("ADD HOUSING")) :
                Error==DreamTown::NotEnoughCash ? FString(TEXT("COLLECT MORE CASH")) :
                Error==DreamTown::NeedDonuts ? FString(TEXT("COLLECT MORE DONUTS")) :
                FString(TEXT("TRAIN    "))+Role(Id);
            Rows->AddSlot().AutoHeight()
            [
                SNew(SHorizontalBox)
                +SHorizontalBox::Slot().FillWidth(1).Padding(0,0,5,0)
                [
                    Button(Fit(Read([Weak=Owner,Id,ActionName,Error](){
                        const auto* PC=Weak.Get();
                        if (PC && Error==DreamTown::Busy)
                            return FString(TEXT("IN CLASS    "))+Time(PC->Town.training[Id]);
                        return ActionName;
                    },12,!Error || bVenue || bHousing ? Ink : Paper),HAlign_Center),
                    bVenue || bHousing ? Green : Yellow,42,[this,Id,Need,bVenue,bHousing](){
                        if (bVenue || bHousing) Plan(bVenue ? Need : 5);
                        else Do(5,0,Id);
                    },!Error || bVenue || bHousing)
                ]
                +SHorizontalBox::Slot().AutoWidth()
                [
                    SNew(SBox).WidthOverride(119)
                    [Action(TEXT("RETIRE"),Blue,42,[this,Id,Count](){
                        PendingRetire=Id;RetireCount=Count;bDirty=true;
                    },Count>0 && Ready>1,11)]
                ]
            ];
        }
        const int32 Bonus=DreamTown::CrewBonus(Town);
        const FString Next=Types<5 ? TEXT("5 types for +$5") : Types<8 ? TEXT("8 types for +$10") :
            Types<10 ? TEXT("10 types for +$15") : TEXT("Full roster!");
        Rows->AddSlot().AutoHeight().Padding(0,5,0,5)
        [Fit(Caption(FString::Printf(TEXT("%d/10 types    +%s per payout    /    %s"),Types,*Money(Bonus),*Next),11,Mint))];
        if (!bRetiring)
            Rows->AddSlot().AutoHeight()
            [
                SNew(SHorizontalBox)
                +SHorizontalBox::Slot().FillWidth(1).Padding(0,0,5,0)
                [Action(bFull ? TEXT("BUILD TREEHOUSE") : TEXT("TRAINING VENUE"),Blue,36,[this,bFull,Need](){
                    auto* PC=Owner.Get();
                    if (!PC) return;
                    if (!bFull)
                    {
                        const int32 Grade=DreamTown::Grade(PC->Town,Need);
                        for (int32 I=0;I<DreamTown::Lots(PC->Town);++I)
                            if (PC->Town.kind[I]==Need && PC->Town.level[I]==Grade) { SelectPlot(I);return; }
                    }
                    Plan(bFull ? 5 : Need);
                },true,11)]
                +SHorizontalBox::Slot().FillWidth(1)[Action(TEXT("SCOUT RIVALS"),Rose,36,[this](){SetPage(Rivals);},true,11)]
            ];
        return Rows;
    }
    FWidget Directory(const ADreamController& PC)
    {
        const int32 Current=FMath::Max(0,PC.TargetPage);
        const int32 Pages=FMath::Max(1,PC.TargetPages);
        auto List=SNew(SVerticalBox);
        List->AddSlot().AutoHeight().Padding(0,0,0,6)
        [
            SNew(SHorizontalBox)
            +SHorizontalBox::Slot().FillWidth(1)[Caption(TEXT("Visit a neighbour"),15,Paper)]
            +SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
            [Caption(FString::Printf(TEXT("%d / %d"),Current+1,Pages),12,Mint)]
        ];
        if (PC.TownTargets.IsEmpty())
            List->AddSlot().AutoHeight().Padding(0,18)[Caption(TEXT("No neighbours listed yet. Refresh after another player or bot joins."),13,Chalk,345)];
        for (const auto& Target:PC.TownTargets)
        {
            const int32 Id=Target.Id;
            const FString Defence=Target.Shield>0 ? FString(TEXT("Shield   "))+Time(Target.Shield)
                                                 : FString::Printf(TEXT("Defence   %d"),Target.Defence);
            List->AddSlot().AutoHeight().Padding(0,0,0,4)
            [
                Button(SNew(SHorizontalBox)
                    +SHorizontalBox::Slot().FillWidth(1).Padding(3,0,12,0).VAlign(VAlign_Center)
                    [
                        SNew(SVerticalBox)
                        +SVerticalBox::Slot().AutoHeight()[Fit(Caption(Target.Name,13,Paper))]
                        +SVerticalBox::Slot().AutoHeight().Padding(0,2,0,0)
                        [
                            Fit(Caption(FString::Printf(TEXT("%s     %d RP"),Target.bBot ? TEXT("BOT") : TEXT("PLAYER"),Target.RP),11,Target.bBot?Chalk:Mint))
                        ]
                    ]
                    +SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
                    [
                        SNew(SVerticalBox)
                        +SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Right)[Caption(TEXT("VISIT  >"),12,Gold)]
                        +SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Right).Padding(0,2,0,0)
                        [Caption(Defence,11,Target.Shield>0 ? Pink:Mint)]
                    ],
                    Dark,54,[this,Id](){if (Owner.IsValid()) { ResetEdits(); Owner->VisitTown(Id); }})
            ];
        }
        List->AddSlot().AutoHeight().Padding(0,4,0,6)
        [
            SNew(SHorizontalBox)
            +SHorizontalBox::Slot().FillWidth(.75f).Padding(0,0,4,0)
            [Action(TEXT("-10"),Dark,41,[this,Current](){if (Owner.IsValid()) Owner->BrowseTowns(Current-10);},Current>=10,11)]
            +SHorizontalBox::Slot().FillWidth(1).Padding(0,0,4,0)
            [Action(TEXT("PREV"),Blue,41,[this,Current](){if (Owner.IsValid()) Owner->BrowseTowns(Current-1);},Current>0,12)]
            +SHorizontalBox::Slot().FillWidth(1.35f).Padding(0,0,4,0)
            [Action(TEXT("REFRESH"),Green,41,[this,Current](){if (Owner.IsValid()) Owner->BrowseTowns(Current);},true,12)]
            +SHorizontalBox::Slot().FillWidth(1).Padding(0,0,4,0)
            [Action(TEXT("NEXT"),Blue,41,[this,Current](){if (Owner.IsValid()) Owner->BrowseTowns(Current+1);},Current+1<Pages,12)]
            +SHorizontalBox::Slot().FillWidth(.75f)
            [Action(TEXT("+10"),Dark,41,[this,Current](){if (Owner.IsValid()) Owner->BrowseTowns(Current+10);},Current+10<Pages,11)]
        ];
        List->AddSlot().AutoHeight()
        [
            Fit(Caption(FString::Printf(TEXT("Your town     %d raid wins     %d losses     %d holds"),
                PC.Town.victories,PC.Town.losses,PC.Town.holds),11,Chalk))
        ];
        return List;
    }
    FWidget GoBack()
    {
        return SNew(SHorizontalBox)
            +SHorizontalBox::Slot().FillWidth(1).Padding(0,0,5,0)
            [Action(TEXT("OTHER RIVALS"),Blue,43,[this](){SetPage(Rivals);},true,12)]
            +SHorizontalBox::Slot().FillWidth(1)
            [Action(TEXT("MY TOWN"),Dark,43,[this](){SetPage(Lots);},true,12)];
    }
    FWidget Scout(const ADreamController& PC)
    {
        const auto& Home=PC.Town;
        const auto& Away=PC.RivalTown;
        const int32 Plot=PC.SelectedPlot;
        if (!DreamTown::OpenLot(Away,Plot) || !Away.kind[Plot])
            return SNew(SVerticalBox)
                +SVerticalBox::Slot().AutoHeight().Padding(0,8)[Caption(TEXT("Select a rival building on the map."),14,Chalk,345)]
                +SVerticalBox::Slot().AutoHeight()[GoBack()];
        const int32 Type=Away.kind[Plot];
        const int32 Recommended=DreamTown::Specialist(Type);
        int32 Total=0;
        for (int32 K:Away.kind) if (K) ++Total;
        const int32 CrewCount=DreamTown::MinI(DreamTown::Total(Home),DreamRaid::MaxUnits);
        const bool Allowed=PC.bTownRaids && !Home.cooldown && !Away.shield && CrewCount>0;
        return SNew(SVerticalBox)
            +SVerticalBox::Slot().AutoHeight()
            [
                SNew(SHorizontalBox)
                +SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[MakeTownBuildingIcon(Type,68)]
                +SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center).Padding(10,0,0,0)
                [
                    SNew(SVerticalBox)
                    +SVerticalBox::Slot().AutoHeight()
                    [Fit(Caption(FString::Printf(TEXT("LOT %02d     LEVEL %d     %d HP"),Plot+1,Away.level[Plot],DreamRaid::Durability(Type,Away.level[Plot])),11,Pink))]
                    +SVerticalBox::Slot().AutoHeight().Padding(0,2,0,0)[Fit(Caption(Building(Type),16,Paper))]
                    +SVerticalBox::Slot().AutoHeight().Padding(0,2,0,0)
                    [Fit(Caption(FString(TEXT("Specialists     "))+Role(Recommended),11,Mint))]
                ]
            ]
            +SVerticalBox::Slot().AutoHeight().Padding(0,9,0,0)
            [
                Pad(Navy,FMargin(11,9),
                    SNew(SVerticalBox)
                    +SVerticalBox::Slot().AutoHeight()[Caption(TEXT("HOW TO WIN"),11,Mint)]
                    +SVerticalBox::Slot().AutoHeight().Padding(0,4,0,0)
                    [Caption(FString::Printf(TEXT("Take the Simpsons house or destroy %d of %d buildings."),(Total+1)/2,Total),14,Paper,328)])
            ]
            +SVerticalBox::Slot().AutoHeight().Padding(0,10,0,5)
            [Fit(Caption(FString::Printf(TEXT("YOUR CREW     /     %d available to deploy"),CrewCount),12,Gold))]
            +SVerticalBox::Slot().AutoHeight()
            [
                SNew(SVerticalBox)
                +SVerticalBox::Slot().AutoHeight().Padding(0,0,0,3)[RosterRow(Home,0,false)]
                +SVerticalBox::Slot().AutoHeight()[RosterRow(Home,5,false)]
            ]
            +SVerticalBox::Slot().AutoHeight().Padding(0,9,0,9)
            [
                Caption(FString::Printf(TEXT("Deploy at a + in the first %ds. Click a building to rally your crew. Invading drops your shield. Only fallen crew need replacing."),DreamRaid::FirstDrop/DreamRaid::Hz),11,Chalk,349)
            ]
            +SVerticalBox::Slot().AutoHeight()
            [
                Button(Fit(Read([Weak=Owner](){
                    const auto* Current=Weak.Get();
                    if (!Current || !Current->bTownRaids) return FString(TEXT("INVASIONS DISABLED"));
                    if (Current->Town.cooldown>0) return FString(TEXT("CREW RESTING    "))+Time(Current->Town.cooldown);
                    if (Current->RivalTown.shield>0) return FString(TEXT("RIVAL SHIELD    "))+Time(Current->RivalTown.shield);
                    if (!DreamTown::Total(Current->Town)) return FString(TEXT("TRAIN A CREW FIRST"));
                    return FString::Printf(TEXT("START INVASION    /    %d RP"),Current->TownStake);
                },13,Allowed ? Ink:Paper),HAlign_Center),Rose,47,[this,Plot](){Do(7,Plot,0);},Allowed)
            ]
            +SVerticalBox::Slot().AutoHeight().Padding(0,5,0,0)[GoBack()];
    }

};
}

TSharedRef<SWidget> MakeTownUI(ADreamController* PC)
{
    return SNew(TownSlate::STownScreen,PC);
}
