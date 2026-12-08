#include "MidwayUI.h"

#include "DreamHost.h"
#include "DreamMidway.h"
#include "MidwayArt.h"
#include "Engine/Texture2D.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "Input/Events.h"
#include "Input/Reply.h"
#include "InputCoreTypes.h"
#include "Layout/Geometry.h"
#include "Math/TransformCalculus2D.h"
#include "Rendering/DrawElements.h"
#include "Rendering/DrawElementTypes.h"
#include "Rendering/SlateRenderer.h"
#include "Styling/CoreStyle.h"
#include "Styling/SlateBrush.h"
#include "UObject/StrongObjectPtrTemplates.h"
#include "UObject/UObjectGlobals.h"
#include "Widgets/SLeafWidget.h"

namespace SpringfieldMidway
{
using V = FVector2f;
using PCType = ADreamController;
using State = DreamMidway::State;
constexpr float W = 1280.f, H = 720.f;
constexpr uint32 Ink=0x090D25, Night=0x11183A, Indigo=0x212A56, SlateBlue=0x394F86;
constexpr uint32 Cream=0xFFFBEB, Lemon=0xFFDB35, Candy=0xFF91BA, Sea=0x76E9DC, Lilac=0xCDDBFF;
constexpr uint32 Tones[3]={Lemon, Candy, Sea};
constexpr float Circle = 6.2831853f;

static FLinearColor Tint(uint32 RGB,float Alpha=1.f)
{
    FLinearColor C=FLinearColor::FromSRGBColor(FColor(uint8(RGB>>16),uint8(RGB>>8),uint8(RGB)));
    C.A=Alpha;
    return C;
}
static float Pulse(float T) { return .5f+.5f*FMath::Sin(T); }
static float Unit(float T) { return FMath::Clamp(T,0.f,1.f); }
static float Frac(float T) { return T-float(FMath::FloorToInt(T)); }
static FString GameName(int32 Id) { return FString(UTF8_TO_TCHAR(DreamMidway::Name(Id))); }

struct FArea
{
    float X,Y,Width,Height;
    V Top() const { return V(X,Y); }
    V Size() const { return V(Width,Height); }
    V Mid() const { return Top()+Size()*.5f; }
    FArea Inset(float Gap) const { return {X+Gap,Y+Gap,Width-2*Gap,Height-2*Gap}; }
    FArea Shift(float DX,float DY) const { return {X+DX,Y+DY,Width,Height}; }
    bool Has(V Where) const { return Where.X>=X && Where.X<X+Width && Where.Y>=Y && Where.Y<Y+Height; }
};

enum EHot : int32
{
    Idle, Exit, Play, Upgrade, Cash, Donuts, Pick1, Pick2, Pick3, Lane1, Lane2, Lane3,
    Stop, Report, Accept, Cancel, HotCount
};

static FArea Area(int32 Hot)
{
    switch (Hot)
    {
    case Exit:    return {1080,13,180,50};
    case Play:    return {925,438,315,60};
    case Upgrade: return {925,507,315,49};
    case Cash:    return {488,614,365,61};
    case Donuts:  return {866,614,373,61};
    case Pick1: case Pick2: case Pick3:
        return {33.f+285.f*(Hot-Pick1),427,275,134};
    case Lane1: case Lane2: case Lane3:
        return {24.f+289.f*(Hot-Lane1),108,289,574};
    case Stop:    return {1080,13,180,50};
    case Report:  return {408,568,464,62};
    case Accept:  return {656,413,224,55};
    case Cancel:  return {400,413,235,55};
    default:      return {0,0,0,0};
    }
}

static V Fit(const FGeometry& Geo)
{
    const auto S=Geo.GetLocalSize();
    return V(FMath::Max(.001f,float(S.X)/W),FMath::Max(.001f,float(S.Y)/H));
}
static V ToBoard(V Local,V Ratio) { return V(Local.X/Ratio.X,Local.Y/Ratio.Y); }
static V Point(const FGeometry& Geo,const FPointerEvent& E)
{
    const auto P=Geo.AbsoluteToLocal(E.GetScreenSpacePosition());
    return ToBoard(V(float(P.X),float(P.Y)),Fit(Geo));
}

// The same rectangles drive the painter, hit testing and DPI checks. An
// acknowledgement that arrives under the pointer must not trigger a new action.
enum class EScreen { Park, Game, Result };
static EScreen ScreenOf(const PCType& PC)
{
    if (!PC.MidwayRun) return EScreen::Park;
    return DreamMidway::Ended(PC.Midway) ? EScreen::Result : EScreen::Game;
}
static int32 Pick(EScreen Screen,V CursorPos,bool bConfirm)
{
    if (bConfirm && Screen==EScreen::Game)
        return Area(Accept).Has(CursorPos) ? Accept : Area(Cancel).Has(CursorPos) ? Cancel : Idle;
    if (Screen==EScreen::Game)
    {
        if (Area(Stop).Has(CursorPos)) return Stop;
        for (int32 K=Lane1; K<=Lane3; ++K) if (Area(K).Has(CursorPos)) return K;
        return Idle;
    }
    if (Area(Exit).Has(CursorPos)) return Exit;
    if (Screen==EScreen::Result) return Area(Report).Has(CursorPos) ? Report : Idle;
    for (int32 K=Play; K<=Pick3; ++K) if (Area(K).Has(CursorPos)) return K;
    return Idle;
}

struct FSticker
{
    TStrongObjectPtr<UTexture2D> Texture;
    FSlateBrush Brush;
    void Load(const FString& Key)
    {
        const FString Path=FString::Printf(TEXT("/Game/Simpsons/Art/%s.%s"),*Key,*Key);
        Texture.Reset(LoadObject<UTexture2D>(nullptr,*Path,nullptr,LOAD_NoWarn));
        if (!Texture.IsValid()) return;
        Brush.SetResourceObject(Texture.Get());
        Brush.SetImageSize(V(float(Texture->GetSizeX()),float(Texture->GetSizeY())));
        Brush.DrawAs=ESlateBrushDrawType::Image;
    }
    const FSlateBrush* Get() const { return Texture.IsValid() ? &Brush : nullptr; }
};

struct FPaint
{
    const FGeometry& Geo;
    FSlateWindowElementList& List;
    int32 Base;
    V Scale;
    const FSlateBrush* White;
    const FMidwayArt& Art;
    const float Time;
    const int32 Hover, Pressed;
    void Image(int32 L,const FSlateBrush* Brush,FArea R,FLinearColor C=FLinearColor::White) const
    {
        if (!Brush || C.A<=.005f || R.Width<=0 || R.Height<=0) return;
        FSlateDrawElement::MakeBox(List,Base+L,Geo.ToPaintGeometry(R.Size()*Scale,FSlateLayoutTransform(R.Top()*Scale)),
            Brush,ESlateDrawEffect::NoPixelSnapping,C);
    }
    void Box(int32 L,FArea R,uint32 Colour,float Alpha=1.f) const { Image(L,White,R,Tint(Colour,Alpha)); }
    void Sprite(int32 L,const FSlateBrush* Brush,V Centre,float Width,float Height,float Alpha=1.f) const
    {
        if (!Brush) return;
        const auto D=Brush->GetImageSize();
        const V Natural(FMath::Max(1.f,float(D.X)),FMath::Max(1.f,float(D.Y)));
        const V Size=Natural*FMath::Min(Width/Natural.X,Height/Natural.Y);
        Image(L,Brush,{Centre.X-Size.X*.5f,Centre.Y-Size.Y*.5f,Size.X,Size.Y},FLinearColor(1,1,1,Alpha));
    }
    void Icon(int32 L,int32 Kind,V Centre,float Size,float Alpha=1.f) const
    { Sprite(L,Art.Icon(Kind),Centre,Size,Size,Alpha); }
    void Bar(int32 L,FArea R,float Progress,uint32 Colour) const
    {
        Box(L,R,Ink);
        R=R.Inset(2.f);
        R.Width*=Unit(Progress);
        Box(L+1,R,Colour);
    }
    void Spark(int32 L,V At,float Radius,uint32 Colour,float Alpha=1.f) const
    {
        Box(L,{At.X-1,At.Y-Radius,2,Radius*2.f},Colour,Alpha);
        Box(L,{At.X-.8f*Radius,At.Y-1,1.6f*Radius,2},Colour,Alpha);
        Box(L+1,{At.X-2,At.Y-2,4,4},Cream,Alpha);
    }
    void Line(int32 L,V A,V B,uint32 Colour,float Stroke=1.5f,float Alpha=1.f) const
    {
        TArray<V> Points{A*Scale,B*Scale};
        FSlateDrawElement::MakeLines(List,Base+L,Geo.ToPaintGeometry(),MoveTemp(Points),ESlateDrawEffect::None,
            Tint(Colour,Alpha),true,Stroke*Scale.X);
    }
    void Text(int32 L,FArea R,const FString& Value,int32 Pt,uint32 Colour,bool bCentre=false,float Alpha=1.f) const
    {
        if (Value.IsEmpty() || R.Width<=0 || R.Height<=0) return;
        const auto Font=FCoreStyle::GetDefaultFontStyle(TEXT("Bold"),Pt);
        const auto Measured=FSlateApplication::Get().GetRenderer()->GetFontMeasureService()->Measure(Value,Font);
        const V D(FMath::Max(float(Measured.X),1.f),FMath::Max(float(Measured.Y),1.f));
        const float K=FMath::Min(1.f,FMath::Min(R.Width/D.X,R.Height/D.Y));
        const V At=R.Top()+V(bCentre ? .5f*(R.Width-D.X*K):0.f,.5f*(R.Height-D.Y*K));
        const auto G=Geo.ToPaintGeometry(D,FSlateLayoutTransform(K*FMath::Min(Scale.X,Scale.Y),At*Scale));
        FSlateDrawElement::MakeText(List,Base+L,G,Value,Font,ESlateDrawEffect::None,Tint(Colour,Alpha));
    }
    void Button(int32 L,int32 Hot,const FString& Value,uint32 Fill,bool bEnabled=true,int32 Pt=14) const
    {
        auto R=Area(Hot);
        const bool bOver=bEnabled && Hover==Hot;
        Box(L,R.Shift(0,3),Ink);
        if (bOver && Pressed==Hot) R.Y+=2;
        Box(L+1,R,bOver?Cream:Ink);
        Box(L+2,R.Inset(2),bEnabled?Fill:SlateBlue);
        if (bOver) Box(L+3,R.Inset(3),Cream,.17f);
        Text(L+4,R.Inset(6),Value,Pt,bEnabled && Fill!=SlateBlue ? Ink:(bEnabled?Cream:Lilac),true);
    }
    void Stars(int32 L,V Centre,float Size,int32 Earned) const
    {
        for (int32 I=0;I<3;++I)
        {
            const bool bLit=I<Earned;
            const float B=bLit ? 1.f+.055f*FMath::Sin(Time*4.f+float(I)) : 1.f;
            Icon(L,9,Centre+V(float(I-1)*Size*1.1f,0),Size*B,bLit?1.f:.24f);
        }
    }
    void Lights(int32 L,float X,float Y,float Span,int32 Count) const
    {
        const int32 Phase=FMath::FloorToInt(Time*6.f)%6;
        for (int32 I=0;I<Count;++I)
        {
            const float At=X+Span*I/(Count-1);
            const bool bOn=(I+Phase)%6<3;
            Box(L,{At-3,Y-3,6,6},bOn?Lemon:Candy,bOn?1.f:.62f);
            if (bOn) Box(L+1,{At-2,Y-2,3,3},Cream);
        }
    }
};

static bool Available(const PCType& PC,int32 Hot)
{
    if (Hot==Cancel) return true;
    if (PC.bMidwayBusy) return false;
    const auto& Town=PC.Town;
    switch (Hot)
    {
    case Cash: return Town.tickets>=30 && Town.cash<=DreamTown::MaxCash-150;
    case Donuts: return Town.tickets>=45 && Town.donuts<=DreamTown::MaxDonuts-5;
    case Upgrade:
        {
            const int32 Price=DreamTown::MidwayCost(Town,PC.MidwaySelection);
            return Price>0 && Town.tickets>=Price;
        }
    default: return Hot!=Idle;
    }
}

class SMidwayScreen final : public SLeafWidget
{
public:
    SLATE_BEGIN_ARGS(SMidwayScreen) {}
    SLATE_END_ARGS()

