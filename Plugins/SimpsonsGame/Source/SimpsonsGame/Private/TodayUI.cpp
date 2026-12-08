#include "TodayUI.h"

#include "DreamHost.h"
#include "DreamTown.h"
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

namespace SpringfieldTodayTV
{
using V=FVector2f;
using Town=DreamTown::Town;
constexpr float Width=1280.f,Height=720.f;
constexpr uint32 Ink=0x0A102B, Ground=0x121B43, Blue=0x24325F, Rail=0x415683;
constexpr uint32 White=0xFFFCF3, Silver=0xC5D5F5, Gold=0xFFDA32, Sky=0x6FE8EC, Pink=0xFF98C0;
constexpr uint32 Accent[]={Sky,Gold,Pink};
constexpr int32 Back=3, NoButton=-1;

static FLinearColor Colour(uint32 RGB,float Opacity=1.f)
{
    FLinearColor C=FLinearColor::FromSRGBColor(FColor(uint8(RGB>>16),uint8(RGB>>8),uint8(RGB)));
    C.A=Opacity;
    return C;
}
struct FPanel
{
    float X,Y,W,H;
    V Start() const { return V(X,Y); }
    V Mid() const { return V(X+W*.5f,Y+H*.5f); }
    bool Contains(V P) const { return P.X>=X && P.X<X+W && P.Y>=Y && P.Y<Y+H; }
    FPanel Inset(float D) const { return {X+D,Y+D,W-D*2,H-D*2}; }
};

static FPanel Control(int32 Id)
{
    return Id==Back ? FPanel{1056,17,200,50} : FPanel{1054,210.f+174.f*Id,180,42};
}
static V Ratio(const FGeometry& Geo)
{
    const auto Size=Geo.GetLocalSize();
    return V(FMath::Max(.001f,float(Size.X)/Width),FMath::Max(.001f,float(Size.Y)/Height));
}
static int32 Pick(V Position,V Scale)
{
    const V P(Position.X/Scale.X,Position.Y/Scale.Y);
    for (int32 I=0;I<=Back;++I) if (Control(I).Contains(P)) return I;
    return NoButton;
}
static int32 TVHit(const FGeometry& Geo,const FPointerEvent& E)
{
    const auto P=Geo.AbsoluteToLocal(E.GetScreenSpacePosition());
    return Pick(V(float(P.X),float(P.Y)),Ratio(Geo));
}
static bool Done(const Town& Home,int32 Id)
{
    return Home.todayProgress[Id]>=DreamTown::TodayGoal(Home,Id);
}
static bool IsStoryOpen(const Town& Home,int32 Id)
{
    return Id==Back || (Id>=0 && Id<Back && Home.todayDay>0 && !Done(Home,Id));
}
static const TCHAR* JumpLabel(int32 Dest)
{
    switch (Dest)
    {
        case 0: return TEXT("MY TOWN");
        case 1: return TEXT("TRAIN CREW");
        case 2: return TEXT("DREAMS");
        case 3: return TEXT("KRUSTYLAND");
        case 4: return TEXT("RIVALS");
        case 5: return TEXT("PLANET");
        default: return TEXT("MY TOWN");
    }
}

struct FCanvasTV
{
    const FGeometry& Geo;
    FSlateWindowElementList& List;
    int32 First;
    V Scale;
    const FSlateBrush* Block;
    const FSlateBrush* Tickets;
    int32 Over,Down;
    float Clock;
    void Picture(int32 Layer,FPanel R,const FSlateBrush* Brush,FLinearColor C=FLinearColor::White) const
    {
        if (!Brush || R.W<=0.f || R.H<=0.f) return;
        const auto G=Geo.ToPaintGeometry(V(R.W,R.H)*Scale,FSlateLayoutTransform(R.Start()*Scale));
        FSlateDrawElement::MakeBox(List,First+Layer,G,Brush,ESlateDrawEffect::NoPixelSnapping,C);
    }
    void Box(int32 Layer,FPanel R,uint32 RGB,float A=1.f) const
    {
        Picture(Layer,R,Block,Colour(RGB,A));
    }
    void Label(int32 Layer,FPanel R,const FString& Value,int32 Size,uint32 RGB,bool Centre=false) const
    {
        if (Value.IsEmpty()) return;
        const auto Font=FCoreStyle::GetDefaultFontStyle(TEXT("Bold"),Size);
        const auto Measured=FSlateApplication::Get().GetRenderer()->GetFontMeasureService()->Measure(Value,Font);
        const V TextSize(FMath::Max(1.f,float(Measured.X)),FMath::Max(1.f,float(Measured.Y)));
        const float Fit=FMath::Min(1.f,FMath::Min(R.W/TextSize.X,R.H/TextSize.Y));
        const V Pos(R.X+(Centre ? (R.W-Fit*TextSize.X)*.5f : 0.f),R.Y+(R.H-Fit*TextSize.Y)*.5f);
        const auto G=Geo.ToPaintGeometry(TextSize,FSlateLayoutTransform(Fit*FMath::Min(Scale.X,Scale.Y),Pos*Scale));
        FSlateDrawElement::MakeText(List,First+Layer,G,Value,Font,ESlateDrawEffect::None,Colour(RGB));
    }
    void Button(int32 Id,const TCHAR* Text,uint32 RGB,bool Clickable=true) const
    {
        auto Area=Control(Id);
        const bool Hover=Clickable && Over==Id;
        Box(9,{Area.X,Area.Y+3,Area.W,Area.H},Ink);
        if (Hover && Down==Id) Area.Y+=2;
        Box(10,Area,Hover ? White : Ink);
        Box(11,Area.Inset(2),Clickable ? RGB : Ground);
        if (Hover) Box(12,Area.Inset(3),White,.18f);
        Label(13,Area.Inset(5),Text,13,Clickable ? Ink : Sky,true);
    }
    void Story(const Town& Home,int32 I) const
    {
        const float Y=108.f+174.f*I;
        const int32 Goal=FMath::Max(1,DreamTown::TodayGoal(Home,I));
        const int32 Current=FMath::Clamp(Home.todayProgress[I],0,Goal);
        const bool Complete=Current==Goal;
        const uint32 Tone=Accent[I];
        Box(2,{556,Y+3,700,160},Ink);
        Box(3,{556,Y,700,160},Blue);
        Box(4,{556,Y,6,160},Tone);
        Box(4,{580,Y+17,44,36},Tone);
        Label(5,{580,Y+17,44,36},FString::Printf(TEXT("%02d"),I+1),15,Ink,true);
        Label(5,{640,Y+12,389,44},UTF8_TO_TCHAR(DreamTown::TodayName(Home,I)),21,White);
        Picture(5,{1064,Y+20,38,28},Tickets);
        Label(5,{1110,Y+14,128,40},FString::Printf(TEXT("+%d tickets"),DreamTown::TodayReward(I)),15,Tone);
        Label(5,{580,Y+57,655,34},UTF8_TO_TCHAR(DreamTown::TodayHint(Home,I)),15,Silver);
        Box(4,{580,Y+116,328,15},Ink);
        Box(5,{582,Y+118,324.f*float(Current)/float(Goal),11},Complete ? Sky : Tone);
        if (Goal<=5) for (int32 J=1;J<Goal;++J)
            Box(6,{581.f+324.f*J/Goal,Y+117,2,13},Ink);
        Label(5,{920,Y+103,116,41},FString::Printf(TEXT("%d / %d"),Current,Goal),14,White,true);
        Button(I,Complete ? TEXT("COMPLETE") : JumpLabel(DreamTown::TodayDestination(Home,I)),Tone,!Complete);
    }
    void Draw(const Town& Home,const FSlateBrush* Studio) const
    {
        const bool Ready=Home.todayDay>0;
        const int32 Count=Ready ? DreamTown::TodayCompleted(Home) : 0;
        Box(0,{0,0,Width,Height},Ground);
        Box(1,{0,0,Width,84},Ink);
        Box(2,{0,81,Width,3},Rail);
        Box(2,{24,17,133,48},Gold);
        Label(3,{31,17,119,48},TEXT("CHANNEL 6"),15,Ink,true);
        Label(3,{179,10,520,62},TEXT("Springfield Today"),29,White);
        Picture(4,{785,23,51,38},Tickets);
        Label(4,{844,17,203,50},FString::Printf(TEXT("%d tickets"),Home.tickets),17,Gold);
        Button(Back,TEXT("N   BACK TO TOWN"),Sky);
        // Broadcast monitor with a tiny beacon over the neighbouring hill.
        Box(2,{24,108,508,511},Ink);
        Box(3,{26,110,504,504},Rail);
        if (Studio)
        {
            Picture(4,{29,113,498,498},Studio);
            const float Glow=FMath::Max(0.f,FMath::Sin(Clock*3.7f));
            Box(5,{121,197,17,3},Gold,Glow*.7f);
            Box(5,{128,190,3,17},White,Glow*.7f);
        }
        else Label(4,{32,225,492,168},TEXT("CHANNEL 6"),39,Gold,true);
        Box(6,{41,125,125,33},0xB31642);
        Box(7,{52,137,9,9},White,.64f+.36f*FMath::Sin(Clock*5.f));
        Label(7,{68,125,90,33},TEXT("ON AIR"),13,White,true);
        // Moving studio meter. The filled story indicators below use host data only.
        Box(6,{421,125,94,33},Ink,.86f);
        for (int32 I=0;I<12;++I)
        {
            const float Bar=11.f+8.f*FMath::Sin(Clock*6.f+I*1.22f)*FMath::Cos(Clock*2.f-I*.17f);
            Box(7,{428.f+7.f*I,152.f-Bar,4,Bar},I>=9 ? Pink : Sky);
        }
        if (Ready) for (int32 I=0;I<3;++I) Story(Home,I);
        else Label(5,{560,248,690,200},TEXT("Tuning in to Channel 6..."),20,White,true);
        Box(2,{24,640,1232,56},Ink);
        for (int32 I=0;I<3;++I)
        {
            const bool Lit=Ready && Done(Home,I);
            Box(3,{42.f+27*I,657,21,21},Lit ? Accent[I] : Rail);
            if (!Lit) Box(4,{45.f+27*I,660,15,15},Ink);
        }
        Label(4,{136,645,358,45},Count==3 ?
            FString::Printf(TEXT("Bonus earned    +%d tickets"),DreamTown::TodayBonus) :
            FString::Printf(TEXT("%d / 3     Bonus    +%d tickets"),Count,DreamTown::TodayBonus),15,Gold);
        Label(4,{502,645,439,45},Home.todayPending>0 ?
            FString::Printf(TEXT("%d held. Spend tickets to make room."),Home.todayPending) :
            FString(TEXT("Tickets are added automatically.")),13,Silver,true);
        Label(4,{958,645,277,45},TEXT("New stories at 00:00 UTC"),13,Sky,true);
    }
};

class STodayBroadcast final : public SLeafWidget
{
public:
    SLATE_BEGIN_ARGS(STodayBroadcast) {}
    SLATE_END_ARGS()

