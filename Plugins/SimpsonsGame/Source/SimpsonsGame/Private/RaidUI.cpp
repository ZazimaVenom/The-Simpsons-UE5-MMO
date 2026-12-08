#include "RaidUI.h"
#include "RaidBoard.h"
#include "CrewArt.h"
#include "PlanetBoard.h"
#include "DreamPlanet.h"
#include "DreamRaid.h"
#include "DreamHost.h"
#include "DreamTown.h"
#include "TownMap.h"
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

namespace RaidSlate
{
using FWidget = TSharedRef<SWidget>;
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

using FState = DreamRaid::State;
using FLabel = TFunction<FString(const ADreamController&,const FState&)>;
using FWhen = TFunction<bool(const ADreamController&)>;
using FCommand = TFunction<void(ADreamController&)>;

static int32 SecondsLeft(int32 Ticks)
{
    return (FMath::Max(0,Ticks)+DreamRaid::Hz-1)/DreamRaid::Hz;
}
static int32 HouseHealth(const FState& S)
{
    if (!DreamTown::OpenLot(S,S.hq) || S.maxHp[S.hq]<=0) return 0;
    return (S.hp[S.hq]*100+S.maxHp[S.hq]-1)/S.maxHp[S.hq];
}
static int32 GuardsLeft(const FState& S)
{
    int32 Alive=0;
    for (int32 I=0; I<S.guards; ++I) if (S.guard[I].hp>0) ++Alive;
    return Alive;
}
static FString Objective(const FState& S)
{
    if (S.capture)
        return FString::Printf(TEXT("Deal %d%% total building damage to capture the outpost. Every hit counts."),DreamRaid::CapturePercent);
    const int32 Need=(S.total+1)/2;
    return FString::Printf(TEXT("Take the Simpsons house or destroy %d of %d buildings."),Need,S.total);
}

class SRaidScreen final : public SCompoundWidget
{
public:
    SLATE_BEGIN_ARGS(SRaidScreen) {}
    SLATE_END_ARGS()

    void Construct(const FArguments&,ADreamController* Controller)
    {
        Owner=Controller;
        Faces[Yellow]=Face(Gold,C(0xFFE979));
        Faces[Rose]=Face(Pink,C(0xFFBDD2));
        Faces[Green]=Face(Mint,C(0xB8FFF3));
        Faces[Blue]=Face(Denim,C(0x465B98));
        Faces[Dark]=Face(Navy,C(0x364478));
        CrewArt.Load();
        Portraits[0].Load(TEXT("Bart"));
        Portraits[1].Load(TEXT("FairyLisa"));
        Portraits[2].Load(TEXT("Germ"));
        // Bind values and switch already-built panels. Snapshot updates never
        // replace the board or invalidate a button between press and release.
        ChildSlot
        [
            SNew(SOverlay)
            +SOverlay::Slot()
            [
                SNew(SBox).IsEnabled(When([](const auto& PC){return !Confirming(PC);}))
                [
                    Pad(Navy,FMargin(16,12),
                        SNew(SVerticalBox)
                        +SVerticalBox::Slot().AutoHeight()[SNew(SBox).HeightOverride(68)[Header()]]
                        +SVerticalBox::Slot().AutoHeight().Padding(0,8)
                        [
                            SNew(SBox).HeightOverride(568)
                            [
                                SNew(SHorizontalBox)
                                +SHorizontalBox::Slot().AutoWidth()
                                [
                                    Pad(Ink,FMargin(4),SNew(SBox).WidthOverride(820).HeightOverride(560)
                                        [MakeRaidBoard(Controller)])
                                ]
                                +SHorizontalBox::Slot().FillWidth(1).Padding(12,0,0,0)
                                [Pad(Ink,FMargin(4),Pad(Board,FMargin(12),Sidebar()))]
                            ]
                        ]
                        +SVerticalBox::Slot().FillHeight(1)[Footer()])
                ]
            ]
            +SOverlay::Slot()
            [
                SNew(SBox).Visibility(Show(Confirming))[RetreatPrompt()]
            ]
        ];
    }

private:
    TWeakObjectPtr<ADreamController> Owner;
    FIcon Portraits[3];
    FSpringfieldCrewArt CrewArt;
    FButtonStyle Faces[FaceCount];