    void Construct(const FArguments&,ADreamController* PC)
    {
        Owner=PC;
        SetClipping(EWidgetClipping::ClipToBounds);
        ForceVolatile(true);
        SetCursor(TOptional<EMouseCursor::Type>(EMouseCursor::Hand));
    }

    virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(W,H); }

    virtual void Tick(const FGeometry& Geo,const double Now,const float Delta) override
    {
        SLeafWidget::Tick(Geo,Now,Delta);
        const PCType* PC=Owner.Get();
        if (!PC || !PC->bShowMidway) return;
        if (!bLoaded)
        {
            Art.Load();
            if (const auto* Background=Art.Backdrop())
            {
                // The live stage is narrower than the park poster. Crop the
                // two edges equally to preserve the round Ferris wheel.
                StageBack=*Background;
                constexpr float Pad=.5f*(1.f-(867.f/594.f)/(1672.f/941.f));
                StageBack.SetUVRegion(FBox2f(V(Pad,0),V(1-Pad,1)));
            }
            Itchy.Load(TEXT("ItchyMouse"));
            Scratchy.Load(TEXT("Cat"));
            Shade.Load(TEXT("Shadow"));
            for (int32 I=0;I<8;++I) Bart[I].Load(FString::Printf(TEXT("BartRun%d"),I));
            bLoaded=true;
        }
        const float DT=FMath::Clamp(Delta,0.f,.1f);
        Clock=FMath::Fmod(Clock+DT,3600.f);
        if (LastRun!=PC->MidwayRun || LastScreen!=ScreenOf(*PC))
        {
            LastScreen=ScreenOf(*PC);
            LastRun=PC->MidwayRun;
            DownTarget=HotTarget=Idle;
            SinceChange=Travel=0.f;
        }
        SinceChange+=DT;
        // Extrapolate only the sprites, and only between host snapshots.
        // Hits, the clock, combo credit and the prize always come from the host.
        if (LastTick!=PC->Midway.tick) { Travel=0.f; LastTick=PC->Midway.tick; }
        else Travel=FMath::Min(.1f,Travel+DT);
    }

