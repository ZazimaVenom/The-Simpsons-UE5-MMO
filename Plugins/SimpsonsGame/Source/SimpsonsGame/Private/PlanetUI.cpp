#include "PlanetUI.h"
#include "PlanetBoard.h"
#include "DreamHost.h"
#include "DreamPlanet.h"
#include "TownMap.h"
#include "Brushes/SlateColorBrush.h"
#include "HAL/PlatformTime.h"
#include "Framework/Application/SlateApplication.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScaleBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/SNullWidget.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

bool PlanetMatches(const ADreamController& PC,const FPlanetNode& Node)
{
    switch (PC.PlanetFilter)
    {
    case 1: return Node.Key>0 && !Node.bBot;
    case 2: return Node.Key>0 && Node.bBot;
    case 3: return Node.Key<0 && DreamPlanet::Resource(-Node.Key);
    case 4: return Node.Key<0 && !DreamPlanet::Resource(-Node.Key);
    case 5: return PC.PlanetHome>0 && (Node.Key==PC.PlanetHome || Node.Owner==PC.PlanetHome);
    case 6: return PC.PlanetBookmarks.Contains(Node.Key);
    default: return true;
    }
}

namespace PlanetSlate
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
    S.SetDisabled(FSlateColorBrush(Normal * .68f));
    S.SetNormalPadding(FMargin(0));
    S.SetPressedPadding(FMargin(0, 2, 0, 0));
    return S;
}

// Coordinate entry is deliberately decimal-only. Accept negative coordinates,
// reject malformed input, and never pass an overflowed position to the host.
static bool Coordinate(const FString& Text, int32& Out)
{
    const FString Number = Text.TrimStartAndEnd();
    if (Number.IsEmpty() || Number.Len()>7) return false;
    const bool Negative = Number[0]==TEXT('-');
    const int32 First = (Negative || Number[0]==TEXT('+')) ? 1 : 0;
    if (First==Number.Len()) return false;
    int32 Value=0;
    for (int32 Index=First; Index<Number.Len(); ++Index)
    {
        const TCHAR Digit=Number[Index];
        if (Digit<TEXT('0') || Digit>TEXT('9')) return false;
        Value=Value*10+int32(Digit-TEXT('0'));
    }
    Out=Negative ? -Value : Value;
    return true;
}

static FString Duration(int32 Seconds)
{
    const int32 Safe=FMath::Max(0,Seconds);
    return FString::Printf(TEXT("%d:%02d"),Safe/60,Safe%60);
}

static FString Cash(int32 Amount)
{
    return FString(TEXT("$"))+FText::AsNumber(Amount).ToString();
}

class SPlanetScreen final : public SCompoundWidget
{
public:
    SLATE_BEGIN_ARGS(SPlanetScreen) {}
    SLATE_END_ARGS()

    void Construct(const FArguments&, ADreamController* Controller)
    {
        Owner=Controller;
        Faces[Yellow]=Face(Gold,C(0xFFE979));
        Faces[Rose]=Face(Pink,C(0xFFBDD2));
        Faces[Green]=Face(Mint,C(0xB8FFF3));
        Faces[Blue]=Face(Denim,C(0x465B98));
        Faces[Dark]=Face(Navy,C(0x364478));
        // The board and coordinate boxes are never reconstructed on incoming
        // snapshots. That keeps mouse capture, zoom and keyboard focus intact.
        ChildSlot
        [
            Pad(Navy,FMargin(16,12),
                SNew(SVerticalBox)
                +SVerticalBox::Slot().AutoHeight()
                [SNew(SBox).HeightOverride(64)[Header()]]
                +SVerticalBox::Slot().AutoHeight().Padding(0,8)
                [
                    SNew(SBox).HeightOverride(572)
                    [
                        SNew(SHorizontalBox)
                        +SHorizontalBox::Slot().AutoWidth()
                        [
                            Pad(Ink,FMargin(4),SNew(SBox).WidthOverride(902).HeightOverride(564)
                                [Viewport(Controller)])
                        ]
                        +SHorizontalBox::Slot().FillWidth(1).Padding(12,0,0,0)
                        [Pad(Ink,FMargin(4),Pad(Board,FMargin(10),Sidebar()))]
                    ]
                ]
                +SVerticalBox::Slot().FillHeight(1)[Footer()])
        ];
    }

    virtual void Tick(const FGeometry& Geometry,double Now,float Delta) override
    {
        SCompoundWidget::Tick(Geometry,Now,Delta);
        ADreamController* PC=Owner.Get();
        if (!PC || !PC->bShowPlanet || !PageBox.IsValid()) return;
        PC->bPlanetTyping=(XEntry.IsValid() && XEntry->HasKeyboardFocus()) ||
            (YEntry.IsValid() && YEntry->HasKeyboardFocus());
        const auto* N=PC->FindNode(PC->PlanetSelection);
        const int32 Version=N ? N->Version : 0;
        if (Shown!=PC->PlanetSelection)
        {
            Mode=Info;
            Shown=PC->PlanetSelection;
            TipUntil=0;
            bExpanded=false;
            bRelease=false;
            ScoutLot=-1;
            bRebuild=true;
        }
        if (Version!=ShownVersion || bFound!=(N!=nullptr))
        {
            ShownVersion=Version;
            bFound=N!=nullptr;
            bRelease=false;
            bExpanded=false;
            bRebuild=true;
        }
        if (!Scouted()) bExpanded=false;
        if (Mode==Turf && LastOwned!=PC->PlanetOwned) { LastOwned=PC->PlanetOwned; bRebuild=true; }
        if (Mode==Saved && LastSaved!=PC->PlanetBookmarks) { LastSaved=PC->PlanetBookmarks; bRebuild=true; }
        if (bRebuild)
        {
            bRebuild=false;
            if (Mode==Find) PageBox->SetContent(Finder());
            else if (Mode==Turf || Mode==Saved) PageBox->SetContent(Directory(*PC));
            else PageBox->SetContent(Details(Shown));
        }
    }

private:
    enum EPane : int32 { Info, Find, Turf, Saved };
    EPane Mode=Info;
    TSharedPtr<SBox> PageBox;
    TArray<int32> LastOwned,LastSaved;
    int32 Shown=0,ShownVersion=0,FirstRow=0,ScoutLot=-1;
    bool bRebuild=true,bRelease=false,bExpanded=false,bFound=false;
    TWeakObjectPtr<ADreamController> Owner;
    TSharedPtr<SEditableTextBox> XEntry,YEntry;
    FButtonStyle Faces[FaceCount];
    FString Tip;
    double TipUntil=0;