    static bool Attacking(const ADreamController& PC)
    {
        return !PC.bRaidDefender && DreamRaid::Active(PC.Raid);
    }
    static bool Confirming(const ADreamController& PC)
    {
        return Attacking(PC) && PC.bConfirmRetreat;
    }
    TAttribute<bool> When(FWhen Fn) const
    {
        return TAttribute<bool>::CreateLambda([Weak=Owner,Fn=MoveTemp(Fn)](){
            const auto* PC=Weak.Get();
            return PC && Fn(*PC);
        });
    }
    TAttribute<EVisibility> Show(FWhen Fn) const
    {
        return TAttribute<EVisibility>::CreateLambda([Weak=Owner,Fn=MoveTemp(Fn)](){
            const auto* PC=Weak.Get();
            return PC && Fn(*PC) ? EVisibility::Visible : EVisibility::Collapsed;
        });
    }
    FWidget Live(FLabel Fn,int32 Size,FLinearColor Color,float Wrap=0.f) const
    {
        return Read([Weak=Owner,Fn=MoveTemp(Fn)](){
            const auto* PC=Weak.Get();
            return PC ? Fn(*PC,PC->Raid) : FString();
        },Size,Color,Wrap);
    }
    FWidget Button(FWidget Content,EFace Style,float Height,FCommand Op,TAttribute<bool> Enabled=true) const
    {
        return SNew(SBox).HeightOverride(Height)
        [
            Pad(Ink,FMargin(1,1,1,3),
                SNew(SButton).ButtonStyle(&Faces[Style]).ContentPadding(FMargin(8,0))
                .IsFocusable(false).IsEnabled(Enabled).HAlign(HAlign_Fill).VAlign(VAlign_Center)
                .OnClicked(FOnClicked::CreateLambda([Weak=Owner,Op=MoveTemp(Op)](){
                    if (auto* PC=Weak.Get()) Op(*PC);
                    return FReply::Handled();
                }))[Content])
        ];
    }
    FWidget Action(const TCHAR* Name,EFace Style,float Height,FCommand Op) const
    {
        return Button(Fit(Caption(Name,13,Style==Blue || Style==Dark ? Paper:Ink),HAlign_Center),
            Style,Height,MoveTemp(Op));
    }
    FWidget Highlight(FWhen IsSelected,FWidget Content) const
    {
        return SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush(TEXT("WhiteBrush")))
            .BorderBackgroundColor(TAttribute<FSlateColor>::CreateLambda([Weak=Owner,Fn=MoveTemp(IsSelected)](){
                const auto* PC=Weak.Get();
                return FSlateColor(PC && Fn(*PC) ? Gold : Denim);
            })).Padding(FMargin(2))[Content];
    }
    FWidget Stat(const TCHAR* Name,FLabel Fn,FLinearColor Color) const
    {
        return Pad(Board,FMargin(12,6),
            SNew(SVerticalBox)
            +SVerticalBox::Slot().AutoHeight()[Fit(Caption(Name,10,Chalk))]
            +SVerticalBox::Slot().FillHeight(1)[Fit(Live(MoveTemp(Fn),18,Color))]);
    }
    FWidget HeaderIcon() const
    {
        // The encounter title comes from the host. Match its theme by name
        // so a late selection or focus response cannot change the raid badge.
        const auto Icons=SNew(SOverlay);
        Icons->AddSlot()
        [
            SNew(SBox).Visibility(Show([](const auto& PC){return !PC.Raid.capture;}))
            [MakeTownBuildingIcon(1,50)]
        ];
        for (int32 Theme=1;Theme<=6;++Theme)
        {
            const FString Title(UTF8_TO_TCHAR(DreamPlanet::ThemeName(Theme)));
            Icons->AddSlot()
            [
                SNew(SBox).Visibility(Show([Title](const auto& PC){return PC.Raid.capture && PC.RaidDefender==Title;}))
                [MakePlanetSiteIcon(Theme,50.f)]
            ];
        }
        return Icons;
    }
    FWidget Header() const
    {
        return SNew(SHorizontalBox)
            +SHorizontalBox::Slot().FillWidth(2.3f).Padding(0,0,7,0)
            [
                Pad(Ink,FMargin(12,6),
                    SNew(SHorizontalBox)
                    +SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[HeaderIcon()]
                    +SHorizontalBox::Slot().FillWidth(1).Padding(12,0,0,0)
                    [
                        SNew(SVerticalBox)
                        +SVerticalBox::Slot().AutoHeight()
                        [Fit(Live([](const auto& PC,const auto&){
                            if (PC.Raid.capture)
                                return PC.bRaidDefender ? FString(TEXT("OUTPOST   /   INVADER")) : FString(TEXT("PLANET   /   CAPTURE"));
                            return PC.bRaidDefender ? FString(TEXT("YOUR TOWN   /   INVADER")) : FString(TEXT("INVASION   /   RIVAL TOWN"));
                        },10,Mint))]
                        +SVerticalBox::Slot().FillHeight(1)
                        [Fit(Live([](const auto& PC,const auto&){ return PC.bRaidDefender ? PC.RaidAttacker : PC.RaidDefender; },18,Paper))]
                    ])
            ]
            +SHorizontalBox::Slot().FillWidth(1).Padding(0,0,7,0)
            [Stat(TEXT("TIME LEFT"),[](const auto&,const auto& S){return Time(SecondsLeft(S.limit-S.tick));},Gold)]
            +SHorizontalBox::Slot().FillWidth(1.6f).Padding(0,0,7,0)
            [Stat(TEXT("DESTRUCTION"),[](const auto&,const auto& S){
                if (S.capture) return FString::Printf(TEXT("%d%% / %d%%"),DreamRaid::Percent(S),DreamRaid::CapturePercent);
                return FString::Printf(TEXT("%d%%    %d / %d"),DreamRaid::Percent(S),S.broken,S.total);
            },Pink)]
            +SHorizontalBox::Slot().FillWidth(1.3f).Padding(0,0,7,0)
            [Stat(TEXT("HOUSE HEALTH"),[](const auto&,const auto& S){
                return FString::Printf(TEXT("%d%%"),HouseHealth(S));
            },Mint)]
            +SHorizontalBox::Slot().FillWidth(1.25f).Padding(0,0,7,0)
            [Stat(TEXT("INVADERS LEFT"),[](const auto&,const auto& S){
                return FString::Printf(TEXT("%d / %d"),S.count,S.sent);
            },Mint)]
            +SHorizontalBox::Slot().FillWidth(1)
            [Stat(TEXT("GUARDS LEFT"),[](const auto&,const auto& S){
                return FString::Printf(TEXT("%d / %d"),GuardsLeft(S),S.guards);
            },Pink)];
    }
    FWidget Sidebar() const
    {
        return SNew(SOverlay)
            +SOverlay::Slot()[SNew(SBox).Visibility(Show(Attacking))[AttackPanel()]]
            +SOverlay::Slot()[SNew(SBox).Visibility(Show([](const auto& PC){
                return PC.bRaidDefender && DreamRaid::Active(PC.Raid);
            }))[DefencePanel()]]
            +SOverlay::Slot()[SNew(SBox).Visibility(Show([](const auto& PC){
                return DreamRaid::Ended(PC.Raid);
            }))[Report()]];
    }
    FWidget Goal() const
    {
        return Pad(Ink,FMargin(12,8),
            SNew(SVerticalBox)
            +SVerticalBox::Slot().AutoHeight()
            [
                SNew(SHorizontalBox)
                +SHorizontalBox::Slot().FillWidth(1)
                [Fit(Live([](const auto& PC,const auto&){
                    return PC.bRaidDefender ? FString(TEXT("THEIR OBJECTIVE")) : FString(TEXT("YOUR OBJECTIVE"));
                },11,Mint))]
                +SHorizontalBox::Slot().AutoWidth()
                [Live([](const auto& PC,const auto&){
                    if (PC.Raid.capture) return FString(TEXT("LAND + INCOME"));
                    return FString::Printf(TEXT("%d RP AT STAKE"),PC.RaidStakeRP);
                },11,Gold)]
            ]
            +SVerticalBox::Slot().FillHeight(1).Padding(0,3,0,0)
            [Fit(Live([](const auto&,const auto& S){return Objective(S);},14,Paper,349))]);
    }
    FWidget Portrait(int32 Id,float Side) const
    {
        if (!DreamTown::IsRole(Id)) return SNullWidget::NullWidget;
        if (Id<3) return Portraits[Id].Show(Side,Side);
        return SNew(SBox).WidthOverride(Side).HeightOverride(Side)
            [SNew(SImage).Image(CrewArt.Get(Id))];
    }
    FWidget RoleButton(int32 Id) const
    {
        const auto Ready=[Id](const auto& PC){return Attacking(PC) && DreamRaid::Available(PC.Raid,Id)>0;};
        return Highlight([Id](const auto& PC){
                return PC.RaidRole==Id && DreamRaid::Available(PC.Raid,Id)>0;
            },
            Button(SNew(SHorizontalBox)
                +SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
                [SNew(SBox).WidthOverride(14)[Fit(Caption(FString::FromInt((Id+1)%10),11,Gold),HAlign_Center)]]
                +SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(1,0,2,0)[Portrait(Id,34)]
                +SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center)
                [Fit(Caption(Role(Id),11,Paper))]
                +SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(2,0,0,0)
                [SNew(SBox).WidthOverride(22)[Fit(Live([Id](const auto&,const auto& S){
                    return FString::FromInt(DreamRaid::Available(S,Id));
                },12,Mint),HAlign_Center)]],
                Dark,39,[Id,Ready](auto& PC){ if (Ready(PC)) PC.RaidRole=Id; },When(Ready)));
    }
    FWidget Roster() const
    {
        static_assert(DreamTown::Roles==10,"The crew picker has two columns and five rows");
        const auto Rows=SNew(SVerticalBox);
        for (int32 Id=0;Id<DreamTown::Roles;Id+=2)
        {
            Rows->AddSlot().AutoHeight().Padding(0,0,0,3)
            [
                SNew(SHorizontalBox)
                +SHorizontalBox::Slot().FillWidth(1).Padding(0,0,5,0)[RoleButton(Id)]
                +SHorizontalBox::Slot().FillWidth(1)[RoleButton(Id+1)]
            ];
        }
        return Rows;
    }
    FWidget AbilityCard() const
    {
        return Pad(Navy,FMargin(10,4),SNew(SVerticalBox)
            +SVerticalBox::Slot().FillHeight(1)
            [Fit(Live([](const auto& PC,const auto& S){
                if (!DreamRaid::Reserve(S)) return FString(TEXT("All waves deployed"));
                return FString::Printf(TEXT("%s    /    %s"),*Role(PC.RaidRole),
                    UTF8_TO_TCHAR(DreamTown::AbilityName(PC.RaidRole)));
            },11,Gold))]
            +SVerticalBox::Slot().FillHeight(1)
            [Fit(Live([](const auto& PC,const auto& S){
                if (!DreamRaid::Reserve(S)) return FString(TEXT("Survivors head home after the raid."));
                return FString(UTF8_TO_TCHAR(DreamTown::Specialty(PC.RaidRole)));
            },11,Chalk))]);
    }
    FWidget Batch(int32 Amount) const
    {
        return Highlight([Amount](const auto& PC){return PC.RaidAmount==Amount && DreamRaid::Reserve(PC.Raid)>0;},
            Button(Fit(Caption(Amount==1 ? TEXT("SINGLE    1") : TEXT("GROUP    UP TO 3"),12,Paper),HAlign_Center),
                Blue,36,[Amount](auto& PC){if (Attacking(PC)) PC.RaidAmount=Amount;},
                When([](const auto& PC){return Attacking(PC) && DreamRaid::Reserve(PC.Raid)>0;})));
    }
    static FString DropHint(const ADreamController& PC,const FState& S)
    {
        if (!DreamRaid::Reserve(S)) return TEXT("All deployed. Click a building to rally.");
        const int32 Count=DreamTown::MinI(DreamRaid::Available(S,PC.RaidRole),PC.RaidAmount);
        if (!Count) return TEXT("Choose a crew with members ready.");
        return FString::Printf(TEXT("%s    /    Click a + to deploy %d"),*Role(PC.RaidRole),Count);
    }
    static FString RallyTitle(const ADreamController&,const FState& S)
    {
        if (DreamTown::OpenLot(S,S.focus) && S.hp[S.focus]>0)
            return FString::Printf(TEXT("FOCUS    /    %s"),*Building(S.kind[S.focus]));
        if (S.rally>0) return FString::Printf(TEXT("RALLY RECHARGING    /    %ds"),SecondsLeft(S.rally));
        return TEXT("RALLY READY");
    }
    FWidget AttackPanel() const
    {
        // 536 logical pixels inside the sidebar. All ten choices remain visible
        // throughout the deadline. Unit counts refresh without rebuilding rows.
        return SNew(SVerticalBox)
            +SVerticalBox::Slot().AutoHeight()[SNew(SBox).HeightOverride(70)[Goal()]]
            +SVerticalBox::Slot().AutoHeight().Padding(0,4,0,4)
            [
                SNew(SBox).HeightOverride(23)
                [Fit(Live([](const auto&,const auto& S){
                    if (!S.sent) return FString::Printf(TEXT("FIRST DEPLOYMENT    /    %ds left"),SecondsLeft(DreamRaid::FirstDrop-S.tick));
                    return FString::Printf(TEXT("DEPLOY CREW     /     %d in reserve"),DreamRaid::Reserve(S));
                },13,Gold))]
            ]
            +SVerticalBox::Slot().AutoHeight()[Roster()]
            +SVerticalBox::Slot().AutoHeight()[SNew(SBox).HeightOverride(47)[AbilityCard()]]
            +SVerticalBox::Slot().AutoHeight().Padding(0,5,0,0)
            [
                SNew(SHorizontalBox)
                +SHorizontalBox::Slot().FillWidth(1).Padding(0,0,6,0)[Batch(1)]
                +SHorizontalBox::Slot().FillWidth(1)[Batch(3)]
            ]
            +SVerticalBox::Slot().AutoHeight().Padding(0,5,0,6)
            [
                SNew(SBox).HeightOverride(34)
                [Pad(Mint,FMargin(8,2),Fit(Live(DropHint,12,Ink),HAlign_Center))]
            ]
            +SVerticalBox::Slot().FillHeight(1)
            [
                Pad(Navy,FMargin(10,5),
                    SNew(SVerticalBox)
                    +SVerticalBox::Slot().FillHeight(1)[Fit(Live(RallyTitle,11,Gold))]
                    +SVerticalBox::Slot().FillHeight(1)
                    [Fit(Live([](const auto&,const auto& S){
                        if (S.rally>0) return FString::Printf(TEXT("Next rally in %ds. Crew pick targets automatically."),SecondsLeft(S.rally));
                        return FString(TEXT("Click a building to rally for 7s. Recharges in 10s."));
                    },11,Chalk))])
            ];
    }
    FWidget GuardCard(int32 SlotId) const
    {
        const auto FacesInSlot=SNew(SOverlay);
        for (int32 Id=0;Id<DreamTown::Roles;++Id)
        {
            FacesInSlot->AddSlot().HAlign(HAlign_Center).VAlign(VAlign_Center)
            [SNew(SBox).Visibility(Show([Id,SlotId](const auto& PC){
                return SlotId<PC.Raid.guards && PC.Raid.guard[SlotId].role==Id;
            }))[Portrait(Id,48)]];
        }
        return SNew(SBox).Visibility(Show([SlotId](const auto& PC){return SlotId<PC.Raid.guards;}))
        [
            Pad(Ink,FMargin(4,5),
                SNew(SVerticalBox)
                +SVerticalBox::Slot().AutoHeight()[FacesInSlot]
                +SVerticalBox::Slot().AutoHeight().Padding(0,4,0,2)
                [Fit(Live([SlotId](const auto&,const auto& S){
                    return SlotId<S.guards ? Role(S.guard[SlotId].role) : FString();
                },10,Paper),HAlign_Center)]
                +SVerticalBox::Slot().AutoHeight()
                [Fit(Live([SlotId](const auto&,const auto& S){
                    if (SlotId>=S.guards) return FString();
                    const auto& G=S.guard[SlotId];
                    if (G.hp<=0) return FString(TEXT("Out"));
                    if (G.jam) return FString(TEXT("Jammed"));
                    if (G.slow) return FString(TEXT("Gummed"));
                    if (G.heal) return FString(TEXT("Healed"));
                    if (G.cheer) return FString(TEXT("Boosted"));
                    return FString::Printf(TEXT("%d HP"),G.hp);
                },10,Mint),HAlign_Center)])
        ];
    }
    FWidget GuardStrip() const
    {
        const auto Slots=SNew(SHorizontalBox);
        for(int32 I=0;I<DreamRaid::MaxGuards;++I)
            Slots->AddSlot().FillWidth(1).Padding(2,0)[GuardCard(I)];
        return SNew(SOverlay)
            +SOverlay::Slot()[Slots]
            +SOverlay::Slot()[SNew(SBox).Visibility(Show([](const auto& PC){return !PC.Raid.guards;}))
                [Pad(Ink,FMargin(10),Fit(Caption(TEXT("No guards on duty. Your buildings are holding the line."),12,Chalk,335)))]];
    }
    FWidget DefencePanel() const
    {
        return SNew(SVerticalBox)
            +SVerticalBox::Slot().AutoHeight()[SNew(SBox).HeightOverride(86)[Goal()]]
            +SVerticalBox::Slot().AutoHeight().Padding(0,18,0,6)[Caption(TEXT("LIVE DEFENCE"),17,Gold)]
            +SVerticalBox::Slot().AutoHeight()
            [Caption(TEXT("Your guards and buildings respond automatically. You can leave this view at any time."),13,Paper,368)]
            +SVerticalBox::Slot().AutoHeight().Padding(0,16,0,10)
            [
                Pad(Navy,FMargin(12,10),
                    SNew(SVerticalBox)
                    +SVerticalBox::Slot().AutoHeight()[Caption(TEXT("INVADING CREW"),11,Mint)]
                    +SVerticalBox::Slot().AutoHeight().Padding(0,7,0,0)
                    [Fit(Live([](const auto&,const auto& S){
                        return FString::Printf(TEXT("%d deployed     %d out     %d in reserve"),S.sent,DreamRaid::Casualties(S),DreamRaid::Reserve(S));
                    },13,Paper))]
                    +SVerticalBox::Slot().AutoHeight().Padding(0,10,0,0)
                    [Fit(Live(RallyTitle,12,Gold))])
            ]
            +SVerticalBox::Slot().AutoHeight().Padding(0,0,0,6)[Caption(TEXT("YOUR GUARDS"),11,Pink)]
            +SVerticalBox::Slot().AutoHeight()[GuardStrip()]
            +SVerticalBox::Slot().FillHeight(1).Padding(0,6,0,0)
            [Fit(Caption(TEXT("Buildings and guards recover after the raid."),11,Chalk))]
            +SVerticalBox::Slot().AutoHeight().Padding(0,12,0,0)
            [Action(TEXT("ESC    CLOSE LIVE VIEW"),Green,51,[](auto& PC){PC.CloseRaid();})];
    }
    static FString Outcome(const ADreamController& PC,const FState& S)
    {
        if (S.capture)
        {
            if (PC.bRaidDefender) return PC.bRaidWon ? TEXT("Outpost defended!") : TEXT("Outpost lost");
            return PC.bRaidWon ? TEXT("Outpost captured!") : TEXT("Capture failed");
        }
        if (PC.bRaidDefender) return PC.bRaidWon ? TEXT("Town defended!") : TEXT("Town overrun");
        return PC.bRaidWon ? TEXT("Invasion won!") : TEXT("Invasion lost");
    }
    static FString Reason(const ADreamController&,const FState& S)
    {
        if (S.capture && S.phase==DreamRaid::Victory)
            return FString::Printf(TEXT("Captured with %d%% building damage."),DreamRaid::Percent(S));
        if (S.capture && S.phase==DreamRaid::Timeout) return TEXT("The outpost held until time ran out.");
        if (S.phase==DreamRaid::Victory)
            return HouseHealth(S)==0 ? TEXT("The Simpsons house fell.") : TEXT("Half the town fell.");
        if (S.phase==DreamRaid::Timeout) return TEXT("Time ran out. The town held.");
        if (S.phase==DreamRaid::Retreat)
            return !S.sent && S.tick>=DreamRaid::FirstDrop ? TEXT("No crew arrived before the deadline.") : TEXT("The invading crew retreated.");
        return TEXT("The invaders ran out of crew.");
    }
    FWidget ReportLine(const TCHAR* Name,FLabel Value) const
    {
        return SNew(SHorizontalBox)
            +SHorizontalBox::Slot().FillWidth(1)[Fit(Caption(Name,12,Chalk))]
            +SHorizontalBox::Slot().AutoWidth()[Live(MoveTemp(Value),13,Paper)];
    }
    FWidget Report() const
    {
        return SNew(SVerticalBox)
            +SVerticalBox::Slot().AutoHeight().Padding(0,5,0,0)[Caption(TEXT("INVASION REPORT"),11,Mint)]
            +SVerticalBox::Slot().AutoHeight().Padding(0,4,0,0)[Fit(Live(Outcome,24,Gold))]
            +SVerticalBox::Slot().AutoHeight().Padding(0,4,0,14)[Fit(Live(Reason,13,Paper))]
            +SVerticalBox::Slot().AutoHeight()
            [
                SNew(SBox).HeightOverride(73)
                [
                    SNew(SHorizontalBox)
                    +SHorizontalBox::Slot().FillWidth(1).Padding(0,0,4,0)
                    [
                        Pad(Ink,FMargin(12,9),SNew(SVerticalBox)
                            +SVerticalBox::Slot().AutoHeight()[Live([](const auto&,const auto& S){
                                return S.capture ? FString(TEXT("TERRITORY")) : FString(TEXT("LADDER"));
                            },10,Chalk)]
                            +SVerticalBox::Slot().FillHeight(1)[Fit(Live([](const auto& PC,const auto&){
                                if (PC.Raid.capture) return PC.bRaidWon ? FString(TEXT("+1 POST")) : FString(TEXT("0 POSTS"));
                                return FString::Printf(TEXT("%+d RP"),PC.RaidRP);
                            },18,Pink))])
                    ]
                    +SHorizontalBox::Slot().FillWidth(1).Padding(4,0,0,0)
                    [
                        Pad(Ink,FMargin(12,9),SNew(SVerticalBox)
                            +SVerticalBox::Slot().AutoHeight()[Caption(TEXT("TOWN CASH"),10,Chalk)]
                            +SVerticalBox::Slot().FillHeight(1)[Fit(Live([](const auto& PC,const auto&){
                                const int32 Loot=PC.RaidLoot;
                                return FString(Loot<0 ? TEXT("-") : Loot>0 ? TEXT("+") : TEXT(""))+Money(Loot<0 ? -Loot : Loot);
                            },18,Mint))])
                    ]
                ]
            ]
            +SVerticalBox::Slot().AutoHeight().Padding(0,10)
            [
                Pad(Navy,FMargin(13,12),
                    SNew(SVerticalBox)
                    +SVerticalBox::Slot().AutoHeight()[ReportLine(TEXT("Duration"),[](const auto&,const auto& S){
                        return Time(SecondsLeft(S.tick));
                    })]
                    +SVerticalBox::Slot().AutoHeight().Padding(0,7,0,0)[ReportLine(TEXT("Buildings down"),[](const auto&,const auto& S){
                        return FString::Printf(TEXT("%d / %d"),S.broken,S.total);
                    })]
                    +SVerticalBox::Slot().AutoHeight().Padding(0,7,0,0)[ReportLine(TEXT("Invaders lost"),[](const auto&,const auto& S){
                        return FString::Printf(TEXT("%d / %d"),DreamRaid::Casualties(S),S.sent);
                    })]
                    +SVerticalBox::Slot().AutoHeight().Padding(0,7,0,0)[ReportLine(TEXT("Guards standing"),[](const auto&,const auto& S){
                        return FString::Printf(TEXT("%d / %d"),GuardsLeft(S),S.guards);
                    })])
            ]
            +SVerticalBox::Slot().FillHeight(1).Padding(0,0,0,10)
            [
                Fit(Live([](const auto& PC,const auto& S){
                    if (S.capture && PC.bRaidWon)
                        return FString(TEXT("Your flag is up. The post sends resources to town and extends your reach. Check its shield on the planet."));
                    if (PC.bRaidDefender)
                        return FString::Printf(TEXT("Your buildings and guards recovered. Your town received a %ds shield."),
                            S.phase==DreamRaid::Victory ? DreamTown::Protection:DreamTown::RaidWait);
                    return FString::Printf(TEXT("Survivors return home. Your shield is down and the crew rests for %ds."),DreamTown::RaidWait);
                },13,Chalk,365))
            ]
            +SVerticalBox::Slot().AutoHeight()
            [
                SNew(SBox).Visibility(Show([](const auto& PC){return !PC.bRaidDefender;}))
                [
                    SNew(SVerticalBox)
                    +SVerticalBox::Slot().AutoHeight()
                    [Button(Fit(Live([](const auto& PC,const auto& S){
                        return S.capture || PC.bShowPlanet ? FString(TEXT("ESC    BACK TO PLANET")) : FString(TEXT("ESC    MY TOWN"));
                    },13,Ink),HAlign_Center),Yellow,51,[](auto& PC){PC.CloseRaid();})]
                    +SVerticalBox::Slot().AutoHeight().Padding(0,5,0,0)
                    [Action(TEXT("BACK TO RIVALS"),Blue,44,[](auto& PC){PC.CloseRaid(true);})]
                ]
            ]
            +SVerticalBox::Slot().AutoHeight()
            [
                SNew(SBox).Visibility(Show([](const auto& PC){return PC.bRaidDefender;}))
                [Action(TEXT("ESC    CLOSE REPORT"),Green,51,[](auto& PC){PC.CloseRaid();})]
            ];
    }
    FWidget Footer() const
    {
        return SNew(SHorizontalBox)
            +SHorizontalBox::Slot().FillWidth(1)
            [
                Pad(Board,FMargin(12,3),Fit(Live([](const auto& PC,const auto& S){
                    if (DreamRaid::Ended(S) && PC.bRaidDefender && PC.bCanResume)
                        return FString(TEXT("Your adventure is paused. Choose Resume in your town when ready."));
                    if (!PC.RaidNotice.IsEmpty()) return PC.RaidNotice;
                    if (DreamRaid::Ended(S)) return FString(TEXT("The final board is available for inspection."));
                    if (PC.bRaidDefender) return FString(TEXT("Close this view and press V to watch again."));
                    if (!S.sent) return FString(TEXT("Choose a crew with 1 to 9 or 0, then click a turquoise + to deploy."));
                    return FString(TEXT("Click a + to reinforce. Click a building to rally. Hover to inspect health and range."));
                },12,Paper)))
            ]
            +SHorizontalBox::Slot().AutoWidth().Padding(8,0,0,0)
            [
                SNew(SBox).WidthOverride(357)
                [Pad(Ink,FMargin(10,3),Fit(Caption(TEXT("Wheel   Zoom     Right drag   Pan     Middle   Reset"),11,Chalk),HAlign_Center))]
            ]
            +SHorizontalBox::Slot().AutoWidth()
            [
                SNew(SBox).WidthOverride(200).Padding(8,0,0,0).Visibility(Show(Attacking))
                [Action(TEXT("ESC    RETREAT"),Rose,44,[](auto& PC){if (Attacking(PC)) PC.bConfirmRetreat=true;})]
            ];
    }
    FWidget RetreatPrompt() const
    {
        FLinearColor Scrim=Ink;
        Scrim.A=.83f;
        return Pad(Scrim,FMargin(0),
            SNew(SBox).HAlign(HAlign_Center).VAlign(VAlign_Center)
            [
                SNew(SBox).WidthOverride(510)
                [
                    Pad(Ink,FMargin(4),Pad(Board,FMargin(24),
                        SNew(SVerticalBox)
                        +SVerticalBox::Slot().AutoHeight()[Caption(TEXT("Retreat from Springfield?"),21,Gold)]
                        +SVerticalBox::Slot().AutoHeight().Padding(0,10,0,10)
                        [Live([](const auto&,const auto& S){
                            return S.capture ?
                                FString(TEXT("The post stays with its current owner. Surviving crew return home and fallen crew need replacing.")) :
                                FString(TEXT("Retreat counts as a loss on the ladder. Survivors go home and fallen crew need replacing."));
                        },14,Paper,452)]
                        +SVerticalBox::Slot().AutoHeight()
                        [Fit(Live([](const auto&,const auto& S){
                            return FString(TEXT("The invasion continues. Time left    "))+Time(SecondsLeft(S.limit-S.tick));
                        },13,Mint))]
                        +SVerticalBox::Slot().AutoHeight().Padding(0,20,0,0)
                        [
                            SNew(SHorizontalBox)
                            +SHorizontalBox::Slot().FillWidth(1).Padding(0,0,8,0)
                            [Action(TEXT("ESC    KEEP PLAYING"),Yellow,50,[](auto& PC){PC.bConfirmRetreat=false;})]
                            +SHorizontalBox::Slot().FillWidth(1)
                            [Action(TEXT("RETREAT"),Rose,50,[](auto& PC){if (Confirming(PC)) PC.RetreatRaid();})]
                        ]))
                ]
            ]);
    }
};
}

TSharedRef<SWidget> MakeRaidUI(ADreamController* PC)
{
    return SNew(RaidSlate::SRaidScreen,PC);
}