    virtual FReply OnMouseMove(const FGeometry& Geo,const FPointerEvent& E) override
    {
        const PCType* PC=Owner.Get();
        if (!PC || !PC->bShowMidway) return FReply::Unhandled();
        HotTarget=Pick(ScreenOf(*PC),Point(Geo,E),PC->bMidwayConfirm);
        return FReply::Handled();
    }
    virtual void OnMouseLeave(const FPointerEvent& E) override
    {
        HotTarget=Idle;
        SLeafWidget::OnMouseLeave(E);
    }
    virtual FReply OnMouseButtonDown(const FGeometry& Geo,const FPointerEvent& E) override
    {
        PCType* PC=Owner.Get();
        if (!PC || !PC->bShowMidway || E.GetEffectingButton()!=EKeys::LeftMouseButton) return FReply::Unhandled();
        HotTarget=Pick(ScreenOf(*PC),Point(Geo,E),PC->bMidwayConfirm);
        DownTarget=Idle;
        if (!Available(*PC,HotTarget)) return FReply::Handled();
        // Lane taps are time-sensitive. Menu and ticket actions wait for release.
        if (HotTarget>=Lane1 && HotTarget<=Lane3)
        {
            PC->MidwayCommand(2,HotTarget-Lane1);
            return FReply::Handled();
        }
        DownTarget=HotTarget;
        DownGame=PC->MidwaySelection;
        DownRun=PC->MidwayRun;
        return FReply::Handled().CaptureMouse(SharedThis(this));
    }
    virtual FReply OnMouseButtonDoubleClick(const FGeometry& Geo,const FPointerEvent& E) override
    {
        const PCType* PC=Owner.Get();
        if (!PC || !PC->bShowMidway || E.GetEffectingButton()!=EKeys::LeftMouseButton) return FReply::Unhandled();
        const int32 Hot=Pick(ScreenOf(*PC),Point(Geo,E),PC->bMidwayConfirm);
        return Hot>=Lane1 && Hot<=Lane3 ? OnMouseButtonDown(Geo,E) : FReply::Handled();
    }
    virtual FReply OnMouseButtonUp(const FGeometry& Geo,const FPointerEvent& E) override
    {
        if (E.GetEffectingButton()!=EKeys::LeftMouseButton || !HasMouseCapture()) return FReply::Unhandled();
        PCType* PC=Owner.Get();
        const int32 Hot=DownTarget;
        DownTarget=Idle;
        if (PC && PC->bShowMidway && Available(*PC,Hot) && DownRun==PC->MidwayRun &&
            DownGame==PC->MidwaySelection && Pick(ScreenOf(*PC),Point(Geo,E),PC->bMidwayConfirm)==Hot)
        {
            switch (Hot)
            {
            case Exit: PC->CloseMidway(); break;
            case Pick1: case Pick2: case Pick3: PC->MidwaySelection=Hot-Pick1; break;
            case Play: PC->MidwayCommand(1,DownGame); break;
            case Upgrade: PC->MidwayCommand(4,DownGame); break;
            case Cash: case Donuts: PC->MidwayCommand(5,Hot-Cash); break;
            case Stop: PC->bMidwayConfirm=true; break;
            case Cancel: PC->bMidwayConfirm=false; break;
            case Accept: PC->bMidwayConfirm=false; PC->MidwayCommand(3); break;
            case Report: PC->MidwayCommand(6); break;
            default: break;
            }
        }
        return FReply::Handled().ReleaseMouseCapture();
    }

