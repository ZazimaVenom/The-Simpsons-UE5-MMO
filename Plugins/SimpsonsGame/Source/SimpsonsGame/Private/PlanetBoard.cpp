#include "PlanetBoard.h"

#include "DreamHost.h"
#include "DreamPlanet.h"
#include "PlanetArt.h"
#include "PlanetUI.h"
#include "TownArt.h"
#include "Engine/Texture2D.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "Rendering/SlateRenderer.h"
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

namespace SpringfieldPlanetBoard
{
using V = FVector2f;
using Hex = DreamPlanet::Hex;
constexpr float Width = 902.f, Height = 564.f;
constexpr float MinZoom = .90f, MaxZoom = 2.40f;
constexpr float Tau = 6.28318530718f;
constexpr uint32 Ink = 0x0c1230, Sunshine = 0xffe138, Mint = 0x62ffe4, Berry = 0xff779d;

static FLinearColor Dye(uint32 RGB, float Alpha = 1.f)
{
    FLinearColor Result = FLinearColor::FromSRGBColor(FColor(uint8(RGB >> 16), uint8(RGB >> 8), uint8(RGB)));
    Result.A = Alpha;
    return Result;
}

static float Loop(float N) { return N - FMath::FloorToInt(N); }
static float Unit(float N) { return FMath::Clamp(N, 0.f, 1.f); }
static float Glow(float T) { return .5f + .5f * FMath::Sin(T); }
static V Axial(Hex H) { return V(float(H.q), float(H.r)); }
static Hex Address(int32 Key) { return Key > 0 ? DreamPlanet::Home(Key) : DreamPlanet::Site(-Key); }
static int32 ThemeOf(int32 Key) { return Key > 0 ? 0 : DreamPlanet::Theme(-Key); }
static uint32 Seed(Hex H) { return DreamTown::Mix(uint32(H.q) * 16777619u + uint32(H.r) * 2654435761u); }
static V Plane(V Axes) { return V(Axes.X + Axes.Y * .5f, Axes.Y); }
static V Unplane(V Flat) { return V(Flat.X - Flat.Y * .5f, Flat.Y); }

// Round all three cube coordinates together. Independent axial rounding
// jumps between rows when crossing either sloped edge of a hex.
static Hex Nearest(V A)
{
    const float S = -A.X - A.Y;
    int32 Q = FMath::RoundToInt(A.X), R = FMath::RoundToInt(A.Y);
    const int32 T = FMath::RoundToInt(S);
    const float X = FMath::Abs(Q - A.X), Y = FMath::Abs(R - A.Y), Z = FMath::Abs(T - S);
    if (X > Y && X > Z) Q = -R - T;
    else if (Y > Z) R = -Q - T;
    return { Q, R };
}

struct FView
{
    V Centre = V(0, 0);
    float Zoom = 1.f;

    // The visible limb in the hand-painted plate. Axial positions, hit tests,
    // territory borders and flight paths all share one spherical projection.
    static V Pivot() { return V(449.f, 301.f); }
    static V Radii() { return V(418.f, 208.f); }
    static V Span() { return V(7.0f, 5.9f); }
    float PlateScale() const { return 1.f + .28f * FMath::Max(0.f, Zoom - 1.f); }
    V ScreenRadii() const { return Radii() * PlateScale(); }
    static V Divide(V A, V B) { return V(A.X / B.X, A.Y / B.Y); }

    V UnitPosition(V A) const { return Divide(Plane(A - Centre), Span()) * Zoom; }
    float Radius(V A) const { return FMath::Sqrt(UnitPosition(A).SizeSquared()); }
    V Project(V A) const
    {
        const V U = UnitPosition(A);
        const float R = FMath::Sqrt(U.SizeSquared());
        constexpr float Arc = Tau * .25f;
        const float Scale = R < .0001f ? Arc : FMath::Sin(Arc * FMath::Min(R, 1.f)) / R;
        return Pivot() + ScreenRadii() * U * Scale;
    }

    V Under(V Pixel) const
    {
        const V U = Divide(Pixel - Pivot(), ScreenRadii());
        const float R = FMath::Sqrt(U.SizeSquared());
        const float Angle = FMath::Asin(FMath::Min(.99999f, R)) / (Tau * .25f);
        const float Scale = R < .0001f ? 4.f / Tau : Angle / R;
        return Centre + Unplane(U * Span() * (Scale / Zoom));
    }

    // Drag in the sky still moves the planet. Beyond the limb use a tangent
    // extension instead of allowing an infinite derivative at the horizon.
    V DragAnchor(V Pixel) const
    {
        const V UV = Divide(Pixel - Pivot(), ScreenRadii());
        const float R = FMath::Sqrt(UV.SizeSquared());
        if (R <= .90f) return Under(Pixel);
        const V Edge = UV * (.90f / R);
        return Under(Pivot() + Edge * ScreenRadii()) + Unplane((UV - Edge) * Span() * (1.3f / Zoom));
    }

    static V Fit(const FGeometry& Geo)
    {
        const auto Size = Geo.GetLocalSize();
        return V(FMath::Max(.001f, float(Size.X) / Width), FMath::Max(.001f, float(Size.Y) / Height));
    }
    static V Pointer(const FGeometry& Geo, const FPointerEvent& Event)
    {
        const auto Local = Geo.AbsoluteToLocal(Event.GetScreenSpacePosition());
        return Divide(V(float(Local.X), float(Local.Y)), Fit(Geo));
    }
};

// Each corner belongs to three adjacent axial cells. Projecting the shared
// corners gives seamless borders even on the curved outer part of the map.
static V Corner(int32 I)
{
    static const V Corners[] = { V(0,-2.f/3.f), V(.5f,-1.f/3.f), V(.5f,1.f/3.f),
        V(0,2.f/3.f), V(-.5f,1.f/3.f), V(-.5f,-1.f/3.f) };
    return Unplane(Corners[I % 6]);
}

struct FSprite
{
    TStrongObjectPtr<UTexture2D> Texture;
    FSlateBrush Brush;
    void Load(const FString& Name)
    {
        const FString Path = FString::Printf(TEXT("/Game/Simpsons/Art/%s.%s"), *Name, *Name);
        Texture.Reset(LoadObject<UTexture2D>(nullptr, *Path, nullptr, LOAD_NoWarn));
        if (!Texture.IsValid()) return;
        Brush.SetResourceObject(Texture.Get());
        Brush.SetImageSize(V(float(Texture->GetSizeX()), float(Texture->GetSizeY())));
        Brush.DrawAs = ESlateBrushDrawType::Image;
    }
    const FSlateBrush* Get() const { return Texture.IsValid() ? &Brush : nullptr; }
};

struct FPaint
{
    const FGeometry& Geo;
    FSlateWindowElementList& Out;
    int32 Base;
    V Ratio;
    const FSlateBrush* White;

