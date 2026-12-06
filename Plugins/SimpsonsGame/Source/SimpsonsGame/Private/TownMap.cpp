#include "TownMap.h"

#include "DreamTown.h"
#include "TownArt.h"
#include "TownFootprints.h"
#include "Engine/Texture2D.h"
#include "Input/Events.h"
#include "Input/Reply.h"
#include "InputCoreTypes.h"
#include "Layout/Geometry.h"
#include "Math/TransformCalculus2D.h"
#include "Rendering/DrawElements.h"
#include "Rendering/DrawElementTypes.h"
#include "Styling/CoreStyle.h"
#include "Styling/SlateBrush.h"
#include "UObject/StrongObjectPtrTemplates.h"
#include "UObject/UObjectGlobals.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScaleBox.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/SLeafWidget.h"

namespace SpringfieldBoard
{
constexpr float Width = 820.f, Height = 560.f;
constexpr float DX = 75.f, DY = 40.f, Apex = 152.f;
constexpr float Radius = DX * 5.f;
constexpr float Pitch = DY / DX;
constexpr int32 Lots = 25;
using V = FVector2f;

static V Project(float Column, float Row)
{
    return V(Width * .5f + (Column - Row) * DX, Apex + (Column + Row) * DY);
}

static V Centre(int32 Plot)
{
    return Project(float(Plot % 5), float(Plot / 5));
}

static bool InBounds(int32 Plot) { return Plot >= 0 && Plot < Lots; }

static FLinearColor TownColour(uint32 Hex, float Alpha = 1.f)
{
    FLinearColor Result = FLinearColor::FromSRGBColor(FColor(uint8(Hex >> 16), uint8(Hex >> 8), uint8(Hex)));
    Result.A = Alpha;
    return Result;
}

// Slate brushes do not keep their UObjects alive. The map and the catalogue own
// references to the same art set. When the viewport goes away it can be collected.
static TSharedRef<FTownArt> SharedArt()
{
    static TWeakPtr<FTownArt> Cached;
    TSharedPtr<FTownArt> Art = Cached.Pin();
    if (!Art.IsValid())
    {
        Art = MakeShared<FTownArt>();
        Art->Load();
        Cached = Art;
    }
    return Art.ToSharedRef();
}

class STownBuildingIcon final : public SCompoundWidget
{
public:
    SLATE_BEGIN_ARGS(STownBuildingIcon) {}
    SLATE_END_ARGS()

    void Construct(const FArguments&, int32 Kind, float Size)
    {
        Art = SharedArt();
        Image = Kind >= 1 && Kind <= 9 ? Art->Building(Kind) : nullptr;
        ChildSlot
        [
            SNew(SBox).WidthOverride(Size).HeightOverride(Size)
            [
                SNew(SScaleBox).Stretch(EStretch::ScaleToFit)
                [
                    SNew(SImage).Image(Image)
                ]
            ]
        ];
    }
private:
    TSharedPtr<FTownArt> Art;
    const FSlateBrush* Image = nullptr;
};

struct FSprite
{
    TStrongObjectPtr<UTexture2D> Texture;
    FSlateBrush Brush, Mirrored;
    void Load(const FString& Name)
    {
        const FString Path = FString::Printf(TEXT("/Game/Simpsons/Art/%s.%s"), *Name, *Name);
        Texture.Reset(LoadObject<UTexture2D>(nullptr, *Path, nullptr, LOAD_NoWarn));
        if (!Texture.IsValid()) return;
        Brush.SetResourceObject(Texture.Get());
        Brush.SetImageSize(V(float(Texture->GetSizeX()), float(Texture->GetSizeY())));
        Brush.DrawAs = ESlateBrushDrawType::Image;
        Mirrored = Brush;
        Mirrored.Mirroring = ESlateBrushMirrorType::Horizontal;
    }
    const FSlateBrush* Get(bool bFlip = false) const { return Texture.IsValid() ? (bFlip ? &Mirrored : &Brush) : nullptr; }
};

struct FBindings
{
    TFunction<const DreamTown::Town*()> Read;
    TFunction<int32()> Selection;
    TFunction<void(int32)> Select;
    TFunction<bool()> Visiting;
};

// Camera coordinates are expressed in the fixed 820 x 560 map. The geometry
// already includes the parent viewport and DPI transforms. Never apply them twice.
struct FView
{
    float Zoom = 1.f;
    V Pan = V(0, 0);