    virtual int32 OnPaint(const FPaintArgs&,const FGeometry& Geo,const FSlateRect&,
        FSlateWindowElementList& Out,int32 LayerId,const FWidgetStyle&,bool) const override
    {
        const PCType* PC=Owner.Get();
        if (!PC || !PC->bShowMidway) return LayerId;
        const FPaint P{Geo,Out,LayerId,Fit(Geo),FCoreStyle::Get().GetBrush(TEXT("WhiteBrush")),
            Art,Clock,HotTarget,HasMouseCapture()?DownTarget:Idle};
        P.Box(0,{0,0,W,H},Night);
        switch (ScreenOf(*PC))
        {
        case EScreen::Park: DrawPark(P,*PC); break;
        case EScreen::Game: DrawGame(P,*PC); break;
        case EScreen::Result: DrawResult(P,*PC); break;
        }
        return LayerId+45;
    }

private:
    TWeakObjectPtr<PCType> Owner;
    FMidwayArt Art;
    FSlateBrush StageBack;
    FSticker Itchy,Scratchy,Shade,Bart[8];
    EScreen LastScreen=EScreen::Park;
    bool bLoaded=false;
    int32 DownTarget=Idle, HotTarget=Idle, DownGame=-1, DownRun=0, LastRun=0, LastTick=-1;
    float Clock=0, SinceChange=0, Travel=0;

    void DrawHeader(const FPaint& P,const PCType& PC,bool bLive) const
    {
        P.Box(2,{0,0,W,76},Ink);
        P.Box(3,{0,73,W,3},SlateBlue);
        P.Icon(4,7,V(49,37+2*FMath::Sin(3*Clock)),55);
        P.Text(4,{86,7,314,60},TEXT("KRUSTYLAND"),27,Lemon);
        if (bLive)
        {
            const int32 Game=FMath::Clamp(PC.Midway.game,0,2);
            P.Text(4,{418,11,356,52},GameName(Game),22,Tones[Game],true);
            P.Text(4,{807,13,240,48},FString::Printf(TEXT("BEST   %d"),PC.Town.midBest[Game]),16,Lilac,true);
            P.Button(5,Stop,TEXT("END ROUND"),SlateBlue,Available(PC,Stop),13);
        }
        else
        {
            const auto& Town=PC.Town;
            const int32 Total=Town.midStars[0]+Town.midStars[1]+Town.midStars[2];
            P.Icon(4,9,V(441,37),38);
            P.Text(4,{471,12,118,50},FString::Printf(TEXT("%d / 9"),Total),18,Cream);
            P.Text(4,{600,12,196,50},FString::Printf(TEXT("BEST COMBO   %dx"),Town.midCombo),15,Sea);
            P.Icon(4,4,V(839,37),53);
            P.Text(4,{875,12,184,50},FString::Printf(TEXT("%d tickets"),Town.tickets),18,Lemon);
            P.Button(5,Exit,TEXT("K    MY TOWN"),SlateBlue,Available(PC,Exit),13);
        }
    }

    void DrawParkArt(const FPaint& P) const
    {
        P.Box(1,{17,79,884,500},Ink);
        P.Image(2,Art.Backdrop(),{20,82,878,494});
        for (int32 I=0;I<13;++I)
        {
            const float Wave=Pulse(Clock*3.75f+I*2.2f);
            if (Wave>.56f) P.Spark(4,V(67.f+(I*193)%780,111.f+(I*137)%245),3.f+6.f*Wave,Cream,Wave);
        }
        // The wheel chase follows the painted rim, above the donut stall.
        for (int32 I=0; I<24; ++I)
        {
            const float A=Circle*I/24;
            const float Lit=Pulse(Clock*5-3*A);
            const V Bulb=V(781,198)+V(FMath::Cos(A)*97,FMath::Sin(A)*105);
            if (Bulb.Y<258 && Lit>.66f) P.Spark(5,Bulb,2+Lit*3,Lemon,Lit);
        }
        // The original eight-frame Bart run cycle crosses the midway.
        const float Flight=Frac(Clock*.049f+.09f);
        const float Glide=Frac(Clock*.085f+.29f);
        P.Icon(5,1,V(66.f+777.f*Flight,167.f+18.f*FMath::Sin(Clock*1.65f)),
            75.f,Unit(FMath::Min(Flight,1-Flight)*15.f));
        const V Feet(59.f+791.f*Glide,425.f-5.f*FMath::Sin(Glide*Circle));
        P.Sprite(6,Shade.Get(),Feet,47,9,.73f);
        P.Sprite(7,Bart[FMath::FloorToInt(Clock*11.f)%8].Get(),Feet-V(0,34),58,70);
    }