    FPaint(const FGeometry& G, FSlateWindowElementList& Output, int32 Layer, V R)
        : Geo(G), Out(Output), Base(Layer), Ratio(R), White(FCoreStyle::Get().GetBrush(TEXT("WhiteBrush"))) {}

    void Image(int32 L, const FSlateBrush* Brush, V P, V Size, FLinearColor Tint = FLinearColor::White) const
    {
        if (!Brush || Size.X < .1f || Size.Y < .1f || Tint.A < .01f) return;
        FSlateDrawElement::MakeBox(Out, Base + L, Geo.ToPaintGeometry(Size * Ratio, FSlateLayoutTransform(P * Ratio)),
            Brush, ESlateDrawEffect::NoPixelSnapping, Tint);
    }
    void Sprite(int32 L, const FSlateBrush* Brush, V P, V Bounds, float Alpha = 1.f) const
    {
        if (!Brush) return;
        const auto D = Brush->GetImageSize();
        const V Natural(FMath::Max(float(D.X), 1.f), FMath::Max(float(D.Y), 1.f));
        const V Size = Natural * FMath::Min(Bounds.X / Natural.X, Bounds.Y / Natural.Y);
        Image(L, Brush, P - Size * .5f, Size, FLinearColor(1.f, 1.f, 1.f, Alpha));
    }
    void Box(int32 L, V P, V Size, FLinearColor Colour) const { Image(L, White, P, Size, Colour); }
    void Dot(int32 L, V P, float W, FLinearColor Colour) const { Box(L, P - V(W,W)*.5f, V(W,W), Colour); }

    void Path(int32 L, TArray<V> Points, FLinearColor C, float Weight) const
    {
        if (Points.Num() < 2 || C.A < .01f) return;
        for (V& A : Points) A = A * Ratio;
        FSlateDrawElement::MakeLines(Out, Base + L, Geo.ToPaintGeometry(), MoveTemp(Points),
            ESlateDrawEffect::None, C, true, Weight * Ratio.X);
    }
    void Line(int32 L, V A, V B, FLinearColor C, float Weight = 1.f) const { Path(L, { A,B }, C, Weight); }
    void Arc(int32 L, V P, V Radii, float Start, float Length, FLinearColor C, float Weight, int32 Steps = 22) const
    {
        TArray<V> Points;
        Points.Reserve(Steps+1);
        for (int32 I = 0; I <= Steps; ++I)
        {
            const float A = Start + Length * I / Steps;
            Points.Add(P + V(FMath::Cos(A), FMath::Sin(A)) * Radii);
        }
        Path(L, MoveTemp(Points), C, Weight);
    }
    void Twinkle(int32 L, V P, float Size, FLinearColor C) const
    {
        if (Size < .8f) return;
        Box(L, P - V(.65f, Size), V(1.3f, Size * 2.f), C);
        Box(L, P - V(Size * .73f, .65f), V(1.46f * Size, 1.3f), C);
        if (Size > 3.5f) Dot(L, P, 2.8f, C);
    }
    void Label(int32 L, V P, const FString& Value, int32 Font, FLinearColor Colour) const
    {
        const auto B = Geo.ToPaintGeometry(V(340.f, 28.f),
            FSlateLayoutTransform(FMath::Min(Ratio.X, Ratio.Y), P * Ratio));
        FSlateDrawElement::MakeText(Out, Base + L, B, Value, FCoreStyle::GetDefaultFontStyle(TEXT("Bold"), Font),
            ESlateDrawEffect::None, Colour);
    }
};

struct FArtwork
{
    FPlanetArt Planet;
    FTownArt Town;
    FSprite Shadow, Balloon, PlaneArt, Hit, Mail[8];

