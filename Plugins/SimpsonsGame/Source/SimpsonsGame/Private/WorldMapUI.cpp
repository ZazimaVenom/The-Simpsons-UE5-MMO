#include "WorldMapUI.h"
#include "DreamHost.h"
#include "InputCoreTypes.h"
#include "Layout/Geometry.h"
#include "Math/TransformCalculus2D.h"
#include "Rendering/DrawElements.h"
#include "Rendering/DrawElementTypes.h"
#include "Widgets/SLeafWidget.h"
#include "Brushes/SlateColorBrush.h"
#include "Engine/Texture2D.h"
#include "Styling/CoreStyle.h"
#include "UObject/StrongObjectPtrTemplates.h"
#include "UObject/UObjectGlobals.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScaleBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/SNullWidget.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

namespace WorldAtlas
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

enum EFace : int32 { Yellow, Rose, Blue, Green, Dark, FaceCount };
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

constexpr int32 TabCount = 5;
constexpr int32 First[] = {0,0,1,4,7};
constexpr int32 Last[]  = {8,0,3,6,8};
constexpr int32 Parent[] = {-1,0,0,2,0,0,5,0,7};
static_assert(Dream::LevelCount == 9, "Update the world map when adding destinations.");

static const TCHAR* TabName(int32 Tab)
{
    constexpr const TCHAR* Names[] = {
        TEXT("All levels"), TEXT("Springfield"), TEXT("Superheroes"),
        TEXT("Strange dreams"), TEXT("Itchy & Scratchy")
    };
    return Names[Tab];
}

static bool Collected(const ADreamController& PC, int32 Id)
{
    return Id > 0 && Id < Dream::LevelCount && (PC.Self.pages & (1 << (Id-1))) != 0;
}

static bool CanPlay(const ADreamController& PC, int32 Id)
{
    return Dream::CanEnter(PC.Self,Id) && (!Collected(PC,Id) || PC.bReplayAllowed);
}

static bool AcceptsInput(const ADreamController* PC)
{
    return PC && PC->Panel == 1 && PC->bReady && !PC->bTravelPending && PC->Opponent.IsEmpty();
}

static void SelectTab(ADreamController& PC, int32 Tab)
{
    PC.MapTab = (Tab+TabCount) % TabCount;
    const int32 Start = First[PC.MapTab], End = Last[PC.MapTab];
    // Retain the same landmark when switching between a group and the overview.
    if (PC.MapSelection < Start || PC.MapSelection > End)
    {
        PC.MapSelection = Start;
        for (int32 Id = Start; Id <= End; ++Id)
        {
            if (CanPlay(PC,Id)) { PC.MapSelection = Id; break; }
        }
    }
    PC.MapNotice.Reset();
}

static void StartLevel(ADreamController& PC)
{
    const int32 Id = PC.MapSelection;
    if (AcceptsInput(&PC) && CanPlay(PC,Id)) PC.SelectLevel(Id);
}

static FString UnlockHint(int32 Id)
{
    if (Id == 0) return TEXT("Jump onto a homework page in Windy World. Choose a door to unlock a dream.");
    if (Parent[Id] == 0) return TEXT("Jump onto a homework page in Windy World and choose this dream's door.");
    return FString::Printf(TEXT("Finish %s to open this route."),*DreamLevelName(Parent[Id]));
}

using V = FVector2f;
constexpr float MapWidth = 861.f, MapHeight = 574.f;
constexpr float PinWidth = 158.f, PinHeight = 47.f, PinDrop = 17.f;

// A route terminates on the illustration. Its caption sits below that point.
// All points are fractions of the full, uncropped 3:2 atlas.
static V Landmark(int32 Id)
{
    static const V Points[] = {
        V(.18f,.535f), V(.175f,.222f), V(.496f,.226f), V(.865f,.275f), V(.845f,.514f),
        V(.823f,.863f), V(.494f,.824f), V(.192f,.864f), V(.49f,.566f)
    };
    return V(MapWidth*Points[Id].X, MapHeight*Points[Id].Y);
}

