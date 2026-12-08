#include "TownMap.h"

#include "DreamTown.h"
#include "TownArt.h"
#include "CrewArt.h"
#include "CrewWalk.h"
#include "TownFootprints.h"
#include "QuestClues.h"
#include "ShopArt.h"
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
constexpr int32 Lots = DreamTown::Plots;
static_assert(Lots == 25, "The original 5x5 block is the reference for street scaling.");
static_assert(DreamTown::Kinds == TownFootprints::BuildingCount);
using V = FVector2f;

static V Project(float Column, float Row)
{
    return V(Width * .5f + (Column - Row) * DX, Apex + (Column + Row) * DY);
}

static V Centre(int32 Plot)
{
    return Project(float(DreamTown::Col(Plot)), float(DreamTown::Row(Plot)));
}

static bool InBounds(int32 Plot) { return DreamTown::IsPlot(Plot); }

// Keep the summit of the road network anchored below the skyline. The entire
// isometric layer, including sprites and footprints, shares this transform.
// The shop lawn, story prizes and sky keep their original visual scale.
static float GridFit(const DreamTown::Town& T)
{
    return float(DreamTown::Side)/float(FMath::Max(DreamTown::Side,DreamTown::SideOf(T)));
}
static V ToMap(const DreamTown::Town& T,V StreetPoint)
{
    const V Pivot=Project(-.5f,-.5f);
    return Pivot+(StreetPoint-Pivot)*GridFit(T);
}
static V ToStreet(const DreamTown::Town& T,V MapPoint)
{
    const V Pivot=Project(-.5f,-.5f);
    return Pivot+(MapPoint-Pivot)/GridFit(T);
}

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
        Image = Kind >= 1 && Kind <= DreamTown::Kinds ? Art->Building(Kind) : nullptr;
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
        NewCrew.Load();
        Lisa.Load(TEXT("FairyLisa"));
        Germ.Load(TEXT("Germ"));
        Mailbox.Load(TEXT("Mailbox"));
        Balloon.Load(TEXT("Airship"));
        Souvenirs.Load();
        DecorationArt.Load();
        SetClipping(EWidgetClipping::ClipToBounds);
        ForceVolatile(true);
        SetCursor(TOptional<EMouseCursor::Type>(EMouseCursor::Hand));
    }

    virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(Width, Height); }

    virtual void Tick(const FGeometry& Geometry, const double Now, const float Delta) override
    {
        SLeafWidget::Tick(Geometry, Now, Delta);
        const float Elapsed=FMath::Clamp(Delta,0.f,.1f);
        Clock=FMath::Fmod(Clock+Elapsed,7200.f);
        WalkTime+=Elapsed;
        const auto* Town=Bind.Read ? Bind.Read() : nullptr;
        if (!Town) { if (ResidentsOnFoot.known) ResidentsOnFoot.Reset(); return; }
        ResidentsOnFoot.Sync(*Town,Bind.Visiting && Bind.Visiting(),WalkTime);
        const int32 CurrentSide=DreamTown::SideOf(*Town);
        if (CurrentSide!=ShownSide)
        {
            ShownSide=CurrentSide;
            Hover=-1;
            View=FView{};
        }
        const int32 Focus=Bind.Selection ? Bind.Selection():-1;
        if (Focus!=FocusedPlot)
        {
            FocusedPlot=Focus;
            if (View.Zoom>1.f && DreamTown::OpenLot(*Town,Focus))
            {
                const V C=ToMap(*Town,Centre(Focus))*View.Zoom+View.Pan;
                if (C.X<48 || C.Y<94 || C.X>Width-48 || C.Y>Height-48)
                {
                    View.Pan+=V(Width*.5f,Height*.5f)-C;
                    View.ClampPan();
                    Hover=-1;
                }
            }
        }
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
        View.Zoom = FMath::Clamp(View.Zoom + Event.GetWheelDelta() * .16f, 1.f, 3.f);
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
    FSpringfieldCrewArt NewCrew;
    CrewWalk::Crowd ResidentsOnFoot;
    double WalkTime=0.;
    int32 ShownSide=0, FocusedPlot=-1;
    FQuestClues Souvenirs;
    FShopArt DecorationArt;
    float Clock = 0.f;
    int32 Hover = -1;

    int32 Hit(V P) const
    {
        const DreamTown::Town* Town = Bind.Read ? Bind.Read() : nullptr;
        if (!Town) return -1;
        P=ToStreet(*Town,P);
        const int32 Edge=DreamTown::SideOf(*Town)-1;
        const float U = (P.X - Width * .5f) / DX;
        const float T = (P.Y - Apex) / DY;
        const int32 Column = FMath::FloorToInt((T + U + 1.f) * .5f);
        const int32 Row = FMath::FloorToInt((T - U + 1.f) * .5f);
        const int32 Cell = Row >= 0 && Column >= 0 && Row <= Edge && Column <= Edge ? DreamTown::Lot(Column,Row) : -1;
        // Every plot has an unambiguous central target, even when the next
        // street has a tall roof. Outside it, prefer the frontmost visible roof.
        if (InBounds(Cell))
        {
            const V D = P - Centre(Cell);
            if (FMath::Abs(D.X) / DX + FMath::Abs(D.Y) / DY < .57f) return Cell;
        }
        for (int32 Depth = 2*Edge; Depth >= 0; --Depth)
        {
            for (int32 C = FMath::Max(0, Depth - Edge); C <= FMath::Min(Edge, Depth); ++C)
            {
                const int32 Plot = DreamTown::Lot(C,Depth-C);
                if (!Town->kind[Plot]) continue;
                const V Relative = P - Centre(Plot);
                if (TownFootprints::Contains(Town->kind[Plot], DX, DY, Relative.X, Relative.Y)) return Plot;
            }
        }
        return Cell;
    }

    void Streets(const FPaintBoard& P,const FPaintBoard& Landscape,const DreamTown::Town& T) const
    {
        Landscape.Image(0, Art->Backdrop(), V(0, 0), V(Width, Height));
        const float Flight = FMath::Fmod(Clock * 7.f + 154.f, Width + 100.f) - 50.f;
        Landscape.Grounded(1, Balloon.Get(), V(Flight, 56.f + FMath::Sin(Clock * .74f) * 5.f), 38, 46);
        const int32 Side=DreamTown::SideOf(T);
        const float Half=.5f*float(Side-1);
        const float ExtentRadius=Radius*float(Side)/float(DreamTown::Side);
        const V Middle=Project(Half,Half);
        P.Diamond(1, Middle + V(0, 5), ExtentRadius + 19, TownColour(0x244A29, .58f));
        P.Diamond(1, Middle, ExtentRadius + 18, TownColour(0x263548));
        P.Diamond(1, Middle, ExtentRadius + 15, TownColour(0xFBF4DB));
        P.Diamond(1, Middle, ExtentRadius + 9, TownColour(0x677183));
        P.Outline(2, Middle, ExtentRadius + 6, TownColour(0x38475D), 1.4f);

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
        for (int32 Plot = 0; Plot < DreamTown::Lots(T); ++Plot)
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
            const V C = Project(float(Side)-.18f, .25f + 1.44f * float(I));
            P.Diamond(4, C, 8, TownColour(0x284A2F, .5f), .36f);
            P.Grounded(5, Mailbox.Get(), C, 11, 23);
        }
    }

    // The three shop spots have no plot IDs, production, or defender stats.
    // Visitors see only the owner's displayed pieces. The lower-right lawn
    // is reserved for the owner's chapter rewards.
    void LawnDisplays(const FPaintBoard& P, const DreamTown::Town& T, bool bRival) const
    {
        static constexpr float Lawns[3][2]={{137.f,149.f},{683.f,149.f},{102.f,454.f}};
        for (int32 SlotIndex = 0; SlotIndex < 3; ++SlotIndex)
        {
            const int32 ItemId = DreamTown::Decor(T, SlotIndex);
            const auto* Sprite = DecorationArt.Icon(ItemId);
            if (!Sprite) continue;
            const V Foot(Lawns[SlotIndex][0], Lawns[SlotIndex][1]);
            const V Size = FPaintBoard::SizeOf(Sprite, 86.f, 71.f);
            const float Half = FMath::Clamp(Size.X * .6f, 29.f, 51.f);
            P.Diamond(1, Foot + V(0, 4), Half, TownColour(0x225929, .56f), .43f);
            P.Diamond(2, Foot, Half, TownColour(0x35482B), .43f);
            P.Diamond(2, Foot, Half - 2.f, TownColour(0xFFF2BA), .43f);
            P.Diamond(2, Foot, Half - 6.f, TownColour(0x90D242), .43f);
            P.Image(3, Sprite, Foot - V(.5f * Size.X, Size.Y - 6.f), Size);
            const float Light = FMath::Sin(Clock * 2.6f + float(SlotIndex) * 2.1f);
            if (Light > .4f)
            {
                const auto Tint = TownColour(0xFFF7B2, (Light - .4f) * 1.5f);
                const V Point = Foot - V(Size.X * .32f, Size.Y * .64f);
                const float Arm = 4.5f * Light;
                P.Line(4, Point - V(Arm, 0), Point + V(Arm, 0), Tint, 1.3f);
                P.Line(4, Point - V(0, Arm), Point + V(0, Arm), Tint, 1.3f);
            }
            if (!bRival)
            {
                const V Badge = Foot + V(Half * .44f, 1.f);
                P.Rect(4, Badge, V(15, 15), TownColour(0x10233F));
                P.Rect(4, Badge + V(1, 1), V(13, 13), TownColour(0x72E5D3));
                P.Text(5, Badge + V(4, 0), FString::FromInt(SlotIndex + 1), 9, TownColour(0x10233F));
            }
        }
    }

    // Permanent chapter prizes live on the southeast lawn, outside all
    // lots and the delivery lane. They have no collision or separate input.
    void StoryGarden(const FPaintBoard& P, const DreamTown::Town& T) const
    {
        static_assert(DreamTown::QuestCount==25 && DreamTown::QuestChapters==5);
        const int32 Earned = FMath::Clamp((T.questStep - 1) / 5, 0, 5);
        if (!Earned || !Souvenirs.Icon(0)) return;
        const V Green(704.f, 456.f);
        if (Earned == 5)
        {
            const auto* Founder = Souvenirs.Icon(4);
            // Keep the plinth planted. Only the reflected highlights move.
            P.Diamond(1, Green + V(0, 4), 49.f, TownColour(0x285735, .55f), .44f);
            P.Diamond(2, Green, 49.f, TownColour(0x70503D), .44f);
            P.Diamond(2, Green, 46.5f, TownColour(0xFFE49A), .44f);
            P.Diamond(2, Green, 41.f, TownColour(0x73C742), .44f);
            P.Grounded(3, Founder, Green + V(0, 5), 60.f, 76.f);
            for (int32 I = 0; I < 2; ++I)
            {
                const float Flare = FMath::Max(0.f, FMath::Sin(Clock * 2.8f + 3.14f * float(I)));
                if (Flare < .05f) continue;
                const auto Shine = TownColour(0xFFF8AA, Flare * Flare);
                const V Point = Green + (I == 0 ? V(-16, -47) : V(19, -31));
                const float Arm = Flare * 4.f;
                P.Line(4, Point - V(Arm, 0), Point + V(Arm, 0), Shine, 1.2f);
                P.Line(4, Point - V(0, Arm), Point + V(0, Arm), Shine, 1.2f);
            }
        }
        // First two prizes flank the monument, the next two sit toward the
        // player. Clear space between each stand keeps every icon readable.
        for (int32 I = 0; I < FMath::Min(4, Earned); ++I)
        {
            const float Sign = (I % 2) ? 1.f : -1.f;
            const V Foot = Green + (I < 2 ? V(Sign * 71.f, 2.f) : V(Sign * 35.f, 29.f));
            const float Bob = 1.3f * FMath::Sin(Clock * 2.1f + float(I) * 1.45f);
            P.Diamond(1, Foot + V(0, 2), 21.f, TownColour(0x254927, .56f), .42f);
            P.Diamond(2, Foot, 19.5f, TownColour(0x4F3C51), .42f);
            P.Diamond(2, Foot - V(0, 2), 18.5f, TownColour(0xFFE69C), .42f);
            P.Diamond(3, Foot - V(0, 2), 15.f, TownColour(0x926646), .42f);
            P.Grounded(4, Souvenirs.Icon(I), Foot - V(0, 4.f + Bob), 32.f, 30.f);
        }
    }

    void Lawns(const FPaintBoard& P,const DreamTown::Town& Model,bool bRival) const
    {
        const auto* Town=&Model;
        LawnDisplays(P, *Town, bRival);
        if (!bRival) StoryGarden(P, *Town);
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

    // Atlas-local attachment points use the same transform as the foundation.
    // Everything here runs on the viewing client and leaves plot picking alone.
    void LandmarkLights(const FPaintBoard& P, int32 Layer, V C, int32 Kind) const
    {
        if (Kind < TownFootprints::FirstLandmark || Kind > TownFootprints::BuildingCount) return;
        const auto Bounds = TownFootprints::Place(Kind, DX, DY);
        const auto FromPixel = [C, Bounds, Kind](float X, float Y)
        {
            const auto& Crop = TownFootprints::Buildings[Kind - 1];
            const float Along = X * Bounds.W / Crop.Width;
            return C + V(Bounds.X + Along, Bounds.Y + Y * Bounds.H / Crop.Height + Bounds.Shear * Along);
        };
        const float Phase = Clock + float(Kind) * .73f;
        const float Pulse = .5f + .5f * FMath::Sin(Phase * 3.4f);
        if (Kind == 12 || Kind == 13)
        {
            // Bubbles over Burns' cylinders and curls of steam over the bun.
            for (int32 I = 0; I < 3; ++I)
            {
                const float Age = FMath::Fmod(Phase * .64f + float(I) / 3.f, 1.f);
                const V Origin = Kind == 12 ? FromPixel(I == 0 ? 389.f : 325.f, I == 0 ? 51.f : 19.f)
                                            : FromPixel(192.f + 36.f * I, 24.f);
                const V Pos = Origin + V(2.3f * FMath::Sin(6.f * Age + I), -12.f * Age);
                const float A = FMath::Sin(Age * 3.14159265f);
                if (Kind == 12) P.Diamond(Layer, Pos, 1.2f + Age, TownColour(0xC8FF49, A), 1.f);
                else P.Line(Layer, Pos, Pos + V(1.1f, -3.f), TownColour(0xFFFCDC, .72f * A), 1.6f);
            }
            return;
        }
        const V Light = Kind == 10 ? FromPixel(208,143) : Kind == 11 ? FromPixel(65,246) :
                        Kind == 14 ? FromPixel(116,90) : FromPixel(375,13);
        const auto Glow = TownColour(Kind == 15 ? 0xFF7069 : Kind == 10 ? 0xFFF1A3 : 0xBAFCFF, .24f + .74f * Pulse);
        const float Arm = 1.f + 3.2f * Pulse;
        P.Line(Layer, Light - V(Arm,0), Light + V(Arm,0), Glow, 1.1f);
        P.Line(Layer, Light - V(0,Arm), Light + V(0,Arm), Glow, 1.1f);
        P.Diamond(Layer, Light, .8f + Pulse, TownColour(0xFFFFFF, Pulse), 1.f);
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
        if (Kind < 1 || Kind > DreamTown::Kinds) return;
        // Selection animates the pointer only. The contact shadow, grass,
        // painted base and mouse targets share a fixed centre and street axes.
        P.Diamond(Layer, C, 56.f, TownColour(0x254826, .34f));
        const FSlateBrush* Image = Art->Building(Kind);
        if (Image)
        {
            P.Building(Layer + 1, Image, C, Kind);
            LandmarkLights(P, Layer + 2, C, Kind);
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
        P.Rect(Layer + 2, Badge + V(1, 1), V(15, 14), TownColour(bHQ ? 0xFFDB28 : Kind >= 10 ? 0x08776E : 0x253762));
        P.Text(Layer + 3, Badge + V(4, -1), FString::FromInt(T.level[Plot]), 10, TownColour(bHQ ? 0x101535 : 0xFFFBE4));
        if (!bRival)
        {
            int32 Bar=0;
            for (int32 Role = 0; Role < DreamTown::Roles; ++Role)
            {
                if (T.training[Role] <= 0 || DreamTown::Required(Role) != Kind) continue;
                const float Progress = 1.f - FMath::Clamp(float(T.training[Role]) /
                    float(FMath::Max(1, DreamTown::TrainTime(T, Role))), 0.f, 1.f);
                const V Anchor=C+V(-18,11.f+7.f*Bar);
                P.Rect(Layer + 2, Anchor, V(35, 6), TownColour(0x0B0D26));
                P.Rect(Layer + 3, Anchor+V(1,1), V(33.f * Progress, 4), TownColour(Bar ? 0xFF9FC5 : 0x78F3D1));
                ++Bar;
            }
        }
    }

    void Residents(const FPaintBoard& P, const DreamTown::Town& T) const
    {
        const int32 Side=DreamTown::SideOf(T);
        const float Scale=FMath::Clamp(1.06f-float(ResidentsOnFoot.count)*.0025f,.69f,1.f);
        const float Size=(38.f+float(Side-5)*3.f)*Scale;
        for (int32 I=0; I<CrewWalk::Seats; ++I)
        {
            const auto& Person=ResidentsOnFoot.people[I];
            const int32 Role=Person.role;
            if (!DreamTown::IsRole(Role) || !T.crew[Role]) continue;
            const auto Loc=CrewWalk::At(I,WalkTime,Side);
            const V C=Project(Loc.col,Loc.row);
            const int32 Depth=FMath::Clamp(FMath::FloorToInt(Loc.col+Loc.row),0,2*(Side-1));
            const float Age=float(WalkTime-Person.joined);
            const bool bNew=Age>=0 && Age<2.8f;
            const int32 Layer=bNew ? 84 : 7+5*Depth+4;
            const float Bounce=FMath::Sin(Clock*5.f+1.8f*I);
            P.Diamond(Layer,C,8.f*Scale,TownColour(0x182639,.46f),.31f);
            if (Role<3)
            {
                const int32 Frame=Loc.paused ? 0 : FMath::FloorToInt(Clock*9.f+2.f*I)%8;
                const FSlateBrush* Sprite=Role==0 ? Bart[Frame].Get(Loc.left) :
                    Role==1 ? Lisa.Get(!Loc.left) : Germ.Get(Loc.left);
                const float Lift=Role==0 ? 0.f : Role==1 ? 8.f+4.f*Bounce : FMath::Abs(Bounce)*4.f;
                P.Grounded(Layer,Sprite,C-V(0,Lift),Size*.79f,Size*.78f);
            }
            else
            {
                const FSlateBrush* Sprite=NewCrew.Get(Role,bNew && Age<.7f ? 6 : Loc.frame,Loc.left);
                if (Sprite) P.Image(Layer,Sprite,C-V(.5f*Size,.94f*Size),V(Size,Size));
                else P.Grounded(Layer,Germ.Get(Loc.left),C,Size*.65f,Size*.65f);
            }
            if (bNew)
            {
                const float Alpha=FMath::Clamp(2.8f-Age,0.f,1.f);
                const V Star=C-V(0,Size+3.f+FMath::Sin(6.f*Age)*2.f);
                const auto Glint=TownColour(0xFFE132,Alpha);
                P.Diamond(Layer+1,Star,8.5f,TownColour(0x181B44,Alpha),1.f);
                P.Rect(Layer+2,Star-V(1.5f,5),V(3,10),Glint);
                P.Rect(Layer+2,Star-V(5,1.5f),V(10,3),Glint);
            }
        }
    }

    void Labels(const FPaintBoard& P, const DreamTown::Town& T, int32 Selected, bool bRival) const
    {
        const int32 Plot = DreamTown::OpenLot(T,Hover) ? Hover : Selected;
        if (DreamTown::OpenLot(T,Plot))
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
        const FPaintBoard Fixed(Geometry, Output, LayerId + 90, FView{});
        const DreamTown::Town* Town = Bind.Read ? Bind.Read() : nullptr;
        if (!Town || !Art.IsValid() || !Art->Backdrop() || !Art->Building(1))
        {
            Fixed.Rect(0, V(0, 0), V(Width, Height), TownColour(0x1C234A));
            Fixed.Text(1, V(80, 270), Town ? TEXT("Run Simpsons Setup to import the neighbourhood artwork.") :
                TEXT("Opening Springfield..."), 15, TownColour(0xFFFFE1));
            return LayerId + 91;
        }
        const FPaintBoard Landscape(Geometry, Output, LayerId, View);
        FView GridView=View;
        GridView.Pan+=ToMap(*Town,V(0,0))*View.Zoom;
        GridView.Zoom*=GridFit(*Town);
        const FPaintBoard P(Geometry, Output, LayerId, GridView);
        const int32 Edge=DreamTown::SideOf(*Town)-1;
        const int32 Selected = Bind.Selection ? Bind.Selection() : -1;
        const bool bRival = Bind.Visiting && Bind.Visiting();
        Streets(P,Landscape,*Town);
        Lawns(Landscape,*Town,bRival);
        if (!bRival && DreamTown::OpenLot(*Town,Selected))
        {
            const int32 Kind = Town->kind[Selected];
            const int32 Range = Kind == 14 ? 3 : (Kind == 1 || Kind == 12) ? 1 : (Kind == 5 || Kind == 7 || Kind == 9) ? 2 : 0;
            if (Range > 0)
            {
                const auto Tint = TownColour((Kind == 7 || Kind == 12) ? 0xFFF285 : 0x79FBE8);
                for (int32 I = 0; I < DreamTown::Lots(*Town); ++I)
                    if (I != Selected && DreamTown::Dist(I, Selected) <= Range)
                        P.Outline(5, Centre(I), 59.f, Tint, 2.35f);
                Fixed.Rect(0, V(12, 488), V(174, 26), TownColour(0x0B102A, .93f));
                Fixed.Diamond(1, V(27, 501), 8.f, Tint);
                Fixed.Text(1, V(42, 493), (Kind == 7 || Kind == 12) ? TEXT("Power coverage") : TEXT("Defence coverage"), 10, Tint);
            }
        }
        if (Selected != Hover && DreamTown::OpenLot(*Town,Hover)) Highlight(P, Hover, false, bRival);
        if (DreamTown::OpenLot(*Town,Selected)) Highlight(P, Selected, true, bRival);
        for (int32 D = 0; D <= 2*Edge; ++D)
        {
            for (int32 Col = FMath::Max(0, D - Edge); Col <= FMath::Min(Edge, D); ++Col)
                Block(P, *Town, DreamTown::Lot(Col,D-Col), D, bRival, Selected);
        }
        Residents(P, *Town);
        if (DreamTown::OpenLot(*Town,Selected))
        {
            const V C = Centre(Selected) + V(0, 27.f + 1.5f * FMath::Sin(Clock * 4.f));
            const auto Dye = TownColour(bRival ? 0xFF7CA7 : 0xFFDC30);
            for (float Side : {-1.f, 1.f})
            {
                P.Line(82, C + V(9.f * Side, -5), C, TownColour(0x10112C), 6.f);
                P.Line(83, C + V(9.f * Side, -5), C, Dye, 3.3f);
            }
        }
        Labels(Fixed, *Town, Selected, bRival);
        return LayerId + 91;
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