    void Construct(const FArguments&,ADreamController* Controller,TFunction<void(int32)> Navigate)
    {
        Owner=Controller;
        Jump=MoveTemp(Navigate);
        SetClipping(EWidgetClipping::ClipToBounds);
        ForceVolatile(true);
    }
    virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(1280,720); }
    virtual void Tick(const FGeometry& Geometry,double Now,float Dt) override
    {
        SLeafWidget::Tick(Geometry,Now,Dt);
        const auto* PC=Owner.Get();
        if (!PC || !PC->bShowToday) return;
        if (!bLoaded)
        {
            Art.Load();
            Studio.Reset(LoadObject<UTexture2D>(nullptr,TEXT("/Game/Simpsons/Art/NXT_Channel6.NXT_Channel6"),nullptr,LOAD_NoWarn));
            if (Studio.IsValid())
            {
                Broadcast.SetResourceObject(Studio.Get());
                Broadcast.SetImageSize(V(float(Studio->GetSizeX()),float(Studio->GetSizeY())));
                Broadcast.DrawAs=ESlateBrushDrawType::Image;
            }
            bLoaded=true;
        }
        Clock=FMath::Fmod(Clock+FMath::Clamp(Dt,0.f,.1f),3600.f);
    }
    virtual FReply OnMouseMove(const FGeometry& Geo,const FPointerEvent& E) override
    {
        HoverId=TVHit(Geo,E);
        return FReply::Handled();
    }
    virtual void OnMouseLeave(const FPointerEvent& E) override
    {
        HoverId=NoButton;
        SLeafWidget::OnMouseLeave(E);
    }
    virtual FReply OnMouseButtonDown(const FGeometry& Geo,const FPointerEvent& E) override
    {
        const auto* PC=Owner.Get();
        if (!PC || !PC->bShowToday || E.GetEffectingButton()!=EKeys::LeftMouseButton) return FReply::Unhandled();
        HoverId=TVHit(Geo,E);
        DownId=NoButton;
        if (!IsStoryOpen(PC->Town,HoverId)) return FReply::Handled();
        DownId=HoverId;
        PressDay=PC->Town.todayDay;
        PressDest=DownId==Back ? -1 : DreamTown::TodayDestination(PC->Town,DownId);
        return FReply::Handled().CaptureMouse(SharedThis(this));
    }
    virtual FReply OnMouseButtonDoubleClick(const FGeometry&,const FPointerEvent&) override { return FReply::Handled(); }
    virtual FReply OnMouseButtonUp(const FGeometry& Geo,const FPointerEvent& E) override
    {
        if (E.GetEffectingButton()!=EKeys::LeftMouseButton || !HasMouseCapture()) return FReply::Unhandled();
        auto* PC=Owner.Get();
        const int32 Id=DownId;
        DownId=NoButton;
        // An incoming completion or a day change between press and release
        // cannot redirect a click to a different destination.
        if (PC && PC->Panel==5 && PC->bShowToday && IsStoryOpen(PC->Town,Id) && TVHit(Geo,E)==Id &&
            (Id==Back || (PressDay==PC->Town.todayDay && PressDest==DreamTown::TodayDestination(PC->Town,Id))))
        {
            PC->bShowToday=false;
            if (Id!=Back && Jump) Jump(PressDest);
        }
        return FReply::Handled().ReleaseMouseCapture();
    }
    virtual int32 OnPaint(const FPaintArgs&,const FGeometry& Geo,const FSlateRect&,
        FSlateWindowElementList& Out,int32 LayerId,const FWidgetStyle&,bool) const override
    {
        const auto* PC=Owner.Get();
        if (!PC || !PC->bShowToday) return LayerId;
        const FCanvasTV PaintTV{Geo,Out,LayerId,Ratio(Geo),FCoreStyle::Get().GetBrush(TEXT("WhiteBrush")),
            Art.Icon(4),HoverId,HasMouseCapture() ? DownId : NoButton,Clock};
        PaintTV.Draw(PC->Town,Studio.IsValid() ? &Broadcast : nullptr);
        return LayerId+14;
    }
private:
    TWeakObjectPtr<ADreamController> Owner;
    TFunction<void(int32)> Jump;
    FMidwayArt Art;
    TStrongObjectPtr<UTexture2D> Studio;
    FSlateBrush Broadcast;
    int32 HoverId=NoButton,DownId=NoButton,PressDay=0,PressDest=-1;
    float Clock=0;
    bool bLoaded=false;
};
}