static V BadgeOrigin(int32 Id)
{
    const V P = Landmark(Id);
    return V(FMath::Clamp(P.X-PinWidth*.5f,4.f,MapWidth-PinWidth-4.f),P.Y+PinDrop);
}

static V RoutePoint(int32 Id, float T)
{
    static const V Bend[] = {
        V(0,0), V(-58,-5), V(-30,-48), V(0,-36), V(34,-188),
        V(15,-16), V(14,32), V(-60,5), V(48,-10)
    };
    const V Start = Landmark(Parent[Id]), End = Landmark(Id);
    return Start + (End-Start)*T + Bend[Id]*(2.f*T*(1.f-T));
}

class STravelRoutes final : public SLeafWidget
{
public:
    SLATE_BEGIN_ARGS(STravelRoutes) {}
    SLATE_END_ARGS()

    void Construct(const FArguments&, ADreamController* PC)
    {
        Owner = PC;
        for (int32 I=0; I<8; ++I) Pages[I].Load(*FString::Printf(TEXT("PageFlutter%d"),I));
        SetClipping(EWidgetClipping::ClipToBounds);
        SetVisibility(EVisibility::HitTestInvisible);
        ForceVolatile(true);
    }

    virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(MapWidth,MapHeight); }

    virtual void Tick(const FGeometry& Geometry, const double Now, const float Delta) override
    {
        SLeafWidget::Tick(Geometry, Now, Delta);
        Clock = FMath::Fmod(Clock+FMath::Min(.1f,Delta),120.f);
    }

    virtual int32 OnPaint(const FPaintArgs&, const FGeometry& Geometry, const FSlateRect&,
        FSlateWindowElementList& Output, int32 Layer, const FWidgetStyle&, bool) const override
    {
        const ADreamController* PC = Owner.Get();
        if (!PC || PC->Panel != 1) return Layer;
        const int32 Tab = FMath::Clamp(PC->MapTab,0,TabCount-1);
        const auto Stroke = [&](int32 Order, TArray<V> Path, FLinearColor Color, float Weight)
        {
            FSlateDrawElement::MakeLines(Output,Layer+Order,Geometry.ToPaintGeometry(),MoveTemp(Path),
                ESlateDrawEffect::None,Color,true,Weight);
        };
        const auto Ring = [&](int32 Order, V Centre, float Radius, FLinearColor Color, float Weight)
        {
            TArray<V> Circle;
            Circle.Reserve(25);
            for (int32 I=0; I<=24; ++I)
            {
                const float Angle = I*(2.f*UE_PI/24.f);
                Circle.Add(Centre+V(FMath::Cos(Angle),FMath::Sin(Angle))*Radius);
            }
            Stroke(Order,MoveTemp(Circle),Color,Weight);
        };

        // This is the actual unlock tree. The three second chapters branch
        // from their first chapters, the other five dreams from Windy World.
        for (int32 Id=FMath::Max(1,First[Tab]); Id<=Last[Tab]; ++Id)
        {
            const bool Selected = Id == PC->MapSelection;
            const bool Open = Dream::CanEnter(PC->Self,Id);
            const int32 Order = Selected ? 3 : 0;
            const FLinearColor Highlight = Selected ? Gold : Open ? Mint : Chalk;
            TArray<V> Curve;
            Curve.Reserve(25);
            for (int32 I=0; I<=24; ++I) Curve.Add(RoutePoint(Id,I/24.f));
            FLinearColor Shadow = Ink;
            Shadow.A = Selected ? .96f : .70f;
            Stroke(Order,MoveTemp(Curve),Shadow,Selected ? 7.f : 5.f);
            if (Open)
            {
                TArray<V> Line;
                Line.Reserve(25);
                for (int32 I=0; I<=24; ++I) Line.Add(RoutePoint(Id,I/24.f));
                Stroke(Order+1,MoveTemp(Line),Highlight,Selected ? 4.f : 2.f);
            }
            else
            {
                const int32 Dashes = FMath::Max(8,int32((Landmark(Id)-Landmark(Parent[Id])).Size()/17.f));
                for (int32 I=0; I<Dashes; ++I)
                {
                    const float T = float(I)/Dashes;
                    Stroke(Order+1,TArray<V>{RoutePoint(Id,T),RoutePoint(Id,T+.45f/Dashes)},
                        Highlight,Selected ? 3.f : 2.f);
                }
            }
            if (Selected && Open)
            {
                const FIcon& Page = Pages[int32(Clock*9.f)%8];
                const float Travel = FMath::Fmod(Clock/4.f,1.f);
                const V Centre = RoutePoint(Id,Travel);
                if (Page.Texture.IsValid())
                {
                    FSlateDrawElement::MakeBox(Output,Layer+5,
                        Geometry.ToPaintGeometry(V(24,24),FSlateLayoutTransform(Centre-V(12,12))),
                        &Page.Brush,ESlateDrawEffect::None,FLinearColor::White);
                }
            }
        }

        for (int32 Id=0; Id<Dream::LevelCount; ++Id)
        {
            const bool InTab = Id>=First[Tab] && Id<=Last[Tab];
            if (!InTab && Id!=0) continue;
            const V P = Landmark(Id);
            const bool Selected = Id == PC->MapSelection;
            const FLinearColor Color = Selected ? Gold : Collected(*PC,Id) ? Mint :
                Dream::CanEnter(PC->Self,Id) ? Paper : Chalk;
            if (Selected)
            {
                const float Radius = 15.f+2.f*FMath::Sin(Clock*3.14f);
                Ring(6,P,Radius,Ink,5.f);
                Ring(7,P,Radius,Gold,3.f);
            }
            Ring(8,P,6.f,Ink,8.f);
            Ring(9,P,5.f,Color,5.f);
        }
        return Layer+9;
    }