    void Load(bool bFull)
    {
        Planet.Load();
        Town.Load();
        Shadow.Load(TEXT("Shadow"));
        if (!bFull) return;
        Balloon.Load(TEXT("Airship"));
        PlaneArt.Load(TEXT("Plane"));
        Hit.Load(TEXT("Hit"));
        for (int32 I = 0; I < 8; ++I) Mail[I].Load(FString::Printf(TEXT("PageFlutter%d"), I));
    }
    const FSlateBrush* Icon(int32 Kind) const
    {
        if (const FSlateBrush* B = Planet.Icon(Kind == 0 ? 7 : Kind)) return B;
        static constexpr int32 Fallback[] = { 1,4,8,2,7,9,6 };
        return Kind >= 0 && Kind <= 6 ? Town.Building(Fallback[Kind]) : nullptr;
    }
};

static uint32 Accent(int32 Theme)
{
    static constexpr uint32 Colours[] = { 0xffe138, 0xff8fc3, 0xff983d, 0xffed62, 0xa8ff65, 0x72deff, 0xd5a0ff };
    return Colours[FMath::Clamp(Theme, 0, 6)];
}

// Per-building animation is tied to map coordinates, so scenery keeps its
// phase while panning. Always leave the footprint anchored to its hex.
static void Animate(const FPaint& P, int32 L, V Feet, float Size, int32 Theme, float T, float Alpha)
{
    if (Size < 23.f || Alpha < .45f) return;
    const float Beat = Loop(.55f*T);
    const V Top = Feet - V(0,Size * .82f);
    if (Theme == 4 || Theme == 2)
    {
        for (int32 K = 0; K < 2; ++K)
        {
            const float F = Loop(Beat + K*.5f);
            const V Puff = Top + V(.12f * FMath::Sin(2.2f*T + F), .12f - .35f*F) * Size;
            P.Arc(L, Puff, V(.074f,.048f) * (Size*(.5f + F)), 0, Tau,
                Dye(0xfffff5, .83f*Alpha*(1.f-F)), 1.f+F*1.2f, 9);
        }
    }
    else if (Theme == 5)
    {
        const V R = V(.05f + .22f*Beat,.05f + .18f*Beat)*Size;
        for (float A : { -.65f, 2.49f })
            P.Arc(L, Top, R, A, 1.3f, Dye(0xa8fcff, Alpha*(1.f-Beat)), 1.9f, 7);
    }
    else if (Theme == 6)
    {
        P.Arc(L, Feet-V(0,.26f*Size), V(.45f,.14f)*Size, T*2.f, 2.7f, Dye(0x9eff6a, Alpha), 1.8f, 10);
        P.Twinkle(L+1, Top + V(.31f*FMath::Cos(2.f*T),.14f*FMath::Sin(2.f*T))*Size,
            Size*.073f, Dye(0xeaff95, Alpha));
    }
    else
    {
        const float Flare = Glow(3.8f*T);
        P.Twinkle(L, Top+V(.22f,.08f)*Size, Size*.10f*Flare, Dye(0xfffbc1, Alpha*Flare));
    }
}

struct FMarker
{
    V Base = V(0,0);
    float Size = 0.f, Alpha = 0.f, Depth = 0.f;
    V Middle() const { return Base - V(0,.34f * Size); }
    bool Visible() const { return Size > 1.f && Alpha > .015f; }
    float PickScore(V P) const
    {
        // Prioritize the nearest body. This also lets a user pick the foot
        // of a distant settlement when two sprites touch at the horizon.
        const V D = P - Middle();
        return (D.X*D.X + D.Y*D.Y*.84f) / FMath::Max(49.f,.30f*Size*Size);
    }
};

static FMarker Marker(const FView& View, int32 Key)
{
    const V A = Axial(Address(Key));
    const float R = View.Radius(A);
    if (R >= .96f) return {};
    const float Depth = FMath::Cos(R * Tau*.25f);
    const float Scale = FMath::Min(1.98f, View.Zoom * View.PlateScale());
    const float Size = (Key > 0 ? 54.f : 47.f) * Scale * (.24f+.76f*Depth);
    const V Ground = View.Project(A) + V(0,Size*.14f);
    if (Ground.X < -Size || Ground.X > Width+Size || Ground.Y < -Size || Ground.Y > Height+Size) return {};
    return { Ground, Size, Unit((.96f-R)*9.f), Depth };
}

static int32 Pick(const FView& View, const ADreamController& PC, V Pointer)
{
    int32 Best = 0;
    float Score = 1.f;
    for (const FPlanetNode& N : PC.PlanetNodes)
    {
        const FMarker M = Marker(View,N.Key);
        if (!M.Visible() || M.Alpha < .18f) continue;
        const float Test = M.PickScore(Pointer);
        if (Test < Score) { Best = N.Key; Score = Test; }
    }
    if (Best != 0) return Best;
    const Hex H = Nearest(View.Under(Pointer));
    if (View.Radius(Axial(H)) > .88f) return 0;
    const int32 Town = DreamPlanet::HomeAt(H);
    const int32 Key = Town ? Town : -DreamPlanet::SiteAt(H);
    return Key && PC.FindNode(Key) ? Key : 0;
}

class SPlanetIcon final : public SLeafWidget
{
public:
    SLATE_BEGIN_ARGS(SPlanetIcon) {}
    SLATE_END_ARGS()

    void Construct(const FArguments&, int32 Theme, float Size)
    {
        Kind = FMath::Clamp(Theme,0,6);
        Edge = FMath::Max(Size,1.f);
        Art.Load(false);
        ForceVolatile(true);
    }
    virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(Edge, Edge); }
    virtual void Tick(const FGeometry& Geo, const double Now, const float Delta) override
    {
        SLeafWidget::Tick(Geo,Now,Delta);
        Clock += FMath::Min(Delta,.1f);
    }
    virtual int32 OnPaint(const FPaintArgs&, const FGeometry& Geo, const FSlateRect&,
        FSlateWindowElementList& Out, int32 LayerId, const FWidgetStyle&, bool) const override
    {
        const auto Extent = Geo.GetLocalSize();
        const float D = FMath::Min(float(Extent.X),float(Extent.Y));
        const FPaint P(Geo,Out,LayerId,V(1,1));
        const V Feet(float(Extent.X)*.5f, float(Extent.Y)*.5f+.39f*D);
        const V S(D*.9f,D*.81f);
        P.Sprite(0,Art.Shadow.Get(),Feet,V(D*.82f,D*.22f),.36f);
        P.Sprite(1,Art.Icon(Kind),Feet-V(0,.39f*D),S);
        Animate(P,2,Feet,D*.88f,Kind,Clock,1.f);
        return LayerId+3;
    }
private:
    FArtwork Art;
    int32 Kind = 0;
    float Edge = 1.f, Clock = 0.f;
};

class SPlanetBoard final : public SLeafWidget
{
public:
    SLATE_BEGIN_ARGS(SPlanetBoard) {}
    SLATE_END_ARGS()

    void Construct(const FArguments&, ADreamController* PC)
    {
        Owner = PC;
        Art.Load(true);
        SetClipping(EWidgetClipping::ClipToBounds);
        ForceVolatile(true);
        SetCursor(TOptional<EMouseCursor::Type>(EMouseCursor::Hand));
    }

    virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(Width, Height); }

    virtual void Tick(const FGeometry& Geo, const double Now, const float Delta) override
    {
        SLeafWidget::Tick(Geo, Now, Delta);
        ADreamController* PC = Owner.Get();
        if (!PC || !PC->bShowPlanet) { bInitial = true; return; }
        const float DT = FMath::Min(.1f, Delta);
        Clock += DT;
        const V Next(float(PC->PlanetQ), float(PC->PlanetR));
        const float Zoom = FMath::Clamp(PC->PlanetZoom, MinZoom, MaxZoom);
        if (bInitial || (Next - Requested).SizeSquared() > 36.f)
        {
            bInitial = false;
            View.Centre = Requested = Goal = Next;
            View.Zoom = Zoom;
            bAnchored = false;
            Hover = 0;
        }
        else if ((Next-Requested).SizeSquared() > .01f)
        {
            // A jump from the coordinate bar, Home or WASD cancels any
            // unfinished pointer-anchored zoom. Never pull the camera back.
            Requested = Goal = Next;
            bAnchored = false;
        }
        const float Ease = 1.f - FMath::Exp(-13.f * DT);
        const V Before = View.DragAnchor(ZoomAt);
        View.Zoom += (Zoom - View.Zoom) * Ease;
        if (FMath::Abs(Zoom - View.Zoom) < .001f) View.Zoom = Zoom;
        if (bAnchored)
        {
            RequestCentre(*PC, View.Centre + Before - View.DragAnchor(ZoomAt));
            if (View.Zoom == Zoom) bAnchored = false;
        }
        else View.Centre += (Goal - View.Centre) * Ease;
        if (!HasMouseCapture()) bDragged = false;
        Hover = bInside && !bDragged ? Pick(View,*PC,Mouse) : 0;
    }

    virtual FReply OnMouseButtonDown(const FGeometry& Geo, const FPointerEvent& E) override
    {
        ADreamController* PC = Owner.Get();
        if (!PC) return FReply::Unhandled();
        if (E.GetEffectingButton() == EKeys::MiddleMouseButton)
        {
            if (PC->PlanetHome > 0)
            {
                const Hex H = DreamPlanet::Home(PC->PlanetHome);
                PC->PlanetZoom = 1.f;
                bAnchored = false;
                Goal = Axial(H);
                PC->MovePlanet(H.q,H.r);
                PC->SelectPlanet(PC->PlanetHome);
            }
            return FReply::Handled();
        }
        if (E.GetEffectingButton() != EKeys::LeftMouseButton && E.GetEffectingButton() != EKeys::RightMouseButton)
            return FReply::Unhandled();
        Press = Previous = Mouse = FView::Pointer(Geo,E);
        bInside = true;
        bDragged = false;
        bRight = E.GetEffectingButton() == EKeys::RightMouseButton;
        return FReply::Handled().CaptureMouse(SharedThis(this));
    }

    virtual FReply OnMouseMove(const FGeometry& Geo, const FPointerEvent& E) override
    {
        Mouse = FView::Pointer(Geo,E);
        bInside = Mouse.X >= 0 && Mouse.X <= Width && Mouse.Y >= 0 && Mouse.Y <= Height;
        ADreamController* PC = Owner.Get();
        if (PC && HasMouseCapture() && E.IsMouseButtonDown(bRight ? EKeys::RightMouseButton : EKeys::LeftMouseButton))
        {
            if ((Mouse - Press).SizeSquared() >= 12.f) bDragged = true;
            if (bDragged)
            {
                bAnchored = false;
                RequestCentre(*PC, View.Centre + View.DragAnchor(Previous) - View.DragAnchor(Mouse));
                Previous = Mouse;
                Hover = 0;
            }
        }
        return FReply::Handled();
    }

    virtual FReply OnMouseButtonUp(const FGeometry& Geo, const FPointerEvent& E) override
    {
        if (!HasMouseCapture() || E.GetEffectingButton() != (bRight ? EKeys::RightMouseButton : EKeys::LeftMouseButton))
            return FReply::Unhandled();
        Mouse = FView::Pointer(Geo,E);
        if (!bDragged && !bRight && (Mouse-Press).SizeSquared() < 12.f)
        {
            if (ADreamController* PC = Owner.Get())
            {
                const int32 Key = Pick(View,*PC,Mouse);
                if (Key != 0) PC->SelectPlanet(Key);
            }
        }
        bDragged = false;
        return FReply::Handled().ReleaseMouseCapture();
    }

    virtual FReply OnMouseWheel(const FGeometry& Geo, const FPointerEvent& E) override
    {
        if (ADreamController* PC = Owner.Get())
        {
            ZoomAt = Mouse = FView::Pointer(Geo,E);
            bAnchored = true;
            PC->PlanetZoom = FMath::Clamp(PC->PlanetZoom + .15f*E.GetWheelDelta(),MinZoom,MaxZoom);
        }
        return FReply::Handled();
    }

    virtual void OnMouseLeave(const FPointerEvent& Event) override
    {
        bInside = false;
        Hover = 0;
        SLeafWidget::OnMouseLeave(Event);
    }