    V ToWorld(V P) const { return (P - Pan) / Zoom; }
    void ClampPan()
    {
        Pan.X = FMath::Clamp(Pan.X, (1.f - Zoom) * Width, 0.f);
        Pan.Y = FMath::Clamp(Pan.Y, (1.f - Zoom) * Height, 0.f);
    }

    static V Fit(const FGeometry& Geo)
    {
        const auto Size = Geo.GetLocalSize();
        return V(FMath::Max(.001f, float(Size.X) / Width), FMath::Max(.001f, float(Size.Y) / Height));
    }

    static V LocalPoint(const FGeometry& Geo, const FPointerEvent& Event)
    {
        const auto Local = Geo.AbsoluteToLocal(Event.GetScreenSpacePosition());
        const V Ratio = Fit(Geo);
        return V(float(Local.X) / Ratio.X, float(Local.Y) / Ratio.Y);
    }
};

struct FPaintBoard
{
    const FGeometry& Geo;
    FSlateWindowElementList& Output;
    int32 Base;
    V Ratio;
    V Shift;
    const FSlateBrush* White;

    FPaintBoard(const FGeometry& G, FSlateWindowElementList& Out, int32 Layer, const FView& View)
        : Geo(G), Output(Out), Base(Layer), Ratio(FView::Fit(G) * View.Zoom),
          Shift(FView::Fit(G) * View.Pan), White(FCoreStyle::Get().GetBrush(TEXT("WhiteBrush"))) {}

    V At(V P) const { return Shift + P * Ratio; }

    void Image(int32 Layer, const FSlateBrush* Brush, V P, V Size, FLinearColor Tint = FLinearColor::White) const
    {
        if (!Brush || Size.X <= 0 || Size.Y <= 0) return;
        const V Top = At(P);
        const V Extent = Size * Ratio;
        const auto Local = Geo.GetLocalSize();
        if (Top.X > Local.X || Top.Y > Local.Y || Top.X + Extent.X < 0.f || Top.Y + Extent.Y < 0.f) return;
        FSlateDrawElement::MakeBox(Output, Base + Layer, Geo.ToPaintGeometry(Extent, FSlateLayoutTransform(Top)),
            Brush, ESlateDrawEffect::NoPixelSnapping, Tint);
    }

    void Building(int32 Layer, const FSlateBrush* Brush, V C, int32 Kind) const
    {
        const auto B = TownFootprints::Place(Kind, DX, DY);
        const V TopLeft = At(C + V(B.X, B.Y));
        const V Extent = V(B.W, B.H) * Ratio;
        // The same corner pivot and anisotropic ratio are used by the lot
        // diamonds. Zoom and DPI therefore cannot shift the building's base.
        const float K = B.Shear * Ratio.Y / Ratio.X;
        const FSlateRenderTransform Matrix(FMatrix2x2f(1.f, K, 0.f, 1.f), V(0.f, 0.f));
        const auto Paint = Geo.ToPaintGeometry(Extent, FSlateLayoutTransform(TopLeft), Matrix, V(0.f, 0.f));
        FSlateDrawElement::MakeBox(Output, Base + Layer, Paint, Brush, ESlateDrawEffect::NoPixelSnapping, FLinearColor::White);
    }

    void Rect(int32 Layer, V P, V Size, FLinearColor Color) const { Image(Layer, White, P, Size, Color); }

    void Diamond(int32 Layer, V P, float Half, FLinearColor Color, float Slope = Pitch) const
    {
        // A unit square becomes the four exact points of an isometric lot.
        // Basis vectors (1,k) and (-1,k) point across the two street axes.
        const float K = Slope * Ratio.Y / Ratio.X;
        const float Side = Half * Ratio.X;
        const V Top = At(P - V(0.f, Half * Slope));
        const FSlateRenderTransform Matrix(FMatrix2x2f(1.f, K, -1.f, K), V(0.f, 0.f));
        const auto Paint = Geo.ToPaintGeometry(V(Side, Side), FSlateLayoutTransform(Top), Matrix, V(0.f, 0.f));
        FSlateDrawElement::MakeBox(Output, Base + Layer, Paint, White, ESlateDrawEffect::NoPixelSnapping, Color);
    }

