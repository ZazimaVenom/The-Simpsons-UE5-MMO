#include "NightUI.h"
#include "DreamHost.h"
#include "NightBoard.h"
#include "CrewGuide.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Engine/Texture2D.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "Input/Events.h"
#include "Input/Reply.h"
#include "InputCoreTypes.h"
#include "Layout/Clipping.h"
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

namespace NightSlate
{
namespace AD=AfterDarkDraw;
using V=FVector2f;

static FLinearColor Colour(unsigned RGB,float A)
{
    FLinearColor C=FLinearColor::FromSRGBColor(FColor(uint8(RGB>>16),uint8(RGB>>8),uint8(RGB)));
    C.A=A;
    return C;
}
struct FLayout
{
    float K;
    V Margin;
    explicit FLayout(V Size)
        : K(FMath::Max(.001f,FMath::Min(Size.X/1280.f,Size.Y/720.f))),
          Margin((Size-V(1280,720)*K)*.5f) {}
    V ToScreen(float X,float Y) const { return Margin+V(X,Y)*K; }
    V ToBoard(V P) const { return (P-Margin)/K; }
};
static FLayout Fit(const FGeometry& Geo)
{
    const auto D=Geo.GetLocalSize();
    return FLayout(V(float(D.X),float(D.Y)));
}

// Cache UV brushes by sheet, cell and orientation. Resources are kept alive
// by the widget, including across a collection during a long marathon.
struct FArt
{
    TStrongObjectPtr<UTexture2D> Textures[14];
    TArray<FSlateBrush> Corners;
    FSlateBrush Cells[14][56][2];
    bool Ready[14][56][2]{};
    void Load(bool bCrew=false)
    {
        for(int I=0;I<14;++I)
        {
            if (bCrew ? (I<9 && I!=3) : I>=9) continue;
            const FString Stem(UTF8_TO_TCHAR(AD::Sheets[I]));
            const FString Path=FString::Printf(TEXT("/Game/Simpsons/Art/%s.%s"),*Stem,*Stem);
            Textures[I].Reset(LoadObject<UTexture2D>(nullptr,*Path));
        }
        for(int I=0;I<=128;++I) Corners.Add(FSlateRoundedBoxBrush(FLinearColor::White,float(I)));
    }
    const FSlateBrush* Cell(int Sheet,float U,float Top,float UW,float VH,bool Flip)
    {
        if(Sheet<0 || Sheet>=14 || !Textures[Sheet].IsValid()) return nullptr;
        const int Index=Sheet>=10?0:Sheet==9?int(Top*7)*8+int(U*8):Sheet<3?int(Top*2):Sheet==3?int(Top*5)*8+int(U*8):int(Top*3)*4+int(U*4);
        if(Index<0 || Index>=56) return nullptr;
        FSlateBrush& B=Cells[Sheet][Index][int(Flip)];
        bool& Exists=Ready[Sheet][Index][int(Flip)];
        if(!Exists)
        {
            const auto* Source=Textures[Sheet].Get();
            B.SetResourceObject(Textures[Sheet].Get());
            B.SetImageSize(V(UW*Source->GetSizeX(),VH*Source->GetSizeY()));
            B.SetUVRegion(FBox2f(V(U,Top),V(U+UW,Top+VH)));
            B.DrawAs=ESlateBrushDrawType::Image;
            if(Flip) B.Mirroring=ESlateBrushMirrorType::Horizontal;
            Exists=true;
        }
        return &B;
    }
};
struct FPaint final : AD::Canvas
{
    const FGeometry& Geo;
    FSlateWindowElementList& Out;
    int32 Layer;
    FLayout Layout;
    FArt& Art;
    FPaint(const FGeometry& G,FSlateWindowElementList& E,int32 Base,FArt& Sprites)
        : Geo(G),Out(E),Layer(Base),Layout(Fit(G)),Art(Sprites) {}
    FPaintGeometry At(float X,float Y,float W,float H) const
    {
        return Geo.ToPaintGeometry(V(W,H),FSlateLayoutTransform(Layout.K,Layout.ToScreen(X,Y)));
    }
    void rect(float X,float Y,float W,float H,unsigned RGB,float A,float Radius) override
    {
        const auto* B=Radius<=0?FCoreStyle::Get().GetBrush(TEXT("WhiteBrush")):
            &Art.Corners[FMath::Clamp(FMath::RoundToInt(Radius),1,128)];
        FSlateDrawElement::MakeBox(Out,Layer++,At(X,Y,W,H),B,ESlateDrawEffect::NoPixelSnapping,Colour(RGB,A));
    }
    void segment(float X,float Y,float X2,float Y2,float Width,unsigned RGB,float A) override
    {
        TArray<V> Ends{Layout.ToScreen(X,Y),Layout.ToScreen(X2,Y2)};
        FSlateDrawElement::MakeLines(Out,Layer++,Geo.ToPaintGeometry(),MoveTemp(Ends),
            ESlateDrawEffect::None,Colour(RGB,A),true,Width*Layout.K);
    }
    void label(float X,float Y,float W,float H,const char* Str,int Size,unsigned RGB,int Align,float A) override
    {
        const FString Value(UTF8_TO_TCHAR(Str));
        const auto Font=FCoreStyle::GetDefaultFontStyle(TEXT("Bold"),FMath::Max(1,FMath::RoundToInt(.78f*Size)));
        const auto Measured=FSlateApplication::Get().GetRenderer()->GetFontMeasureService()->Measure(Value,Font);
        const V D(FMath::Max(1.f,float(Measured.X)),FMath::Max(1.f,float(Measured.Y)));
        const float K=FMath::Min(1.f,FMath::Min(W/D.X,H/D.Y));
        const V P=Layout.ToScreen(X+Align*.5f*(W-K*D.X),Y+.5f*(H-K*D.Y));
        FSlateDrawElement::MakeText(Out,Layer++,Geo.ToPaintGeometry(D,FSlateLayoutTransform(K*Layout.K,P)),
            Value,Font,ESlateDrawEffect::None,Colour(RGB,A));
    }
    void image(int Sheet,float X,float Y,float W,float H,float U,float Top,float UW,float VH,float Degrees,float A,bool Flip) override
    {
        const auto* B=Art.Cell(Sheet,U,Top,UW,VH,Flip);
        if(!B || A<=0) return;
        const auto G=At(X,Y,W,H);
        const FLinearColor Tint(1,1,1,A);
        if(FMath::Abs(Degrees)<.01f)
            FSlateDrawElement::MakeBox(Out,Layer++,G,B,ESlateDrawEffect::NoPixelSnapping,Tint);
        else
            FSlateDrawElement::MakeRotatedBox(Out,Layer++,G,B,ESlateDrawEffect::NoPixelSnapping,
                FMath::DegreesToRadians(Degrees),TOptional<FVector2f>(),FSlateDrawElement::ERotationSpace::RelativeToElement,Tint);
    }
    void clip(float X,float Y,float W,float H) override { Out.PushClip(FSlateClippingZone(At(X,Y,W,H))); }
    void unclip() override { Out.PopClip(); }
};

static AD::View Read(const ADreamController& PC)
{
    AD::View Result;
    Result.s=PC.NightGame;
    Result.selected=PC.NightSelection;
    Result.confirm=PC.bNightConfirm;
    Result.busy=PC.bNightBusy;
    Result.tickets=PC.Town.tickets;
    Result.pending=PC.Town.nightPending;
    Result.total=DreamTown::NightTotal(PC.Town);
    Result.earned=PC.NightEarned;
    Result.notice=TCHAR_TO_UTF8(*PC.NightNotice);
    for(int I=0;I<AfterDark::Games;++I)
    {
        Result.plays[I]=PC.Town.nightPlays[I];
        Result.best[I]=PC.Town.nightBest[I];
        Result.leaders[I]=PC.NightLeaders[I];
        Result.champions[I]=TCHAR_TO_UTF8(*PC.NightChampions[I]);
    }
    return Result;
}
static int Pick(const ADreamController& PC,const FGeometry& Geo,const FPointerEvent& E)
{
    const auto S=Geo.AbsoluteToLocal(E.GetScreenSpacePosition());
    const V P=Fit(Geo).ToBoard(V(float(S.X),float(S.Y)));
    AD::View Probe;
    Probe.s=PC.NightGame;
    Probe.busy=PC.bNightBusy;
    Probe.confirm=PC.bNightConfirm;
    return AD::Hit(Probe,P.X,P.Y);
}

class SNightScreen final : public SLeafWidget
{
    TWeakObjectPtr<ADreamController> Owner;
    mutable FArt Art;
    int Hot=-1, Held=-1, DownRun=0, DownGame=0, LastRun=-1, LastTick=-1;
    float Clock=0, Lead=0, TapLeft=0;
    bool bDownEnded=false;
public:
    SLATE_BEGIN_ARGS(SNightScreen) {}
    SLATE_END_ARGS()
    void Construct(const FArguments&,ADreamController* PC)
    {
        Owner=PC;
        Art.Load();
    }
    virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(1280,720); }
    virtual void Tick(const FGeometry&,double,float Dt) override
    {
        const auto* PC=Owner.Get();
        if(!PC || !PC->bShowNight) return;
        Clock=FMath::Fmod(Clock+Dt,3600.f);
        if(LastRun!=PC->NightRun || LastTick!=PC->NightGame.tick)
        {
            if(LastRun!=PC->NightRun) Hot=Held=-1;
            LastRun=PC->NightRun;
            LastTick=PC->NightGame.tick;
            Lead=0;
        }
        else Lead=FMath::Min(1.9f,Lead+Dt*AfterDark::Hz);
        if(Held>=AD::Pad && (TapLeft-=Dt)<=0) Held=-1;
        Invalidate(EInvalidateWidgetReason::Paint);
    }
    virtual int32 OnPaint(const FPaintArgs&,const FGeometry& Geo,const FSlateRect&,FSlateWindowElementList& Out,
        int32 Base,const FWidgetStyle&,bool) const override
    {
        const auto* PC=Owner.Get();
        if(!PC || !PC->bShowNight) return Base;
        auto Frame=Read(*PC);
        Frame.time=Clock; Frame.lead=Lead;
        Frame.hover=Hot; Frame.pressed=Held;
        FPaint Draw(Geo,Out,Base,Art);
        AD::Board(Draw,Frame);
        return Draw.Layer;
    }
    virtual FReply OnMouseMove(const FGeometry& Geo,const FPointerEvent& E) override
    {
        if(Owner.IsValid()) Hot=Pick(*Owner.Get(),Geo,E);
        return FReply::Handled();
    }
    virtual void OnMouseCaptureLost(const FCaptureLostEvent& Event) override
    {
        Held=Hot=-1;
        SLeafWidget::OnMouseCaptureLost(Event);
    }
    virtual void OnMouseLeave(const FPointerEvent& E) override
    {
        Hot=-1;
        SLeafWidget::OnMouseLeave(E);
    }
    virtual FReply OnMouseButtonDown(const FGeometry& Geo,const FPointerEvent& E) override
    {
        auto* PC=Owner.Get();
        if(!PC || !PC->bShowNight || E.GetEffectingButton()!=EKeys::LeftMouseButton) return FReply::Unhandled();
        Held=Hot=Pick(*PC,Geo,E);
        if(Held<0) return FReply::Handled();
        if(Held>=AD::Pad)
        {
            TapLeft=.09f;
            PC->NightCommand(2,Held-AD::Pad);
            return FReply::Handled();
        }
        DownRun=PC->NightRun;
        DownGame=PC->NightSelection;
        bDownEnded=AfterDark::Ended(PC->NightGame);
        return FReply::Handled().CaptureMouse(SharedThis(this));
    }
    virtual FReply OnMouseButtonDoubleClick(const FGeometry& Geo,const FPointerEvent& E) override
    {
        return Owner.IsValid() && Pick(*Owner.Get(),Geo,E)>=AD::Pad?OnMouseButtonDown(Geo,E):FReply::Handled();
    }
    virtual FReply OnMouseButtonUp(const FGeometry& Geo,const FPointerEvent& E) override
    {
        if(E.GetEffectingButton()!=EKeys::LeftMouseButton || !HasMouseCapture()) return FReply::Unhandled();
        auto* PC=Owner.Get();
        const int Target=Held;
        Held=-1;
        if(PC && PC->bShowNight && Target>=0 && PC->NightRun==DownRun && PC->NightSelection==DownGame &&
            AfterDark::Ended(PC->NightGame)==bDownEnded && Pick(*PC,Geo,E)==Target)
        {
            if(AfterDark::IsGame(Target)) PC->NightSelection=Target;
            else if(Target==AD::Leave) PC->CloseNight();
            else if(Target==AD::Start) PC->NightCommand(1,DownGame);
            else if(Target==AD::Browse) PC->NightCommand(6);
            else if(Target==AD::Quit) PC->NightCommand(3);
            else if(Target==AD::Resume) PC->bNightConfirm=false;
        }
        return FReply::Handled().ReleaseMouseCapture();
    }
};
class SCrewGuide final : public SLeafWidget
{
    TWeakObjectPtr<ADreamController> Owner;
    mutable FArt Art;
    int Hot=-1, Held=-1, DownPage=-1;
    float Clock=0;
    static int TargetAt(const FGeometry& Geo,const FPointerEvent& E)
    {
        const auto At=Geo.AbsoluteToLocal(E.GetScreenSpacePosition());
        const V P=Fit(Geo).ToBoard(V(float(At.X),float(At.Y)));
        return BlockParty::Hit(P.X,P.Y);
    }
public:
    SLATE_BEGIN_ARGS(SCrewGuide) {}
    SLATE_END_ARGS()
    void Construct(const FArguments&,ADreamController* PC)
    {
        Owner=PC;
        Art.Load(true);
        ForceVolatile(true);
        SetClipping(EWidgetClipping::ClipToBounds);
    }
    virtual FVector2D ComputeDesiredSize(float) const override {return FVector2D(1280,720);}
    virtual void Tick(const FGeometry&,double,float Dt) override
    {
        Clock=FMath::Fmod(Clock+FMath::Clamp(Dt,0.f,.1f),3600.f);
    }
    virtual int32 OnPaint(const FPaintArgs&,const FGeometry& Geo,const FSlateRect&,FSlateWindowElementList& Out,
        int32 Base,const FWidgetStyle&,bool) const override
    {
        const auto* PC=Owner.Get();
        if(!PC || !PC->bShowCrewGuide) return Base;
        FPaint Draw(Geo,Out,Base,Art);
        BlockParty::Draw(Draw,PC->Town,PC->CrewPage,Clock,Hot,Held);
        return Draw.Layer;
    }
    virtual FReply OnMouseMove(const FGeometry& Geo,const FPointerEvent& E) override
    {
        Hot=TargetAt(Geo,E);
        return FReply::Handled();
    }
    virtual void OnMouseLeave(const FPointerEvent& E) override
    {
        Hot=-1;
        SLeafWidget::OnMouseLeave(E);
    }
    virtual void OnMouseCaptureLost(const FCaptureLostEvent& E) override
    {
        Hot=Held=-1;
        SLeafWidget::OnMouseCaptureLost(E);
    }
    virtual FReply OnMouseButtonDown(const FGeometry& Geo,const FPointerEvent& E) override
    {
        const auto* PC=Owner.Get();
        if(!PC || !PC->bShowCrewGuide || E.GetEffectingButton()!=EKeys::LeftMouseButton) return FReply::Unhandled();
        DownPage=PC->CrewPage;
        Hot=Held=TargetAt(Geo,E);
        if(Held<0) return FReply::Handled();
        return FReply::Handled().CaptureMouse(SharedThis(this));
    }
    virtual FReply OnMouseButtonUp(const FGeometry& Geo,const FPointerEvent& E) override
    {
        if(!HasMouseCapture() || E.GetEffectingButton()!=EKeys::LeftMouseButton) return FReply::Unhandled();
        auto* PC=Owner.Get();
        const int Id=Held;
        Held=-1;
        if(PC && PC->bShowCrewGuide && DownPage==PC->CrewPage && TargetAt(Geo,E)==Id)
        {
            if(Id==BlockParty::Back) PC->ShowCrewGuide(false);
            else if(Id==BlockParty::Train && !PC->RivalId)
            {
                PC->CrewRequest=PC->CrewPage;
                PC->ShowCrewGuide(false);
            }
            else if(DreamTown::IsRole(Id)) { PC->CrewPage=Id; Clock=0; }
        }
        return FReply::Handled().ReleaseMouseCapture();
    }
};
}
TSharedRef<SWidget> MakeCrewGuideUI(ADreamController* PC)
{
    return SNew(NightSlate::SCrewGuide,PC);
}