private:
    TWeakObjectPtr<ADreamController> Owner;
    FIcon Pages[8];
    float Clock = 0;
};

class SWorldMap final : public SCompoundWidget
{
public:
    SLATE_BEGIN_ARGS(SWorldMap) {}
    SLATE_END_ARGS()

    void Construct(const FArguments&, ADreamController* PC)
    {
        Owner = PC;
        Faces[Yellow] = Face(Gold,C(0xFFE979));
        Faces[Rose] = Face(Pink,C(0xFFBDD2));
        Faces[Green] = Face(Mint,C(0xB8FFF3));
        Faces[Blue] = Face(Denim,C(0x465B98));
        Faces[Dark] = Face(Navy,C(0x364478));
        ClearFace = Face(FLinearColor::Transparent,FLinearColor(1.f,1.f,1.f,.16f));
        ChildSlot[SAssignNew(ContentBox,SBox)];
    }

    virtual void Tick(const FGeometry& Geometry, const double Now, const float Delta) override
    {
        SCompoundWidget::Tick(Geometry,Now,Delta);
        ADreamController* PC = Owner.Get();
        if (!PC || PC->Panel != 1) return;
        if (!bLoaded) LoadArt();
        PC->MapTab = FMath::Clamp(PC->MapTab,0,TabCount-1);
        const int32 Tab = PC->MapTab;
        PC->MapSelection = FMath::Clamp(PC->MapSelection,First[Tab],Last[Tab]);
        // The census and feedback use live attributes. Neither should steal
        // pointer capture or restart the route animation on a network update.
        const int32 Flags = (PC->bCanResume ? 1 : 0) | (PC->bTravelPending ? 2 : 0)
            | (PC->bReplayAllowed ? 4 : 0) | (PC->bReady ? 8 : 0) | (PC->Opponent.IsEmpty() ? 16 : 0);
        if (Tab != ShownTab || ShownLevel != PC->MapSelection || ShownFlags != Flags ||
            ShownPages != PC->Self.pages || ShownUnlocks != PC->Self.unlocks || ShownRun != PC->Self.level)
        {
            ShownTab = Tab;
            ShownLevel = PC->MapSelection;
            ShownFlags = Flags;
            ShownPages = PC->Self.pages;
            ShownUnlocks = PC->Self.unlocks;
            ShownRun = PC->Self.level;
            ContentBox->SetContent(LayoutMap(*PC));
        }
    }

private:
    TWeakObjectPtr<ADreamController> Owner;
    TSharedPtr<SBox> ContentBox;
    FButtonStyle Faces[FaceCount], ClearFace;
    FIcon Atlas, Homework, Scenes[Dream::LevelCount], Heroes[Dream::LevelCount];
    bool bLoaded = false;
    int32 ShownTab = -1, ShownLevel = -1, ShownFlags = -1, ShownPages = -1, ShownUnlocks = -1, ShownRun = -1;

