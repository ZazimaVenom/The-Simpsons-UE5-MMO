#include "DreamUI.h"
#include "TownUI.h"
#include "RaidUI.h"
#include "PlanetUI.h"
#include "WorldMapUI.h"
#include "DreamHost.h"
#include "DreamAccounts.h"
#include "DreamSim.h"

#include "Brushes/SlateColorBrush.h"
#include "Engine/Texture2D.h"
#include "Styling/CoreStyle.h"
#include "UObject/StrongObjectPtrTemplates.h"
#include "UObject/UObjectGlobals.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SCheckBox.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScaleBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/SOverlay.h"
#include "Widgets/SNullWidget.h"
#include "Widgets/Text/STextBlock.h"

namespace DreamSlate
{
static FLinearColor Color(uint32 RGB, float Alpha = 1.f)
{
    FLinearColor C = FLinearColor::FromSRGBColor(FColor(uint8(RGB >> 16), uint8(RGB >> 8), uint8(RGB)));
    C.A = Alpha;
    return C;
}

static const FLinearColor Ink = Color(0x0B0D26);
static const FLinearColor Night = Color(0x13193D);
static const FLinearColor PanelBlue = Color(0x222955);
static const FLinearColor Denim = Color(0x344478);
static const FLinearColor Paper = Color(0xFFFAE9);
static const FLinearColor Chalk = Color(0xC6D5FC);
static const FLinearColor Gold = Color(0xFFDA29);
static const FLinearColor Pink = Color(0xFF92B6);
static const FLinearColor Mint = Color(0x79E8DA);

static FSlateFontInfo Font(int32 Pt, bool bBold = true)
{
    return FCoreStyle::GetDefaultFontStyle(bBold ? TEXT("Bold") : TEXT("Regular"), Pt);
}

static TSharedRef<SBorder> Box(FLinearColor Tint, FMargin Padding, TSharedRef<SWidget> Child)
{
    return SNew(SBorder)
        .BorderImage(FCoreStyle::Get().GetBrush(TEXT("WhiteBrush")))
        .BorderBackgroundColor(Tint).Padding(Padding)[Child];
}

static TSharedRef<STextBlock> Label(const FString& Value, int32 Pt, FLinearColor Tint, bool bBold = true)
{
    return SNew(STextBlock).Text(FText::FromString(Value)).ColorAndOpacity(Tint).Font(Font(Pt, bBold));
}

static TSharedRef<SWidget> Line(FLinearColor Tint, float Height = 3.f)
{
    return SNew(SBox).HeightOverride(Height)[Box(Tint, FMargin(0), SNullWidget::NullWidget)];
}

static FButtonStyle ButtonStyle(FLinearColor Face, FLinearColor Hover)
{
    FButtonStyle Style;
    Style.SetNormal(FSlateColorBrush(Face));
    Style.SetHovered(FSlateColorBrush(Hover));
    Style.SetPressed(FSlateColorBrush(Face * 0.85f));
    Style.SetDisabled(FSlateColorBrush(Denim));
    Style.SetNormalPadding(FMargin(0));
    Style.SetPressedPadding(FMargin(0, 2, 0, 0));
    return Style;
}

// A plain brush does not root a texture for the garbage collector.
struct FArt
{
    TStrongObjectPtr<UTexture2D> Texture;
    FSlateBrush Brush;

    void Load(const TCHAR* Name)
    {
        const FString Path = FString::Printf(TEXT("/Game/Simpsons/Art/%s.%s"), Name, Name);
        Texture.Reset(LoadObject<UTexture2D>(nullptr, *Path, nullptr, LOAD_NoWarn));
        if (Texture.IsValid())
        {
            Brush.SetResourceObject(Texture.Get());
            Brush.SetImageSize(FVector2f(float(Texture->GetSizeX()), float(Texture->GetSizeY())));
            Brush.DrawAs = ESlateBrushDrawType::Image;
        }
    }
    TSharedRef<SWidget> Icon(float Width, float Height) const
    {
        if (!Texture.IsValid()) { return SNullWidget::NullWidget; }
        return SNew(SBox).WidthOverride(Width).HeightOverride(Height)
            [SNew(SScaleBox).Stretch(EStretch::ScaleToFit)[SNew(SImage).Image(&Brush)]];
    }
};

using FController = ADreamController;
using FReadout = TFunction<FString(const FController&)>;
using FCondition = TFunction<bool(const FController&)>;

class SDreamOverlay final : public SCompoundWidget
{
public:
    SLATE_BEGIN_ARGS(SDreamOverlay) {}
    SLATE_END_ARGS()