    void Line(int32 Layer, V A, V B, FLinearColor Color, float Thickness = 1.5f) const
    {
        FSlateDrawElement::MakeLines(Output, Base + Layer, Geo.ToPaintGeometry(), TArray<V>{ At(A), At(B) },
            ESlateDrawEffect::None, Color, true, Thickness * Ratio.X);
    }

    void Outline(int32 Layer, V P, float Half, FLinearColor Color, float Thickness) const
    {
        const V A(0, Half * Pitch), B(Half, 0);
        TArray<V> Points = { At(P - A), At(P + B), At(P + A), At(P - B), At(P - A) };
        FSlateDrawElement::MakeLines(Output, Base + Layer, Geo.ToPaintGeometry(), MoveTemp(Points),
            ESlateDrawEffect::None, Color, true, Thickness * Ratio.X);
    }

    void Text(int32 Layer, V P, const FString& Value, int32 Size, FLinearColor Color) const
    {
        const auto Bounds = Geo.ToPaintGeometry(V(350.f, 26.f), FSlateLayoutTransform(FMath::Min(Ratio.X, Ratio.Y), At(P)));
        FSlateDrawElement::MakeText(Output, Base + Layer, Bounds, Value,
            FCoreStyle::GetDefaultFontStyle(TEXT("Bold"), Size), ESlateDrawEffect::None, Color);
    }

    static V SizeOf(const FSlateBrush* Brush, float MaxX, float MaxY)
    {
        if (!Brush) return V(0, 0);
        const auto BrushSize = Brush->GetImageSize();
        const V Natural(FMath::Max(1.f, float(BrushSize.X)), FMath::Max(1.f, float(BrushSize.Y)));
        return Natural * FMath::Min(MaxX / Natural.X, MaxY / Natural.Y);
    }

    void Grounded(int32 Layer, const FSlateBrush* Brush, V Feet, float MaxX, float MaxY) const
    {
        const V Size = SizeOf(Brush, MaxX, MaxY);
        Image(Layer, Brush, Feet - V(Size.X * .5f, Size.Y), Size);
    }
};

class STownMap final : public SLeafWidget
{
public:
    SLATE_BEGIN_ARGS(STownMap) {}
    SLATE_END_ARGS()

    void Construct(const FArguments&, FBindings Links)
    {
        Bind = MoveTemp(Links);
        Art = SharedArt();
        for (int32 I = 0; I < 8; ++I) Bart[I].Load(FString::Printf(TEXT("BartRun%d"), I));
        Lisa.Load(TEXT("FairyLisa"));
        Germ.Load(TEXT("Germ"));
        Mailbox.Load(TEXT("Mailbox"));
        Balloon.Load(TEXT("Airship"));
        SetClipping(EWidgetClipping::ClipToBounds);
        ForceVolatile(true);
        SetCursor(TOptional<EMouseCursor::Type>(EMouseCursor::Hand));
    }

    virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(Width, Height); }

    virtual void Tick(const FGeometry& Geometry, const double Now, const float Delta) override
    {
        SLeafWidget::Tick(Geometry, Now, Delta);
        Clock += FMath::Min(.1f, Delta);
    }

    virtual FReply OnMouseMove(const FGeometry& Geometry, const FPointerEvent& Event) override
    {
        const V Pointer = FView::LocalPoint(Geometry, Event);
        if (HasMouseCapture() && Event.IsMouseButtonDown(EKeys::RightMouseButton))
        {
            View.Pan += Pointer - LastDrag;
            View.ClampPan();
            LastDrag = Pointer;
            Hover = -1;
        }
        else Hover = Hit(View.ToWorld(Pointer));
        return FReply::Handled();
    }

    virtual FReply OnMouseWheel(const FGeometry& Geometry, const FPointerEvent& Event) override
    {
        const V Pointer = FView::LocalPoint(Geometry, Event);
        const V Before = View.ToWorld(Pointer);
        View.Zoom = FMath::Clamp(View.Zoom + Event.GetWheelDelta() * .16f, 1.f, 1.96f);
        View.Pan = Pointer - Before * View.Zoom;
        View.ClampPan();
        Hover = Hit(View.ToWorld(Pointer));
        return FReply::Handled();
    }