private:
    TWeakObjectPtr<ADreamController> Owner;
    FArtwork Art;
    FView View;
    float Clock = 0.f;
    int32 Hover = 0;
    bool bInitial = true, bRight = false, bDragged = false, bInside = false, bAnchored = false;
    V Requested = V(0,0), Goal = V(0,0), ZoomAt = V(0,0);
    V Mouse = V(0,0), Previous = V(0,0), Press = V(0,0);

    void RequestCentre(ADreamController& PC, V Proposed)
    {
        const Hex H = Nearest(Proposed);
        if (H.q != PC.PlanetQ || H.r != PC.PlanetR) PC.MovePlanet(H.q,H.r);
        Requested = V(float(PC.PlanetQ),float(PC.PlanetR));
        if (PC.PlanetQ != H.q) Proposed.X = Requested.X;
        if (PC.PlanetR != H.r) Proposed.Y = Requested.Y;
        Goal = View.Centre = Proposed;
    }

    void Orbit(const FPaint& P) const
    {
        const V Pivot = View.Pivot();
        const float Scale = View.PlateScale();
        const V Shift = Pivot * (1.f-Scale);
        P.Box(0,V(0,0),V(Width,Height),Dye(0x0a133e));
        P.Image(1,Art.Planet.Backdrop(),Shift,V(Width,Height)*Scale);
        // Pulse the atmospheric rim, catching the bright sun on the west.
        const V Rim(447.5f,240.f);
        const V RimCentre = Shift + V(449.f,293.f) * Scale;
        const float Pulse = Glow(1.9f*Clock);
        P.Arc(2,RimCentre,Rim*Scale,0,Tau,Dye(0x49fff9,.10f+.14f*Pulse),5.f,108);
        P.Arc(2,RimCentre,Rim*Scale,3.65f,.96f,Dye(0xfffbbe,.28f+.46f*Pulse),2.f,42);
        const V Sun = Shift+V(160,107)*Scale;
        P.Twinkle(3,Sun,8.f+7.f*Pulse,Dye(0xfffdeb,.94f));
        for (int32 I=0; I<82; ++I)
        {
            const uint32 H=DreamTown::Mix(uint32(I+17));
            const V Star(float(H%895u)+4.f, float((H>>12)%558u)+3.f);
            if (FView::Divide(Star-V(449.f,293.f),Rim).SizeSquared() < 1.08f) continue;
            const float Shine = Glow(.3f*I+Clock*(.8f+.035f*(H%67u)));
            const V At = Shift+Star*Scale;
            if (Shine > .66f) P.Twinkle(3,At,(Shine-.66f)*11.f,Dye(I%3 ? 0x98fbff : 0xffefae,Shine));
            else P.Dot(3,At,1.35f,Dye(0xfdfbff,.25f+Shine));
        }
        const float Fall = Loop(Clock*.104f+.028f)*5.f;
        if (Fall < 1.f)
        {
            const V Head = Shift + V(735.f-440.f*Fall,2.f+56.f*Fall)*Scale;
            for (int32 I=0; I<6; ++I)
                P.Line(4,Head+V(11,-1.4f)*float(I),Head+V(11,-1.4f)*float(I+1),
                    Dye(I<2 ? 0xfffdc8 : 0xff92d4, (1.f-I*.15f)*Unit(Fall*14.f)*Unit((1.f-Fall)*7.f)), 2.3f-I*.28f);
            P.Twinkle(4,Head,4.f,Dye(0xfffbea));
        }
    }

    void Grass(const FPaint& P) const
    {
        const Hex Cell = Nearest(View.Centre);
        // One half of each hex suffices. Adjacent cells draw the other half
        // once, which avoids doubled lines and seams under fractional pan.
        for (int32 R=-8; R<=8; ++R)
        for (int32 Q=-9; Q<=9; ++Q)
        {
            const Hex H = {Cell.q+Q,Cell.r+R};
            const V A = Axial(H);
            const float Distance = View.Radius(A);
            if (Distance > .96f) continue;
            const V Pos = View.Project(A);
            if (Pos.X < -155 || Pos.X > Width+155 || Pos.Y < -145 || Pos.Y > Height+145) continue;
            const float Fade = Unit((.96f-Distance)*3.5f);
            TArray<V> Points;
            Points.Reserve(4);
            for (int32 K=0; K<4; ++K) Points.Add(View.Project(A+Corner(K)));
            P.Path(5,MoveTemp(Points),Dye(0x264729,.30f*Fade),1.f);
            if (DreamPlanet::HomeAt(H) || DreamPlanet::SiteAt(H)) continue;
            const uint32 Hash = Seed(H);
            const float Depth = FMath::Cos(Tau*.25f*Distance);
            const float W = View.Zoom * (.27f+.73f*Depth);
            const float Phase = Clock*1.7f + float(Hash%143u);
            if (Hash%10u <= 3u)
            {
                const float S = (29.f + float((Hash>>5)%19u))*W;
                const V Tree = Pos + V(.12f*float(int32(Hash%53u)-26),-S*.13f);
                P.Sprite(6,Art.Planet.Icon(8),Tree,V(S,S*(.91f+.025f*FMath::Sin(Phase))),Fade);
                if ((Hash&32u) && Distance < .65f)
                    P.Sprite(6,Art.Planet.Icon(8),Pos+V(.30f,.05f)*S,V(.58f,.55f)*S,Fade);
            }
            else if (Hash%10u == 5u && Distance < .73f)
            {
                // Scattered buttercups and butterflies animate with the wind.
                const V Dash = Pos+V(4.f*FMath::Sin(Phase),1.4f*FMath::Cos(Phase*2.f))*W;
                P.Dot(6,Pos+V(-3,2)*W,2.4f*W,Dye(0xfffead,Fade));
                P.Dot(6,Pos+V(2,0)*W,2.1f*W,Dye(0xffdb35,Fade));
                P.Line(6,Dash+V(-1,-5)*W,Dash+V(-3,-6.f-1.8f*Glow(Phase*6.f))*W,Dye(0xff90b9,Fade),1.8f);
            }
        }
    }

    void Border(const FPaint& P, int32 Key, float Scale, uint32 Colour, float Weight, float Alpha) const
    {
        const V A = Axial(Address(Key));
        TArray<V> Hexagon;
        Hexagon.Reserve(7);
        for (int32 K=0; K<=6; ++K) Hexagon.Add(View.Project(A+Corner(K)*Scale));
        P.Path(8,MoveTemp(Hexagon),Dye(Colour,Alpha),Weight);
    }

    void Influence(const FPaint& P,const ADreamController& PC) const
    {
        if (!PC.PlanetSelection) return;
        const FPlanetNode* Selected = PC.FindNode(PC.PlanetSelection);
        if (!Selected) return;
        const Hex Target = Address(Selected->Key);
        if (View.Radius(Axial(Target)) > .93f) return;
        // Trace the actual axial reach, including all six straight sides.
        // Ignore points on the hidden side instead of connecting clipped ends.
        const int32 Radius = DreamPlanet::Reach(Selected->Key < 0 ? -Selected->Key : 0);
        const uint32 Colour = Selected->Owner == PC.PlanetHome ? 0x36f4fe : 0xff965e;
        TArray<V> Arc;
        for (int32 Side=0; Side<6; ++Side)
        {
            const V A = Axial(DreamPlanet::Neighbor({},Side));
            const V B = Axial(DreamPlanet::Neighbor({},(Side+1)%6));
            for (int32 I=0; I<=Radius*2; ++I)
            {
                if (I == 0 && Side > 0) continue;
                const V H = Axial(Target) + (A + (B-A)*(float(I)/(Radius*2))) * (Radius+.38f);
                if (View.Radius(H) < .96f) Arc.Add(View.Project(H));
                else if (Arc.Num())
                {
                    P.Path(7,MoveTemp(Arc),Dye(Colour,.80f),1.8f);
                    Arc.Reset();
                }
            }
        }
        P.Path(7,MoveTemp(Arc),Dye(Colour,.80f),1.8f);
        if (Selected->Owner == PC.PlanetHome || !Selected->bReach) return;
        const FPlanetNode* Origin = nullptr;
        int32 NearestDistance = 100;
        for (const FPlanetNode& N : PC.PlanetNodes)
        {
            if (N.Owner != PC.PlanetHome) continue;
            const int32 D = DreamPlanet::Distance(Address(N.Key),Target);
            if (D <= DreamPlanet::Reach(N.Key < 0 ? -N.Key : 0) && D < NearestDistance)
            {
                NearestDistance = D;
                Origin = &N;
            }
        }
        if (!Origin || View.Radius(Axial(Address(Origin->Key))) > .93f) return;
        const V A = View.Project(Axial(Address(Origin->Key)));
        const V B = View.Project(Axial(Target));
        const float Bend = FMath::Min(80.f, FMath::Sqrt((A-B).SizeSquared())*.18f);
        const auto Route = [A,B,Bend](float U) { return A+(B-A)*U - V(0,4.f*Bend*U*(1.f-U)); };
        const int32 Count = FMath::Clamp(FMath::RoundToInt(FMath::Sqrt((A-B).SizeSquared())/17.f),4,32);
        for (int32 I=0; I<Count; ++I)
        {
            const float U = (I + Loop(Clock*1.5f))/Count;
            const V Start = Route(U), End = Route(FMath::Min(1.f,U+.51f/Count));
            P.Line(9,Start,End,Dye(Ink,.87f),3.4f);
            P.Line(10,Start,End,Dye(0xfffbd2),1.5f);
        }
        const float Position = Loop(Clock*.28f);
        P.Sprite(19,Art.Mail[FMath::FloorToInt(Clock*10.f)%8].Get(),Route(Position),V(22,18),
            Unit(Position*7.f)*Unit((1.f-Position)*7.f));
    }

    void Flag(const FPaint& P, const FMarker& M, uint32 Colour, float Phase, float A) const
    {
        const float S = M.Size;
        const V Pole = M.Base+V(.34f,-.36f)*S;
        const V Top = Pole-V(0,.49f*S);
        const float Wave = .025f*FMath::Sin(4.f*Clock+Phase);
        P.Line(14,Pole,Top,Dye(Ink,A),2.f);
        const V Mid = Top+V(.115f,.067f+Wave)*S;
        const V Tip = Top+V(.23f,.064f-Wave)*S;
        const V Left = Top+V(0,.061f)*S;
        P.Path(15,{ Left,Mid,Tip },Dye(Ink,A),S*.145f+1.8f);
        P.Path(16,{ Left,Mid,Tip },Dye(Colour,A),S*.136f);
        P.Dot(17,Top,2.6f,Dye(0xfff7c4,A));
    }

    void Settlement(const FPaint& P,const ADreamController& PC,const FPlanetNode& N) const
    {
        const FMarker M = Marker(View,N.Key);
        if (!M.Visible()) return;
        const bool Selected = N.Key == PC.PlanetSelection, UnderMouse = N.Key == Hover;
        const bool Ours = N.Owner == PC.PlanetHome && N.Owner != 0;
        const bool Match = PlanetMatches(PC,N);
        const bool Bright = Selected || UnderMouse || Match;
        const bool Pin = PC.PlanetBookmarks.Contains(N.Key);
        const int32 Kind = ThemeOf(N.Key);
        const float A = M.Alpha * (Bright ? 1.f : .24f);
        const uint32 Colour = Ours ? Sunshine : N.Owner == 0 ? Accent(Kind) : N.bBot ? 0xb18aff : Berry;
        const float T = Clock + float(Seed(Address(N.Key))%101u)*.1f;
        const float Pulse = Glow(4.f*Clock);
        const V Feet = M.Base;
        const float S = M.Size * (Selected ? 1.15f : UnderMouse ? 1.10f : 1.f);
        const float Lift = UnderMouse ? 3.5f : Selected ? 1.5f*Pulse : 0.f;
        if (Selected || UnderMouse)
        {
            Border(P,N.Key,.96f,Ink,4.6f,A);
            Border(P,N.Key,.96f,Selected ? Sunshine : 0xffffff,2.4f,A);
            Border(P,N.Key,.63f+Pulse*.20f,0xfff9a5,1.2f,A*(1.f-Pulse*.65f));
        }
        else if (Ours || (Match && PC.PlanetFilter != 0))
        {
            Border(P,N.Key,.89f,Ink,3.1f,A*.75f);
            Border(P,N.Key,.89f,Ours ? Sunshine : Mint,1.8f,A);
        }
        P.Image(11,Art.Shadow.Get(),Feet-V(.46f,.177f)*S,V(.92f,.27f)*S,Dye(0x183731,A*.35f));
        if (Ours || Selected || UnderMouse || N.bBusy)
        {
            const uint32 Ring = N.bBusy ? 0xff4b37 : Ours ? Sunshine : Mint;
            P.Arc(12,Feet,V(.56f,.216f)*S,0,Tau,Dye(Ink,.87f*A),3.6f);
            P.Arc(12,Feet,V(.56f,.216f)*S,0,Tau,Dye(Ring,A),2.2f);
        }
        const V At = Feet - V(0,S*(Kind == 0 ? .332f : .375f) + Lift);
        P.Sprite(13,Art.Icon(Kind),At,V(S,S*.91f),A);
        if (Bright) Animate(P,14,Feet-V(0,Lift),S,Kind,T,A);
        if (N.Owner != 0 && M.Size >= 18.f && Bright)
            Flag(P,M,Colour,T,A);
        if (N.bOnline && !N.bBot && N.Key > 0 && M.Size >= 24.f && Bright)
        {
            const V Beacon = Feet+V(-.37f,-.63f)*S;
            P.Dot(17,Beacon,7.f,Dye(Ink,A));
            P.Dot(18,Beacon,4.3f,Dye(0x73ff9b,A));
        }
        if (N.Shield > 0 && M.Size > 21.f && Bright)
        {
            P.Arc(17,At,V(.53f,.50f)*S,3.20f,3.04f,Dye(0x41ccff,A*.82f),2.f);
            P.Arc(18,At,V(.53f,.50f)*S,3.43f+Pulse*.69f,.52f,Dye(0xd5fbff,A),2.6f,7);
        }
        if (Pin && Bright)
        {
            const V Star = At+V(-.32f,-.44f)*S;
            P.Twinkle(18,Star,7.f,Dye(Ink,A));
            P.Twinkle(19,Star,5.1f,Dye(Sunshine,A));
        }
        if (N.bBusy && Bright)
        {
            const float HitPhase = Loop(T*1.74f);
            const V Blast = At+V(.28f*FMath::Cos(T*3.6f),-.17f-HitPhase*.28f)*S;
            P.Sprite(18,Art.Hit.Get(),Blast,V(.43f,.43f)*S, A*(1.f-HitPhase*.78f));
            P.Arc(17,Feet,V(.58f,.22f)*(S*(1.f+.42f*HitPhase)),0,Tau,Dye(0xff5029,A*(1.f-HitPhase)),2.4f);
        }
    }

    void Traffic(const FPaint& P) const
    {
        const V Pivot = View.Pivot();
        const float Scale = View.PlateScale();
        const V Shift = Pivot * (1.f-Scale);
        // Kang and Kodos skim the north rim before diving off the west edge.
        // Their orbit is independent of town positions and never intercepts input.
        const float UFOTime = Loop(.029f*Clock+.16f);
        const float X = 976.f - UFOTime*1120.f;
        const float Y = 39.f + 56.f*((X-470.f)/470.f)*((X-470.f)/470.f) + 9.f*FMath::Sin(Clock*1.65f);
        const float W = (59.f+18.f*Glow(Clock*.42f));
        const V Craft(X,Y);
        if (X >= -W && X <= Width+W)
        {
            for (int32 I=0; I<4; ++I)
            {
                const float F = Loop(Clock*1.6f + I*.25f);
                P.Twinkle(20,Craft+V(W*(.45f+.47f*F),6.f*FMath::Sin(Clock*3.f+I)),
                    3.3f*(1.f-F),Dye(0xdcff7e,1.f-F));
            }
            P.Sprite(21,Art.Planet.Icon(9),Craft,V(W,W));
            P.Twinkle(22,Craft+V(-.16f,-.16f)*W,1.5f+2.f*Glow(Clock*5.f),Dye(0xffffff,.92f));
        }

        const float Drift = Loop(.018f*Clock + .125f);
        const V Kite = V(-50.f+Drift*1010.f, 46.f+14.f*FMath::Sin(Clock*.83f)+6.f*FMath::Cos(Clock*2.f));
        P.Sprite(20,Art.Balloon.Get(),Kite,V(36,43));
        const float Jet = Loop(.062f*Clock+.21f);
        const V Flyer(-85.f+1080.f*Jet, Height-30.f-12.f*FMath::Sin(Clock*.74f));
        for (int32 K=0; K<3; ++K)
        {
            const float F=Loop(Clock*2.f+K/3.f);
            P.Line(20,Flyer+V(-26.f-49.f*F,K*2.f),Flyer+V(-37.f-49.f*F,K*2.f),Dye(0xffeda8,(1.f-F)*.7f),1.3f);
        }
        P.Sprite(21,Art.PlaneArt.Get(),Flyer,V(56,30));
        // Highlights run along the two painted rivers with the moving sun.
        for (int32 K=0; K<6; ++K)
        {
            static const V Ripples[] = { V(183,155),V(140,188),V(93,210),V(739,383),V(648,423),V(559,465) };
            const float Wave = Glow(Clock*2.9f+K*1.71f);
            P.Twinkle(20,Shift+(Ripples[K]+V(-Wave*7.f,Wave*2.f))*Scale,Wave*3.5f,Dye(0xfcffff,Wave));
        }
    }

    struct FTag
    {
        V Top = V(0,0), Size = V(0,0);
        bool Intersects(const FTag& Other) const
        {
            return Other.Size.X > 0 && Top.X < Other.Top.X+Other.Size.X+5 && Top.X+Size.X+5 > Other.Top.X &&
                Top.Y < Other.Top.Y+Other.Size.Y+5 && Top.Y+Size.Y+5 > Other.Top.Y;
        }
    };

    FTag Caption(const FPaint& P, const ADreamController& PC, int32 Key, const FTag& Avoid, int32 L) const
    {
        const FPlanetNode* N = Key ? PC.FindNode(Key) : nullptr;
        if (!N) return {};
        const FMarker M = Marker(View, Key);
        if (!M.Visible() || M.Alpha < .23f || M.Base.X < 0 || M.Base.X > Width ||
            M.Base.Y < 0 || M.Base.Y > Height+M.Size*.65f) return {};
        const bool Mine = Key == PC.PlanetHome;
        const bool Chosen = Key == PC.PlanetSelection;
        const uint32 Tone = Chosen ? Sunshine : Mine ? Mint : 0xffffff;
        const FString Title = Key < 0 ? FString(UTF8_TO_TCHAR(DreamPlanet::Name(-Key))) :
            (Mine ? FString(TEXT("My Springfield")) : N->Name);
        const Hex H = Address(Key);
        const FString Text = FString::Printf(TEXT("%s   %d, %d"), *Title,H.q,H.r);
        const auto Font = FCoreStyle::GetDefaultFontStyle(TEXT("Bold"),10);
        const auto Metrics = FSlateApplication::Get().GetRenderer()->GetFontMeasureService();
        const float W = float(Metrics->Measure(Text,Font).X)+19.f;
        const float X = FMath::Clamp(M.Base.X - W*.5f, 5.f, Width-W-5.f);
        const float Below = M.Base.Y + 9.f, Above = M.Base.Y-M.Size-29.f;
        FTag CaptionBounds{ V(X,Below), V(W,23.f) };
        if (Below+24.f > Height || CaptionBounds.Intersects(Avoid)) CaptionBounds.Top.Y = FMath::Max(3.f,Above);
        if (CaptionBounds.Intersects(Avoid))
        {
            // When two selected buildings touch, stack both labels instead of
            // covering the previous text with a second opaque box.
            CaptionBounds.Top.Y = Avoid.Top.Y < 36.f ? Avoid.Top.Y+28.f : Avoid.Top.Y-28.f;
        }
        const V Near(FMath::Clamp(M.Base.X,X+3.f,X+W-3.f),CaptionBounds.Top.Y < M.Base.Y ? CaptionBounds.Top.Y+23.f : CaptionBounds.Top.Y);
        const V End = CaptionBounds.Top.Y < M.Base.Y ? M.Base-V(0,.83f*M.Size) : M.Base;
        P.Line(L,End,Near,Dye(Ink),3.f);
        P.Line(L+1,End,Near,Dye(Tone),1.3f);
        P.Box(L+2,CaptionBounds.Top+V(-1,1),CaptionBounds.Size+V(2,2),Dye(Ink,.78f));
        P.Box(L+3,CaptionBounds.Top,CaptionBounds.Size,Dye(Tone));
        P.Box(L+4,CaptionBounds.Top+V(1.4f,1.4f),CaptionBounds.Size-V(2.8f,2.8f),Dye(Ink,.98f));
        P.Label(L+5,CaptionBounds.Top+V(9,3),Text,10,Dye(Tone));
        return CaptionBounds;
    }

    virtual int32 OnPaint(const FPaintArgs&, const FGeometry& Geo, const FSlateRect&,
        FSlateWindowElementList& Out, int32 LayerId, const FWidgetStyle&, bool) const override
    {
        const ADreamController* PC = Owner.Get();
        if (!PC || !PC->bShowPlanet) return LayerId;
        const FPaint P(Geo,Out,LayerId,FView::Fit(Geo));
        Orbit(P);
        Grass(P);
        Influence(P,*PC);
        for (const FPlanetNode& N : PC->PlanetNodes) Settlement(P,*PC,N);
        Traffic(P);
        const FTag Selected = Caption(P,*PC,PC->PlanetSelection,FTag{},23);
        if (Hover && Hover != PC->PlanetSelection) Caption(P,*PC,Hover,Selected,29);
        else if (PC->PlanetHome != PC->PlanetSelection) Caption(P,*PC,PC->PlanetHome,Selected,29);
        return LayerId+34;
    }
};
}