    void DrawCards(const FPaint& P,const PCType& PC,int32 Game) const
    {
        for (int32 I=0; I<3; ++I)
        {
            const int32 Hot=Pick1+I;
            const bool bSelected=I==Game;
            const bool bHover=Hot==P.Hover;
            const uint32 Theme=Tones[I];
            const auto R=Area(Hot);
            const float X=R.X, Y=R.Y;
            P.Box(8,R.Shift(0,4),Ink,.72f);
            P.Box(9,R,bSelected?Theme:(bHover?Cream:Ink));
            P.Box(10,R.Inset(3),Indigo);
            P.Box(11,{X+3,Y+3,R.Width-6,37},bSelected?Theme:Night);
            P.Text(12,{X+11,Y+5,R.Width-22,31},GameName(I),16,bSelected?Ink:Cream,true);
            if (bHover) P.Box(11,{X+3,Y+40,R.Width-6,91},Theme,.08f);
            const V At(X+57,Y+86+(bSelected?3*FMath::Sin(Clock*3):0));
            if (I==2) P.Sprite(13,Itchy.Get(),At,78,74);
            else P.Icon(13,I+1,At,80);
            P.Stars(13,V(X+184,Y+68),34,PC.Town.midStars[I]);
            P.Text(13,{X+110,Y+90,145,30},FString::Printf(TEXT("Best   %d"),PC.Town.midBest[I]),13,Theme,true);
        }
    }

    void DrawInstructions(const FPaint& P,int32 Game,float Y) const
    {
        const TCHAR* First[]={TEXT("Pop balloons. Stars pay 2x."),TEXT("Pick a lane to start the cart."),TEXT("Tap Itchy when he appears.")};
        const TCHAR* Next[]={TEXT("Skip the purple boxes."),TEXT("Catch donuts. Dodge the boxes."),TEXT("Leave Scratchy the cat alone.")};
        P.Text(7,{926,Y,314,24},First[Game],14,Cream);
        P.Text(7,{926,Y+24,314,24},Next[Game],14,Cream);
    }

    void DrawPark(const FPaint& P,const PCType& PC) const
    {
        DrawHeader(P,PC,false);
        DrawParkArt(P);
        const auto& Town=PC.Town;
        const int32 Game=FMath::Clamp(PC.MidwaySelection,0,2);
        const uint32 Theme=Tones[Game];
        const int32 Level=Town.midLevel[Game];
        const int32 Cost=DreamTown::MidwayCost(Town,Game);
        DrawCards(P,PC,Game);
        P.Box(1,{906,79,357,500},Ink);
        P.Box(2,{909,82,351,494},Indigo);
        P.Box(3,{909,82,351,5},Theme);
        P.Text(4,{925,96,315,25},FString::Printf(TEXT("BOOTH %d / 3      30 SECONDS"),Game+1),13,Theme);
        P.Text(4,{925,123,315,44},GameName(Game),23,Cream);
        DrawInstructions(P,Game,174);
        P.Box(3,{925,238,315,89},Night);
        P.Icon(4,8,V(963,282),60);
        P.Text(4,{1006,245,222,26},TEXT("LIVE LEADER"),12,Lemon);
        if (PC.MidwayChampions[Game].IsEmpty())
            P.Text(4,{1006,273,222,43},TEXT("Take the lead!"),14,Cream);
        else
        {
            P.Text(4,{1006,268,222,26},PC.MidwayChampions[Game],14,Cream);
            P.Text(4,{1006,293,222,25},FString::Printf(TEXT("%d points"),PC.MidwayLeaders[Game]),13,Sea);
        }
        P.Text(4,{925,335,316,28},FString::Printf(TEXT("Level %d / 3     +%d%% tickets"),Level,(Level-1)*25),15,Theme);
        P.Text(4,{925,368,316,24},FString::Printf(TEXT("%d %s     First star at %d points"),
            Town.midPlays[Game],Town.midPlays[Game]==1?TEXT("play"):TEXT("plays"),DreamMidway::Target(Game,1)),13,Lilac);
        P.Text(4,{925,395,316,26},TEXT("Earn a star to win tickets."),13,Lilac);
        P.Button(6,Play,PC.bMidwayBusy?TEXT("PLEASE WAIT"):TEXT("ENTER    PLAY FREE"),Theme,Available(PC,Play),16);
        const FString Price=Cost>0?FString::Printf(TEXT("UPGRADE TO +%d%%    %d tickets"),Level*25,Cost):FString(TEXT("FULLY UPGRADED"));
        P.Button(6,Upgrade,Price,Sea,Available(PC,Upgrade),13);

        P.Box(1,{17,587,1246,116},Ink);
        P.Box(2,{20,590,1240,110},Indigo);
        P.Text(4,{40,601,429,43},TEXT("PRIZE COUNTER"),20,Candy);
        P.Text(4,{40,644,418,37},FString::Printf(TEXT("$%d cash     %d donuts"),Town.cash,Town.donuts),15,Cream);
        P.Button(5,Cash,Town.cash>DreamTown::MaxCash-150 ? TEXT("CASH WALLET FULL"):TEXT("30 tickets     +$150 cash"),Sea,Available(PC,Cash),16);
        P.Button(5,Donuts,Town.donuts>DreamTown::MaxDonuts-5 ? TEXT("DONUT WALLET FULL"):TEXT("45 tickets     +5 donuts"),Candy,Available(PC,Donuts),16);
        const FString Tip=Town.tickets>=DreamTown::MaxTickets ? FString(TEXT("Ticket roll full! Spend tickets at the prize counter.")) :
            FString(TEXT("Choose a booth below or use the arrow keys."));
        P.Box(12,{35,95,468,38},Ink,.92f);
        P.Text(13,{46,98,446,32},PC.MidwayNotice.IsEmpty()?Tip:PC.MidwayNotice,13,PC.MidwayNotice.IsEmpty()?Cream:Sea);
    }