    void Construct(const FArguments&, FController* InOwner, bool bShowMenu)
    {
        Owner = InOwner;
        bMenu = bShowMenu;
        Primary = ButtonStyle(Gold, Color(0xFFE979));
        Secondary = ButtonStyle(Denim, Color(0x4A5FA2));
        Accent = ButtonStyle(Pink, Color(0xFFBBD2));
        if (bMenu)
        {
            Title.Load(TEXT("Title"));
            Logo.Load(TEXT("Logo"));
        }
        else
        {
            Life.Load(TEXT("Life"));
            Page.Load(TEXT("Page"));
            Door.Load(TEXT("Door"));
            Bedroom.Load(TEXT("Bedroom"));
            Homework.Load(TEXT("Homework"));
            Family.Load(TEXT("Family"));
        }
        const TSharedRef<SWidget> Content = bMenu ? MainMenu() : InGame();
        ChildSlot
        [
            SNew(SOverlay)
            + SOverlay::Slot()
            [
                SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush(TEXT("WhiteBrush")))
                .BorderBackgroundColor(Night)
                .Visibility(TAttribute<EVisibility>::CreateLambda([this]()
                {
                    const FController* PC=Owner.Get();
                    return bMenu || !PC || PC->Panel!=0 ? EVisibility::HitTestInvisible : EVisibility::Collapsed;
                }))
            ]
            + SOverlay::Slot()
            [
                SNew(SScaleBox).Stretch(EStretch::ScaleToFit)
                [
                    SNew(SBox).WidthOverride(1280.f).HeightOverride(720.f)[Content]
                ]
            ]
        ];
    }

    virtual void Tick(const FGeometry& Geometry, const double Now, const float Delta) override
    {
        SCompoundWidget::Tick(Geometry, Now, Delta);
        const auto Size = Geometry.GetLocalSize();
        bWide = Size.X >= Size.Y * 1.73f;
        const FController* PC = Owner.Get();
        if (!bMenu && PC && PC->Notice != LastNotice)
        {
            LastNotice = PC->Notice;
            NoticeUntil = Now + 6.0;
        }
        bShowNotice = Now < NoticeUntil && !LastNotice.IsEmpty();
        if (!bMenu && PC && PC->Panel == 2 && LadderRows.IsValid() &&
            (!bLoadedLadder || LastLadder != PC->Ladder))
        {
            bLoadedLadder = true;
            LastLadder = PC->Ladder;
            LadderRows->ClearChildren();
            if (LastLadder.IsEmpty())
            {
                LadderRows->AddSlot().AutoHeight().Padding(12)[Label(TEXT("Waiting for the host's standings..."), 15, Chalk)];
            }
            for (int32 Index = 0; Index < LastLadder.Num(); ++Index)
            {
                TArray<FString> Tokens;
                LastLadder[Index].ParseIntoArrayWS(Tokens);
                if (Tokens.Num() != 9)
                {
                    LadderRows->AddSlot().AutoHeight().Padding(10, 6)[Label(LastLadder[Index], 13, Paper)];
                    continue;
                }
                const bool bLocal = Tokens[1].Equals(PC->UserName, ESearchCase::IgnoreCase);
                const FLinearColor Fill = bLocal ? Denim : (Index % 2) ? Night : PanelBlue;
                const FLinearColor TextColor = bLocal ? Mint : (Index < 3) ? Gold : Paper;
                LadderRows->AddSlot().AutoHeight().Padding(0, 1)
                [
                    Box(Fill, FMargin(14, 6),
                        BoardLine(Tokens[0], Tokens[1], Tokens[2], Tokens[4], Tokens[7], TextColor, 14))
                ];
            }
        }
    }

private:
    TWeakObjectPtr<FController> Owner;
    FArt Title, Logo, Life, Page, Door, Bedroom, Homework, Family;
    FButtonStyle Primary, Secondary, Accent;
    TSharedPtr<SEditableTextBox> Account, Password;
    TSharedPtr<SVerticalBox> LadderRows;
    TArray<FString> LastLadder;
    bool bLoadedLadder = false;
    bool bCreate = false;
    bool bMenu = false;
    bool bWide = true;
    FString LastNotice;
    double NoticeUntil = 0;
    bool bShowNotice = false;

    TAttribute<EVisibility> Show(FCondition Fn) const
    {
        return TAttribute<EVisibility>::CreateLambda([Weak = Owner, Fn = MoveTemp(Fn)]()
        {
            const FController* PC = Weak.Get();
            return PC && Fn(*PC) ? EVisibility::Visible : EVisibility::Collapsed;
        });
    }

    TAttribute<bool> Enabled(FCondition Fn) const
    {
        return TAttribute<bool>::CreateLambda([Weak = Owner, Fn = MoveTemp(Fn)]()
        {
            const FController* PC = Weak.Get();
            return PC && Fn(*PC);
        });
    }

    TSharedRef<STextBlock> Read(FReadout Fn, int32 Pt, FLinearColor Tint, float Wrap = 0.f) const
    {
        return SNew(STextBlock).Font(Font(Pt)).ColorAndOpacity(Tint).WrapTextAt(Wrap)
            .Text_Lambda([Weak = Owner, Fn = MoveTemp(Fn)]()
            {
                const FController* PC = Weak.Get();
                return PC ? FText::FromString(Fn(*PC)) : FText::GetEmpty();
            });
    }

    TSharedRef<SWidget> Button(TSharedRef<SWidget> Face, const FButtonStyle& Style, FOnClicked Click,
                               float Height = 48.f, TAttribute<bool> Allowed = true)
    {
        return SNew(SBox).HeightOverride(Height)
        [
            Box(Ink, FMargin(2, 2, 2, 5),
                SNew(SButton).ButtonStyle(&Style).ContentPadding(FMargin(6, 0))
                .HAlign(HAlign_Fill).VAlign(VAlign_Center).IsFocusable(bMenu)
                .IsEnabled(Allowed).OnClicked(Click)[Face])
        ];
    }