    void LoadArt()
    {
        constexpr const TCHAR* Scenery[] = {
            TEXT("Street"),TEXT("Bartman"),TEXT("City"),TEXT("Tower"),TEXT("Blood"),
            TEXT("Temple"),TEXT("Temple2"),TEXT("Itchy"),TEXT("Itchy2")
        };
        constexpr const TCHAR* Forms[] = {
            TEXT("Bart"),TEXT("HeroBart"),TEXT("Bartzilla"),TEXT("TowerBart"),TEXT("BloodBart"),
            TEXT("TempleBart"),TEXT("TempleBart"),TEXT("ItchyBart"),TEXT("ItchyBart")
        };
        Atlas.Load(TEXT("DreamAtlas"));
        Homework.Load(TEXT("Page"));
        for (int32 Id=0; Id<Dream::LevelCount; ++Id)
        {
            Scenes[Id].Load(Scenery[Id]);
            Heroes[Id].Load(Forms[Id]);
        }
        bLoaded = true;
    }

    static FString Population(const ADreamController* PC, int32 Id)
    {
        if (!PC || !PC->BotCounts.IsValidIndex(Id)) return TEXT("Counting bots...");
        const int32 Count = PC->BotCounts[Id];
        return FString::Printf(TEXT("%d %s"),Count,Count == 1 ? TEXT("bot") : TEXT("bots"));
    }

    FWidget Button(FWidget Label, EFace Style, float Height, FAction Op, bool Enabled = true)
    {
        return SNew(SBox).HeightOverride(Height)
        [
            Pad(Ink,FMargin(2,2,2,4),
                SNew(SButton).ButtonStyle(&Faces[Style]).ContentPadding(FMargin(7,0))
                .IsFocusable(false).IsEnabled(Enabled).HAlign(HAlign_Fill).VAlign(VAlign_Center)
                .OnClicked(FOnClicked::CreateLambda([Fn=MoveTemp(Op)]()
                {
                    Fn();
                    return FReply::Handled();
                }))[Label])
        ];
    }

    FWidget Action(const FString& Text, EFace Style, float Height, FAction Op, int32 Size = 13, bool Enabled = true)
    {
        const auto Color = Style == Blue || Style == Dark || !Enabled ? Paper : Ink;
        return Button(Fit(Caption(Text,Size,Color),HAlign_Center),Style,Height,MoveTemp(Op),Enabled);
    }

    FWidget Header(const ADreamController& PC)
    {
        TSharedRef<SHorizontalBox> Row = SNew(SHorizontalBox);
        Row->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(4,0,28,0)
            [Caption(TEXT("WORLD MAP"),26,Gold)];
        Row->AddSlot().AutoWidth().VAlign(VAlign_Center)[Homework.Show(34,32)];
        Row->AddSlot().FillWidth(1).Padding(9,0,18,0)
        [
            Fit(Read([Weak=Owner]()
            {
                const auto* Current = Weak.Get();
                if (!Current) return FString();
                return FString::Printf(TEXT("%d / 8 pages    Grade %s"),Dream::CountPages(Current->Self.pages),
                    UTF8_TO_TCHAR(Dream::Grade(Current->Self)));
            },15,Paper))
        ];
        if (PC.bCanResume)
        {
            Row->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(0,0,8,0)
            [
                SNew(SBox).WidthOverride(244)
                [
                    Action(FString(TEXT("Resume  /  "))+DreamLevelName(PC.Self.level),Green,46,[Weak=Owner]()
                    {
                        auto* Current = Weak.Get();
                        if (AcceptsInput(Current) && Current->bCanResume) Current->ResumeAdventure();
                    })
                ]
            ];
        }
        Row->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(0,0,8,0)
        [
            SNew(SBox).WidthOverride(156)
            [
                Action(TEXT("TAB   LADDER"),Blue,46,[Weak=Owner]()
                {
                    if (auto* Current = Weak.Get(); AcceptsInput(Current)) Current->TogglePanel(2);
                })
            ]
        ];
        Row->AddSlot().AutoWidth().VAlign(VAlign_Center)
        [
            SNew(SBox).WidthOverride(184)
            [
                Action(TEXT("T   MY TOWN"),Rose,46,[Weak=Owner]()
                {
                    if (auto* Current = Weak.Get(); AcceptsInput(Current)) Current->GoHome();
                },15)
            ]
        ];
        return Row;
    }