    static void DrawDoor(const FPaint& P,FArea R,int32 Lane)
    {
        const float X=R.Mid().X;
        // Painted stage doors with a raised frame, red curtains and footlights.
        P.Box(5,{X-116,212,232,328},Ink);
        P.Box(6,{X-111,217,222,318},0xB64B79);
        P.Box(7,{X-100,229,200,286},0x581B51);
        P.Box(8,{X-93,232,186,277},Ink);
        for (int32 I=0;I<4;++I)
        {
            const float Offset=10.f*I+2*FMath::Sin(P.Time*2+Lane+I*.35f);
            P.Box(9,{X-92+Offset,233,10,111.f-I*18.f},I%2?0xC73867:0xE34C73);
            P.Box(9,{X+82-Offset,233,10,111.f-I*18.f},I%2?0xC73867:0xE34C73);
        }
        P.Box(10,{X-117,211,234,27},0xF94772);
        P.Box(10,{X-119,504,238,18},0xE88551);
        P.Box(11,{X-119,504,238,6},Lemon);
        P.Lights(11,X-98,224,196,10);
        P.Icon(12,9,V(X,218),54);
    }

    void DrawStage(const FPaint& P,const State& S) const
    {
        const int32 Game=S.game;
        const uint32 Wash[]={0x376DA0,0x8E416C,0x30224C};
        P.Box(1,{17,81,881,609},Ink);
        if (Art.Backdrop()) P.Image(2,&StageBack,{24,88,867,594});
        P.Box(3,{24,88,867,594},Wash[Game],Game==2?.92f:.69f);
        for (int32 I=0;I<3;++I)
        {
            const int32 Hot=Lane1+I;
            const auto R=Area(Hot);
            const float X=R.Mid().X;
            const bool bCart=Game==1 && S.lane==I && S.armed;
            const bool bGlowing=S.flash && S.feedbackLane==I;
            const uint32 Glow=bGlowing ? (S.feedback==1?Sea:Candy) : Tones[Game];
            P.Box(4,R.Inset(2),Ink,I==1?.22f:.11f);
            if (P.Hover==Hot || bCart || bGlowing)
                P.Box(5,R.Inset(2),Glow,bGlowing?.12f+.15f*(S.flash/6.f):.11f);
            P.Box(6,{R.X,108,3,574},Ink,.7f);
            P.Box(6,{R.X+4,108,1,574},Cream,.48f);
            if (Game==2) DrawDoor(P,R,I);
            else if (Game==1)
            {
                for (int32 J=0;J<2;++J)
                for (int32 K=0;K<8;++K)
                {
                    const float Y=136+365*Frac(Clock*.48f+K*.125f);
                    P.Box(7,{X+(J?111.f:-115.f),Y,4,15},Candy,.51f);
                }
                P.Box(7,{R.X+4,512,R.Width-6,5},bCart?Lemon:Cream,bCart?1.f:.52f);
                if (I==S.lane)
                {
                    P.Icon(11,5,V(X,563.f+1.5f*FMath::Sin(Clock*11)),99,S.armed?1.f:.56f);
                    if (!S.armed)
                    {
                        P.Box(12,{X-105,548,210,35},Ink);
                        P.Text(13,{X-99,549,198,32},TEXT("CHOOSE A LANE"),13,Lemon,true);
                    }
                }
            }
            else
            {
                for (int32 J=0;J<7;++J)
                {
                    const float Rise=Frac(Clock*.15f+I*.35f+J*.148f);
                    P.Spark(7,V(R.X+24.f+(J*91+63*I)%232,585.f-Rise*435),3+5*Pulse(Clock*3+J),Cream,.58f);
                }
            }
            P.Box(16,{R.X+2,617,R.Width-3,65},Ink,.93f);
            const bool bOn=bCart || P.Hover==Hot || bGlowing;
            P.Box(17,{X-38,626,76,46},bOn?Glow:SlateBlue);
            P.Text(18,{X-38,626,76,46},FString::FromInt(I+1),22,bOn?Ink:Cream,true);
            if (bCart) P.Box(18,{R.X+7,676,R.Width-12,4},Lemon);
        }
        for (int32 I=0;I<27;++I)
            P.Box(15,{24.f+I*(867.f/27),88,867.f/27+.1f,24},I%2?0xF44F7A:0xFFED9E);
        P.Box(16,{24,112,867,15},Ink);
        P.Lights(17,35,119,844,36);
        P.Box(14,{888,108,3,574},Ink);
    }

    void DrawObject(const FPaint& P,const DreamMidway::Object& O) const
    {
        using namespace DreamMidway;
        if (!IsLane(O.lane) || O.life<=0) return;
        const float ProgressNow=Unit(Progress(O)+Travel*Hz/float(O.life));
        const float X=Area(Lane1+O.lane).Mid().X;
        if (O.kind==Mouse || O.kind==Cat)
        {
            const float Pop=Unit(ProgressNow*6);
            const float Bounce=FMath::Sin(Pop*3.1415926f);
            const float Size=133+18*Pop+21*Bounce;
            const V Where(X+5*FMath::Sin(Clock*10+O.lane),413-17*Pop-10*Bounce);
            P.Sprite(13,O.kind==Mouse?Itchy.Get():Scratchy.Get(),Where,Size,Size);
            P.Bar(14,{X-87,481,174,12},1-ProgressNow,O.kind==Mouse?Sea:Candy);
            return;
        }

        const bool bFall=O.kind==Donut || O.kind==Hazard;
        const bool bDanger=O.kind==Decoy || O.kind==Hazard;
        const bool bGold=O.kind==Gold;
        const float T=Clock*4.f+2*O.lane;
        const float Drift=bFall?0.f:22.f*FMath::Sin(T);
        const V Where(X+Drift,bFall?175+339*ProgressNow:541-343*ProgressNow);
        if (bGold)
        {
            for (int32 I=0;I<8;++I)
            {
                const float A=I*(Circle/8)+Clock*2.f;
                const V Direction(FMath::Cos(A),FMath::Sin(A));
                P.Line(8,Where+Direction*48.f,Where+Direction*(64+7*Pulse(T)),Lemon,5);
            }
            P.Icon(10,9,Where,118);
            P.Box(12,{Where.X-29,Where.Y-18,58,36},Ink,.94f);
            P.Text(13,{Where.X-28,Where.Y-17,56,34},TEXT("2x"),19,Lemon,true);
        }
        else
        {
            if (bFall) P.Line(8,Where-V(0,18),Where-V(0,44),bDanger?Candy:Cream,5,.5f);
            P.Icon(10,bDanger?3:(bFall?2:1),Where,bFall?86.f:118.f+5.f*FMath::Sin(T));
            if (bDanger)
            {
                const V Badge=Where+V(bFall?32.f:40.f,bFall?23.f:39.f);
                P.Box(12,{Badge.X-15,Badge.Y-15,30,30},Ink);
                P.Box(13,{Badge.X-13,Badge.Y-13,26,26},0xCD2353);
                P.Text(14,{Badge.X-13,Badge.Y-13,26,26},TEXT("X"),15,Cream,true);
            }
        }
    }