TSharedRef<SWidget> MakeNightUI(ADreamController* PC)
{
    return SNew(NightSlate::SNightScreen,PC);
}

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNxtAfterDarkTest,"TheSimpsonsUE5.AfterDark.Board",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FNxtAfterDarkTest::RunTest(const FString&)
{
    namespace ND=AfterDarkDraw;
    using NightSlate::V;
    for(V Size:{V(640,360),V(1280,720),V(2560,1080),V(1024,768)})
    {
        const NightSlate::FLayout FitTest(Size);
        ND::View Sample;
        const auto Centre=[&](int Id)
        {
            const auto R=ND::Bounds(Id,AfterDark::Mode(Sample.s));
            const V P=FitTest.ToBoard(FitTest.ToScreen(R.x+R.w*.5f,R.y+R.h*.5f));
            return ND::Hit(Sample,P.X,P.Y);
        };
        for(int I=0;I<7;++I)
        {
            Sample.s={};
            TestTrue(TEXT("Poster selects its own game"),Centre(I)==I);
            AfterDark::Begin(Sample.s,I,38);
            for(int J=0;J<(AfterDark::Mode(Sample.s)==0?3:4);++J)
                TestTrue(TEXT("Action button routes to the right key"),Centre(ND::Pad+J)==ND::Pad+J);
            Sample.confirm=true;
            TestTrue(TEXT("Confirmation blocks actions"),Centre(ND::Pad)==ND::NoAction && Centre(ND::Quit)==ND::Quit);
            Sample.confirm=false;
            Sample.s.tick=AfterDark::Duration(I);
            TestTrue(TEXT("Retry and browse stay separate"),Centre(ND::Start)==ND::Start && Centre(ND::Browse)==ND::Browse);
        }
    }
    return true;
}
#endif