    FWidget Tabs(const ADreamController& PC)
    {
        TSharedRef<SHorizontalBox> Row = SNew(SHorizontalBox);
        for (int32 Tab=0; Tab<TabCount; ++Tab)
        {
            const bool Selected = Tab == PC.MapTab;
            int32 Open = 0;
            for (int32 Id=First[Tab]; Id<=Last[Tab]; ++Id) Open += Dream::CanEnter(PC.Self,Id) ? 1 : 0;
            const FString Name = FString::Printf(TEXT("%s    %d/%d"),TabName(Tab),Open,Last[Tab]-First[Tab]+1);
            Row->AddSlot().FillWidth(Tab == 0 ? .78f : 1.f).Padding(Tab ? 5.f : 0.f,0,0,0)
            [
                Action(Name,Selected ? Yellow : Blue,42,[Weak=Owner,Tab]()
                {
                    if (auto* Current = Weak.Get(); AcceptsInput(Current)) SelectTab(*Current,Tab);
                })
            ];
        }
        // Planet is a separate game mode tab. Keep the adventure indices
        // and Q/E traversal stable when switching between the two boards.
        Row->AddSlot().FillWidth(.86f).Padding(5,0,0,0)
        [
            Action(TEXT("P   PLANET"),Green,42,[Weak=Owner]()
            {
                if (auto* Current=Weak.Get(); AcceptsInput(Current)) Current->OpenPlanet();
            })
        ];
        return Row;
    }

    FWidget BoardMap(ADreamController& PC)
    {
        TSharedRef<SOverlay> Map = SNew(SOverlay);
        if (Atlas.Texture.IsValid()) Map->AddSlot()[SNew(SImage).Image(&Atlas.Brush)];
        else
        {
            Map->AddSlot()[Pad(Board,FMargin(0),SNullWidget::NullWidget)];
            Map->AddSlot().HAlign(HAlign_Center).VAlign(VAlign_Top).Padding(8)
                [Caption(TEXT("Run Simpsons Setup to import the illustrated world map."),12,Paper)];
        }
        Map->AddSlot()[SNew(STravelRoutes,&PC)];
        for (int32 Id=0; Id<Dream::LevelCount; ++Id)
        {
            if (Id != 0 && (Id < First[PC.MapTab] || Id > Last[PC.MapTab])) continue;
            const V P = Landmark(Id);
            const bool Selected = Id == PC.MapSelection;
            const bool Open = Dream::CanEnter(PC.Self,Id);
            const bool Done = Collected(PC,Id);
            const EFace Style = Selected ? Yellow : Done ? Green : Open ? Dark : Blue;
            const FLinearColor Fore = Selected || Done ? Ink : Paper;
            const FLinearColor Detail = Selected || Done ? Ink : Open ? Mint : Chalk;
            const FString Status = !Open ? TEXT("Locked") : Done ? TEXT("Cleared") : TEXT("Open");
            const auto Choose = [Weak=Owner,Id]()
            {
                if (auto* Current = Weak.Get(); AcceptsInput(Current))
                {
                    if (Id == 0 && Current->MapTab > 1) SelectTab(*Current,0);
                    Current->MapSelection = Id;
                    Current->MapNotice.Reset();
                }
            };
            Map->AddSlot().HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(P.X-17.f,P.Y-17.f,0,0)
            [
                SNew(SBox).WidthOverride(34).HeightOverride(34)
                [
                    SNew(SButton).ButtonStyle(&ClearFace).IsFocusable(false)
                    .ToolTipText(FText::FromString(DreamLevelName(Id)))
                    .OnClicked(FOnClicked::CreateLambda([Choose](){ Choose(); return FReply::Handled(); }))
                    [SNullWidget::NullWidget]
                ]
            ];
            const V Origin = BadgeOrigin(Id);
            Map->AddSlot().HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(Origin.X,Origin.Y,0,0)
            [
                SNew(SBox).WidthOverride(PinWidth)
                [
                    Button(
                        SNew(SVerticalBox)
                        +SVerticalBox::Slot().AutoHeight()
                        [
                            Fit(Caption(DreamLevelName(Id),11,Fore),HAlign_Center)
                        ]
                        +SVerticalBox::Slot().AutoHeight()
                        [
                            Fit(Read([Weak=Owner,Id,Status]()
                            {
                                return Status+TEXT("  /  ")+Population(Weak.Get(),Id);
                            },9,Detail),HAlign_Center)
                        ],Style,PinHeight,Choose)
                ]
            ];
        }
        return Map;
    }