    virtual FReply OnMouseButtonDown(const FGeometry& Geometry, const FPointerEvent& Event) override
    {
        const V Pointer = FView::LocalPoint(Geometry, Event);
        if (Event.GetEffectingButton() == EKeys::RightMouseButton)
        {
            LastDrag = Pointer;
            return FReply::Handled().CaptureMouse(SharedThis(this));
        }
        if (Event.GetEffectingButton() == EKeys::MiddleMouseButton)
        {
            View = FView{};
            Hover = Hit(Pointer);
            return FReply::Handled();
        }
        if (Event.GetEffectingButton() != EKeys::LeftMouseButton) return FReply::Unhandled();
        const int32 Plot = Hit(View.ToWorld(Pointer));
        if (InBounds(Plot) && Bind.Select) Bind.Select(Plot);
        return FReply::Handled();
    }

    virtual FReply OnMouseButtonUp(const FGeometry&, const FPointerEvent& Event) override
    {
        if (Event.GetEffectingButton() == EKeys::RightMouseButton && HasMouseCapture())
            return FReply::Handled().ReleaseMouseCapture();
        return FReply::Unhandled();
    }

    virtual void OnMouseLeave(const FPointerEvent& Event) override
    {
        Hover = -1;
        SLeafWidget::OnMouseLeave(Event);
    }

private:
    FBindings Bind;
    FView View;
    V LastDrag = V(0.f, 0.f);
    TSharedPtr<FTownArt> Art;
    FSprite Bart[8], Lisa, Germ, Mailbox, Balloon;
    float Clock = 0.f;
    int32 Hover = -1;

    int32 Hit(V P) const
    {
        const DreamTown::Town* Town = Bind.Read ? Bind.Read() : nullptr;
        if (!Town) return -1;
        const float U = (P.X - Width * .5f) / DX;
        const float T = (P.Y - Apex) / DY;
        const int32 Column = FMath::FloorToInt((T + U + 1.f) * .5f);
        const int32 Row = FMath::FloorToInt((T - U + 1.f) * .5f);
        const int32 Cell = Row >= 0 && Column >= 0 && Row < 5 && Column < 5 ? Row * 5 + Column : -1;
        // Every plot has an unambiguous central target, even when the next
        // street has a tall roof. Outside it, prefer the frontmost visible roof.
        if (InBounds(Cell))
        {
            const V D = P - Centre(Cell);
            if (FMath::Abs(D.X) / DX + FMath::Abs(D.Y) / DY < .57f) return Cell;
        }
        for (int32 Depth = 8; Depth >= 0; --Depth)
        {
            for (int32 C = FMath::Max(0, Depth - 4); C <= FMath::Min(4, Depth); ++C)
            {
                const int32 Plot = (Depth - C) * 5 + C;
                if (!Town->kind[Plot]) continue;
                const V Relative = P - Centre(Plot);
                if (TownFootprints::Contains(Town->kind[Plot], DX, DY, Relative.X, Relative.Y)) return Plot;
            }
        }
        return Cell;
    }