TSharedRef<SWidget> MakePlanetBoard(ADreamController* PC)
{
    return SNew(SpringfieldPlanetBoard::SPlanetBoard,PC);
}

TSharedRef<SWidget> MakePlanetSiteIcon(int32 Theme, float Size)
{
    return SNew(SpringfieldPlanetBoard::SPlanetIcon,Theme,Size);
}

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDreamPlanetBoardTest, "TheSimpsonsUE5.Planet.Board",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FDreamPlanetBoardTest::RunTest(const FString&)
{
    using namespace SpringfieldPlanetBoard;
    for (float Z : { MinZoom, 1.f, 1.55f, MaxZoom })
    {
        FView View;
        View.Zoom = Z;
        View.Centre = V(-30.2f,15.13f);
        for (int32 I=-9; I<=9; ++I)
        for (int32 J=-9; J<=9; ++J)
        {
            const Hex H = { -30+I,15+J };
            const V A = Axial(H);
            if (View.Radius(A) >= .94f) continue;
            const V Back = View.Under(View.Project(A));
            const Hex Picked = Nearest(Back);
            TestTrue(TEXT("A projected settlement maps back to the same axial site"),
                Picked.q == H.q && Picked.r == H.r && (Back-A).SizeSquared() < .0001f);
        }
        const V Target(515.f,335.f);
        const V Before = View.DragAnchor(Target);
        View.Zoom = 1.7f;
        View.Centre += Before-View.DragAnchor(Target);
        TestTrue(TEXT("Zoom keeps the selected surface point under the cursor"),
            (View.Project(Before)-Target).SizeSquared() < .001f);
    }
    for (int32 I=0; I<6; ++I)
    {
        const V N = Axial(DreamPlanet::Neighbor({},I));
        TestTrue(TEXT("Adjacent hexagons share exact corners"),
            (N+Corner(I+5)-Corner(I+1)).SizeSquared() < .00001f);
    }
    return true;
}
#endif