    FWidget Preview(int32 Id)
    {
        TSharedRef<SOverlay> Scene = SNew(SOverlay);
        if (Scenes[Id].Texture.IsValid())
        {
            Scene->AddSlot()
            [
                SNew(SScaleBox).Stretch(EStretch::ScaleToFill).HAlign(HAlign_Center).VAlign(VAlign_Center)
                [SNew(SImage).Image(&Scenes[Id].Brush)]
            ];
        }
        Scene->AddSlot().VAlign(VAlign_Bottom).HAlign(HAlign_Center).Padding(0,0,0,12)
            [Heroes[Id].Show(104,106)];
        return Pad(Ink,FMargin(3),
            SNew(SBox).HeightOverride(182).Clipping(EWidgetClipping::ClipToBounds)[Scene]);
    }

    FWidget Details(const ADreamController& PC)
    {
        const int32 Id = PC.MapSelection;
        const bool Open = Dream::CanEnter(PC.Self,Id), Done = Collected(PC,Id);
        const bool CanStart = CanPlay(PC,Id);
        const bool Restart = PC.bCanResume && Id == PC.Self.level;
        const FString PageStatus = Id == 0 ? TEXT("Dream doors") : Done ? TEXT("Page collected") :
            !Open ? TEXT("Locked") : TEXT("Page to collect");
        const FLinearColor Accent = !Open ? Pink : Done ? Mint : Gold;
        const FString Hint = !Open || Id == 0 ? UnlockHint(Id) : FString(UTF8_TO_TCHAR(Dream::Hint(Id)));
        const FString Label = PC.bTravelPending ? FString(TEXT("Travelling...")) :
            !Open ? FString(TEXT("Show "))+DreamLevelName(Parent[Id]) :
            !CanStart ? TEXT("Replay disabled by host") : Restart ? TEXT("ENTER    Restart level") :
            Done ? TEXT("ENTER    Replay level") : TEXT("ENTER    Play level");
        return Pad(Ink,FMargin(4),Pad(Board,FMargin(15,12),
            SNew(SVerticalBox)
            +SVerticalBox::Slot().AutoHeight()
            [
                SNew(SHorizontalBox)
                +SHorizontalBox::Slot().FillWidth(1)
                [
                    Caption(Id == 0 ? FString(TEXT("SPRINGFIELD")) :
                        FString::Printf(TEXT("DREAM   %02d / 08"),Id),11,Pink)
                ]
                +SHorizontalBox::Slot().AutoWidth()
                [
                    Read([Weak=Owner,Id](){ return Population(Weak.Get(),Id); },11,Mint)
                ]
            ]
            +SVerticalBox::Slot().AutoHeight().Padding(0,4,0,10)
            [
                SNew(SBox).HeightOverride(37)[Fit(Caption(DreamLevelName(Id),21,Paper))]
            ]
            +SVerticalBox::Slot().AutoHeight()[Preview(Id)]
            +SVerticalBox::Slot().AutoHeight().Padding(0,12,0,5)
            [
                SNew(SHorizontalBox)
                +SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0,0,8,0)[Homework.Show(21,21)]
                +SHorizontalBox::Slot().FillWidth(1)[Caption(PageStatus,14,Accent)]
            ]
            +SVerticalBox::Slot().FillHeight(1)
            [
                Fit(Caption(Hint,14,Paper,325))
            ]
            +SVerticalBox::Slot().AutoHeight().Padding(0,4,0,8)
            [
                SNew(SBox).HeightOverride(54)
                [
                    Fit(Read([Weak=Owner,Id]()
                    {
                        const ADreamController* Current = Weak.Get();
                        if (!Current) return FString();
                        if (!Current->MapNotice.IsEmpty()) return Current->MapNotice;
                        if (Current->bCanResume)
                            return FString(TEXT("Starting a level replaces your paused run."));
                        if (Id == 0) return FString(TEXT("Dodge traffic and use J to spit seeds."));
                        if (!Dream::CanEnter(Current->Self,Id)) return FString(UTF8_TO_TCHAR(Dream::Hint(Id)));
                        if (Id == 2 || Id == 5 || Id == 7)
                            return FString::Printf(TEXT("Next stop  /  %s"),*DreamLevelName(Id+1));
                        return FString::Printf(TEXT("Best score   %d"),Current->Self.best);
                    },11,Chalk,325))
                ]
            ]
            +SVerticalBox::Slot().AutoHeight()
            [
                Action(Label,Open ? Yellow : Blue,56,[Weak=Owner,Id]()
                {
                    auto* Current = Weak.Get();
                    if (!AcceptsInput(Current) || Id != Current->MapSelection) return;
                    if (Dream::CanEnter(Current->Self,Id)) StartLevel(*Current);
                    else if (Id > 0)
                    {
                        SelectTab(*Current,0);
                        Current->MapSelection = Parent[Id];
                    }
                },15,!PC.bTravelPending && (!Open || CanStart))
            ]
            +SVerticalBox::Slot().AutoHeight().Padding(0,10,0,0)
            [
                Fit(Caption(TEXT("Q / E   Tabs     Left / Right   Levels     T   Town"),11,Chalk),HAlign_Center)
            ]));
    }

    FWidget LayoutMap(ADreamController& PC)
    {
        return Pad(Navy,FMargin(14,12),
            SNew(SVerticalBox)
            +SVerticalBox::Slot().AutoHeight()
            [
                SNew(SBox).HeightOverride(56)[Header(PC)]
            ]
            +SVerticalBox::Slot().AutoHeight().Padding(0,8)
            [
                SNew(SBox).HeightOverride(42)[Tabs(PC)]
            ]
            +SVerticalBox::Slot().FillHeight(1)
            [
                SNew(SHorizontalBox)
                +SHorizontalBox::Slot().AutoWidth()
                [
                    Pad(Ink,FMargin(4),
                        SNew(SBox).WidthOverride(MapWidth).HeightOverride(MapHeight)
                        .Clipping(EWidgetClipping::ClipToBounds)[BoardMap(PC)])
                ]
                +SHorizontalBox::Slot().FillWidth(1).Padding(12,0,0,0)[Details(PC)]
            ]);
    }
};
} // namespace WorldAtlas