    void DrawFeedback(const FPaint& P,const State& S) const
    {
        if (S.tick<DreamMidway::Hz)
        {
            P.Box(23,{264,301,387,98},Ink,.95f);
            P.Lights(24,280,313,355,17);
            P.Lights(24,280,387,355,17);
            P.Text(25,{276,322,363,57},S.game==1?TEXT("Pick a lane!"):TEXT("Get ready!"),27,Lemon,true);
            return;
        }
        if (!S.flash || !DreamMidway::IsLane(S.feedbackLane)) return;
        const float X=Area(Lane1+S.feedbackLane).Mid().X;
        const float F=Unit(S.flash/6.f);
        const bool bSuccess=S.feedback==1;
        const float Y=582+7*F;
        const uint32 Tone=bSuccess?Sea:Candy;
        if (bSuccess)
        {
            if (S.game==2) P.Icon(19,6,V(X+29-32*F,383-83*F),100,F);
            for (int32 I=0;I<10;++I)
            {
                const float A=Circle*I*.1f;
                P.Spark(19,V(X,Y)+V(FMath::Cos(A)*(122-40*F),FMath::Sin(A)*24),4+3*F,I%2?Lemon:Sea);
            }
        }
        P.Box(21,{X-79,Y-19,158,38},Ink,.96f);
        const FString Call=bSuccess?FString::Printf(TEXT("%dx   NICE!"),S.combo):FString(TEXT("MISS"));
        P.Text(22,{X-73,Y-18,146,36},Call,15,Tone,true);
    }

    void DrawScore(const FPaint& P,const PCType& PC) const
    {
        const State& S=PC.Midway;
        const int32 Game=S.game;
        const int32 Points=S.score;
        const int32 StarCount=DreamMidway::Stars(S);
        const int32 Remaining=DreamMidway::Duration-S.tick;
        const uint32 Theme=Tones[Game];
        const uint32 Countdown=Remaining<=5*DreamMidway::Hz?Candy:Sea;
        P.Box(2,{905,81,358,609},Ink);
        P.Box(3,{908,84,352,603},Indigo);
        P.Text(4,{926,101,143,28},TEXT("TIME LEFT"),13,Countdown);
        P.Text(4,{1085,94,155,41},FString::Printf(TEXT("%d s"),(Remaining+DreamMidway::Hz-1)/DreamMidway::Hz),21,Countdown,true);
        P.Bar(5,{926,142,314,14},float(Remaining)/DreamMidway::Duration,Countdown);
        P.Text(4,{926,175,125,28},TEXT("SCORE"),14,Theme);
        P.Text(4,{926,204,171,69},FString::FromInt(Points),34,Cream);
        P.Stars(5,V(1166,233),43,StarCount);
        const int32 Next=FMath::Min(3,StarCount+1);
        const int32 Target=DreamMidway::Target(Game,Next);
        P.Bar(5,{926,278,314,11},float(Points)/Target,Lemon);
        const FString Goal=StarCount==3?FString(TEXT("All three stars!")):
            FString::Printf(TEXT("%d points to star %d"),Target-Points,Next);
        P.Text(5,{926,297,314,26},Goal,13,Lemon);
        P.Box(4,{926,342,314,75},Night);
        P.Text(5,{936,349,140,25},TEXT("COMBO"),12,Sea,true);
        P.Text(5,{936,372,140,38},FString::Printf(TEXT("%dx"),S.combo),19,Cream,true);
        P.Text(5,{1090,349,141,25},TEXT("HITS"),12,Sea,true);
        P.Text(5,{1090,372,141,38},FString::FromInt(S.hits),19,Cream,true);
        P.Box(5,{1082,356,2,45},SlateBlue);
        DrawInstructions(P,Game,439);
        if (Game==2)
        {
            P.Sprite(5,Itchy.Get(),V(991,545),74,75);
            P.Sprite(5,Scratchy.Get(),V(1161,545),74,75);
        }
        else
        {
            P.Icon(5,Game+1,V(991,545),79);
            P.Icon(5,3,V(1161,545),79);
        }
        P.Text(5,{920,584,142,26},Game==1?TEXT("CATCH"):TEXT("TAP"),13,Sea,true);
        P.Text(5,{1090,584,142,26},TEXT("AVOID"),13,Candy,true);
        P.Box(5,{925,625,317,45},Ink);
        P.Text(6,{932,628,303,39},TEXT("Click a lane or press 1, 2, 3"),14,Cream,true);
    }

