#include "RaidBoard.h"

#include "DreamHost.h"
#include "DreamRaid.h"
#include "TownFootprints.h"
#include "TownArt.h"
#include "CrewArt.h"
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
#include "Widgets/SLeafWidget.h"

namespace SpringfieldRaidBoard
{
constexpr float Width = 820.f, Height = 560.f;
constexpr float DX = 66.f, DY = 35.2f, Apex = 151.f;
constexpr float Pitch = DY / DX;
// The guard target and entrance ID ranges both start above the largest
// possible building ID. Slots 0..24 retain their historical coordinates.
constexpr int32 Lots = DreamTown::MaxPlots;
using V = FVector2f;

static V Project(float Column, float Row)
{
    return V(Width * .5f + (Column - Row) * DX, Apex + (Column + Row) * DY);
}

static V Centre(int32 Plot)
{
    return Project(float(DreamTown::Col(Plot)), float(DreamTown::Row(Plot)));
}

static bool InBounds(int32 Plot) { return Plot >= 0 && Plot < Lots; }

static FLinearColor TownColour(uint32 Hex, float Alpha = 1.f)
{
    FLinearColor Result = FLinearColor::FromSRGBColor(FColor(uint8(Hex >> 16), uint8(Hex >> 8), uint8(Hex)));
    Result.A = Alpha;
    return Result;
}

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