    void Hint(const FString& Value)
    {
        Tip=Value;
        TipUntil=FPlatformTime::Seconds()+4.5;
    }

    FWidget Button(FWidget Child,EFace Style,float Height,FAction Op,TAttribute<bool> CanUse=true) const
    {
        return SNew(SBox).HeightOverride(Height)
        [
            Pad(Ink,FMargin(1,1,1,4),
                SNew(SButton).ButtonStyle(&Faces[Style]).ContentPadding(FMargin(7,0))
                .HAlign(HAlign_Fill).VAlign(VAlign_Center).IsFocusable(false)
                .IsEnabled(CanUse).OnClicked(FOnClicked::CreateLambda([Fn=MoveTemp(Op)]()
                {
                    Fn();
                    return FReply::Handled();
                }))[Child])
        ];
    }
    FWidget Action(const FString& Text, EFace Style, float Height,FAction Op,int32 Size=12) const
    {
        return Button(Fit(Caption(Text,Size,Style==Blue || Style==Dark ? Paper:Ink),HAlign_Center),
            Style,Height,MoveTemp(Op));
    }
    FWidget LiveButton(FRead Label,EFace Style,float Height,FAction Op,int32 Size=12,
        TAttribute<bool> CanUse=true) const
    {
        return Button(Fit(Read(MoveTemp(Label),Size,Style==Blue || Style==Dark ? Paper:Ink),HAlign_Center),
            Style,Height,MoveTemp(Op),CanUse);
    }
    FWidget Field(TSharedPtr<SEditableTextBox>& Target,const TCHAR* Axis)
    {
        return SNew(SBox).WidthOverride(85).HeightOverride(39)
        [
            SAssignNew(Target,SEditableTextBox)
            .Font(FCoreStyle::GetDefaultFontStyle(TEXT("Bold"),13))
            .SelectAllTextWhenFocused(true).MaximumLength(7)
            .HintText(FText::FromString(Axis))
            .OnTextCommitted_Lambda([this](const FText&,ETextCommit::Type Commit)
            {
                if (Commit==ETextCommit::OnEnter) Jump();
            })
        ];
    }

    FWidget Stat(const TCHAR* Label,FRead Value,FLinearColor Colour) const
    {
        return Pad(Board,FMargin(10,6),
            SNew(SVerticalBox)
            +SVerticalBox::Slot().AutoHeight()[Fit(Caption(Label,10,Chalk))]
            +SVerticalBox::Slot().FillHeight(1)[Fit(Read(MoveTemp(Value),15,Colour))]);
    }