    void DrawGame(const FPaint& P,const PCType& PC) const
    {
        const State& S=PC.Midway;
        DrawHeader(P,PC,true);
        if (!DreamMidway::Active(S))
        {
            P.Text(6,{30,301,1220,91},TEXT("Opening the booth..."),25,Lemon,true);
            return;
        }
        DrawStage(P,S);
        for (int32 I=0;I<FMath::Min(S.count,DreamMidway::MaxObjects);++I) DrawObject(P,S.objects[I]);
        DrawFeedback(P,S);
        DrawScore(P,PC);
        if (PC.bMidwayConfirm)
        {
            P.Box(32,{0,0,W,H},Ink,.73f);
            P.Box(33,{363,238,554,270},Ink);
            P.Box(34,{367,242,546,262},Indigo);
            P.Lights(35,392,262,496,25);
            P.Text(35,{389,281,502,53},TEXT("End this round?"),24,Lemon,true);
            P.Text(35,{385,337,510,26},TEXT("This round will not count or award tickets."),14,Cream,true);
            P.Text(35,{385,366,510,24},TEXT("The clock is still running."),13,Candy,true);
            P.Button(36,Cancel,TEXT("KEEP PLAYING"),Sea);
            P.Button(36,Accept,TEXT("END ROUND"),Candy,Available(PC,Accept));
        }
    }

    void DrawResult(const FPaint& P,const PCType& PC) const
    {
        const State& S=PC.Midway;
        const int32 Game=S.game;
        const int32 Stars=DreamMidway::Stars(S);
        P.Image(1,Art.Backdrop(),{0,0,W,H});
        P.Box(2,{0,76,W,H-76},Ink,.7f);
        DrawHeader(P,PC,false);
        if (Stars)
        {
            for (int32 I=0;I<64;++I)
            {
                const float X=30.f+(I*327)%1212+17*FMath::Sin(I+Clock*3);
                const float Y=87+620*Frac(.132f*Clock+I*.067f);
                P.Box(3,{X,Y,3+6*Pulse(Clock*4+I),9},Tones[I%3]);
            }
        }
        P.Box(4,{304,104,672,576},Ink);
        P.Box(5,{308,108,664,568},Tones[Game]);
        P.Box(6,{311,111,658,562},Indigo);
        P.Lights(7,327,125,626,31);
        P.Lights(7,327,657,626,31);
        P.Text(7,{333,141,614,34},GameName(Game),17,Tones[Game],true);
        P.Text(7,{332,182,616,60},Stars==3?TEXT("Three-star finish!"):Stars?TEXT("Winner, winner!"):TEXT("Round complete"),27,Cream,true);
        P.Stars(8,V(640,284),77,Stars);
        for (int32 I=0;I<Stars;++I)
        {
            const float Burst=Unit((SinceChange-.16f*I)*2.f);
            if (Burst>0 && Burst<1)
                for (int32 J=0;J<8;++J)
                {
                    const V Centre(640+84.7f*(I-1),284);
                    const float Angle=Circle*J/8;
                    P.Spark(10,Centre+V(FMath::Cos(Angle),FMath::Sin(Angle))*(37+28*Burst),7,Lemon,1-Burst);
                }
        }
        P.Text(7,{344,323,592,60},FString::Printf(TEXT("%d points"),S.score),29,Lemon,true);
        P.Text(7,{334,386,612,35},FString::Printf(TEXT("Hits  %d       Misses  %d       Best combo  %dx"),S.hits,S.misses,S.bestCombo),15,Cream,true);
        P.Box(7,{360,433,560,70},Night);
        P.Icon(8,4,V(421,468),61);
        P.Text(8,{474,436,408,64},FString::Printf(TEXT("+%d tickets"),PC.MidwayEarned),23,Sea,true);
        const FString Caption=!Stars ?
            FString::Printf(TEXT("Score %d to earn a star and win tickets."),DreamMidway::Target(Game,1)) :
            (PC.Town.tickets>=DreamTown::MaxTickets ? FString(TEXT("Ticket roll full! Visit the prize counter.")) :
            FString::Printf(TEXT("Your best at this booth     %d points"),PC.Town.midBest[Game]));
        P.Text(7,{333,515,614,35},Caption,15,Lilac,true);
        P.Button(9,Report,TEXT("ENTER    BACK TO THE PARK"),Lemon,Available(PC,Report),17);
    }
};
} // namespace SpringfieldMidway

TSharedRef<SWidget> MakeMidwayUI(ADreamController* PC)
{
    return SNew(SpringfieldMidway::SMidwayScreen,PC);
}

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDreamMidwayBoardTest,"TheSimpsonsUE5.Midway.Board",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FDreamMidwayBoardTest::RunTest(const FString&)
{
    using namespace SpringfieldMidway;
    for (const V Ratio : {V(.5f,.5f),V(1,1),V(1.5f,1.5f),V(2.f,1.4f)})
    {
        for (int32 Hot=Exit;Hot<HotCount;++Hot)
        {
            const EScreen Screen=Hot==Report?EScreen::Result:Hot>=Lane1?EScreen::Game:EScreen::Park;
            const bool bModal=Hot==Cancel || Hot==Accept;
            const V Logical=ToBoard(Area(Hot).Mid()*Ratio,Ratio);
            TestTrue(TEXT("Scaled pointer lands on painted control"),Pick(Screen,Logical,bModal)==Hot);
        }
    }
    const auto Game=EScreen::Game;
    for (int32 I=0; I<3; ++I)
    {
        const FArea R=Area(Lane1+I);
        TestTrue(TEXT("Each lane includes its left edge"),Pick(Game,R.Top(),false)==Lane1+I);
        TestTrue(TEXT("A border tap selects exactly one lane"),
            Pick(Game,R.Top()+V(R.Width,30),false)==(I==2 ? Idle : Lane2+I));
        TestTrue(TEXT("End-round modal blocks the lane beneath it"),Pick(Game,R.Mid(),true)==Idle);
    }
    TestTrue(TEXT("Only confirmation can forfeit a round"),Pick(Game,Area(Accept).Mid(),false)!=Accept);
    TestTrue(TEXT("No unconfirmed lane input beneath report"),Pick(EScreen::Result,Area(Lane1).Mid(),false)==Idle);
    TestTrue(TEXT("No accidental restart beneath report"),Pick(EScreen::Result,Area(Play).Mid(),false)==Idle);
    return true;
}
#endif