    void Streets(const FPaintBoard& P) const
    {
        P.Image(0, Art->Backdrop(), V(0, 0), V(Width, Height));
        const float Flight = FMath::Fmod(Clock * 7.f + 154.f, Width + 100.f) - 50.f;
        P.Grounded(1, Balloon.Get(), V(Flight, 56.f + FMath::Sin(Clock * .74f) * 5.f), 38, 46);
        const V Middle = Centre(12);
        P.Diamond(1, Middle + V(0, 5), Radius + 19, TownColour(0x244A29, .58f));
        P.Diamond(1, Middle, Radius + 18, TownColour(0x263548));
        P.Diamond(1, Middle, Radius + 15, TownColour(0xFBF4DB));
        P.Diamond(1, Middle, Radius + 9, TownColour(0x677183));
        P.Outline(2, Middle, Radius + 6, TownColour(0x38475D), 1.4f);

        // Centre markings line up with the internal grid and the service loop.
        for (int32 Street = 0; Street <= 5; ++Street)
        {
            const float Axis = float(Street) - .5f;
            for (int32 Section = 0; Section < 5; ++Section)
            {
                for (int32 Dash = 0; Dash < 3; ++Dash)
                {
                    const float Start = float(Section) - .36f + float(Dash) * .28f;
                    const auto Colour = TownColour(0xFFE8A1);
                    P.Line(2, Project(Axis, Start), Project(Axis, Start + .14f), Colour, 1.35f);
                    P.Line(2, Project(Start, Axis), Project(Start + .14f, Axis), Colour, 1.35f);
                }
            }
        }
        for (int32 Plot = 0; Plot < Lots; ++Plot)
        {
            const V C = Centre(Plot);
            const bool bSunny = (Plot % 2 == 0);
            P.Diamond(3, C + V(0, 2), 67, TownColour(0x293949));
            P.Diamond(3, C, 66.5f, TownColour(0xEFEDDB));
            P.Diamond(3, C, 60.f, TownColour(0x4D842D));
            P.Diamond(3, C, 58.f, TownColour(bSunny ? 0x8BDC49 : 0x79CD3C));
            // Small verge details break up the empty blocks without hiding the placement area.
            const V Spot = C + V(Plot % 3 == 0 ? -29.f : 28.f, -2.f + float((Plot * 13) % 11));
            P.Line(4, Spot - V(3, 2), Spot, TownColour(0x458C36), 1.6f);
            P.Line(4, Spot, Spot + V(2, -4), TownColour(0x458C36), 1.6f);
            if (Plot % 3 == 0)
            {
                P.Diamond(4, Spot + V(3, -5), 3.25f, TownColour(0xFFFECD), .8f);
                P.Diamond(4, Spot + V(3, -5), 1.55f, TownColour(0xF9A31B), .8f);
            }
        }
        for (int32 I = 0; I < 3; ++I)
        {
            const V C = Project(4.82f, .25f + 1.44f * float(I));
            P.Diamond(4, C, 8, TownColour(0x284A2F, .5f), .36f);
            P.Grounded(5, Mailbox.Get(), C, 11, 23);
        }
    }

    void Highlight(const FPaintBoard& P, int32 Plot, bool bSelected, bool bRival) const
    {
        if (!InBounds(Plot)) return;
        const V C = Centre(Plot);
        const auto Colour = TownColour(!bSelected ? 0xF9FFF6 : bRival ? 0xFF7C9C : 0xFFDC38);
        P.Diamond(5, C, 61.f, FLinearColor(Colour.R, Colour.G, Colour.B, .21f));
        P.Outline(5, C, 65.f, TownColour(0x17223B), bSelected ? 6.f : 4.f);
        P.Outline(6, C, 65.f, Colour, bSelected ? 3.6f : 2.f);
    }

    void Block(const FPaintBoard& P, const DreamTown::Town& T, int32 Plot, int32 Depth, bool bRival, int32 Selected) const
    {
        const int32 Kind = T.kind[Plot];
        const V C = Centre(Plot);
        const int32 Layer = 7 + 5 * Depth;
        if (Kind == 0)
        {
            if (bRival) return;
            const bool bBright = Hover == Plot || Selected == Plot;
            const float Opacity = bBright ? 1.f : .52f;
            const V Point = C;
            if (bBright) P.Diamond(Layer, Point + V(0, 1), 18.f, TownColour(0x347539, .65f), .7f);
            P.Rect(Layer + 1, Point - V(1.65f, 6.f), V(3.3f, 12), TownColour(0xFCFFEB, Opacity));
            P.Rect(Layer + 1, Point - V(6.f, 1.65f), V(12, 3.3f), TownColour(0xFCFFEB, Opacity));
            return;
        }
        if (Kind < 1 || Kind > 9) return;
        // Selection animates the pointer only. The contact shadow, grass,
        // painted base and mouse targets share a fixed centre and street axes.
        P.Diamond(Layer, C, 56.f, TownColour(0x254826, .34f));
        const FSlateBrush* Image = Art->Building(Kind);
        if (Image)
        {
            P.Building(Layer + 1, Image, C, Kind);
        }
        else
        {
            // A missing texture must not make an occupied plot indistinguishable from a vacant one.
            P.Rect(Layer + 1, C - V(22, 25), V(44, 32), TownColour(0x222955));
            P.Text(Layer + 2, C - V(16, 21), FString::Printf(TEXT("#%d"), Kind), 12, TownColour(0xFFDC38));
        }
        const V Badge = C + V(17, -5);
        const bool bHQ = Kind == 1;
        P.Rect(Layer + 2, Badge, V(17, 16), TownColour(0x121932));
        P.Rect(Layer + 2, Badge + V(1, 1), V(15, 14), TownColour(bHQ ? 0xFFDB28 : 0x253762));
        P.Text(Layer + 3, Badge + V(4, -1), FString::FromInt(T.level[Plot]), 10, TownColour(bHQ ? 0x101535 : 0xFFFBE4));
        if (!bRival)
        {
            for (int32 Role = 0; Role < 3; ++Role)
            {
                if (T.training[Role] <= 0 || DreamTown::Required(Role) != Kind) continue;
                const float Progress = 1.f - FMath::Clamp(float(T.training[Role]) /
                    float(FMath::Max(1, DreamTown::TrainTime(T, Role))), 0.f, 1.f);
                P.Rect(Layer + 2, C + V(-18, 12), V(35, 6), TownColour(0x0B0D26));
                P.Rect(Layer + 3, C + V(-17, 13), V(33.f * Progress, 4), TownColour(0x78F3D1));
            }
        }
    }