TSharedRef<SWidget> MakeWorldMapUI(ADreamController* PC)
{
    return SNew(WorldAtlas::SWorldMap,PC);
}

void HandleWorldMapInput(ADreamController* PC)
{
    using namespace WorldAtlas;
    if (!AcceptsInput(PC)) return;
    // A global shortcut can have opened the map during this same PlayerTick.
    if (PC->WasInputKeyJustPressed(EKeys::L) || PC->WasInputKeyJustPressed(EKeys::Tab) ||
        PC->WasInputKeyJustPressed(EKeys::Escape) || PC->WasInputKeyJustPressed(EKeys::T)) return;
    const int32 Tab = FMath::Clamp(PC->MapTab,0,TabCount-1);
    PC->MapTab = Tab;
    PC->MapSelection = FMath::Clamp(PC->MapSelection,First[Tab],Last[Tab]);
    if (PC->WasInputKeyJustPressed(EKeys::Q)) SelectTab(*PC,Tab-1);
    else if (PC->WasInputKeyJustPressed(EKeys::E)) SelectTab(*PC,Tab+1);
    else if (PC->WasInputKeyJustPressed(EKeys::Left))
    {
        PC->MapSelection = PC->MapSelection == First[Tab] ? Last[Tab] : PC->MapSelection-1;
        PC->MapNotice.Reset();
    }
    else if (PC->WasInputKeyJustPressed(EKeys::Right))
    {
        PC->MapSelection = PC->MapSelection == Last[Tab] ? First[Tab] : PC->MapSelection+1;
        PC->MapNotice.Reset();
    }
    else if (PC->WasInputKeyJustPressed(EKeys::Enter)) StartLevel(*PC);
}

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDreamWorldMapLayoutTest, "TheSimpsonsUE5.WorldMap.Layout",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FDreamWorldMapLayoutTest::RunTest(const FString& Parameters)
{
    using namespace WorldAtlas;
    TestTrue(TEXT("Overview contains every destination"),First[0]==0 && Last[0]==Dream::LevelCount-1);
    TestTrue(TEXT("Windy World is the start"),Parent[0]==-1);
    for (int32 Id=0; Id<Dream::LevelCount; ++Id)
    {
        const FString Name = DreamLevelName(Id);
        int32 Coverage = 0;
        for (int32 Tab=1; Tab<TabCount; ++Tab) Coverage += Id>=First[Tab] && Id<=Last[Tab] ? 1 : 0;
        TestEqual(Name+TEXT(" appears in one group"),Coverage,1);
        const V P = Landmark(Id), Origin = BadgeOrigin(Id);
        TestTrue(Name+TEXT(" marker fits"),P.X>=18 && P.X<=MapWidth-18 && P.Y>=18 && P.Y<=MapHeight-18);
        TestTrue(Name+TEXT(" caption fits"),Origin.X>=0 && Origin.Y>=0 &&
            Origin.X+PinWidth<=MapWidth && Origin.Y+PinHeight<=MapHeight);
        for (int32 Prev=0; Prev<Id; ++Prev)
        {
            const V Delta = Origin-BadgeOrigin(Prev);
            TestTrue(Name+TEXT(" separated from ")+DreamLevelName(Prev),
                FMath::Abs(Delta.X)>=PinWidth || FMath::Abs(Delta.Y)>=PinHeight);
        }
        if (Id==0) continue;
        const int32 Prerequisite = Id==3 || Id==6 || Id==8 ? Id-1 : 0;
        if (!TestEqual(Name+TEXT(" prerequisite"),Parent[Id],Prerequisite)) return false;
        TestTrue(Name+TEXT(" route starts at prerequisite"),
            (RoutePoint(Id,0.f)-Landmark(Prerequisite)).Size()<.01f);
        TestTrue(Name+TEXT(" route reaches landmark"),(RoutePoint(Id,1.f)-P).Size()<.01f);
        Dream::Runner Fresh{};
        TestFalse(Name+TEXT(" starts locked"),Dream::CanEnter(Fresh,Id));
        const int32 Door = Prerequisite > 0 ? Prerequisite : Id;
        for (int32 Attempt=0; Attempt<5; ++Attempt)
        {
            Dream::Detail::Doors(Fresh);
            if (Fresh.doorLeft==Door) break;
        }
        if (!TestEqual(Name+TEXT(" has a matching Windy World door"),Fresh.doorLeft,Door)) return false;
        Fresh.wait = 0.f;
        Dream::Input LeftDoor{};
        LeftDoor.x = -1.f;
        Dream::Detail::Street(Fresh,LeftDoor,1.f/30.f,false);
        TestEqual(Name+TEXT(" enters the first chapter"),Fresh.level,Door);
        if (Prerequisite>0)
        {
            TestFalse(Name+TEXT(" requires finishing the first chapter"),Dream::CanEnter(Fresh,Id));
            Dream::Detail::Win(Fresh);
        }
        TestTrue(Name+TEXT(" is accessible after host unlock"),Dream::CanEnter(Fresh,Id));
    }
    return true;
}
#endif