    // The town grows by rings. Keep the street footprint at a constant
    // screen size. Use the same composed camera to draw and hit-test it.
    FView OnGrid(const DreamRaid::State& S) const
    {
        const float Side = float(DreamTown::SideOf(S));
        const float K = float(DreamTown::Side) / Side;
        const float Mid = (Side - 1.f) * .5f;
        const V Origin = Project(2.f,2.f) - Project(Mid,Mid) * K;
        return FView{ Zoom * K, Pan + Origin * Zoom };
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

    void Structure(int32 Layer, const FSlateBrush* Brush, V TopLeft, V Size, float Shear, FLinearColor Tint) const
    {
        const V Top=At(TopLeft);
        const V Extent=Size*Ratio;
        const float Drift=Size.X*Shear*Ratio.Y;
        const auto Local=Geo.GetLocalSize();
        if (Top.X>Local.X || Top.X+Extent.X<0.f ||
            Top.Y+FMath::Min(0.f,Drift)>Local.Y || Top.Y+Extent.Y+FMath::Max(0.f,Drift)<0.f) return;
        const FSlateRenderTransform Matrix(FMatrix2x2f(1.f, Shear * Ratio.Y / Ratio.X, 0.f, 1.f), V(0, 0));
        const auto Paint = Geo.ToPaintGeometry(Extent, FSlateLayoutTransform(Top), Matrix, V(0, 0));
        FSlateDrawElement::MakeBox(Output, Base + Layer, Paint, Brush, ESlateDrawEffect::NoPixelSnapping, Tint);
    }

    void Rect(int32 Layer, V P, V Size, FLinearColor Color) const { Image(Layer, White, P, Size, Color); }

    void Diamond(int32 Layer, V P, float Half, FLinearColor Color, float Slope = Pitch) const
    {
        // A unit square becomes the four exact points of an isometric lot.
        // Basis vectors (1,k) and (-1,k) point across the two street axes.
        const float K = Slope * Ratio.Y / Ratio.X;
        const float Side = Half * Ratio.X;
        const V Top = At(P - V(0.f, Half * Slope));
        const auto Local = Geo.GetLocalSize();
        if (Top.X + Side < 0.f || Top.X - Side > Local.X || Top.Y > Local.Y || Top.Y + 2.f*K*Side < 0.f) return;
        const FSlateRenderTransform Matrix(FMatrix2x2f(1.f, K, -1.f, K), V(0.f, 0.f));
        const auto Paint = Geo.ToPaintGeometry(V(Side, Side), FSlateLayoutTransform(Top), Matrix, V(0.f, 0.f));
        FSlateDrawElement::MakeBox(Output, Base + Layer, Paint, White, ESlateDrawEffect::NoPixelSnapping, Color);
    }

    void Line(int32 Layer, V A, V B, FLinearColor Color, float Thickness = 1.5f) const
    {
        // At maximum zoom most of the 432 street markings on a full
        // block are offscreen. Reject those before allocating Slate points.
        const V Start=At(A), End=At(B);
        const float Weight=Thickness*Ratio.X, Margin=Weight+1.f;
        const auto Local=Geo.GetLocalSize();
        if ((Start.X < -Margin && End.X < -Margin) || (Start.Y < -Margin && End.Y < -Margin) ||
            (Start.X > Local.X+Margin && End.X > Local.X+Margin) ||
            (Start.Y > Local.Y+Margin && End.Y > Local.Y+Margin)) return;
        FSlateDrawElement::MakeLines(Output, Base + Layer, Geo.ToPaintGeometry(), TArray<V>{ Start, End },
            ESlateDrawEffect::None, Color, true, Weight);
    }

    void Ring(int32 Layer, V P, V Radii, FLinearColor Color, float Thickness) const
    {
        TArray<V> Points;
        Points.Reserve(17);
        for (int32 I=0;I<=16;++I)
        {
            const float Theta=.39269908f*float(I);
            Points.Add(At(P+V(FMath::Cos(Theta),FMath::Sin(Theta))*Radii));
        }
        FSlateDrawElement::MakeLines(Output,Base+Layer,Geo.ToPaintGeometry(),MoveTemp(Points),
            ESlateDrawEffect::None,Color,true,Thickness*Ratio.X);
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

// Gate ids increase clockwise starting on the upper right. Extend each entry
// outward along its grid axis so its button stays clear of defenders and roofs.
// The dotted lead-in ends at the exact simulation coordinate.
static V Entry(const DreamRaid::State& S, int32 Gate)
{
    return Project(DreamRaid::GateX(S, Gate), DreamRaid::GateY(S, Gate));
}

static V Pad(const DreamRaid::State& S, int32 Gate)
{
    const V Offset[] = { V(1, -1), V(1, 1), V(-1, 1), V(-1, -1) };
    return Entry(S, Gate) + Offset[Gate / DreamTown::SideOf(S)] * V(.42f * DX, .7f * DY);
}

// Pad ids are disjoint from plot ids. Use exactly the same test for cursor
// feedback, click dispatch and the editor layout test.
static int32 Pick(const DreamRaid::State& S, V Point, bool bAllowDrop)
{
    if (bAllowDrop && DreamRaid::Reserve(S) > 0)
    {
        for (int32 Gate = 0; Gate < DreamRaid::GateCount(S); ++Gate)
        {
            const V D = Point - Pad(S, Gate);
            if (FMath::Abs(D.X) / 29.f + FMath::Abs(D.Y) / 24.f <= 1.f) return Lots + Gate;
        }
    }
    // Preserve a clear centre for every building behind a tall neighbour.
    const int32 Side = DreamTown::SideOf(S);
    for (int32 I = 0; I < DreamTown::Lots(S); ++I)
    {
        if (!S.hp[I]) continue;
        const V D = Point - Centre(I);
        if (FMath::Abs(D.X) / DX + FMath::Abs(D.Y) / DY < .53f) return I;
    }
    for (int32 Depth = 2 * (Side - 1); Depth >= 0; --Depth)
    {
        for (int32 Col = FMath::Max(0, Depth - Side + 1); Col <= FMath::Min(Side - 1, Depth); ++Col)
        {
            const int32 I = DreamTown::Lot(Col,Depth - Col);
            if (!S.hp[I]) continue;
            const V D = Point - Centre(I);
            if (TownFootprints::Contains(S.kind[I], DX, DY, D.X, D.Y)) return I;
        }
    }
    return -1;
}

// Stable slot indices come from the host. Blend toward successive wire samples,
// never extrapolate through buildings, and stop effects when updates stop.
struct FWalker
{
    V From = V(0, 0), To = V(0, 0);
    float Time = 0.f, Duration = .1f, Dust = 0.f;
    bool bKnown = false, bLeft = false, bAlive = false;
    V Point() const { return From + (To - From) * FMath::Min(1.f, Time / Duration); }
    bool Walking() const { return Time < Duration && (To - From).SizeSquared() > .36f; }
    void Update(const DreamRaid::Unit& Unit, float Period, float Delta, bool bPlaying)
    {
        Time += Delta;
        Dust = FMath::Max(0.f, Dust - Delta);
        if (Unit.hp <= 0)
        {
            if (bAlive) Dust = .45f;
            bAlive = false;
            return;
        }
        const V NewPoint = Project(Unit.x, Unit.y);
        if (!bKnown || !bAlive || !bPlaying)
        {
            From = To = NewPoint;
            Time = Duration;
        }
        else if ((NewPoint - To).SizeSquared() > .0001f)
        {
            From = Point();
            To = NewPoint;
            Time = 0.f;
            Duration = Period;
            if (FMath::Abs(To.X - From.X) > .2f) bLeft = To.X < From.X;
        }
        bKnown = bAlive = true;
    }
};

class SRaidBoard final : public SLeafWidget
{
public:
    SLATE_BEGIN_ARGS(SRaidBoard) {}
    SLATE_END_ARGS()

    void Construct(const FArguments&, ADreamController* PC)
    {
        Owner = PC;
        Art.Load();
        CrewArt.Load();
        for (int32 I = 0; I < 8; ++I) Bart[I].Load(FString::Printf(TEXT("BartRun%d"), I));
        for (int32 I = 0; I < 4; ++I) Hero[I].Load(FString::Printf(TEXT("HeroBartRun%d"), I));
        HeroIdle.Load(TEXT("HeroBart"));
        IdleBart.Load(TEXT("Bart"));
        Lisa.Load(TEXT("FairyLisa"));
        Germ.Load(TEXT("Germ"));
        Guard.Load(TEXT("GreenRival"));
        Burst.Load(TEXT("Hit"));
        Page.Load(TEXT("Page"));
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
        const ADreamController* PC = Owner.Get();
        if (!PC) return;
        const auto& S = PC->Raid;
        const bool bPlaying = DreamRaid::Active(S);
        if (S.tick < LastTick || PC->RaidId != LastRaid)
        {
            for (auto& Walker : Crew) Walker = FWalker{};
            for (auto& Walker : Defenders) Walker = FWalker{};
            LastTick = -1;
            LastRaid = PC->RaidId;
            Hover = -1;
            View = FView{};
            for (int32 I = 0; I < Lots; ++I) { PreviousHP[I] = 0; Collapse[I] = 0.f; }
        }
        if (LastTick != S.tick)
        {
            SampleAge = 0.f;
            Period = FMath::Clamp(float(S.tick - LastTick) / float(DreamRaid::Hz), .07f, .28f);
            LastTick = S.tick;
        }
        else SampleAge += Delta;
        for (int32 I = 0; I < S.sent; ++I) Crew[I].Update(S.units[I], Period, Delta, bPlaying);
        for (int32 I = 0; I < S.guards; ++I) Defenders[I].Update(S.guard[I], Period, Delta, bPlaying);
        for (int32 I = 0; I < DreamTown::Lots(S); ++I)
        {
            if (S.hp[I] <= 0 && PreviousHP[I] > 0) Collapse[I] = .7f;
            else Collapse[I] = FMath::Max(0.f, Collapse[I] - Delta);
            PreviousHP[I] = S.hp[I];
        }
    }

    virtual FReply OnMouseMove(const FGeometry& Geometry, const FPointerEvent& Event) override
    {
        const V Pointer = FView::LocalPoint(Geometry, Event);
        PointerY = Pointer.Y;
        if (HasMouseCapture() && Event.IsMouseButtonDown(EKeys::RightMouseButton))
        {
            View.Pan += Pointer - LastDrag;
            View.ClampPan();
            LastDrag = Pointer;
            Hover = -1;
        }
        else Hover = Hit(Pointer);
        return FReply::Handled();
    }

    virtual FReply OnMouseWheel(const FGeometry& Geometry, const FPointerEvent& Event) override
    {
        const V Pointer = FView::LocalPoint(Geometry, Event);
        PointerY = Pointer.Y;
        const V Before = View.ToWorld(Pointer);
        const auto* PC = Owner.Get();
        const float Limit = PC ? 1.96f * float(DreamTown::SideOf(PC->Raid)) / float(DreamTown::Side) : 1.96f;
        View.Zoom = FMath::Clamp(View.Zoom + Event.GetWheelDelta() * .16f, 1.f, Limit);
        View.Pan = Pointer - Before * View.Zoom;
        View.ClampPan();
        Hover = Hit(Pointer);
        return FReply::Handled();
    }

    virtual FReply OnMouseButtonDown(const FGeometry& Geometry, const FPointerEvent& Event) override
    {
        const V Pointer = FView::LocalPoint(Geometry, Event);
        PointerY = Pointer.Y;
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
        const int32 Plot = Hit(Pointer);
        ADreamController* PC = Owner.Get();
        if (PC && CanOrder(*PC))
        {
            if (Plot >= Lots && Plot < Lots + DreamRaid::GateCount(PC->Raid)) PC->DeployRaid(Plot - Lots);
            else if (InBounds(Plot) && PC->Raid.hp[Plot] > 0) PC->FocusRaid(Plot);
        }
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
        PointerY = -1.f;
        SLeafWidget::OnMouseLeave(Event);
    }

private:
    TWeakObjectPtr<ADreamController> Owner;
    FView View;
    V LastDrag = V(0, 0);
    FTownArt Art;
    FSpringfieldCrewArt CrewArt;
    FSprite Bart[8], IdleBart, Hero[4], HeroIdle, Lisa, Germ, Guard, Burst, Page, Balloon;
    FWalker Crew[DreamRaid::MaxUnits], Defenders[DreamRaid::MaxGuards];
    int32 PreviousHP[Lots] = {};
    float Collapse[Lots] = {};
    float PointerY = -1.f;
    float Clock = 0.f, Period = .1f, SampleAge = 0.f;
    int32 Hover = -1, LastTick = -1, LastRaid = -1;

    static bool CanOrder(const ADreamController& PC)
    {
        return DreamRaid::Active(PC.Raid) && !PC.bRaidDefender && !PC.bConfirmRetreat;
    }

    int32 Hit(V Point) const
    {
        const ADreamController* PC = Owner.Get();
        if (!PC) return -1;
        const auto& S = PC->Raid;
        return Pick(S, View.OnGrid(S).ToWorld(Point), CanOrder(*PC));
    }

    void Landscape(const FPaintBoard& P) const
    {
        P.Rect(0, V(0, 0), V(Width, Height), TownColour(0x69AB40));
        P.Image(0, Art.Backdrop(), V(0, 0), V(Width, Height));
        const float Flight = FMath::Fmod(Clock * 7.f + 376.f, Width + 100.f) - 50.f;
        P.Grounded(1, Balloon.Get(), V(Flight, 56.f + FMath::Sin(Clock * .74f) * 5.f), 38, 46);
    }
    void Streets(const FPaintBoard& P, const DreamRaid::State& S) const
    {
        const int32 Side = DreamTown::SideOf(S);
        const float Mid = float(Side - 1) * .5f;
        const float Radius = DX * float(Side);
        const V Middle = Project(Mid, Mid);
        P.Diamond(1, Middle + V(0, 5), Radius + 19, TownColour(0x244A29, .58f));
        P.Diamond(1, Middle, Radius + 18, TownColour(0x263548));
        P.Diamond(1, Middle, Radius + 15, TownColour(0xFBF4DB));
        P.Diamond(1, Middle, Radius + 9, TownColour(0x677183));
        P.Outline(2, Middle, Radius + 6, TownColour(0x38475D), 1.4f);

        // Centre markings line up with the internal grid and the service loop.
        for (int32 Street = 0; Street <= Side; ++Street)
        {
            const float Axis = float(Street) - .5f;
            for (int32 Section = 0; Section < Side; ++Section)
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
        for (int32 Plot = 0; Plot < DreamTown::Lots(S); ++Plot)
        {
            const V C = Centre(Plot);
            const bool bSunny = (Plot % 2 == 0);
            P.Diamond(3, C + V(0, 2), DX * (67.f / 75.f), TownColour(0x293949));
            P.Diamond(3, C, DX * (66.5f / 75.f), TownColour(0xEFEDDB));
            P.Diamond(3, C, DX * .8f, TownColour(0x4D842D));
            P.Diamond(3, C, DX * (58.f / 75.f), TownColour(bSunny ? 0x8BDC49 : 0x79CD3C));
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
    }

    void Entrances(const FPaintBoard& P, const ADreamController& PC) const
    {
        const auto& S = PC.Raid;
        if (!CanOrder(PC) || DreamRaid::Reserve(S) == 0) return;
        const bool bReady = DreamRaid::Available(S, PC.RaidRole) > 0;
        const auto Ink = TownColour(0x0A1029);
        const auto Mint = TownColour(0x79F6DF);
        for (int32 G = 0; G < DreamRaid::GateCount(S); ++G)
        {
            const bool bHover = G + Lots == Hover;
            const float Pulse = FMath::Sin(Clock * 4.6f - float(G) * .63f);
            const float Half = bHover ? 24.f : 20.f + Pulse * .8f;
            const V At = Pad(S, G);
            const auto Tint = !bReady ? TownColour(0xBBC9E7) : bHover ? TownColour(0xFFDC38) : Mint;
            const V Path = Entry(S, G) - At;
            for (int32 Dot = 0; Dot < 3; ++Dot)
            {
                const float U = (float(Dot) + FMath::Fmod(Clock * 2.f, 1.f)) / 3.f;
                P.Diamond(5, At + Path * U, bHover ? 3.5f : 2.4f, Ink, .85f);
                P.Diamond(5, At + Path * U, bHover ? 2.5f : 1.5f, Tint, .85f);
            }
            P.Diamond(68, At + V(0, 3), Half + 1.f, TownColour(0x162442, .68f), .77f);
            P.Diamond(68, At, Half + 1.f, Ink, .77f);
            P.Diamond(68, At, Half - 2.f, Tint, .77f);
            P.Rect(69, At - V(6, 1.6f), V(12, 3.2f), Ink);
            P.Rect(69, At - V(1.6f, 6), V(3.2f, 12), Ink);
        }
    }

    void Highlight(const FPaintBoard& P, const DreamRaid::State& S, int32 Plot, bool bFocus) const
    {
        if (!InBounds(Plot) || !S.hp[Plot]) return;
        const V C = Centre(Plot);
        const auto Tint = TownColour(bFocus ? 0xFFDC31 : 0xFFFFEB);
        P.Outline(5, C, DX * .89f, TownColour(0x132144), 6.f);
        P.Outline(6, C, DX * .89f, Tint, 3.6f);
        if (bFocus)
        {
            const V Arrow = C + V(0, 27.f + 2.f * FMath::Sin(Clock * 4.4f));
            for (float Sign : { -1.f, 1.f })
            {
                const V End = Arrow + V(Sign * 9.f, 5.f);
                P.Line(65, Arrow, End, TownColour(0x12183B), 6.f);
                P.Line(66, Arrow, End, Tint, 3.4f);
            }
        }
        if (Plot != Hover) return;
        const float RadiusCells = DreamRaid::Range(S.kind[Plot]);
        if (RadiusCells <= 0.f) return;
        // Project the simulation's circular reach as an ellipse on the grid.
        for (int32 I = 0; I < 48; ++I)
        {
            const float Angle = 6.2831853f * float(I) / 48.f;
            const V Radii = V(DX, DY) * (1.41421356f * RadiusCells);
            const V A = C + Radii * V(FMath::Cos(Angle), FMath::Sin(Angle));
            const V B = C + Radii * V(FMath::Cos(Angle + .086f), FMath::Sin(Angle + .086f));
            P.Line(5, A, B, TownColour(0x1F213A, .9f), 3.6f);
            P.Line(6, A, B, TownColour(0xFF94B6), 2.2f);
        }
    }

    static void Health(const FPaintBoard& P, int32 Layer, V C, int32 HP, int32 MaxHP,
        float Span, FLinearColor Tint)
    {
        if (MaxHP <= 0 || HP <= 0) return;
        const V Start = C - V(Span * .5f, 2.f);
        P.Rect(Layer, Start - V(1.5f, 1.5f), V(Span + 3.f, 7.f), TownColour(0x0A1028));
        P.Rect(Layer + 1, Start, V(Span, 4), TownColour(0x464567));
        P.Rect(Layer + 1, Start, V(FMath::Max(1.f, Span * float(HP) / float(MaxHP)), 4), Tint);
    }

    void Cloud(const FPaintBoard& P, V Foot, float Age, float Size) const
    {
        for (int32 I = 0; I < 7; ++I)
        {
            const float Angle = float(I) * .897598f;
            const V Offset(FMath::Cos(Angle), .37f * FMath::Sin(Angle) - .65f);
            const V Point = Foot + Offset * (Size * Age);
            P.Diamond(62, Point, Size * (.22f - .14f * Age), TownColour(0xFFEECA, 1.f - Age), .82f);
            if (I % 3 == 0)
                P.Diamond(62, Point + V(4, -5), 3.4f, TownColour(0xFFF6DC, 1.f - Age), 1.f);
        }
    }

    void Rubble(const FPaintBoard& P, int32 Plot, int32 Layer) const
    {
        const V C = Centre(Plot);
        P.Diamond(Layer, C, DX * .77f, TownColour(0x74584C));
        P.Diamond(Layer, C - V(0, 1), DX * .68f, TownColour(0xAA896C));
        // Irregular, bevelled masonry with a short dust bloom on collapse.
        for (int32 I = 0; I < 8; ++I)
        {
            const float X = float((I * 23 + Plot) % 51 - 25);
            const float Y = float((I * 17 + Plot) % 15 - 7);
            const V At = C + V(X, Y);
            const float Half = 5.f + float((I + Plot) % 6);
            P.Diamond(Layer + 1, At, Half, TownColour(0x5B4A50));
            P.Diamond(Layer + 1, At - V(0, Half * .5f), Half, TownColour(I % 2 ? 0xD6AD83 : 0xA59B9A));
        }
        if (Collapse[Plot] > 0.f)
        {
            const float T = 1.f - Collapse[Plot] / .7f;
            Cloud(P, C, T, 58.f);
            P.Outline(61, C, 27.f + 38.f * T, TownColour(0xFFF3BC, 1.f - T), 3.f);
        }
    }

    float Remaining(int32 Ticks) const
    {
        return FMath::Max(0.f, float(Ticks) / float(DreamRaid::Hz) - SampleAge);
    }

    void Building(const FPaintBoard& P, const DreamRaid::State& S, int32 Plot, int32 Depth) const
    {
        const int32 Kind = S.kind[Plot];
        if (!Kind) return;
        const int32 Layer = 7 + 3 * Depth;
        if (S.hp[Plot] <= 0) { Rubble(P, Plot, Layer); return; }
        const V C = Centre(Plot);
        const auto B = TownFootprints::Place(Kind, DX, DY);
        const float Flash = Remaining(S.flash[Plot]);
        const bool bCritical = S.hp[Plot] * 3 <= S.maxHp[Plot];
        P.Diamond(Layer, C, DX * (56.f / 75.f), TownColour(0x254826, .34f));
        if (const auto* Image = Art.Building(Kind))
        {
            const auto Tint = Flash > 0.f ? FLinearColor(1.45f, .7f, .74f, 1.f) :
                bCritical ? FLinearColor(.83f, .67f, .62f, 1.f) : FLinearColor::White;
            P.Structure(Layer + 1, Image, C + V(B.X, B.Y), V(B.W, B.H), B.Shear, Tint);
        }
        else
        {
            P.Diamond(Layer + 1, C, 42.f, TownColour(0x252C54));
            P.Text(Layer + 2, C - V(13, 12), FString::Printf(TEXT("#%d"), Kind), 11, TownColour(0xFFDC38));
        }
        if (bCritical)
        {
            const float T = FMath::Fmod(Clock * .76f + float(Plot) * .29f, 1.f);
            const V Wisp = C + V(7.f + 6.f * T, B.Top + 8.f - 30.f * T);
            P.Diamond(Layer + 2, Wisp, 5.f + 4.f * T, TownColour(0x433B4E, .68f * (1.f - T)), .82f);
        }
        if (Flash > 0.f)
            P.Grounded(60, Burst.Get(), C + V(11, -7), 16.f + Flash * 24.f, 22.f);

        const V Bar = C + V(0, 16.f);
        const bool bHouse = Plot == S.hq;
        const bool bPriority = Plot == S.focus || Plot == Hover;
        if (bHouse || bPriority || S.hp[Plot] < S.maxHp[Plot] || DreamRaid::Range(Kind) > 0.f)
        {
            const float Span = bHouse ? 45.f : 34.f;
            Health(P, 52, Bar, S.hp[Plot], S.maxHp[Plot], Span, TownColour(bCritical ? 0xFF657D : 0xFF96B6));
            if (bHouse)
            {
                const V HQLabelPosition = Bar - V(46, 8);
                P.Rect(54, HQLabelPosition, V(22, 16), TownColour(0x0B1028));
                P.Text(55, HQLabelPosition + V(2, 0), TEXT("HQ"), 8, TownColour(0xFFDF38));
            }
        }
    }

    // Spread overlapping sprites a few pixels on screen. World positions and
    // target selection always remain the ones in the received sample.
    V Feet(const DreamRaid::State& S, int32 Slot, bool bGuard) const
    {
        const FWalker* Group = bGuard ? Defenders : Crew;
        const int32 Count = bGuard ? S.guards : S.sent;
        const V At = Group[Slot].Point();
        float Closeness = 0.f;
        for (int32 I = 0; I < Count; ++I)
        {
            if (I == Slot || !Group[I].bAlive) continue;
            const float D2 = (Group[I].Point() - At).SizeSquared();
            Closeness = FMath::Max(Closeness, 1.f - D2 / 484.f);
        }
        const float Angle = float(Slot) * 2.4f;
        return At + V(14.f * FMath::Cos(Angle), 9.f * FMath::Sin(Angle)) * Closeness;
    }

    bool TargetPoint(const DreamRaid::State& S, int32 Target, bool bGuard, V& Point) const
    {
        if (Target < 0) return false;
        if (bGuard)
        {
            if (Target >= S.sent || !Crew[Target].bKnown) return false;
            Point = Feet(S, Target, false) - V(0, 14);
        }
        else if (Target < Lots)
        {
            Point = Centre(Target) - V(0, 14);
        }
        else
        {
            if (Target >= Lots + S.guards || !Defenders[Target - Lots].bKnown) return false;
            Point = Feet(S, Target - Lots, true) - V(0, 14);
        }
        return true;
    }

    void Response(const FPaintBoard& P, const DreamRaid::State& S, int32 Plot) const
    {
        if (!S.hp[Plot] || !DreamRaid::Active(S)) return;
        if (S.jam[Plot] || S.slow[Plot])
        {
            Status(P, Centre(Plot)+V(0,-31), S.jam[Plot], S.slow[Plot], 0, 0);
            if (S.jam[Plot]) return;
        }
        V Target;
        if (!TargetPoint(S, S.aim[Plot], true, Target)) return;
        const V Start = Centre(Plot) - V(0, 25);
        const auto Pink = TownColour(0xFF8EBD);
        const float Swing = Remaining(S.swing[Plot]);
        if (Swing > 0.f)
        {
            const float T = FMath::Clamp(1.f - Swing * 2.f, 0.f, 1.f);
            const V Toss = Start + (Target - Start) * T - V(0, 22.f * FMath::Sin(3.141593f * T));
            P.Diamond(61, Toss + V(0, 1), 7.f, TownColour(0x16183C), .93f);
            P.Diamond(61, Toss, 5.8f, Pink, .93f);
            P.Diamond(61, Toss - V(1, 1), 2.3f, TownColour(0xFFF7CF), .93f);
        }
        else if (S.cd[Plot] <= 5 && SampleAge < .45f)
        {
            // A pink dotted warning runs from the occupied lot to its target.
            for (int32 I = 1; I <= 6; ++I)
            {
                const V Dot = Start + (Target - Start) * (float(I) / 7.f);
                P.Diamond(55, Dot, 2.35f, TownColour(0x25163C), .9f);
                P.Diamond(55, Dot, 1.6f, Pink, .9f);
            }
            P.Outline(55, Target + V(0, 14), 15.f + FMath::Sin(Clock * 13.f) * 2.f, Pink, 2.4f);
        }
    }

    void Status(const FPaintBoard& P,V At,int32 Jam,int32 Slow,int32 Heal,int32 Cheer) const
    {
        const auto Ink=TownColour(0x17142D);
        if (Remaining(Jam)>0.f)
        {
            // Amber double bars mean a temporary blackout.
            const V Pause=At+V(0,1.4f*FMath::Sin(Clock*13.f));
            P.Diamond(63,Pause,11,Ink,1.f);
            for (float X : {-4.f,1.f}) P.Rect(64,Pause+V(X,-4),V(3,8),TownColour(0xFFCF32));
        }
        else if (Remaining(Slow)>0.f)
        {
            const V Gum=At+V(0,2.f*FMath::Sin(Clock*8.f));
            P.Ring(63,Gum,V(6,6),Ink,4.6f);
            P.Ring(64,Gum,V(6,6),TownColour(0xFF89C9),2.9f);
            P.Diamond(65,Gum-V(2,2),1.7f,TownColour(0xFFFFEF),1.f);
        }
        if (Remaining(Heal)>0.f)
        {
            const float Age=FMath::Min(1.f,Remaining(Heal)*2.f);
            const V Plus=At+V(11.f,-10.f*(1.f-Age));
            const auto Mint=TownColour(0x96FF9E,Age);
            P.Line(63,Plus-V(5,0),Plus+V(5,0),Ink,5.f);
            P.Line(63,Plus-V(0,5),Plus+V(0,5),Ink,5.f);
            P.Line(64,Plus-V(5,0),Plus+V(5,0),Mint,3.f);
            P.Line(64,Plus-V(0,5),Plus+V(0,5),Mint,3.f);
        }
        if (Remaining(Cheer)>0.f)
        {
            const V Rise=At+V(-12,-2.f-1.8f*FMath::Sin(Clock*10.f));
            for(float Side : {-1.f,1.f})
            {
                P.Line(63,Rise,Rise+V(4.f*Side,4.f),Ink,5.f);
                P.Line(64,Rise,Rise+V(4.f*Side,4.f),TownColour(0xFFE14E),3.f);
            }
        }
    }

    void Spark(const FPaintBoard& P,V A,V B,float Glow) const
    {
        V From=A;
        const float Jitter=FMath::Sin(Clock*48.f);
        for(int32 I=1;I<=5;++I)
        {
            const float Offset=I==5?0.f:(I%2?1.f:-1.f)*(3.f+1.5f*Jitter);
            const V To=A+(B-A)*(.2f*float(I))+V(.6f*Offset+Jitter*Offset,Offset);
            P.Line(60,From,To,TownColour(0x135970,Glow),5.f);
            P.Line(61,From,To,TownColour(0xFFFA6C,Glow),2.6f);
            From=To;
        }
        P.Diamond(62,B,6.f*Glow,TownColour(0xFFFBEC),1.4f);
    }

    // Effects use the host's primary and secondary IDs. They never search
    // for their own victim or send a second command over the network.
    void Special(const FPaintBoard& P,const DreamRaid::State& S,const DreamRaid::Unit& U,
        bool bGuard,V Origin,V Target,float T) const
    {
        const auto Ink=TownColour(0x17142D);
        const auto Pink=TownColour(0xFF82C1);
        const auto Cream=TownColour(0xFFFAE1);
        const auto Gold=TownColour(0xFFDC31);
        const float Lift=FMath::Sin(T*3.14159265f);
        const float Fade=1.f-T;
        const V Path=Target-Origin;
        const V Arc=Origin+Path*T-V(0,16*Lift);
        switch(U.role)
        {
        case 3:
        {
            // The frosted ring flies to the actual recipient. A full team
            // gets the ordinary toss instead of a misleading healing trail.
            V End=Target;
            const bool bGift=U.link>=0 && U.link<(bGuard?S.guards:S.sent);
            if (bGift) End=Feet(S,U.link,bGuard)-V(0,17);
            const V D=Origin+(End-Origin)*T-V(0,23*Lift);
            P.Ring(60,D,V(5,4.4f),Ink,5.8f);
            P.Ring(61,D,V(5,4.4f),Pink,3.7f);
            P.Diamond(62,D+V(-3,-3),1.7f,Cream,1.f);
            P.Diamond(62,D+V(4,2),1.45f,Gold,1.f);
            if (bGift) P.Diamond(61,Target,4.f*Fade,Gold,1.f);
            break;
        }
        case 4:
        {
            Spark(P,Origin,Target,Fade);
            V Second;
            if (U.link>=0 && TargetPoint(S,U.link,bGuard,Second)) Spark(P,Target,Second,Lift);
            break;
        }
        case 5:
        {
            const float Sign=Path.X<0?-1.f:1.f;
            const V Nose=Arc+V(9*Sign,-2);
            P.Line(60,Arc-V(9*Sign,4),Nose,Ink,5.f);
            P.Line(60,Arc-V(5*Sign,-6),Nose,Ink,5.f);
            P.Line(61,Arc-V(9*Sign,4),Nose,Cream,3.f);
            P.Line(61,Arc-V(5*Sign,-6),Nose,TownColour(0xFFB347),3.f);
            break;
        }
        case 6:
        {
            const V Bag=Origin+Path*FMath::Min(1.f,T*1.7f)-V(0,6.f*Lift);
            P.Rect(60,Bag-V(6,7),V(12,14),Ink);
            P.Rect(61,Bag-V(4.5f,5.5f),V(9,11),TownColour(0xF6C580));
            P.Rect(62,Bag-V(4.5f,2),V(9,3),TownColour(0x06BCB3));
            for (float Y : {-4.f,3.f})
                P.Line(60,Bag-V(0,Y)-Path*.28f,Bag-V(0,Y)-Path*.12f,Cream,1.7f);
            break;
        }
        case 7:
        {
            const float R=4.f+3.5f*Lift;
            P.Ring(60,Arc,V(R,R),Ink,4.f);
            P.Ring(61,Arc,V(R,R),Pink,2.5f);
            P.Diamond(62,Arc-V(.34f*R,.36f*R),2.f,Cream,1.f);
            break;
        }
        case 8:
        {
            const V Ball=Origin+Path*FMath::Min(1.f,T*1.6f)+V(0,8.f-4.f*Lift);
            P.Ring(60,Ball,V(4,4),Ink,8.f);
            P.Ring(61,Ball,V(3.2f,3.2f),TownColour(0x5082F6),6.f);
            for (int32 I=0;I<3;++I)
            {
                const float A=T*8.f+float(I)*2.0943951f;
                P.Diamond(62,Ball+V(FMath::Cos(A),FMath::Sin(A))*2.7f,1.45f,Ink,1.f);
            }
            if (T>.56f)
            {
                const float Progress=(T-.56f)/.44f;
                P.Ring(60,Target+V(0,14),V(DX,DY)*(1.6263456f*Progress),
                    TownColour(0xA9D8FF,1.f-Progress),2.f);
            }
            break;
        }
        case 9:
        {
            for (int32 I=0;I<5;++I)
            {
                const float A=3.35f+.68f*float(I);
                const V Ray=V(FMath::Cos(A),FMath::Sin(A))*(12.f+10.f*T);
                P.Line(60,Origin+Ray,Origin+Ray*1.45f,TownColour(I%2?0xFF576B:0xFFE047,Fade),3.f);
            }
            P.Diamond(61,Arc,6.5f,Ink,1.f);
            P.Diamond(62,Arc,4.9f,TownColour(0xFF576B),1.f);
            P.Diamond(63,Arc,2.f,Cream,1.f);
            break;
        }
        default: break;
        }
    }

    void Resident(const FPaintBoard& P, const DreamRaid::State& S, int32 Slot, bool bGuard) const
    {
        const auto& Unit = bGuard ? S.guard[Slot] : S.units[Slot];
        const FWalker& Walker = bGuard ? Defenders[Slot] : Crew[Slot];
        if (Unit.hp <= 0)
        {
            if (Walker.Dust > 0.f) Cloud(P, Walker.Point(), 1.f - Walker.Dust / .45f, 24.f);
            return;
        }
        const V At = Walker.bKnown ? Feet(S, Slot, bGuard) : Project(Unit.x, Unit.y);
        V Target;
        const bool bTarget = TargetPoint(S, Unit.target, bGuard, Target);
        const bool bMoving = Walker.Walking();
        const bool bLeft = !bMoving && bTarget ? Target.X < At.X : Walker.bLeft;
        const float Step = Clock * (bMoving ? 11.f : 4.f) + float(Slot) * 2.35f;
        const float Hop = FMath::Abs(FMath::Sin(Step));
        const float Swing = Remaining(Unit.swing);
        const float Flash = Remaining(Unit.flash);
        const float T = FMath::Clamp(1.f - Swing * 2.f, 0.f, 1.f);
        const float Lunge = Swing > 0.f ? FMath::Sin(T * 3.141593f) : 0.f;
        const int32 Frame = FMath::FloorToInt(Clock * 11.f + float(Slot)) % 8;
        const FSlateBrush* Sprite = nullptr;
        if (Unit.role >= 3)
        {
            const bool bCelebrating=DreamRaid::Ended(S) &&
                ((S.phase==DreamRaid::Victory)!=bGuard);
            const int32 Pose=bCelebrating ? 6 : Flash>.24f ? 7 : Swing>0.f ?
                (Unit.role==9?6:5) : bMoving?1+Frame%4:0;
            Sprite=CrewArt.Get(Unit.role,Pose,bLeft);
        }
        else if (Unit.role == 2) Sprite = bGuard ? Guard.Get(bLeft) : Germ.Get(bLeft);
        else if (Unit.role == 1) Sprite = Lisa.Get(!bLeft);
        else if (bGuard) Sprite = bMoving ? Hero[Frame % 4].Get(bLeft) : HeroIdle.Get(bLeft);
        else Sprite = bMoving ? Bart[Frame].Get(bLeft) : IdleBart.Get(bLeft);
        const float Lift = Unit.role == 1 ? 6.f + 3.f * Hop : (bMoving ? 2.8f : 1.f) * Hop;
        const V Foot = At + V((bLeft ? -5.f : 5.f) * Lunge, -Lift - 3.f * Lunge);
        const auto Team = TownColour(bGuard ? 0xFF92B6 : 0x79F5E3);
        P.Diamond(56, At + V(0, 1), 12.f, TownColour(0x181E38, .75f), .34f);
        P.Diamond(56, At, 9.f, Team, .32f);
        if (bMoving)
        {
            const float Age = FMath::Fmod(Clock * 3.1f + float(Slot) * .24f, 1.f);
            const V Dot = At + V((bLeft ? 1.f : -1.f) * (6.f + 8.f * Age), -4.f * Age);
            P.Diamond(56, Dot, 2.f + Age * 2.f, TownColour(0xFFF1D0, .84f * (1.f - Age)), .8f);
        }
        const float CastSize=bGuard?33.f:40.f;
        const V Extent = Unit.role>=3 ? V(CastSize,CastSize) : FPaintBoard::SizeOf(Sprite, 32.f, bGuard ? 26.f : 33.f);
        const float Ground = Unit.role>=3 ? Extent.Y*(240.f/256.f) : Extent.Y;
        if (Sprite)
            P.Image(57, Sprite, Foot - V(Extent.X * .5f, Ground), Extent,
                Flash > 0.f ? FLinearColor(1.7f, .49f, .56f, 1.f) : FLinearColor::White);
        else
            P.Diamond(57, Foot - V(0, 9), 9.f, Team, 1.f);

        if (Swing > 0.f && bTarget && DreamRaid::Active(S))
        {
            if (Unit.role>=3) Special(P,S,Unit,bGuard,Foot-V(0,16),Target,T);
            else if (Unit.role == 1)
            {
                const V Origin = Foot - V(0, 16);
                const V Arc = Origin + (Target - Origin) * T - V(0, 16.f * Lunge);
                P.Grounded(60, Page.Get(), Arc, 14, 12);
            }
            else
            {
                const V Mid = Foot - V(0, 13);
                const V End = Mid + (Target - Mid) * (.28f + .55f * Lunge);
                P.Diamond(60, End, 5.f, TownColour(0x232649), .84f);
                P.Diamond(60, End, 3.8f, bGuard ? Team : TownColour(0xFFDA29), .84f);
            }
        }
        if (Flash > 0.f) P.Grounded(60, Burst.Get(), Foot + V(7, -6), 12, 12);
        const V Meter=Foot-V(0, Ground + 4.f);
        Health(P, 58, Meter, Unit.hp, Unit.maxHp, 19.f, Team);
        if (DreamRaid::Active(S)) Status(P,Meter-V(0,9),Unit.jam,Unit.slow,Unit.heal,Unit.cheer);
    }

    void Labels(const FPaintBoard& Fixed, const ADreamController& PC) const
    {
        const auto& S = PC.Raid;
        const auto Ink = TownColour(0x0B102A, .94f);
        const auto Pink = TownColour(0xFFA0BD);
        const auto Mint = TownColour(0x79F5E3);
        const auto Paper = TownColour(0xFFFCE9);
        // Keep the hovered pad clear of the fixed HUD after zoom and pan.
        if (PointerY < 0.f || PointerY > 72.f)
        {
            Fixed.Rect(0, V(12, 12), V(244, 30), Ink);
            Fixed.Diamond(1, V(27, 27), 6.f, Mint, .88f);
            Fixed.Text(1, V(39, 18), TEXT("Invaders"), 10, Paper);
            Fixed.Diamond(1, V(133, 27), 6.f, Pink, .88f);
            Fixed.Text(1, V(145, 18), TEXT("Defenders"), 10, Paper);
        }
        if (PointerY>484.f) return;
        const int32 Plot = InBounds(Hover) ? Hover : S.focus;
        FString Caption;
        if (Hover >= Lots && CanOrder(PC) && DreamRaid::Reserve(S) > 0)
        {
            const FString Name = UTF8_TO_TCHAR(DreamTown::CrewName(PC.RaidRole));
            const int32 WaveSize = FMath::Min(DreamRaid::Available(S, PC.RaidRole), PC.RaidAmount);
            Caption = WaveSize > 0 ? FString::Printf(TEXT("Entry %02d     %s    x%d"), Hover - Lots + 1, *Name, WaveSize) :
                FString(TEXT("Choose a crew with reserves to deploy."));
        }
        else if (InBounds(Plot) && S.hp[Plot] > 0)
        {
            const FString Name = UTF8_TO_TCHAR(DreamTown::Name(S.kind[Plot]));
            Caption = FString::Printf(TEXT("%s    Lv %d     %d / %d HP"), *Name, S.level[Plot], S.hp[Plot], S.maxHp[Plot]);
        }
        else if (PC.bRaidDefender) Caption = TEXT("Town defence    /    Spectator");
        else if (CanOrder(PC)) Caption = DreamRaid::Reserve(S) ?
            TEXT("Click a + to deploy. Click a building to rally.") : TEXT("Crew deployed. Click a building to rally.");
        if (!Caption.IsEmpty())
        {
            Fixed.Rect(0, V(12, 517), V(390, 31), Ink);
            Fixed.Rect(1, V(12, 517), V(4, 31), InBounds(Plot) ? Pink : Mint);
            Fixed.Text(1, V(25, 523), Caption, 10, Paper);
        }
        const bool bZoomed = View.Zoom > 1.001f;
        Fixed.Rect(0, V(bZoomed ? 519.f : 659.f, 517), V(bZoomed ? 289.f : 149.f, 31), Ink);
        Fixed.Text(1, V(bZoomed ? 532.f : 672.f, 523), bZoomed ?
            TEXT("Right-drag to pan      Middle to reset") : TEXT("Wheel to zoom"), 10, Paper);
    }

    virtual int32 OnPaint(const FPaintArgs&, const FGeometry& Geometry, const FSlateRect&,
        FSlateWindowElementList& Output, int32 LayerId, const FWidgetStyle&, bool) const override
    {
        const FPaintBoard Fixed(Geometry, Output, LayerId + 70, FView{});
        const ADreamController* PC = Owner.Get();
        if (!PC || PC->Raid.phase == DreamRaid::Idle)
        {
            Fixed.Rect(0, V(0, 0), V(Width, Height), TownColour(0x1C234A));
            Fixed.Text(1, V(299, 268), TEXT("Opening Springfield..."), 15, TownColour(0xFFFFE1));
            return LayerId + 71;
        }
        const auto& S = PC->Raid;
        Landscape(FPaintBoard(Geometry, Output, LayerId, View));
        const FPaintBoard P(Geometry, Output, LayerId, View.OnGrid(S));
        Streets(P, S);
        const int32 Side = DreamTown::SideOf(S);
        if (Hover != S.focus) Highlight(P, S, Hover, false);
        Highlight(P, S, S.focus, true);
        for (int32 Depth = 0; Depth <= 2 * (Side - 1); ++Depth)
        {
            for (int32 Col = FMath::Max(0, Depth - Side + 1); Col <= FMath::Min(Side - 1, Depth); ++Col)
                Building(P, S, DreamTown::Lot(Col,Depth - Col), Depth);
        }
        for (int32 I = 0; I < DreamTown::Lots(S); ++I) Response(P, S, I);
        for (int32 I = 0; I < S.guards; ++I) Resident(P, S, I, true);
        for (int32 I = 0; I < S.sent; ++I) Resident(P, S, I, false);
        Entrances(P, *PC);
        Labels(Fixed, *PC);
        return LayerId + 71;
    }
};
}

TSharedRef<SWidget> MakeRaidBoard(ADreamController* PC)
{
    return SNew(SpringfieldRaidBoard::SRaidBoard, PC);
}

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDreamRaidBoardLayoutTest, "TheSimpsonsUE5.Invasions.Board",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FDreamRaidBoardLayoutTest::RunTest(const FString&)
{
    using namespace SpringfieldRaidBoard;
    for (int32 Extra=0; Extra<=DreamTown::MaxSide-DreamTown::Side; ++Extra)
    {
        DreamRaid::State Snapshot{};
        Snapshot.expansion=Extra;
        Snapshot.phase=DreamRaid::Playing;
        Snapshot.ready[DreamTown::Roles-1]=1;
        const int32 Side=DreamTown::SideOf(Snapshot);
        const FView FitGrid=FView{}.OnGrid(Snapshot);
        for (int32 Plot=0; Plot<DreamTown::Lots(Snapshot); ++Plot)
        {
            Snapshot.kind[Plot]=1+Plot%DreamTown::Kinds;
            Snapshot.hp[Plot]=100;
        }
        for (int32 Plot=0; Plot<DreamTown::Lots(Snapshot); ++Plot)
        {
            const V Local=Centre(Plot);
            const V BoardPoint=Local*FitGrid.Zoom+FitGrid.Pan;
            TestTrue(TEXT("Each lot has a stable coordinate"), DreamTown::Lot(DreamTown::Col(Plot),DreamTown::Row(Plot))==Plot);
            TestTrue(TEXT("Each lot fits in the raid view"),
                BoardPoint.X>=DX*FitGrid.Zoom && BoardPoint.X<=Width-DX*FitGrid.Zoom &&
                BoardPoint.Y>=DY*FitGrid.Zoom && BoardPoint.Y<=Height-DY*FitGrid.Zoom);
            TestEqual(TEXT("A rear plot remains selectable behind a neighbour"),
                Pick(Snapshot,FitGrid.ToWorld(BoardPoint),true),Plot);
        }
        TestEqual(TEXT("Each side has one pad per lot"),DreamRaid::GateCount(Snapshot),4*Side);
        for (int32 G=0; G<DreamRaid::GateCount(Snapshot); ++G)
        {
            const V C=Pad(Snapshot,G);
            const V Screen=C*FitGrid.Zoom+FitGrid.Pan;
            TestTrue(TEXT("Each entry fits and clears both fixed HUD strips"),
                Screen.X>=29.f*FitGrid.Zoom && Screen.X<=Width-29.f*FitGrid.Zoom &&
                Screen.Y>=42.f+24.f*FitGrid.Zoom && Screen.Y<=517.f-24.f*FitGrid.Zoom);
            TestEqual(TEXT("Entry selects the correct deployment lane"),Pick(Snapshot,FitGrid.ToWorld(Screen),true),Lots+G);
            TestTrue(TEXT("Spectators cannot deploy"),Pick(Snapshot,C,false)<Lots);
            FView Camera;
            Camera.Zoom=1.96f/FitGrid.Zoom;
            Camera.Pan=Screen-Screen*Camera.Zoom;
            Camera.ClampPan();
            TestEqual(TEXT("Zoom stays anchored on the pointer"),Pick(Snapshot,Camera.OnGrid(Snapshot).ToWorld(Screen),true),Lots+G);
            for (int32 H=0; H<G; ++H)
            {
                const V D=C-Pad(Snapshot,H);
                TestTrue(TEXT("Entry hit areas never overlap"),FMath::Abs(D.X)/29.f+FMath::Abs(D.Y)/24.f>2.f);
            }
        }
        Snapshot.ready[DreamTown::Roles-1]=0;
        TestTrue(TEXT("No pads once the crew is deployed"),Pick(Snapshot,Pad(Snapshot,0),true)<Lots);
    }
    return true;
}
#endif