    void Residents(const FPaintBoard& P, const DreamTown::Town& T) const
    {
        // These walkers use existing ROM sprites. Positions are local decoration.
        // The authoritative crew totals are never modified by animation.
        for (int32 I = 0; I < 5; ++I)
        {
            const int32 Role = I % 3;
            if (T.crew[Role] < (I / 3) + 1) continue;
            const float Offset = float(I) * 1.72f;
            const float Travel = FMath::Fmod(Clock * (.31f + .025f * I) + Offset, 9.6f);
            const float Along = -.4f + (Travel > 4.8f ? 9.6f - Travel : Travel);
            const float Lane = float((I * 3 + 1) % 5) + .5f;
            const bool bAcross = (I % 2 == 0);
            const V C = bAcross ? Project(Along, Lane) : Project(Lane, Along);
            const int32 Depth = FMath::Clamp(FMath::FloorToInt(Along + Lane), 0, 8);
            const int32 Layer = 7 + 5 * Depth + 4;
            const int32 Frame = FMath::FloorToInt(Clock * 9.f + 2.f * I) % 8;
            const float Bounce = FMath::Sin(Clock * 4.7f + Offset);
            const bool bLeft = bAcross ? Travel > 4.8f : Travel <= 4.8f;
            const FSlateBrush* Brush = Role == 0 ? Bart[Frame].Get(bLeft) : Role == 1 ? Lisa.Get(bLeft) : Germ.Get(bLeft);
            const float HeightAbove = Role == 0 ? 0.f : Role == 1 ? 8.f + 4.f * Bounce : FMath::Abs(Bounce) * 4.f;
            P.Diamond(Layer, C, 8.f, TownColour(0x182639, .42f), .31f);
            P.Grounded(Layer, Brush, C - V(0, HeightAbove), Role == 0 ? 16.f : 25.f, Role == 0 ? 26.f : 23.f);
        }
    }

    void Labels(const FPaintBoard& P, const DreamTown::Town& T, int32 Selected, bool bRival) const
    {
        const int32 Plot = InBounds(Hover) ? Hover : Selected;
        if (InBounds(Plot))
        {
            const int32 Kind = T.kind[Plot];
            const FString Name = UTF8_TO_TCHAR(DreamTown::Name(Kind));
            FString Label = FString::Printf(TEXT("%02d    %s"), Plot + 1, *Name);
            if (Kind > 0)
            {
                Label += bRival ? FString::Printf(TEXT("    DEF %d"), DreamTown::Defence(T, Plot)) :
                                  FString::Printf(TEXT("    LV %d"), T.level[Plot]);
            }
            P.Rect(0, V(12, 517), V(310, 31), TownColour(0x0B102A, .93f));
            P.Rect(1, V(12, 517), V(4, 31), TownColour(bRival ? 0xFF92B6 : 0xFFDA29));
            P.Text(1, V(25, 523), Label, 10, TownColour(0xFFFCE9));
        }
        const bool Zoomed = View.Zoom > 1.001f;
        P.Rect(0, V(Zoomed ? 526.f : 652.f, 517), V(Zoomed ? 282.f : 156.f, 31), TownColour(0x0B102A, .92f));
        P.Text(1, V(Zoomed ? 539.f : 670.f, 523), Zoomed ? TEXT("Right-drag to pan      Middle to reset") :
            TEXT("Wheel to zoom"), 10, TownColour(0xF7F4DF));
    }