    FWidget Header()
    {
        return SNew(SHorizontalBox)
            +SHorizontalBox::Slot().FillWidth(1).Padding(0,0,8,0)
            [
                Pad(Ink,FMargin(12,5),
                    SNew(SVerticalBox)
                    +SVerticalBox::Slot().FillHeight(1)[Fit(Caption(TEXT("PLANET SPRINGFIELD"),18,Gold))]
                    +SVerticalBox::Slot().AutoHeight().Padding(0,2,0,1)
                    [Fit(Read([this](){return Population();},11,Mint))])
            ]
            +SHorizontalBox::Slot().AutoWidth().Padding(0,0,6,0)
            [
                SNew(SBox).WidthOverride(100)
                [Stat(TEXT("CREW"),[this](){
                    const auto* PC=Owner.Get();
                    return PC ? FString::Printf(TEXT("%d / %d"),DreamTown::Total(PC->Town),DreamTown::Capacity(PC->Town)) : FString();
                },Paper)]
            ]
            +SHorizontalBox::Slot().AutoWidth().Padding(0,0,8,0)
            [
                SNew(SBox).WidthOverride(188)
                [Stat(TEXT("OUTPOSTS   /   PER MIN"),[this](){return Totals();},Mint)]
            ]
            +SHorizontalBox::Slot().AutoWidth().Padding(0,0,8,0)
            [
                Pad(Board,FMargin(8,4),
                    SNew(SHorizontalBox)
                    +SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0,0,5,0)
                    [Field(XEntry,TEXT("X"))]
                    +SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0,0,6,0)
                    [Field(YEntry,TEXT("Y"))]
                    +SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
                    [SNew(SBox).WidthOverride(70)[Action(TEXT("JUMP"),Green,44,[this](){Jump();})]])
            ]
            +SHorizontalBox::Slot().AutoWidth().Padding(0,0,6,0)
            [SNew(SBox).WidthOverride(104)[Action(TEXT("HOME"),Blue,64,[this](){Home();})]]
            +SHorizontalBox::Slot().AutoWidth().Padding(0,0,6,0)
            [
                SNew(SBox).WidthOverride(127)
                [Action(TEXT("L   DREAMS"),Yellow,64,[Weak=Owner](){
                    if (auto* PC=Weak.Get()) { PC->ClosePlanet(); PC->TogglePanel(1); }
                })]
            ]
            +SHorizontalBox::Slot().AutoWidth()
            [
                SNew(SBox).WidthOverride(136)
                [Action(TEXT("T   MY TOWN"),Rose,64,[Weak=Owner](){
                    if (auto* PC=Weak.Get()) PC->ClosePlanet();
                })]
            ];
    }

    static DreamPlanet::Hex Position(int32 Key)
    {
        return Key>0 ? DreamPlanet::Home(Key) : Key<0 ? DreamPlanet::Site(-Key) : DreamPlanet::Hex{};
    }
    static FString Coordinates(int32 Key)
    {
        const auto H=Position(Key);
        return FString::Printf(TEXT("X %d    Y %d"),H.q,H.r);
    }
    static FString SiteName(int32 Site)
    {
        return FString(UTF8_TO_TCHAR(DreamPlanet::Name(Site)));
    }
    static FString Income(int32 Dollars,int32 Donuts)
    {
        return Donuts>0 ? FString::Printf(TEXT("%s   +%d %s"),*Cash(Dollars),Donuts,
            Donuts==1 ? TEXT("donut") : TEXT("donuts")) : Cash(Dollars);
    }
    FString Population() const
    {
        const auto* PC=Owner.Get();
        if (!PC || !PC->PlanetHome) return TEXT("Locating your Springfield...");
        return FString::Printf(TEXT("%s towns     /     X %d    Y %d"),
            *FText::AsNumber(PC->PlanetCount).ToString(),PC->PlanetQ,PC->PlanetR);
    }
    FString Totals() const
    {
        const auto* PC=Owner.Get();
        if (!PC) return {};
        return FString::Printf(TEXT("%d/%d    %s"),PC->PlanetOwned.Num(),PC->PlanetLimit,
            *Income(PC->PlanetIncome,PC->PlanetDonuts));
    }
    void Switch(EPane Next)
    {
        Mode=Next; FirstRow=0; bRelease=false; bExpanded=false;
        TipUntil=0; bRebuild=true;
    }
    void Home()
    {
        if (auto* PC=Owner.Get())
        {
            Switch(Info);
            PC->PlanetFilter=0;
            PC->PlanetAction(8);
        }
    }
    void Jump()
    {
        auto* PC=Owner.Get();
        if (!PC || !XEntry.IsValid() || !YEntry.IsValid()) return;
        int32 Q=0,R=0;
        const int32 Extent=DreamPlanet::Extent(PC->PlanetCount);
        if (!Coordinate(XEntry->GetText().ToString(),Q) || !Coordinate(YEntry->GetText().ToString(),R)
            || FMath::Abs(Q)>Extent || FMath::Abs(R)>Extent)
        {
            Switch(Info);
            Hint(FString::Printf(TEXT("Enter both coordinates between -%d and %d."),Extent,Extent));
            return;
        }
        Switch(Info);
        PC->bPlanetTyping=false;
        FSlateApplication::Get().SetAllUserFocusToGameViewport(EFocusCause::SetDirectly);
        PC->MovePlanet(Q,R);
        const DreamPlanet::Hex Hex{Q,R};
        const int32 Town=DreamPlanet::HomeAt(Hex);
        const int32 Post=DreamPlanet::SiteAt(Hex);
        if (Town>0 && Town<=PC->PlanetCount) PC->SelectPlanet(Town);
        else if (Post>0 && Post<=PC->PlanetCount) PC->SelectPlanet(-Post);
        else
        {
            PC->SelectPlanet(0);
            PC->PlanetNotice=TEXT("No settlement at that coordinate. Select a nearby marker.");
        }
    }
    void Go(int32 Key)
    {
        auto* PC=Owner.Get();
        if (!PC || !Key) return;
        const auto Hex=Position(Key);
        Switch(Info);
        PC->PlanetFilter=0;
        PC->MovePlanet(Hex.q,Hex.r);
        PC->SelectPlanet(Key);
    }
    void Bookmark(int32 Key)
    {
        auto* PC=Owner.Get();
        if (!PC || !Key) return;
        if (PC->PlanetBookmarks.Contains(Key))
        {
            PC->PlanetBookmarks.Remove(Key);
            Hint(TEXT("Bookmark removed."));
        }
        else if (PC->PlanetBookmarks.Num()>=24) Hint(TEXT("Remove a bookmark before adding another. You can keep up to 24."));
        else
        {
            PC->PlanetBookmarks.Add(Key);
            Hint(TEXT("Saved for this session. Open Saved to jump back."));
        }
    }

    const FPlanetNode* Node(int32 Key) const
    {
        const auto* PC=Owner.Get();
        return PC && Key ? PC->FindNode(Key) : nullptr;
    }
    bool Scouted() const
    {
        const auto* PC=Owner.Get();
        return PC && Shown<0 && Shown==PC->PlanetSelection && Shown==PC->PlanetScoutKey &&
            ShownVersion==PC->PlanetScoutVersion;
    }
    bool IsMine(int32 Key) const
    {
        const auto* PC=Owner.Get();
        const auto* N=Node(Key);
        return PC && PC->PlanetHome && (Key==PC->PlanetHome || (N && N->Owner==PC->PlanetHome && Key<0));
    }
    bool Ready(int32 Key) const
    {
        const auto* PC=Owner.Get();
        return PC && PC->bShowPlanet && !PC->bShowRaid && PC->bTownReady && !PC->bTravelPending &&
            PC->PlanetSelection==Key && Key && Node(Key);
    }
    FString Name(int32 Key) const
    {
        if (Key<0) return SiteName(-Key);
        const auto* N=Node(Key);
        if (N) return N->Name;
        if (Key && Owner.IsValid() && Key==Owner->PlanetHome) return Owner->UserName;
        return Key ? FString::Printf(TEXT("Town %d"),Key) : FString(TEXT("Choose a marker"));
    }
    FString Category(int32 Key) const
    {
        if (Key<0) return DreamPlanet::Resource(-Key) ? TEXT("RESOURCE BASE") : TEXT("OUTPOST");
        if (IsMine(Key)) return TEXT("MY SPRINGFIELD");
        if (const auto* N=Node(Key)) return N->bBot ? TEXT("BOT TOWN") : TEXT("PLAYER TOWN");
        return TEXT("PLANET VIEW");
    }
    TAttribute<EVisibility> Show(TFunction<bool()> Fn) const
    {
        return TAttribute<EVisibility>::CreateLambda([Fn=MoveTemp(Fn)](){
            return Fn() ? EVisibility::Visible : EVisibility::Collapsed;
        });
    }
    FWidget ScoutMap(bool Large)
    {
        return MakeTownMap([this]() -> const DreamTown::Town* {
                return Scouted() ? &Owner->PlanetScout : nullptr;
            },
            [this](){return ScoutLot;},
            [this,Large](int32 Plot){
                if (!Scouted()) return;
                ScoutLot=Plot;
                if (!Large) bExpanded=true;
            },
            [](){return true;});
    }
    FWidget Viewport(ADreamController* PC)
    {
        return SNew(SOverlay)
            +SOverlay::Slot()
            [SNew(SBox).Visibility(Show([this](){return !bExpanded;}))[MakePlanetBoard(PC)]]
            +SOverlay::Slot()
            [
                SNew(SBox).Visibility(Show([this](){return bExpanded && Scouted();}))
                [
                    SNew(SOverlay)
                    +SOverlay::Slot()
                    [
                        Pad(Ink,FMargin(0),SNew(SScaleBox).Stretch(EStretch::ScaleToFit)
                            [SNew(SBox).WidthOverride(820).HeightOverride(560)[ScoutMap(true)]])
                    ]
                    +SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(9)
                    [
                        SNew(SBox).WidthOverride(164)
                        [Action(TEXT("BACK TO PLANET"),Yellow,42,[this](){bExpanded=false;})]
                    ]
                ]
            ];
    }

    FWidget Chip(FRead Label,TFunction<bool()> Selected,FAction Click,int32 Pt=11) const
    {
        return SNew(SBorder).Padding(FMargin(0,0,0,3))
            .BorderImage(FCoreStyle::Get().GetBrush(TEXT("WhiteBrush")))
            .BorderBackgroundColor(TAttribute<FSlateColor>::CreateLambda([Fn=Selected](){
                return FSlateColor(Fn() ? Gold : Ink);
            }))
            [
                SNew(SButton).ButtonStyle(&Faces[Dark]).IsFocusable(false)
                .ContentPadding(FMargin(5,0)).HAlign(HAlign_Fill).VAlign(VAlign_Center)
                .OnClicked(FOnClicked::CreateLambda([Fn=MoveTemp(Click)](){Fn();return FReply::Handled();}))
                [
                    Fit(SNew(STextBlock).Font(FCoreStyle::GetDefaultFontStyle(TEXT("Bold"),Pt))
                        .ColorAndOpacity(TAttribute<FSlateColor>::CreateLambda([Fn=Selected](){
                            return FSlateColor(Fn() ? Gold : Paper);
                        }))
                        .Text_Lambda([Fn=MoveTemp(Label)](){return FText::FromString(Fn());}),HAlign_Center)
                ]
            ];
    }
    FWidget PanelTab(EPane Which,const TCHAR* Label)
    {
        return Chip([this,Which,Label](){
            const auto* PC=Owner.Get();
            if (PC && (Which==Turf || Which==Saved))
                return FString::Printf(TEXT("%s %d"),Label,Which==Turf ? PC->PlanetOwned.Num() : PC->PlanetBookmarks.Num());
            return FString(Label);
        },[this,Which](){return Which==Mode;},[this,Which](){Switch(Which);},10);
    }
    FWidget Sidebar()
    {
        return SNew(SVerticalBox)
            +SVerticalBox::Slot().AutoHeight()
            [
                SNew(SBox).HeightOverride(39)
                [
                    SNew(SHorizontalBox)
                    +SHorizontalBox::Slot().FillWidth(.77f)[PanelTab(Info,TEXT("INFO"))]
                    +SHorizontalBox::Slot().FillWidth(.78f).Padding(3,0,0,0)[PanelTab(Find,TEXT("FIND"))]
                    +SHorizontalBox::Slot().FillWidth(1.13f).Padding(3,0,0,0)[PanelTab(Turf,TEXT("MY TURF"))]
                    +SHorizontalBox::Slot().FillWidth(1.06f).Padding(3,0,0,0)[PanelTab(Saved,TEXT("SAVED"))]
                ]
            ]
            +SVerticalBox::Slot().FillHeight(1).Padding(0,10,0,0)
            [SAssignNew(PageBox,SBox)];
    }
    FWidget Search(const TCHAR* Label,const TCHAR* Detail,int32 Op,int32 Filter)
    {
        return Button(SNew(SVerticalBox)
            +SVerticalBox::Slot().AutoHeight()[Fit(Caption(Label,13,Gold))]
            +SVerticalBox::Slot().AutoHeight().Padding(0,3,0,0)[Fit(Caption(Detail,10,Paper))],
            Blue,61,[this,Op,Filter](){
                if (auto* PC=Owner.Get())
                {
                    Switch(Info);
                    PC->PlanetFilter=Filter;
                    PC->PlanetAction(Op);
                }
            });
    }
    FWidget Finder()
    {
        return SNew(SVerticalBox)
            +SVerticalBox::Slot().AutoHeight().Padding(0,4,0,6)[Caption(TEXT("Where to next?"),18,Paper)]
            +SVerticalBox::Slot().AutoHeight().Padding(0,0,0,9)
            [Fit(Caption(TEXT("Jump to a matching location on the planet."),11,Chalk))]
            +SVerticalBox::Slot().AutoHeight().Padding(0,0,0,5)
            [Search(TEXT("Unclaimed territory"),TEXT("Find a free base within your reach"),6,0)]
            +SVerticalBox::Slot().AutoHeight().Padding(0,0,0,5)
            [Search(TEXT("Challenge an owner"),TEXT("Find a rival outpost in range"),7,0)]
            +SVerticalBox::Slot().AutoHeight().Padding(0,0,0,5)
            [Search(TEXT("Player towns"),TEXT("Find another live player"),4,1)]
            +SVerticalBox::Slot().AutoHeight().Padding(0,0,0,5)
            [Search(TEXT("Bot towns"),TEXT("Locate a computer rival"),5,2)]
            +SVerticalBox::Slot().AutoHeight()
            [Search(TEXT("My next outpost"),TEXT("Cycle through your territories"),3,5)]
            +SVerticalBox::Slot().FillHeight(1).Padding(0,10,0,0)
            [Pad(Navy,FMargin(10,6),Fit(Caption(TEXT("Drag or use WASD to explore. Enter X and Y to jump to a known location."),11,Mint,274)))];
    }
    FWidget Directory(const ADreamController& PC)
    {
        const bool Mine=Mode==Turf;
        const auto& Entries=Mine ? PC.PlanetOwned : PC.PlanetBookmarks;
        constexpr int32 PerPage=5;
        const int32 Count=Entries.Num();
        const int32 Pages=FMath::Max(1,(Count+PerPage-1)/PerPage);
        FirstRow=FMath::Clamp(FirstRow,0,(Pages-1)*PerPage);
        const auto Rows=SNew(SVerticalBox);
        Rows->AddSlot().AutoHeight().Padding(0,3,0,7)
        [Caption(Mine ? TEXT("My territory") : TEXT("Saved places"),18,Paper)];
        Rows->AddSlot().AutoHeight().Padding(0,0,0,10)
        [
            SNew(SBox).HeightOverride(51)
            [
                Pad(Ink,FMargin(8,4),Fit(Read([this,Mine](){
                    if (TipUntil>FPlatformTime::Seconds()) return Tip;
                    if (!Mine) return FString(TEXT("Bookmarks last for this session. Select a place to jump there."));
                    return Totals()+TEXT(" per minute. Collect earnings back in town.");
                },11,Mint,277)))
            ]
        ];
        if (!Count)
        {
            Rows->AddSlot().FillHeight(1)
            [
                SNew(SVerticalBox)
                +SVerticalBox::Slot().FillHeight(1).HAlign(HAlign_Center).VAlign(VAlign_Center)
                [MakePlanetSiteIcon(Mine ? 1 : 5,146)]
                +SVerticalBox::Slot().AutoHeight().Padding(6,0,6,12)
                [Fit(Caption(Mine ? TEXT("Scout a nearby site and deal 90% building damage to claim your first outpost.") :
                    TEXT("Pick a town or a resource base and use Save place to pin its location here."),13,Chalk,277))]
                +SVerticalBox::Slot().AutoHeight()
                [Action(Mine ? TEXT("FIND AN OUTPOST") : TEXT("EXPLORE THE PLANET"),Yellow,50,[this,Mine](){
                    Switch(Mine ? Find : Info);
                })]
            ];
            return Rows;
        }
        for (int32 I=FirstRow;I<FMath::Min(Count,FirstRow+PerPage);++I)
        {
            const int32 Key=Mine ? -Entries[I] : Entries[I];
            if (!Key) continue;
            const auto Row=SNew(SHorizontalBox);
            Row->AddSlot().FillWidth(1)
            [
                Button(SNew(SHorizontalBox)
                    +SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
                    [MakePlanetSiteIcon(Key<0 ? DreamPlanet::Theme(-Key) : 0,44)]
                    +SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center).Padding(7,0,0,0)
                    [
                        SNew(SVerticalBox)
                        +SVerticalBox::Slot().AutoHeight()[Fit(Read([this,Key](){return Name(Key);},12,Paper))]
                        +SVerticalBox::Slot().AutoHeight().Padding(0,3,0,0)
                        [Fit(Caption(Mine ? Coordinates(Key)+TEXT("    ")+Income(DreamPlanet::Cash(-Key),DreamPlanet::Donuts(-Key))
                            : Coordinates(Key),10,Mint))]
                    ],Blue,62,[this,Key](){Go(Key);})
            ];
            if (!Mine)
            {
                Row->AddSlot().AutoWidth().Padding(5,0,0,0)
                    [SNew(SBox).WidthOverride(40)[Action(TEXT("X"),Rose,62,[this,Key](){Bookmark(Key);})]];
            }
            Rows->AddSlot().AutoHeight().Padding(0,0,0,5)[Row];
        }
        Rows->AddSlot().FillHeight(1)[SNullWidget::NullWidget];
        if (Pages>1)
        {
            Rows->AddSlot().AutoHeight()
            [
                SNew(SHorizontalBox)
                +SHorizontalBox::Slot().FillWidth(1)[Action(TEXT("PREV"),Blue,42,[this,Pages](){
                    FirstRow=FirstRow?FirstRow-5:(Pages-1)*5; bRebuild=true;
                })]
                +SHorizontalBox::Slot().FillWidth(.85f).Padding(6,0)
                [Fit(Caption(FString::Printf(TEXT("%d / %d"),FirstRow/PerPage+1,Pages),12,Paper),HAlign_Center)]
                +SHorizontalBox::Slot().FillWidth(1)[Action(TEXT("NEXT"),Blue,42,[this,Pages](){
                    FirstRow=(FirstRow+5)%(Pages*5); bRebuild=true;
                })]
            ];
        }
        return Rows;
    }

    FString RangeText(int32 Key) const
    {
        const auto* PC=Owner.Get();
        const auto* N=Node(Key);
        if (!PC || !PC->PlanetHome || !N) return TEXT("Waiting for a planet update...");
        if (N->bBusy) return TEXT("Battle in progress");
        if (N->Shield>0) return FString(TEXT("Shield    "))+Duration(N->Shield);
        if (Key==PC->PlanetHome) return FString::Printf(TEXT("Home range     %d hexes"),DreamPlanet::HomeReach);
        const int32 Distance=DreamPlanet::Distance(DreamPlanet::Home(PC->PlanetHome),Position(Key));
        if (Key>0) return FString::Printf(TEXT("%s     /     %d from home"),N->bOnline ? TEXT("Online") : TEXT("Offline"),Distance);
        return FString::Printf(TEXT("%s     /     %d from home"),IsMine(Key) ? TEXT("Held") :
            N->bReach ? TEXT("In reach") : TEXT("Too far"),Distance);
    }
    FString OwnerLabel(int32 Key) const
    {
        const auto* N=Node(Key);
        if (!N) return TEXT("Locating...");
        if (Key>0) return FString::Printf(TEXT("House level %d"),N->Level);
        if (IsMine(Key)) return TEXT("Owned by you");
        if (!N->Owner) return TEXT("Unclaimed");
        return N->Name;
    }
    FString DetailValue(int32 Key) const
    {
        const auto* N=Node(Key);
        if (!N) return {};
        if (Key>0) return FString::Printf(TEXT("%s RP"),*FText::AsNumber(N->RP).ToString());
        return FString::Printf(TEXT("Tier %d   /   %d hexes"),DreamPlanet::Tier(-Key),DreamPlanet::Reach(-Key));
    }
    FString DetailHint(int32 Key) const
    {
        if (bRelease && IsMine(Key)) return TEXT("Give up this base? You lose its income and reach. Anyone can claim it.");
        if (TipUntil>FPlatformTime::Seconds()) return Tip;
        const auto* PC=Owner.Get();
        if (!PC) return {};
        const auto* N=Node(Key);
        if (!PC->PlanetNotice.IsEmpty()) return PC->PlanetNotice;
        if (!Key) return TEXT("Pick a town or an outpost, or use Find to locate a rival.");
        if (!N) return TEXT("Move closer or use Centre to load this location again.");
        if (Key>0)
        {
            if (IsMine(Key)) return TEXT("Use Find to scout nearby territory. Your home reaches six hexes.");
            if (!N->bOnline) return TEXT("This town is offline. Use Find to locate an active neighbour.");
            if (!PC->bTownRaids) return TEXT("Ranked town raids are disabled for this host.");
            return FString::Printf(TEXT("Take the house or half the buildings. %d RP at stake."),PC->TownStake);
        }
        if (IsMine(Key)) return FString(UTF8_TO_TCHAR(DreamPlanet::Perk(-Key)))+
            TEXT(" Use Collect in town for payouts.");
        if (!N->bReach) return TEXT("Capture an outpost closer to home to extend your reach.");
        if (PC->PlanetOwned.Num()>=PC->PlanetLimit) return TEXT("At capacity. Open My Turf and release a base to claim a new one.");
        if (!Scouted()) return TEXT("Scout first. Deal 90% total building damage to claim the site and its income. No RP at stake.");
        return FString::Printf(TEXT("Deal 90%% building damage. Tier %d   /   %s"),DreamPlanet::Tier(-Key),
            DreamPlanet::Tier(-Key)==1 ? TEXT("Starter crew") : DreamPlanet::Tier(-Key)==2 ?
            TEXT("Bring 8+ crew") : TEXT("Bring 12 trained crew"));
    }
    FString Blocked(int32 Key) const
    {
        const auto* PC=Owner.Get();
        const auto* N=Node(Key);
        if (!N || !PC || !Ready(Key)) return TEXT("WAITING");
        if (Key>0 && !N->bOnline) return TEXT("OFFLINE");
        if (N->bBusy || DreamRaid::Active(PC->Raid)) return TEXT("IN BATTLE");
        if (Key>0 && !PC->bTownRaids) return TEXT("RAIDS OFF");
        if (Key<0 && !PC->bPlanetCaptures) return TEXT("CLAIMS OFF");
        if (N->Shield>0) return FString(TEXT("SHIELD   "))+Duration(N->Shield);
        if (Key<0 && !N->bReach) return TEXT("OUT OF REACH");
        if (Key<0 && PC->PlanetOwned.Num()>=PC->PlanetLimit) return TEXT("LIMIT REACHED");
        if (PC->Town.cooldown) return FString(TEXT("REST   "))+Duration(PC->Town.cooldown);
        if (DreamTown::Total(PC->Town)<1) return TEXT("TRAIN CREW");
        if (Key<0 && !Scouted()) return TEXT("SCOUT FIRST");
        return {};
    }
    bool CanInspect(int32 Key) const
    {
        const auto* N=Node(Key);
        return Ready(Key) && N && (Key<0 || IsMine(Key) || (N->bOnline && !N->bBusy));
    }
    void Inspect(int32 Key)
    {
        auto* PC=Owner.Get();
        if (!PC || !Ready(Key)) return;
        if (bRelease) { bRelease=false; return; }
        if (IsMine(Key) && Key>0) { Switch(Find); return; }
        if (Scouted()) { bExpanded=!bExpanded; return; }
        if (CanInspect(Key)) PC->PlanetAction(1);
    }
    bool CanAct(int32 Key) const
    {
        const auto* N=Node(Key);
        if (!N || !Ready(Key) || N->Version!=ShownVersion) return false;
        if (IsMine(Key)) return Key>0 || (!N->bBusy && !DreamRaid::Active(Owner->Raid));
        return Blocked(Key).IsEmpty();
    }
    void Act(int32 Key)
    {
        auto* PC=Owner.Get();
        if (!PC || !CanAct(Key)) return;
        if (IsMine(Key))
        {
            if (Key>0) { PC->ClosePlanet(); return; }
            if (!bRelease) { bRelease=true; return; }
            bRelease=false;
            PC->PlanetAction(9);
            return;
        }
        // An old release click can never turn into an attack on a new owner.
        if (bRelease) { bRelease=false; return; }
        PC->PlanetAction(2);
    }
    FWidget Commands(int32 Key)
    {
        return SNew(SHorizontalBox)
            +SHorizontalBox::Slot().FillWidth(1).Padding(0,0,3,0)
            [
                LiveButton([this,Key]() -> FString {
                    if (bRelease) return TEXT("KEEP IT");
                    if (IsMine(Key) && Key>0) return TEXT("FIND A BASE");
                    if (Scouted()) return bExpanded ? TEXT("PLANET") : TEXT("ENLARGE");
                    return TEXT("SCOUT");
                },Green,49,[this,Key](){Inspect(Key);},12,
                TAttribute<bool>::CreateLambda([this,Key](){return bRelease || CanInspect(Key);}))
            ]
            +SHorizontalBox::Slot().FillWidth(1.24f).Padding(3,0,0,0)
            [
                LiveButton([this,Key]() -> FString {
                    if (IsMine(Key)) return Key>0 ? TEXT("MY TOWN") : bRelease ? TEXT("YES, RELEASE") : TEXT("RELEASE");
                    const FString Reason=Blocked(Key);
                    if (!Reason.IsEmpty()) return Reason;
                    return Key<0 ? TEXT("CAPTURE") : TEXT("INVADE");
                },Rose,49,[this,Key](){Act(Key);},12,
                TAttribute<bool>::CreateLambda([this,Key](){return CanAct(Key);}))
            ];
    }

    FWidget Hero(int32 Key)
    {
        return SNew(SOverlay)
            +SOverlay::Slot()
            [
                SNew(SBox).Visibility(Show([this](){return !Scouted();}))
                [
                    Pad(Navy,FMargin(10,6),
                        SNew(SVerticalBox)
                        +SVerticalBox::Slot().FillHeight(1).HAlign(HAlign_Center).VAlign(VAlign_Center)
                        [MakePlanetSiteIcon(Key<0 ? DreamPlanet::Theme(-Key) : 0,141)]
                        +SVerticalBox::Slot().AutoHeight()
                        [Fit(Read([this,Key](){return RangeText(Key);},11,Mint),HAlign_Center)])
                ]
            ]
            +SOverlay::Slot()
            [
                SNew(SBox).Visibility(Show([this](){return Scouted();}))
                [
                    Pad(Ink,FMargin(2),SNew(SScaleBox).Stretch(EStretch::ScaleToFit)
                        [SNew(SBox).WidthOverride(820).HeightOverride(560)[ScoutMap(false)]])
                ]
            ];
    }
    FWidget Details(int32 Key)
    {
        if (!Key || !Node(Key))
        {
            return SNew(SVerticalBox)
                +SVerticalBox::Slot().AutoHeight().Padding(0,6,0,4)
                [Fit(Read([this,Key](){return Name(Key);},17,Gold))]
                +SVerticalBox::Slot().FillHeight(1).HAlign(HAlign_Center).VAlign(VAlign_Center)
                [MakePlanetSiteIcon(Key<0 ? DreamPlanet::Theme(-Key) : 0,170)]
                +SVerticalBox::Slot().AutoHeight().Padding(0,8)
                [Fit(Read([this,Key](){return DetailHint(Key);},13,Chalk,291))]
                +SVerticalBox::Slot().AutoHeight().Padding(0,6)
                [Action(Key ? TEXT("CENTRE") : TEXT("FIND A LOCATION"),Green,46,[this,Key](){
                    if (Key) Go(Key); else Switch(Find);
                })]
                +SVerticalBox::Slot().AutoHeight()
                [Action(TEXT("REFRESH"),Blue,44,[Weak=Owner](){if (auto* PC=Weak.Get()) PC->RefreshPlanet();})];
        }
        return SNew(SVerticalBox)
            +SVerticalBox::Slot().AutoHeight()
            [
                SNew(SHorizontalBox)
                +SHorizontalBox::Slot().FillWidth(1)[Fit(Read([this,Key](){return Category(Key);},11,Mint))]
                +SHorizontalBox::Slot().AutoWidth()[Caption(Coordinates(Key),10,Chalk)]
            ]
            +SVerticalBox::Slot().AutoHeight().Padding(0,2,0,6)
            [SNew(SBox).HeightOverride(32)[Fit(Read([this,Key](){return Name(Key);},18,Paper))]]
            +SVerticalBox::Slot().AutoHeight()[SNew(SBox).HeightOverride(185)[Hero(Key)]]
            +SVerticalBox::Slot().AutoHeight().Padding(0,7,0,0)
            [
                SNew(SBox).HeightOverride(65)
                [
                    Pad(Ink,FMargin(10,7),
                        SNew(SVerticalBox)
                        +SVerticalBox::Slot().FillHeight(1)
                        [
                            SNew(SHorizontalBox)
                            +SHorizontalBox::Slot().FillWidth(1).Padding(0,0,4,0)
                            [Fit(Read([this,Key](){return OwnerLabel(Key);},12,Paper))]
                            +SHorizontalBox::Slot().AutoWidth()
                            [Read([this,Key](){return DetailValue(Key);},11,Gold)]
                        ]
                        +SVerticalBox::Slot().FillHeight(1)
                        [Fit(Read([this,Key]() -> FString {
                            if (Key<0) return Income(DreamPlanet::Cash(-Key),DreamPlanet::Donuts(-Key))+TEXT(" per minute");
                            if (IsMine(Key)) return TEXT("Your starting point on the planet");
                            return TEXT("Ranked town invasion");
                        },11,Mint))])
                ]
            ]
            +SVerticalBox::Slot().FillHeight(1).Padding(0,5,0,5)
            [Fit(Read([this,Key](){return DetailHint(Key);},12,Chalk,291))]
            +SVerticalBox::Slot().AutoHeight()[Commands(Key)]
            +SVerticalBox::Slot().AutoHeight().Padding(0,5,0,0)
            [
                SNew(SHorizontalBox)
                +SHorizontalBox::Slot().FillWidth(1.45f).Padding(0,0,4,0)
                [LiveButton([this,Key](){
                    return FString(Owner.IsValid() && Owner->PlanetBookmarks.Contains(Key) ?
                        TEXT("UNSAVE PLACE") : TEXT("SAVE PLACE"));
                },Blue,39,[this,Key](){Bookmark(Key);},10)]
                +SHorizontalBox::Slot().FillWidth(1)
                [Action(TEXT("CENTRE"),Dark,39,[this,Key](){Go(Key);},10)]
            ];
    }
    FWidget Filter(int32 Id,const TCHAR* Title)
    {
        return Chip([Title](){return FString(Title);},
            [Weak=Owner,Id](){return Weak.IsValid() && Weak->PlanetFilter==Id;},
            [this,Id](){
                if (auto* PC=Owner.Get())
                {
                    PC->PlanetFilter=PC->PlanetFilter==Id ? 0 : Id;
                    bExpanded=false;
                    if (PC->PlanetFilter==5) Switch(Turf);
                    else if (PC->PlanetFilter==6) Switch(Saved);
                    else Switch(Info);
                }
            });
    }
    void Zoom(float Delta)
    {
        if (auto* PC=Owner.Get())
        {
            bExpanded=false;
            PC->PlanetZoom=Delta==0.f ? 1.f : FMath::Clamp(PC->PlanetZoom+Delta,.9f,2.4f);
        }
    }
    FWidget Footer()
    {
        return SNew(SHorizontalBox)
            +SHorizontalBox::Slot().AutoWidth().Padding(0,0,6,0)
            [SNew(SBox).WidthOverride(90)[Action(TEXT("REFRESH"),Blue,44,
                [Weak=Owner](){if (auto* PC=Weak.Get()) PC->RefreshPlanet();},10)]]
            +SHorizontalBox::Slot().AutoWidth().Padding(0,0,6,0)
            [
                SNew(SBox).WidthOverride(620)
                [
                    SNew(SHorizontalBox)
                    +SHorizontalBox::Slot().FillWidth(.63f)[Filter(0,TEXT("All"))]
                    +SHorizontalBox::Slot().FillWidth(1.02f).Padding(3,0,0,0)[Filter(1,TEXT("Players"))]
                    +SHorizontalBox::Slot().FillWidth(.77f).Padding(3,0,0,0)[Filter(2,TEXT("Bots"))]
                    +SHorizontalBox::Slot().FillWidth(1.26f).Padding(3,0,0,0)[Filter(3,TEXT("Resources"))]
                    +SHorizontalBox::Slot().FillWidth(1.15f).Padding(3,0,0,0)[Filter(4,TEXT("Outposts"))]
                    +SHorizontalBox::Slot().FillWidth(.86f).Padding(3,0,0,0)[Filter(5,TEXT("Mine"))]
                    +SHorizontalBox::Slot().FillWidth(.92f).Padding(3,0,0,0)[Filter(6,TEXT("Saved"))]
                ]
            ]
            +SHorizontalBox::Slot().FillWidth(1).Padding(0,0,7,0)
            [
                Pad(Board,FMargin(10,2),Fit(Read([this](){
                    if (bExpanded) return FString(TEXT("Scout view   /   Right drag to pan     Wheel to zoom"));
                    if (TipUntil>FPlatformTime::Seconds()) return Tip;
                    return FString(TEXT("Drag or WASD to move     /     Wheel to zoom"));
                },11,Chalk),HAlign_Center))
            ]
            +SHorizontalBox::Slot().AutoWidth()
            [SNew(SBox).WidthOverride(45)[Action(TEXT("-"),Blue,44,[this](){Zoom(-.15f);},18)]]
            +SHorizontalBox::Slot().AutoWidth().Padding(3,0)
            [SNew(SBox).WidthOverride(72)[LiveButton([Weak=Owner](){
                return Weak.IsValid() ? FString::Printf(TEXT("%d%%"),FMath::RoundToInt(Weak->PlanetZoom*100.f)) : FString();
            },Dark,44,[this](){Zoom(0.f);},11)]]
            +SHorizontalBox::Slot().AutoWidth()
            [SNew(SBox).WidthOverride(45)[Action(TEXT("+"),Blue,44,[this](){Zoom(.15f);},18)]];
    }
};
}

TSharedRef<SWidget> MakePlanetUI(ADreamController* PC)
{
    return SNew(PlanetSlate::SPlanetScreen,PC);
}