    TSharedRef<SWidget> Action(const FString& Caption, const FButtonStyle& Style,
                               TFunction<void(FController&)> Operation, float Height = 48.f,
                               TAttribute<bool> Allowed = true, int32 Pt = 14)
    {
        return Button(SNew(SBox).HAlign(HAlign_Center)
            [
                Label(Caption, Pt, &Style == &Secondary ? Paper : Ink)
            ], Style,
            FOnClicked::CreateLambda([Weak = Owner, Operation = MoveTemp(Operation)]()
            {
                if (FController* PC = Weak.Get()) { Operation(*PC); }
                return FReply::Handled();
            }), Height, Allowed);
    }

    TSharedRef<SWidget> Art()
    {
        if (Title.Texture.IsValid())
        {
            return SNew(SScaleBox).Stretch(EStretch::ScaleToFit)
                [SNew(SImage).Image(&Title.Brush)];
        }
        return SNew(SBox).HAlign(HAlign_Center).VAlign(VAlign_Center)
        [
            SNew(SVerticalBox)
            + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)[Label(TEXT("THE SIMPSONS"), 41, Gold)]
            + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)[Label(TEXT("BART'S NIGHTMARE"), 28, Pink)]
        ];
    }

    void Submit(FController& PC, bool bHost)
    {
        if (PC.bConnecting || !Account.IsValid() || !Password.IsValid()) { return; }
        const FString Name = Account->GetText().ToString().TrimStartAndEnd();
        if (!UDreamAccounts::ValidName(Name))
        {
            PC.Notice = TEXT("Use 3 to 20 letters, digits or underscores. The bot_ prefix is reserved.");
            return;
        }
        FString Secret = Password->GetText().ToString();
        if (Secret.Len() < 8 || Secret.Len() > 128)
        {
            UDreamAccounts::Wipe(Secret);
            PC.Notice = TEXT("Your password needs 8 to 128 characters.");
            return;
        }
        Password->SetText(FText::GetEmpty());
        PC.Connect(bHost, bCreate, Name, Secret);
        UDreamAccounts::Wipe(Secret);
    }

    TSharedRef<SWidget> MainMenu()
    {
        const TAttribute<bool> Idle = Enabled([](const FController& PC){ return !PC.bConnecting; });
        const auto Form = SNew(SVerticalBox)
            + SVerticalBox::Slot().AutoHeight()
            [
                SNew(STextBlock).Font(Font(26)).ColorAndOpacity(Paper)
                .Text_Lambda([this](){ return FText::FromString(bCreate ? TEXT("Create account") : TEXT("Sign in")); })
            ]
            + SVerticalBox::Slot().AutoHeight().Padding(0, 5, 0, 20)
            [
                Label(TEXT("Your progress stays with the host."), 13, Chalk, false)
            ]
            + SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 5)[Label(TEXT("PLAYER NAME"), 12, Gold)]
            + SVerticalBox::Slot().AutoHeight()
            [
                SNew(SBox).HeightOverride(46)
                [
                    SAssignNew(Account, SEditableTextBox).Font(Font(16, false)).IsEnabled(Idle)
                    .Text(FText::FromString(Owner.IsValid() ? Owner->UserName : FString()))
                    .HintText(FText::FromString(TEXT("3 to 20 characters")))
                    .SelectAllTextWhenFocused(true).MaximumLength(20)
                ]
            ]
            + SVerticalBox::Slot().AutoHeight().Padding(0, 16, 0, 5)[Label(TEXT("PASSWORD"), 12, Gold)]
            + SVerticalBox::Slot().AutoHeight()
            [
                SNew(SBox).HeightOverride(46)
                [
                    SAssignNew(Password, SEditableTextBox).Font(Font(16, false)).IsEnabled(Idle)
                    .IsPassword(true).MaximumLength(128).RevertTextOnEscape(false).HintText(FText::FromString(TEXT("At least 8 characters")))
                ]
            ]
            + SVerticalBox::Slot().AutoHeight().Padding(0, 15, 0, 18)
            [
                SNew(SCheckBox).IsEnabled(Idle)
                .IsChecked_Lambda([this](){ return bCreate ? ECheckBoxState::Checked : ECheckBoxState::Unchecked; })
                .OnCheckStateChanged_Lambda([this](ECheckBoxState State)
                {
                    bCreate = State == ECheckBoxState::Checked;
                    if (FController* PC = Owner.Get()) { PC->Notice.Reset(); }
                })
                [SNew(SBox).Padding(FMargin(9, 0))[Label(TEXT("Create a new account on this host"), 13, Paper)]]
            ]
            + SVerticalBox::Slot().AutoHeight()
            [
                Action(TEXT("JOIN GAME"), Primary, [this](FController& PC){ Submit(PC, false); }, 55, Idle, 16)
            ]
            + SVerticalBox::Slot().AutoHeight().Padding(0, 6, 0, 0)
            [
                Action(TEXT("HOST & PLAY"), Accent, [this](FController& PC){ Submit(PC, true); }, 55, Idle, 16)
            ]
            + SVerticalBox::Slot().FillHeight(1).VAlign(VAlign_Center).Padding(0, 8, 0, 0)
            [
                SNew(SScaleBox).Stretch(EStretch::ScaleToFit).StretchDirection(EStretchDirection::DownOnly)
                    .HAlign(HAlign_Left)
                [
                    Read([](const FController& PC) -> FString
                    {
                        if (!PC.Notice.IsEmpty()) { return PC.Notice; }
                        return PC.bConnecting ? TEXT("Connecting to the host...") : TEXT("Use a password unique to this game.");
                    }, 12, Mint, 395)
                ]
            ];

        return SNew(SBox).Padding(FMargin(54, 38))
        [
            SNew(SVerticalBox)
            + SVerticalBox::Slot().AutoHeight()
            [
                SNew(SHorizontalBox)
                + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[Logo.Icon(99, 45)]
                + SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center).Padding(10, 0)
                [
                    Label(Logo.Texture.IsValid() ? TEXT("UE5") : TEXT("THE SIMPSONS UE5"), 18, Gold)
                ]
                + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[Label(TEXT("BART'S NIGHTMARE"), 14, Pink)]
            ]
            + SVerticalBox::Slot().AutoHeight().Padding(0, 10, 0, 22)[Line(Denim)]
            + SVerticalBox::Slot().FillHeight(1)
            [
                SNew(SHorizontalBox)
                + SHorizontalBox::Slot().FillWidth(1).Padding(0, 0, 28, 0)
                [
                    Box(Ink, FMargin(6), Box(PanelBlue, FMargin(5), Box(Ink, FMargin(0), Art())))
                ]
                + SHorizontalBox::Slot().AutoWidth()
                [
                    SNew(SBox).WidthOverride(468)
                    [
                        Box(Ink, FMargin(3, 3, 3, 7), Box(PanelBlue, FMargin(30, 24), Form))
                    ]
                ]
            ]
        ];
    }

    TSharedRef<SWidget> LeftRail()
    {
        const auto Rail = SNew(SVerticalBox)
            + SVerticalBox::Slot().AutoHeight()
            [
                SNew(SHorizontalBox)
                + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[Page.Icon(30, 22)]
                + SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center).Padding(8, 0)[Label(TEXT("HOMEWORK"), 12, Pink)]
            ]
            + SVerticalBox::Slot().AutoHeight().Padding(0, 5, 0, 0)
            [
                Read([](const FController& PC)
                {
                    return FString::Printf(TEXT("%d / 8"), Dream::CountPages(PC.Self.pages));
                }, 29, Gold)
            ]
            + SVerticalBox::Slot().AutoHeight()
            [
                Read([](const FController& PC)
                {
                    return FString::Printf(TEXT("Grade  %s"), UTF8_TO_TCHAR(Dream::Grade(PC.Self)));
                }, 15, Paper)
            ]
            + SVerticalBox::Slot().AutoHeight().Padding(0, 18)[Line(Denim)]
            + SVerticalBox::Slot().AutoHeight()[Label(TEXT("NOW PLAYING"), 11, Mint)]
            + SVerticalBox::Slot().AutoHeight().Padding(0, 5, 0, 8)
            [
                Read([](const FController& PC){ return DreamLevelName(PC.Self.level); }, 16, Paper, 165)
            ]
            + SVerticalBox::Slot().AutoHeight()
            [
                SNew(SBox).HeightOverride(90)
                [
                    SNew(SScaleBox).Stretch(EStretch::ScaleToFit).StretchDirection(EStretchDirection::DownOnly)
                    .HAlign(HAlign_Left).VAlign(VAlign_Top)
                    [
                        Read([](const FController& PC){ return FString(UTF8_TO_TCHAR(Dream::Objective(PC.Self))); }, 12, Chalk, 165)
                    ]
                ]
            ]
            + SVerticalBox::Slot().AutoHeight().Padding(0, 18)[Line(Denim)]
            + SVerticalBox::Slot().AutoHeight()
            [
                SNew(SHorizontalBox)
                + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[Life.Icon(32, 32)]
                + SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center).Padding(8, 0)
                [
                    Read([](const FController& PC)
                    {
                        return FString::Printf(TEXT("HP  %d"), PC.Self.hp);
                    }, 17, Pink)
                ]
            ]
            + SVerticalBox::Slot().AutoHeight().Padding(0, 4)
            [
                Read([](const FController& PC){ return FString::Printf(TEXT("Score  %d"), PC.Self.score); }, 13, Paper)
            ]
            + SVerticalBox::Slot().AutoHeight()
            [
                Read([](const FController& PC){ return FString::Printf(TEXT("Best  %d"), PC.Self.best); }, 12, Chalk)
            ]
            + SVerticalBox::Slot().AutoHeight().Padding(0, 11)
            [
                Read([](const FController& PC){ return FString::Printf(TEXT("%d%% complete"), PC.Self.progress / 10); }, 12, Mint)
            ]
            + SVerticalBox::Slot().AutoHeight()
            [
                Read([](const FController& PC)
                {
                    const Dream::Runner& R = PC.Self;
                    switch (R.level)
                    {
                    case 0: return FString::Printf(TEXT("Seeds   %d"), R.aux);
                    case 1: return FString::Printf(TEXT("Bosses   %d / 5"), R.stage);
                    case 2: return FString::Printf(TEXT("Blocks   %d / 9"), R.stage);
                    case 3: return FString::Printf(TEXT("Kong HP   %d"), R.aux);
                    case 4: return FString::Printf(TEXT("Joes   %d / 6"), R.aux);
                    case 5: case 6: return FString::Printf(TEXT("Eggs   %d"), R.aux);
                    default: return FString::Printf(TEXT("Rooms   %d / 4"), R.stage);
                    }
                }, 12, Paper)
            ]
            + SVerticalBox::Slot().FillHeight(1).VAlign(VAlign_Bottom)
            [
                SNew(SVerticalBox)
                + SVerticalBox::Slot().AutoHeight()[Label(TEXT("MOVE   WASD"), 11, Chalk)]
                + SVerticalBox::Slot().AutoHeight().Padding(0, 4)[Label(TEXT("JUMP   SPACE"), 11, Chalk)]
                + SVerticalBox::Slot().AutoHeight()[Label(TEXT("ACTION   J"), 11, Chalk)]
            ];
        return SNew(SBox).WidthOverride(204)[Box(Night, FMargin(18, 24), Rail)];
    }

    TSharedRef<SWidget> RightRail()
    {
        const auto Rail = SNew(SVerticalBox)
            + SVerticalBox::Slot().AutoHeight()[Label(TEXT("PLAYER"), 12, Pink)]
            + SVerticalBox::Slot().AutoHeight().Padding(0, 5)
            [
                SNew(SBox).HeightOverride(32)
                [
                    SNew(SScaleBox).Stretch(EStretch::ScaleToFit).StretchDirection(EStretchDirection::DownOnly)
                    .HAlign(HAlign_Left)
                    [
                        Read([](const FController& PC){ return PC.UserName; }, 17, Paper)
                    ]
                ]
            ]
            + SVerticalBox::Slot().AutoHeight().Padding(0, 12, 0, 4)
            [
                Read([](const FController& PC){ return FString::Printf(TEXT("%d RP"), PC.Self.rp); }, 18, Gold)
            ]
            + SVerticalBox::Slot().AutoHeight()
            [
                Read([](const FController& PC)
                {
                    return FString::Printf(TEXT("%d W   %d L"), PC.Self.wins, PC.Self.losses);
                }, 12, Chalk, 165)
            ]
            + SVerticalBox::Slot().AutoHeight().Padding(0, 18)[Line(Denim)]
            + SVerticalBox::Slot().AutoHeight()
            [
                Read([](const FController& PC)
                {
                    if (!PC.Opponent.IsEmpty()) { return FString(TEXT("RANKED\nvs ")) + PC.Opponent; }
                    if (PC.bQueued) { return FString(TEXT("Finding a rival...")); }
                    return PC.BotCounts.IsValidIndex(PC.Self.level)
                        ? FString::Printf(TEXT("%d bots here"), PC.BotCounts[PC.Self.level]) : FString();
                }, 13, Mint, 165)
            ]
            + SVerticalBox::Slot().AutoHeight().Padding(0, 10, 0, 0)
            [
                Read([](const FController& PC) -> FString
                {
                    return PC.Opponent.IsEmpty() ? TEXT("") : TEXT("Race to the finish. Use J near your rival. Jump to dodge.");
                }, 12, Chalk, 165)
            ]
            + SVerticalBox::Slot().FillHeight(1).VAlign(VAlign_Center)
            [
                SNew(SScaleBox).Stretch(EStretch::ScaleToFit).StretchDirection(EStretchDirection::DownOnly)
                [
                    Read([this](const FController& PC){ return bShowNotice ? PC.Notice : FString(); }, 12, Gold, 165)
                ]
            ]
            + SVerticalBox::Slot().AutoHeight()
            [
                Action(TEXT("T   MY TOWN"), Primary, [](FController& PC){ PC.GoHome(); }, 45,
                    Enabled([](const FController& PC){ return PC.Opponent.IsEmpty(); }), 13)
            ]
            + SVerticalBox::Slot().AutoHeight().Padding(0, 4, 0, 0)
            [
                Action(TEXT("L   WORLD MAP"), Secondary, [](FController& PC){ PC.TogglePanel(1); }, 43,
                    Enabled([](const FController& PC){ return PC.Opponent.IsEmpty(); }), 13)
            ]
            + SVerticalBox::Slot().AutoHeight().Padding(0, 4, 0, 0)
            [
                Action(TEXT("TAB   LADDER"), Accent, [](FController& PC){ PC.TogglePanel(2); }, 48, Enabled([](const FController& PC){ return PC.Opponent.IsEmpty(); }), 12)
            ]
            + SVerticalBox::Slot().AutoHeight().Padding(0, 4, 0, 0)
            [
                Action(TEXT("LEAVE GAME"), Secondary, [](FController& PC){ PC.Leave(); }, 42, true, 11)
            ];
        return SNew(SBox).WidthOverride(204)[Box(Night, FMargin(18, 24), Rail)];
    }

    TSharedRef<SWidget> Compact()
    {
        return SNew(SVerticalBox)
            + SVerticalBox::Slot().AutoHeight()
            [
                Box(Color(0x0B0D26, .9f), FMargin(15, 6),
                    SNew(SHorizontalBox)
                    + SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center)
                    [
                        Read([](const FController& PC)
                        {
                            return FString::Printf(TEXT("%s     HP %d    Score %d    Pages %d/8    %d RP"),
                                *DreamLevelName(PC.Self.level), PC.Self.hp, PC.Self.score,
                                Dream::CountPages(PC.Self.pages), PC.Self.rp);
                        }, 14, Gold)
                    ]
                    + SHorizontalBox::Slot().AutoWidth()
                    [
                        Action(TEXT("T   TOWN"), Primary, [](FController& PC){ PC.GoHome(); }, 39,
                               Enabled([](const FController& PC){ return PC.Opponent.IsEmpty(); }), 11)
                    ]
                    + SHorizontalBox::Slot().AutoWidth()
                    [
                        Action(TEXT("L   WORLD MAP"), Secondary, [](FController& PC){ PC.TogglePanel(1); }, 39,
                               Enabled([](const FController& PC){ return PC.Opponent.IsEmpty(); }), 11)
                    ]
                    + SHorizontalBox::Slot().AutoWidth()
                    [
                        Action(TEXT("TAB   LADDER"), Accent, [](FController& PC){ PC.TogglePanel(2); }, 39, Enabled([](const FController& PC){ return PC.Opponent.IsEmpty(); }), 11)
                    ]
                    + SHorizontalBox::Slot().AutoWidth()
                    [
                        Action(TEXT("LEAVE"), Secondary, [](FController& PC){ PC.Leave(); }, 39, true, 11)
                    ])
            ]
            + SVerticalBox::Slot().FillHeight(1).VAlign(VAlign_Bottom).HAlign(HAlign_Center)
            [
                Box(Color(0x0B0D26, .88f), FMargin(14, 6),
                    Read([this](const FController& PC)
                    {
                        if (!PC.Opponent.IsEmpty()) { return FString(TEXT("Ranked vs ")) + PC.Opponent + TEXT("    J to slow your rival, Space to dodge"); }
                        if (bShowNotice) { return PC.Notice; }
                        if (PC.bQueued) { return FString(TEXT("Finding a rival...")); }
                        return FString(UTF8_TO_TCHAR(Dream::Objective(PC.Self))) + TEXT("    WASD   Space jump   J action");
                    }, 13, Paper, 1040))
            ];
    }

    TSharedRef<SWidget> LadderTitle()
    {
        return SNew(SHorizontalBox)
            + SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center)[Label(TEXT("Ranked ladder"), 24, Gold)]
            + SHorizontalBox::Slot().AutoWidth().Padding(0, 0, 8, 0)
            [
                SNew(SBox).WidthOverride(174)
                [Action(TEXT("L   WORLD MAP"), Accent, [](FController& PC){ PC.TogglePanel(1); }, 45, true, 12)]
            ]
            + SHorizontalBox::Slot().AutoWidth()
            [
                SNew(SBox).WidthOverride(174)
                [Action(TEXT("ESC   MY TOWN"), Primary, [](FController& PC){ PC.GoHome(); }, 45, true, 12)]
            ];
    }

    TSharedRef<SWidget> BoardLine(const FString& Rank, const FString& Name, const FString& RP,
                                 const FString& Wins, const FString& Losses, FLinearColor Tint, int32 Pt) const
    {
        const auto Cell = [Tint, Pt](const FString& Value, float Width) -> TSharedRef<SWidget>
        {
            return SNew(SBox).WidthOverride(Width).HeightOverride(25)
            [
                SNew(SScaleBox).Stretch(EStretch::ScaleToFit).StretchDirection(EStretchDirection::DownOnly)
                    .HAlign(HAlign_Left)[Label(Value, Pt, Tint)]
            ];
        };
        return SNew(SHorizontalBox)
            + SHorizontalBox::Slot().AutoWidth()[Cell(Rank, 83)]
            + SHorizontalBox::Slot().AutoWidth()[Cell(Name, 285)]
            + SHorizontalBox::Slot().AutoWidth()[Cell(RP, 134)]
            + SHorizontalBox::Slot().AutoWidth()[Cell(Wins, 111)]
            + SHorizontalBox::Slot().AutoWidth()[Cell(Losses, 108)];
    }

    TSharedRef<SWidget> RankedPanel()
    {
        return SNew(SBox).WidthOverride(860).HeightOverride(630)
        [
            Box(Ink, FMargin(5), Box(PanelBlue, FMargin(27, 24),
                SNew(SVerticalBox)
                + SVerticalBox::Slot().AutoHeight()[LadderTitle()]
                + SVerticalBox::Slot().AutoHeight().Padding(0, 9, 0, 8)
                [
                    Label(TEXT("Earn RP in races and town invasions. You can manage your town while you wait."), 14, Chalk, false)
                ]
                + SVerticalBox::Slot().AutoHeight().Padding(0, 3, 0, 12)
                [
                    Read([](const FController& PC)
                    {
                        return FString::Printf(TEXT("%s     %d RP      %d wins     %d losses"),
                            *PC.UserName, PC.Self.rp, PC.Self.wins, PC.Self.losses);
                    }, 14, Mint)
                ]
                + SVerticalBox::Slot().AutoHeight()
                [
                    Box(Night, FMargin(18, 4), BoardLine(TEXT("RANK"), TEXT("PLAYER"), TEXT("RP"),
                        TEXT("WINS"), TEXT("LOSSES"), Chalk, 11))
                ]
                + SVerticalBox::Slot().FillHeight(1)
                [
                    Box(Ink, FMargin(4),
                        SNew(SScrollBox)
                        + SScrollBox::Slot()[SAssignNew(LadderRows, SVerticalBox)])
                ]
                + SVerticalBox::Slot().AutoHeight().Padding(0, 15, 0, 0)
                [
                    SNew(SHorizontalBox)
                    + SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center).Padding(0, 0, 10, 0)
                    [
                        Read([](const FController& PC) -> FString
                        {
                            if (!PC.Opponent.IsEmpty()) { return FString(TEXT("Playing against ")) + PC.Opponent; }
                            return PC.bQueued ? FString(TEXT("Finding a rival...")) : PC.Notice.Left(68);
                        }, 12, Chalk, 378)
                    ]
                    + SHorizontalBox::Slot().AutoWidth()
                    [
                        SNew(SBox).WidthOverride(134)
                        [
                            Action(TEXT("REFRESH"), Secondary, [](FController& PC){ PC.RefreshLadder(); }, 49, true, 12)
                        ]
                    ]
                    + SHorizontalBox::Slot().AutoWidth().Padding(6, 0, 0, 0)
                    [
                        SNew(SBox).WidthOverride(251)
                        [
                            Button(SNew(SBox).HAlign(HAlign_Center)
                                [
                                    Read([](const FController& PC) -> FString
                                    {
                                        if (!PC.Opponent.IsEmpty()) { return TEXT("IN BATTLE"); }
                                        return PC.bQueued ? TEXT("CANCEL SEARCH") : TEXT("FIND A RIVAL");
                                    }, 13, Ink)
                                ], Primary, FOnClicked::CreateLambda([Weak = Owner]()
                                {
                                    if (FController* PC = Weak.Get()) { PC->QueueBattle(); }
                                    return FReply::Handled();
                                }), 49, Enabled([](const FController& PC){ return PC.Opponent.IsEmpty(); }))
                        ]
                    ]
                ]))
        ];
    }

    TSharedRef<SWidget> DoorPrompt()
    {
        return SNew(SBox).WidthOverride(692)
        [
            Box(Ink, FMargin(4), Box(PanelBlue, FMargin(22, 18),
                SNew(SVerticalBox)
                + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
                [Label(TEXT("Choose a door"), 20, Gold)]
                + SVerticalBox::Slot().AutoHeight().Padding(0, 15, 0, 0)
                [
                    SNew(SHorizontalBox)
                    + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[Door.Icon(31, 72)]
                    + SHorizontalBox::Slot().FillWidth(1).Padding(8, 2, 2, 2)
                    [
                        Box(Night, FMargin(12), Read([](const FController& PC)
                        {
                            return FString(TEXT("LEFT  /  A\n")) + DreamLevelName(PC.Self.doorLeft);
                        }, 14, Mint, 235))
                    ]
                    + SHorizontalBox::Slot().FillWidth(1).Padding(2)
                    [
                        Box(Night, FMargin(12), Read([](const FController& PC)
                        {
                            return FString(TEXT("RIGHT  /  D\n")) + DreamLevelName(PC.Self.doorRight);
                        }, 14, Pink, 235))
                    ]
                    + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(6, 0, 0, 0)
                    [Door.Icon(31, 72)]
                ]))
        ];
    }

    TSharedRef<SWidget> Result()
    {
        return Box(Ink, FMargin(5), Box(PanelBlue, FMargin(28, 22),
            SNew(SVerticalBox)
            + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0, 0, 0, 16)
            [
                SNew(SOverlay)
                + SOverlay::Slot()
                [
                    SNew(SBox).Visibility(Show([](const FController& PC){ return PC.Self.outcome < 0; }))
                    [Bedroom.Icon(384, 336)]
                ]
                + SOverlay::Slot()
                [
                    SNew(SBox).Visibility(Show([](const FController& PC)
                    {
                        return PC.Self.outcome > 0 && Dream::CountPages(PC.Self.pages) < 8;
                    }))[Homework.Icon(384, 336)]
                ]
                + SOverlay::Slot()
                [
                    SNew(SBox).Visibility(Show([](const FController& PC)
                    {
                        return PC.Self.outcome > 0 && Dream::CountPages(PC.Self.pages) == 8;
                    }))[Family.Icon(384, 336)]
                ]
            ]
            + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
            [
                Read([](const FController& PC) -> FString
                {
                    if (PC.Self.outcome < 0) { return TEXT("Try again!"); }
                    return Dream::CountPages(PC.Self.pages) == 8 ? TEXT("Homework complete!") : TEXT("Page recovered!");
                }, 26, Gold)
            ]
            + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0, 8, 0, 16)
            [
                Read([](const FController& PC)
                {
                    return FString::Printf(TEXT("Score   %d      Grade   %s"), PC.Self.score, UTF8_TO_TCHAR(Dream::Grade(PC.Self)));
                }, 16, Paper)
            ]
            + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
            [
                SNew(SHorizontalBox)
                + SHorizontalBox::Slot().AutoWidth()
                [
                    SNew(SBox).WidthOverride(131)
                    [Action(TEXT("R   RETRY"),Secondary,[](FController& PC){ PC.SelectLevel(PC.Self.level); },46,
                        Enabled([](const FController& PC)
                        {
                            const int32 Level=PC.Self.level;
                            return !PC.bTravelPending && (PC.bReplayAllowed || !Level || !(PC.Self.pages & (1<<(Level-1))));
                        }),12)]
                ]
                + SHorizontalBox::Slot().AutoWidth().Padding(6,0)
                [
                    SNew(SBox).WidthOverride(159)
                    [Action(TEXT("L   WORLD MAP"),Accent,[](FController& PC){ PC.TogglePanel(1); },46,true,12)]
                ]
                + SHorizontalBox::Slot().AutoWidth()
                [
                    SNew(SBox).WidthOverride(171)
                    [Action(TEXT("ENTER   MY TOWN"),Primary,[](FController& PC){ PC.GoHome(); },46,true,12)]
                ]
            ]
            + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0,9,0,0)
            [
                Read([](const FController& PC) -> FString
                {
                    if (PC.ReturnDelay==0) return TEXT("Choose where to go next.");
                    return FString::Printf(TEXT("Returning to Springfield in %d s"), FMath::Max(0,FMath::CeilToInt(float(PC.ReturnDelay)-PC.ResultSeconds)));
                },12,Mint)
            ]));
    }

    TSharedRef<SWidget> InGame()
    {
        return SNew(SOverlay)
            + SOverlay::Slot()
            [
                SNew(SHorizontalBox).Visibility(Show([this](const FController& PC){ return PC.bReady && !PC.bShowRaid && PC.Panel==0 && bWide; }))
                + SHorizontalBox::Slot().AutoWidth()[LeftRail()]
                + SHorizontalBox::Slot().FillWidth(1)[SNullWidget::NullWidget]
                + SHorizontalBox::Slot().AutoWidth()[RightRail()]
            ]
            + SOverlay::Slot()
            [
                SNew(SBox).Visibility(Show([this](const FController& PC){ return PC.bReady && !PC.bShowRaid && PC.Panel==0 && !bWide; }))[Compact()]
            ]
            + SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)
            [
                SNew(SBox).Visibility(Show([](const FController& PC)
                {
                    return PC.bReady && !PC.bShowRaid && PC.Panel == 0 && PC.Self.doorLeft != 0 && !PC.Self.outcome;
                }))[DoorPrompt()]
            ]
            + SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)
            [
                SNew(SBox).Visibility(Show([](const FController& PC)
                {
                    return PC.bReady && !PC.bShowRaid && PC.Panel == 0 && PC.Self.outcome && PC.Opponent.IsEmpty();
                }))[Result()]
            ]
            + SOverlay::Slot()
            [
                SNew(SBox).Visibility(Show([](const FController& PC){ return PC.bReady && !PC.bShowRaid && PC.Panel == 2; }))
                [
                    Box(Color(0x070A20, .78f), FMargin(0), SNullWidget::NullWidget)
                ]
            ]
            + SOverlay::Slot()
            [
                SNew(SBox).Visibility(Show([](const FController& PC){ return PC.bReady && !PC.bShowRaid && PC.Panel == 1; }))
                [MakeWorldMapUI(Owner.Get())]
            ]
            + SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)
            [
                SNew(SBox).Visibility(Show([](const FController& PC){ return PC.bReady && !PC.bShowRaid && PC.Panel == 2; }))[RankedPanel()]
            ]
            + SOverlay::Slot()
            [
                SNew(SBox).Visibility(Show([](const FController& PC){ return PC.bReady && !PC.bShowPlanet && !PC.bShowRaid && PC.Panel==5; }))
                [MakeTownUI(Owner.Get())]
            ]
            + SOverlay::Slot()
            [
                SNew(SBox).Visibility(Show([](const FController& PC)
                { return PC.bReady && PC.bShowPlanet && !PC.bShowRaid; }))
                [MakePlanetUI(Owner.Get())]
            ]
            + SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Top).Padding(0,4,0,0)
            [
                SNew(SBox).WidthOverride(258).Visibility(Show([](const FController& PC)
                {
                    return PC.bReady && (PC.Panel!=5 || PC.bShowPlanet) && !PC.bShowRaid && PC.bRaidDefender && DreamRaid::Active(PC.Raid);
                }))
                [Action(TEXT("V   WATCH TOWN DEFENCE"),Secondary,[](FController& PC){ PC.WatchRaid(); },35,true,11)]
            ]
            + SOverlay::Slot()
            [
                SNew(SBox).Visibility(Show([](const FController& PC){ return PC.bReady && PC.bShowRaid; }))
                [MakeRaidUI(Owner.Get())]
            ]
            + SOverlay::Slot()
            [
                SNew(SBox).Visibility(Show([](const FController& PC){ return !PC.bReady; }))
                [
                    Box(Night, FMargin(24),
                        SNew(SBox).HAlign(HAlign_Center).VAlign(VAlign_Center)
                        [
                            SNew(SVerticalBox)
                            + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)[Label(TEXT("Signing in..."), 30, Gold)]
                            + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0, 12, 0, 18)
                            [
                                Read([](const FController& PC){ return PC.Notice; }, 16, Paper, 610)
                            ]
                            + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
                            [
                                SNew(SBox).WidthOverride(202)[Action(TEXT("BACK TO MENU"), Secondary, [](FController& PC){ PC.Leave(); })]
                            ]
                        ])
                ]
            ];
    }
};
}

TSharedRef<SWidget> MakeDreamUI(ADreamController* PC, bool bMenu)
{
    return SNew(DreamSlate::SDreamOverlay, PC, bMenu);
}