    virtual int32 OnPaint(const FPaintArgs&, const FGeometry& Geometry, const FSlateRect&,
        FSlateWindowElementList& Output, int32 LayerId, const FWidgetStyle&, bool) const override
    {
        const FPaintBoard Fixed(Geometry, Output, LayerId + 55, FView{});
        const DreamTown::Town* Town = Bind.Read ? Bind.Read() : nullptr;
        if (!Town || !Art.IsValid() || !Art->Backdrop() || !Art->Building(1))
        {
            Fixed.Rect(0, V(0, 0), V(Width, Height), TownColour(0x1C234A));
            Fixed.Text(1, V(80, 270), Town ? TEXT("Run Simpsons Setup to import the neighbourhood artwork.") :
                TEXT("Opening Springfield..."), 15, TownColour(0xFFFFE1));
            return LayerId + 56;
        }
        const FPaintBoard P(Geometry, Output, LayerId, View);
        const int32 Selected = Bind.Selection ? Bind.Selection() : -1;
        const bool bRival = Bind.Visiting && Bind.Visiting();
        Streets(P);
        if (!bRival && InBounds(Selected))
        {
            const int32 Kind = Town->kind[Selected];
            const int32 Range = Kind == 1 ? 1 : (Kind == 5 || Kind == 7 || Kind == 9) ? 2 : 0;
            if (Range > 0)
            {
                const auto Tint = TownColour(Kind == 7 ? 0xFFF285 : 0x79FBE8);
                for (int32 I = 0; I < Lots; ++I)
                    if (I != Selected && DreamTown::Dist(I, Selected) <= Range)
                        P.Outline(5, Centre(I), 59.f, Tint, 2.35f);
                Fixed.Rect(0, V(12, 488), V(174, 26), TownColour(0x0B102A, .93f));
                Fixed.Diamond(1, V(27, 501), 8.f, Tint);
                Fixed.Text(1, V(42, 493), Kind == 7 ? TEXT("Power coverage") : TEXT("Defence coverage"), 10, Tint);
            }
        }
        if (Selected != Hover) Highlight(P, Hover, false, bRival);
        Highlight(P, Selected, true, bRival);
        for (int32 D = 0; D <= 8; ++D)
        {
            for (int32 Col = FMath::Max(0, D - 4); Col <= FMath::Min(4, D); ++Col)
                Block(P, *Town, (D - Col) * 5 + Col, D, bRival, Selected);
        }
        Residents(P, *Town);
        if (InBounds(Selected))
        {
            const V C = Centre(Selected) + V(0, 27.f + 1.5f * FMath::Sin(Clock * 4.f));
            const auto Dye = TownColour(bRival ? 0xFF7CA7 : 0xFFDC30);
            for (float Side : {-1.f, 1.f})
            {
                P.Line(49, C + V(9.f * Side, -5), C, TownColour(0x10112C), 6.f);
                P.Line(50, C + V(9.f * Side, -5), C, Dye, 3.3f);
            }
        }
        Labels(Fixed, *Town, Selected, bRival);
        return LayerId + 56;
    }
};
}

TSharedRef<SWidget> MakeTownMap(TFunction<const DreamTown::Town*()> GetTown,
    TFunction<int32()> GetSelected, TFunction<void(int32)> OnSelect,
    TFunction<bool()> IsRival)
{
    SpringfieldBoard::FBindings Bindings{MoveTemp(GetTown), MoveTemp(GetSelected), MoveTemp(OnSelect),
        MoveTemp(IsRival)};
    return SNew(SpringfieldBoard::STownMap, MoveTemp(Bindings));
}

TSharedRef<SWidget> MakeTownBuildingIcon(int32 Kind, float Size)
{
    return SNew(SpringfieldBoard::STownBuildingIcon, Kind, Size);
}