TSharedRef<SWidget> MakeTodayUI(ADreamController* Controller,TFunction<void(int32)> Navigate)
{
    return SNew(SpringfieldTodayTV::STodayBroadcast,Controller,MoveTemp(Navigate));
}

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDreamTodayBoardTest,"TheSimpsonsUE5.Today.Board",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FDreamTodayBoardTest::RunTest(const FString&)
{
    using namespace SpringfieldTodayTV;
    for (const V Scale : {V(.5f,.5f),V(1,1),V(1.5f,1.5f),V(2.f,1.4f)})
    {
        for (int32 Id=0;Id<=Back;++Id)
        {
            const auto R=Control(Id);
            TestTrue(TEXT("Channel 6 centres use the rendered scale"),Pick(R.Mid()*Scale,Scale)==Id);
            TestTrue(TEXT("Channel 6 includes top-left boundaries"),Pick(R.Start()*Scale,Scale)==Id);
            TestTrue(TEXT("Channel 6 excludes the space after a button"),Pick(V(R.X+R.W+1,R.Y)*Scale,Scale)==NoButton);
        }
    }
    Town Home{};
    TestTrue(TEXT("Close while connecting"),IsStoryOpen(Home,Back));
    for (int32 I=0;I<3;++I) TestTrue(TEXT("Wait for the host before navigating"),!IsStoryOpen(Home,I));
    Home.todayDay=20000;
    for (int32 I=0;I<3;++I)
    {
        TestTrue(TEXT("Open a live story"),IsStoryOpen(Home,I));
        Home.todayProgress[I]=DreamTown::TodayGoal(Home,I);
        TestTrue(TEXT("Cannot replay a paid story"),!IsStoryOpen(Home,I));
    }
    return true;
}
#endif
