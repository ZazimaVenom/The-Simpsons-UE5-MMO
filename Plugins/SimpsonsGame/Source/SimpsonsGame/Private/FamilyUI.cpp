#include "FamilyUI.h"

#include "AdventureUV.h"
#include "DreamHost.h"
#include "DreamTown.h"
#include "FamilyBoard.h"
#include "FamilyCast.h"
#include "FamilySim.h"
#include "MidwayArt.h"
#include "TownArt.h"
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

namespace SpringfieldTrip
{
using namespace FamilyBoard;
namespace Sim=FamilySim;
using V=FVector2f;
using Driver=ADreamController;
constexpr uint32 Ink=0x080E28, Night=0x101A3E, Panel=0x212E5A, Denim=0x364C80,
    Paper=0xFFFCF1, Sun=0xFFDD37, Pink=0xFF97BB, Mint=0x77EAD9, Chalk=0xC6D8FA;
constexpr uint32 Tones[5]={Sun,0xFFAF64,Mint,Pink,0xACB5FF};
constexpr float Tau=6.2831853f;
static float Beat(float T){return .5f+.5f*FMath::Sin(T);}
static float Part(float T){return T-FMath::FloorToInt(T);}
static float Unit(float T){return FMath::Clamp(T,0.f,1.f);}
static FString Label(const char* S){return FString(UTF8_TO_TCHAR(S));}
static FString Stamp(int32 T)
{
    // A single simulation tick over par must look slower than the target.
    const int32 Centis=(T*100+Sim::Hz/2)/Sim::Hz;
    return FString::Printf(TEXT("%d:%02d.%02d"),Centis/6000,Centis/100%60,Centis%100);
}
static FLinearColor Colour(uint32 RGB,float A)
{
    auto C=FLinearColor::FromSRGBColor(FColor(uint8(RGB>>16),uint8(RGB>>8),uint8(RGB)));
    C.A=A;
    return C;
}
static View Mode(const Driver& PC)
{
    if(!PC.FamilyRun || !Sim::IsRoute(PC.Family.route)) return View::Select;
    if(PC.Family.outcome) return PC.Family.outcome>0 ? View::Won : View::Lost;
    return PC.bFamilyConfirm?View::Confirm:View::Run;
}
static bool Another(const Driver& PC)
{
    return PC.Family.outcome>0 && Sim::IsRoute(PC.Family.route+1);
}
static bool Enabled(const Driver& PC,int Key)
{
    return !PC.bFamilyBusy && Shown(Mode(PC),Key,Another(PC)) &&
        (Key!=Start || DreamTown::FamilyUnlocked(PC.Town,PC.FamilySelection));
}
struct FLayout
{
    V Scale;
    V Offset;
    explicit FLayout(const FGeometry& Geo)
    {
        const auto Size=Geo.GetLocalSize();
        const float K=FMath::Max(.001f,FMath::Min(float(Size.X)/Width,float(Size.Y)/Height));
        Scale=V(K,K);
        Offset=V(.5f*(float(Size.X)-Width*K),.5f*(float(Size.Y)-Height*K));
    }
    V At(float X,float Y)const{return V(X,Y)*Scale+Offset;}
};
static int Hit(const Driver& PC,const FGeometry& Geo,const FPointerEvent& E)
{
    const auto Pt=Geo.AbsoluteToLocal(E.GetScreenSpacePosition());
    const FLayout L(Geo);
    return Pick(Mode(PC),(float(Pt.X)-L.Offset.X)/L.Scale.X,(float(Pt.Y)-L.Offset.Y)/L.Scale.Y,Another(PC));
}

// Brushes survive the draw list and each backing texture has a strong owner.
// Even mirrored poses reference a normalised atlas region with clear gutters.
struct FSheet
{
    TStrongObjectPtr<UTexture2D> Tex;
    FSlateBrush Whole;
    void Load(const FString& Key)
    {
        const FString Path=FString::Printf(TEXT("/Game/Simpsons/Art/%s.%s"),*Key,*Key);
        Tex.Reset(LoadObject<UTexture2D>(nullptr,*Path,nullptr,LOAD_NoWarn));
        if(!Tex.IsValid())return;
        Whole.SetResourceObject(Tex.Get());
        Whole.DrawAs=ESlateBrushDrawType::Image;
        Whole.SetImageSize(V(float(Tex->GetSizeX()),float(Tex->GetSizeY())));
    }
    const FSlateBrush* Get()const{return Tex.IsValid()?&Whole:nullptr;}
    void Cut(FSlateBrush& Out,float U,float V0,float DU,float DV)const
    {
        if(!Tex.IsValid())return;
        Out=Whole;
        Out.SetUVRegion(FBox2f(V(U,V0),V(U+DU,V0+DV)));
        Out.SetImageSize(V(Tex->GetSizeX()*DU,Tex->GetSizeY()*DV));
    }
    void FitCrop(FSlateBrush& Out,float Aspect,float Focus)const
    {
        if(!Tex.IsValid())return;
        const float Ratio=float(Tex->GetSizeX())/FMath::Max(Tex->GetSizeY(),1);
        const float DU=FMath::Min(1.f,Aspect/Ratio),DV=FMath::Min(1.f,Ratio/Aspect);
        Cut(Out,(1-DU)*Focus,(1-DV)*.5f,DU,DV);
    }
};
struct FTripArt
{
    FMidwayArt Awards;
    FTownArt Homes;
    FSheet Cast[Sim::Heroes],District[Sim::Routes],Extras,Shadow,Gear;
    FSlateBrush Props[9];
    FSlateBrush Frames[Sim::Heroes][FamilyCast::Frames][2],Postcards[Sim::Routes],Details[Sim::Routes],Heart;
    void Load()
    {
        Awards.Load();
        Homes.Load();
        Shadow.Load(TEXT("Shadow"));
        Extras.Load(TEXT("AdventureProps"));
        const int* R=DreamAdventureArt::Rect[1];
        Extras.Cut(Heart,R[0]/1254.f,R[1]/1254.f,(R[2]-R[0])/1254.f,(R[3]-R[1])/1254.f);
        for(int32 H=0;H<Sim::Heroes;++H)
        {
            Cast[H].Load(Label(FamilyCast::Names[H]));
            for(int32 J=0;J<FamilyCast::Frames;++J)
            {
                constexpr float DU=1.f/FamilyCast::Columns,DV=1.f/FamilyCast::Rows;
                auto* Both=Frames[H][J];
                Cast[H].Cut(Both[0],(J%FamilyCast::Columns)*DU,(J/FamilyCast::Columns)*DV,DU,DV);
                Both[1]=Both[0];
                Both[1].Mirroring=ESlateBrushMirrorType::Horizontal;
            }
        }
        Gear.Load(TEXT("Trip_Gear"));
        static constexpr int UV[9][4]={
            {78,94,366,416},{468,39,793,429},{959,78,1166,424},
            {41,511,412,817},{550,491,780,820},{897,521,1208,824},
            {17,979,451,1189},{474,963,808,1170},{862,923,1238,1189}};
        for(int I=0;I<9;++I)
        {
            const auto* B=UV[I];
            Gear.Cut(Props[I],B[0]/1254.f,B[1]/1254.f,(B[2]-B[0])/1254.f,(B[3]-B[1])/1254.f);
        }
        LoadDistricts();
    }
    const FSlateBrush* Prop(int I)const{return Gear.Get()?&Props[I]:nullptr;}
    void LoadDistricts();
    const FSlateBrush* Pose(int H,int Frame,bool Reverse)const
    {
        return Sim::IsHero(H) && Cast[H].Get() ? &Frames[H][Frame][Reverse?1:0] : nullptr;
    }
};

struct FDraw
{
    const FGeometry& Geo;
    FSlateWindowElementList& Out;
    int32 Base;
    FLayout Layout;
    const FSlateBrush* White;
    const FTripArt& Art;
    float Time;
    int Hover,Pressed;
    void Image(int Layer,const FSlateBrush* Brush,Tile R,float A=1.f,uint32 Tint=0xFFFFFF)const
    {
        if(!Brush || R.w<=0 || R.h<=0 || A<=.001f)return;
        const auto G=Geo.ToPaintGeometry(V(R.w,R.h)*Layout.Scale,FSlateLayoutTransform(Layout.At(R.x,R.y)));
        FSlateDrawElement::MakeBox(Out,Base+Layer,G,Brush,ESlateDrawEffect::NoPixelSnapping,Colour(Tint,A));
    }
    void Box(int Layer,Tile R,uint32 Tone,float A=1.f)const{Image(Layer,White,R,A,Tone);}
    void Sprite(int Layer,const FSlateBrush* Brush,float X,float Y,float W,float H,float A=1.f)const
    {
        if(!Brush)return;
        const auto D=Brush->GetImageSize();
        const float K=FMath::Min(W/FMath::Max(1.f,float(D.X)),H/FMath::Max(1.f,float(D.Y)));
        Image(Layer,Brush,{X-.5f*float(D.X)*K,Y-.5f*float(D.Y)*K,float(D.X)*K,float(D.Y)*K},A);
    }
    void Icon(int Layer,int Kind,float X,float Y,float Size,float A=1.f)const
    {Sprite(Layer,Art.Awards.Icon(Kind),X,Y,Size,Size,A);}
    void Line(int Layer,float X,float Y,float X2,float Y2,uint32 Tone,float Weight=2.f,float A=1.f)const
    {
        TArray<V> Ends{Layout.At(X,Y),Layout.At(X2,Y2)};
        FSlateDrawElement::MakeLines(Out,Base+Layer,Geo.ToPaintGeometry(),MoveTemp(Ends),
            ESlateDrawEffect::None,Colour(Tone,A),true,Weight*Layout.Scale.X);
    }
    void Text(int Layer,Tile R,const FString& S,int Pt,uint32 Tone,bool Centre=false,float A=1.f)const
    {
        if(S.IsEmpty() || R.w<=0 || R.h<=0 || A<=.001f)return;
        const auto Font=FCoreStyle::GetDefaultFontStyle(TEXT("Bold"),Pt);
        const auto Size=FSlateApplication::Get().GetRenderer()->GetFontMeasureService()->Measure(S,Font);
        const V D(FMath::Max(1.f,float(Size.X)),FMath::Max(1.f,float(Size.Y)));
        const float K=FMath::Min(1.f,FMath::Min(R.w/D.X,R.h/D.Y));
        const V XY=Layout.At(R.x+(Centre?.5f*(R.w-D.X*K):0.f),R.y+.5f*(R.h-D.Y*K));
        const auto G=Geo.ToPaintGeometry(D,FSlateLayoutTransform(K*Layout.Scale.X,XY));
        FSlateDrawElement::MakeText(Out,Base+Layer,G,S,Font,ESlateDrawEffect::None,Colour(Tone,A));
    }
    void Press(int Layer,int Key,const FString& Title,uint32 Tone,bool On=true,int Pt=14)const
    {
        Tile R=Bounds(Key);
        const bool Over=Hover==Key && On;
        Box(Layer,R.Move(0,3),Ink);
        if(Over && Pressed==Key)R.y+=2;
        Box(Layer+1,R,Over?Paper:Ink);
        Box(Layer+2,R.Pad(2),On?Tone:Denim);
        if(Over)Box(Layer+3,R.Pad(2),Paper,.17f);
        Text(Layer+4,R.Pad(6),Title,Pt,!On?Chalk:Tone==Denim?Paper:Ink,true);
    }
    void Runner(int Layer,int H,int Pose,float X,float Feet,float Size,bool Flip=false,float A=1.f)const
    {
        Image(Layer,Art.Pose(H,Pose,Flip),{X-Size*FamilyCast::PivotX,Feet-Size*FamilyCast::PivotY,Size,Size},A);
    }
    void Spark(int Layer,float X,float Y,float Size,float A=1.f)const
    {
        Box(Layer,{X-1,Y-Size,2,2*Size},Sun,A);
        Box(Layer,{X-.8f*Size,Y-1,1.6f*Size,2},Sun,A);
        Box(Layer+1,{X-2,Y-2,4,4},Paper,A);
    }
    void Stars(int Layer,float X,float Y,float D,int Earned)const
    {
        for(int32 I=0;I<3;++I)
        {
            const bool Lit=I<Earned;
            Icon(Layer,9,X+(I-1)*D*1.1f,Y,D*(Lit?1.f+.045f*FMath::Sin(Time*4+I):1.f),Lit?1.f:.22f);
        }
    }
};
void FTripArt::LoadDistricts()
{
    static constexpr const char* Files[]={
        "Trip_School","Trip_Monorail","Trip_Plant","Trip_Pier","Trip_Gorge",
        "Trip_School2","Trip_Monorail2","Trip_Plant2","Trip_Pier2","Trip_Gorge2"};
    for(int I=0;I<Sim::Routes;++I)
    {
        auto& D=District[I];
        D.Load(Label(Files[I]));
        D.FitCrop(Postcards[I],136.f/80.f,.5f);
        D.FitCrop(Details[I],430.f/213.f,.47f);
    }
}

static void Reward(const FDraw& P,int L,int Route,float X,float Y,float W,bool Cleared,bool Fresh=false)
{
    const bool Final=Route==9;
    const int Building=Final?15:10+Route%5;
    const FString Item=Label(DreamTown::Name(Building));
    const bool Boost=Route>=5 && !Final;
    const FString Title=Boost ? (Fresh?TEXT("TOWN BONUS EARNED"):Cleared?TEXT("TOWN BONUS ACTIVE"):TEXT("WIN TO BOOST")) :
        (Fresh?TEXT("NEW BUILDING UNLOCKED"):Cleared?TEXT("AVAILABLE IN TOWN"):TEXT("WIN TO UNLOCK"));
    P.Box(L,{X,Y,W,78},Ink,.82f);
    P.Box(L+1,{X,Y,4,78},Mint);
    P.Sprite(L+2,P.Art.Homes.Building(Building),X+54,Y+39,82,68);
    P.Text(L+2,{X+106,Y+8,W-113,19},Title,11,Mint);
    P.Text(L+2,{X+106,Y+27,W-113,28},Item,16,Paper);
    const FString Tip=Final ? TEXT("Observatory gains $6 per level per payday") :
        Boost?TEXT("+$6 per level on every payday"):Cleared?TEXT("Build on a vacant lot"):TEXT("New in the town build menu");
    P.Text(L+2,{X+106,Y+55,W-114,17},Tip,10,Chalk);
}

static void DrawSelection(const FDraw& P,const Driver& PC)
{
    const int Route=FMath::Clamp(PC.FamilySelection,0,Sim::Routes-1);
    const int Hero=FMath::Clamp(PC.FamilyHero,0,Sim::Heroes-1);
    const auto& T=PC.Town;
    const auto& Course=Sim::Map(Route);
    const bool Open=DreamTown::FamilyUnlocked(T,Route);
    const bool Clear=T.familyStars[Route]>0;
    int Wins=0;
    for(int N:T.familyStars)Wins+=N>0?1:0;

    P.Box(1,{0,0,Width,77},Ink);
    P.Box(1,{26,75,1228,2},Denim);
    P.Text(2,{26,10,344,56},TEXT("FAMILY ROAD TRIP"),27,Sun);
    P.Text(2,{390,13,206,51},FString::Printf(TEXT("%d / 10  routes clear"),Wins),15,Paper);
    P.Icon(2,9,642,38,36);
    P.Text(2,{670,16,110,44},FString::Printf(TEXT("%d / 30"),DreamTown::FamilyTotal(T)),17,Sun);
    P.Icon(2,4,833,38,46);
    P.Text(2,{868,16,184,44},FString::Printf(TEXT("%d tickets"),T.tickets),16,Mint);
    P.Press(2,Town,TEXT("ESC    MY TOWN"),Denim,Enabled(PC,Town));

    P.Text(2,{26,82,320,34},TEXT("PICK A ROUTE"),14,Mint);
    P.Text(2,{503,83,287,32},TEXT("Left / Right   Change route"),12,Chalk,true);
    for(int I=0;I<Sim::Routes;++I)
    {
        const int Key=FirstRoute+I;
        const Tile B=Bounds(Key);
        const bool On=Route==I,Hover=P.Hover==Key,Unlocked=DreamTown::FamilyUnlocked(T,I);
        const uint32 Accent=On?Sun:Hover?Paper:Denim;
        P.Box(2,B.Move(0,4),Ink);
        P.Box(3,B,Accent);
        P.Box(4,B.Pad(3),On?Sun:Panel);
        P.Image(5,P.Art.District[I].Get()?&P.Art.Postcards[I]:nullptr,{B.x+4,B.y+4,136,80});
        if(!Unlocked)P.Box(6,{B.x+4,B.y+4,136,80},Ink,On?.15f:.48f);
        P.Box(7,{B.x+4,B.y+4,32,25},On?Sun:Ink);
        P.Text(8,{B.x+4,B.y+4,32,25},FString::Printf(TEXT("%02d"),I+1),12,On?Ink:Paper,true);
        P.Text(8,{B.x+6,B.y+86,132,25},Label(Sim::Name(I)),13,On?Ink:Paper,true);
        if(T.familyStars[I]>0)
        {
            if(On)P.Box(8,{B.x+25,B.y+113,94,27},Panel);
            P.Stars(9,B.CX(),B.y+126,23,T.familyStars[I]);
        }
        else
        {
            P.Text(9,{B.x+8,B.y+112,128,25},Unlocked?TEXT("PLAY"):TEXT("LOCKED"),11,On?Ink:Unlocked?Mint:Chalk,true);
        }
    }

    P.Text(2,{26,432,280,33},TEXT("CHOOSE YOUR RUNNER"),14,Mint);
    P.Text(2,{495,433,295,30},TEXT("1 - 5   Switch anytime on the run"),12,Chalk,true);
    for(int I=0;I<Sim::Heroes;++I)
    {
        const Tile B=Bounds(FirstHero+I);
        const bool On=I==Hero,Hover=P.Hover==FirstHero+I;
        P.Box(2,B.Move(0,4),Ink);
        P.Box(3,B,On?Tones[I]:Hover?Paper:Denim);
        P.Box(4,B.Pad(3),On?Denim:Panel);
        P.Box(5,{B.x+3,B.y+3,26,24},On?Tones[I]:Ink);
        P.Text(6,{B.x+3,B.y+3,26,24},FString::FromInt(I+1),12,On?Ink:Paper,true);
        P.Sprite(5,P.Art.Shadow.Get(),B.CX(),B.y+94,77,10,.45f);
        const float Sizes[]={108,114,113,103,92};
        P.Runner(6,I,FamilyCast::Pose(Hover,false,false,P.Time),B.CX(),B.y+96,Sizes[I]);
        P.Box(7,{B.x+3,B.y+101,B.w-6,48},On?Tones[I]:Ink);
        P.Text(8,{B.x+6,B.y+101,B.w-12,25},Label(Sim::HeroName(I)),15,On?Ink:Paper,true);
        P.Text(8,{B.x+6,B.y+125,B.w-12,20},Label(Sim::Ability(I)),11,On?Ink:Tones[I],true);
    }
    P.Box(2,{26,640,764,53},Panel);
    P.Box(3,{26,640,5,53},Tones[Hero]);
    P.Text(4,{44,643,152,46},Label(Sim::Ability(Hero)),15,Tones[Hero]);
    P.Text(4,{201,643,576,46},Label(Sim::Hint(Hero)),15,Paper);

    P.Box(2,{814,91,440,606},Ink);
    P.Box(3,{818,95,432,598},Panel);
    P.Image(4,P.Art.District[Route].Get()?&P.Art.Details[Route]:nullptr,{819,96,430,213});
    P.Box(5,{819,96,119,32},Ink,.93f);
    P.Text(6,{825,97,106,30},FString::Printf(TEXT("ROUTE  %02d"),Route+1),12,Sun,true);
    const float Y=297.f+1.5f*FMath::Sin(P.Time*7);
    P.Sprite(5,P.Art.Shadow.Get(),941,300,113,15,.6f);
    P.Runner(6,Hero,FamilyCast::Pose(true,false,false,P.Time),941,Y,FamilyCast::Sizes[Hero]*1.15f);
    P.Text(7,{837,317,308,42},Label(Sim::Name(Route)),22,Paper);
    P.Stars(8,1191,338,27,T.familyStars[Route]);
    const FString Record=Clear?FString::Printf(TEXT("Best  %d pts      Fastest  %s"),T.familyBest[Route],*Stamp(T.familyTicks[Route])):
        Open?FString(Route==9?TEXT("Finish to complete the road trip"):TEXT("First finish opens the next route")):FString::Printf(TEXT("Clear %s first"),*Label(Sim::Name(Route-1)));
    P.Text(7,{837,358,394,26},Record,13,Open?Mint:Pink);
    P.Box(6,{837,392,394,2},Denim);
    P.Text(7,{837,398,394,24},TEXT("ONE STAR FOR EACH GOAL"),11,Chalk);
    P.Icon(7,9,852,442,25);
    P.Text(7,{873,425,353,30},TEXT("Reach the finish line"),14,Paper);
    P.Icon(7,2,852,474,27);
    P.Text(7,{873,458,152,30},FString::Printf(TEXT("%d donuts"),Sim::Target(Route)),14,Paper);
    P.Text(7,{1028,458,201,30},FString::Printf(TEXT("Time   %s"),*Stamp(Course.par)),14,Sun);
    Reward(P,7,Route,837,510,394,Clear);
    const FString Play=PC.bFamilyBusy ? TEXT("CONTACTING HOST...") : !Open ? FString::Printf(TEXT("CLEAR ROUTE %02d FIRST"),Route) :
        Clear ? TEXT("ENTER     REPLAY ROUTE") : TEXT("ENTER     START ROUTE");
    P.Press(9,Start,Play,Sun,Enabled(PC,Start),18);
    if(PC.FamilyNotice.IsEmpty())
        P.Text(9,{837,670,394,21},FString::Printf(TEXT("+%d tickets per new star"),DreamTown::FamilyStarTickets),11,Chalk,true);
    else P.Text(9,{837,670,394,21},PC.FamilyNotice,11,Pink,true);
}

static void Skyline(const FDraw& P,const Sim::State& S,float Camera)
{
    // Travel across the actual panorama once. This keeps the horizon seamless
    // and ensures every route ends on the opposite edge of the illustration.
    const auto* Sky=P.Art.District[S.route].Get();
    const float Progress=Unit(Camera/FMath::Max(1.f,Sim::Map(S.route).finish-930.f));
    if(Sky)
    {
        const auto Size=Sky->GetImageSize();
        const float W=FMath::Max(Width,Height*float(Size.X)/FMath::Max(1.f,float(Size.Y)));
        P.Image(1,Sky,{-(W-Width)*Progress,0,W,Height});
    }
    const bool Rain=S.route==6,Snow=S.route==5;
    for(int I=0;I<3;++I)
    {
        const float CX=1590*Part(.21f+.37f*I-P.Time*(.006f+.0015f*I)-Camera*.000055f)-155;
        P.Sprite(2,P.Art.Prop(7),CX,113.f+I*43,177.f+32*I,91,S.route==8 || Rain?.22f:.8f);
    }
    if(S.route%5==2 || S.route%5==4)
    {
        const float X=1510*Part(.18f+.047f*P.Time-Camera*.00011f)-115;
        P.Sprite(3,P.Art.Prop(8),X,185+18*FMath::Sin(P.Time*3),103,67);
    }
    if(Snow || Rain)
    {
        for(int I=0;I<68;++I)
        {
            const float X=1350*Part(.13717f*I-Camera*.00026f-P.Time*(Rain?.095f:.017f))-25;
            const float Y=636*Part(.0379f*I+P.Time*(Rain?1.35f:.135f)*(1+I%5*.095f));
            if(Rain)P.Line(4,X,Y,X-4,Y+14,Chalk,1.6f,.45f);
            else P.Box(4,{X+6*FMath::Sin(I+P.Time),Y,3.f+I%3,3.f+I%3},Paper,.84f);
        }
    }
    if(S.route==8)
    {
        for(int I=0;I<3;++I)
        {
            const float Phase=Part(P.Time*.43f+I*.36f),R=9+70*Phase;
            const float X=181.f+I*387-40*Progress,Y=138.f+I*30;
            for(int J=0;J<14;++J)
            {
                const float A=Tau*J/14.f;
                P.Line(4,X+R*FMath::Cos(A),Y+R*FMath::Sin(A),X+R*.76f*FMath::Cos(A),
                    Y+R*.76f*FMath::Sin(A),Tones[I],2.5f,1-Phase);
            }
        }
    }
}

static void Terrain(const FDraw& P,Sim::Surface F,float Camera,int Route)
{
    const float X=F.x-Camera,Y=float(F.y),W=float(F.w);
    if(X>Width+4 || X+W< -4)return;
    const int Region=Route%5;
    constexpr uint32 Surface[]={0xE1B08A,0x96BAD5,0x72B594,0xF4AA64,0xFAAA64};
    constexpr uint32 Shade[]={0x96514D,0x415375,0x285161,0x934837,0xA5433E};
    constexpr uint32 Light[]={0xFFEBAD,0xDEFCFF,0xC7FF93,0xFFDF9D,0xFFE59D};
    const uint32 Fill=Route==5?0xA1D7F7:Surface[Region];
    const bool Conveyor=F.kind==Sim::Lift || F.kind==Sim::Ferry;
    const bool Bounce=F.kind==Sim::Spring;
    const float H=F.kind==Sim::Road?Height-Y:27.f;
    P.Box(6,{X-1,Y-2,W+2,H+5},Ink);
    P.Box(7,{X+2,Y+1,W-4,H-1},Shade[Region]);
    if(F.kind==Sim::Road)
    {
        P.Box(8,{X+2,Y+26,W-4,8},Ink,.44f);
        for(int R=0;R<4 && Y+30+R*28<645;++R)
        {
            const float BY=Y+30+R*28;
            P.Box(8,{X+2,BY,W-4,2},Ink,.32f);
            for(float TX=X+29+(R%2)*39;TX<X+W-6;TX+=83)
            {
                P.Box(8,{TX,BY,2,28},Ink,.35f);
                P.Box(8,{TX+3,BY+3,FMath::Min(37.f,X+W-TX-5),2},Surface[Region],.54f);
            }
        }
    }
    P.Box(9,{X+2,Y+1,W-4,19},Conveyor?Sun:Bounce?Pink:Fill);
    P.Box(10,{X+2,Y+1,W-4,4},Conveyor?Paper:Light[Region]);
    P.Box(10,{X+2,Y+19,W-4,3},Ink,.68f);
    for(float TX=X+12;TX<X+W-12;TX+=Conveyor?25.f:61.f)
    {
        if(Conveyor)P.Line(10,TX+7,Y+6,TX-2,Y+19,Ink,8);
        else if(!Bounce)
        {
            P.Line(10,TX+3,Y+4,TX,Y+19,Ink,1.6f,.58f);
            P.Box(10,{TX+7,Y+8,3,3},Shade[Region]);
        }
    }
    if(Conveyor || Bounce)
    {
        for(int I=-1;I<=1;++I)
        {
            const float CX=X+W*.5f+I*W*.277f;
            P.Sprite(11,P.Art.Prop(Bounce?5:6),CX,Y+30,76,44);
        }
        const float VY=Y+48+Beat(P.Time*7)*4;
        P.Box(12,{X+W*.5f-50,VY-9,100,20},Ink,.9f);
        P.Text(13,{X+W*.5f-49,VY-8,98,18},Bounce?TEXT("BOUNCE"):F.kind==Sim::Lift?TEXT("LIFT"):TEXT("SHUTTLE"),10,Bounce?Pink:Sun,true);
    }
}

static void Collectible(const FDraw& P,const Sim::State& S,Sim::Item Item,float Camera)
{
    const float X=Item.x-Camera,Y=float(Item.y);
    if(X< -120 || X>Width+120)return;
    const bool Disabled=S.stun>0 && (Item.kind==Sim::Patrol || Item.kind==Sim::Spark);
    const float A=Disabled?.45f:1.f;
    switch(Item.kind)
    {
        case Sim::Donut:
        {
            if(S.mask&(1<<Item.id))return;
            const float Wave=Beat(4*P.Time+Item.id),Bob=Y+6*Wave-3;
            P.Icon(14,2,X,Bob,43.f+Wave*4);
            P.Spark(15,X+18,Bob-15,4+Wave*4,Wave);
            break;
        }
        case Sim::Flag:
        case Sim::Goal:
        {
            const bool Goal=Item.kind==Sim::Goal,Set=!Goal && S.checkpoint>=Item.id;
            const float H=Goal?162.f:99.f;
            const float W=Goal?209.f:91.f;
            P.Image(13,P.Art.Prop(Goal?3:4),{X-.5f*W,Y-H,W,H},Set?.62f:1.f);
            P.Box(14,{X-55,Y-H-24,110,23},Ink);
            P.Text(15,{X-54,Y-H-24,108,23},Goal?TEXT("FINISH"):Set?TEXT("SAVED"):TEXT("CHECKPOINT"),10,Set?Mint:Sun,true);
            if(Goal || Set)P.Spark(15,X+45,Y-H+14,9,Beat(P.Time*5));
            break;
        }
        case Sim::Cone:P.Sprite(14,P.Art.Prop(0),X,Y,51,47);break;
        case Sim::Patrol:
            P.Sprite(14,P.Art.Prop(1),X,Y-2+2*Beat(P.Time*14),64,56,A);break;
        case Sim::Spark:
            P.Sprite(14,P.Art.Prop(2),X,Y,52,53,A);
            if(!Disabled)P.Spark(15,X-12,Y-12,10,Beat(P.Time*16));
            break;
        default:break;
    }
    if(Disabled)
    {
        P.Box(15,{X-27,Y-46,54,18},Ink,.85f);
        P.Text(16,{X-26,Y-46,52,18},TEXT("STUN"),10,Mint,true);
    }
}

static void HeroFX(const FDraw& P,const Sim::State& S,float X,float Y)
{
    if(S.hero==Sim::Maggie || S.hero==Sim::Lisa)
    {
        const float R=S.hero==Sim::Maggie?47+3*Beat(P.Time*6):41+9*(12-S.active);
        const float CY=Y-(S.hero==Sim::Maggie?32.f:55.f);
        for(int I=0;I<30;++I)
        {
            const float Angle=Tau*I/30,A2=Tau*(I+1)/30;
            P.Line(21,X+R*FMath::Cos(Angle),CY+R*FMath::Sin(Angle),X+R*FMath::Cos(A2),
                CY+R*FMath::Sin(A2),I>=16 && I<21?Paper:Mint,3.5f,.89f);
        }
        P.Spark(22,X+.65f*R,CY-.75f*R,8);
    }
    else
    {
        for(int I=0;I<6;++I)
        {
            const float T=Part(I*.1667f+P.Time*2.4f);
            const float Dir=S.face<0?-1.f:1.f;
            const float MX=X-Dir*(26+69*T),MY=Y-12-I*13;
            if(S.hero==Sim::Bart)P.Spark(21,X-23+I*9.f,Y+6+T*38,7,1-T);
            else P.Line(20,MX,MY,MX-Dir*(17+T*36),MY+T*6,Tones[S.hero],4,1-T);
        }
    }
}

static void Scene(const FDraw& P,const Driver& PC,float Lag)
{
    const auto& S=PC.Family;
    const auto& C=Sim::Map(S.route);
    const float PX=FMath::Clamp(float(S.x)+S.vx*Lag,30.f,C.finish+40.f);
    const float PY=FMath::Clamp(S.y+S.vy*Lag,180.f,768.f);
    auto Display=S;
    Display.x=FMath::FloorToInt(PX);
    const float Camera=float(Sim::CameraX(Display));
    Skyline(P,S,Camera);
    for(int I=0;I<C.count;++I)Terrain(P,Sim::Platform(S.route,I,S.tick),Camera,S.route);
    for(int I=0;I<C.items;++I)Collectible(P,S,Sim::Prop(S.route,I,S.tick),Camera);
    for(const auto& G:PC.FamilyPeers)
    {
        if(!Sim::IsHero(G.hero))continue;
        const float X=G.x+G.vx*Lag-Camera,Y=G.y+G.vy*Lag;
        const float D=FamilyCast::Sizes[G.hero];
        const int Pose=FamilyCast::Pose(G.vx!=0,G.floor<0,G.active>0,P.Time+.031f*(G.id%100));
        P.Runner(17,G.hero,Pose,X,Y,D,G.face<0,.47f);
        const float BY=Y-D*.86f-17;
        P.Box(18,{X-29,BY,58,17},Ink,.73f);
        P.Text(19,{X-28,BY,56,17},G.bot?TEXT("BOT"):TEXT("RIVAL"),9,G.bot?Chalk:Mint,true);
    }
    const float X=PX-Camera,D=FamilyCast::Sizes[S.hero];
    const int Pose=FamilyCast::Pose(S.vx!=0,S.floor<0,S.active>0,P.Time);
    if(S.floor>=0)P.Sprite(19,P.Art.Shadow.Get(),X,PY,70,13,.57f);
    if(S.active>0)
    {
        HeroFX(P,S,X,PY);
        if(S.hero==Sim::Homer)
            for(int K=2;K>=1;--K)P.Runner(20,S.hero,Pose,X-29*K*S.face,PY,D,S.face<0,.48f/K);
    }
    P.Runner(22,S.hero,Pose,X,PY,D,S.face<0,S.invuln>0 && (S.tick/3)%2?.45f:1.f);
}

static void HUD(const FDraw& P,const Driver& PC)
{
    const auto& S=PC.Family;
    const auto& C=Sim::Map(S.route);
    const int Rings=Sim::Donuts(S),Target=Sim::Target(S.route);
    P.Box(25,{16,16,1126,62},Ink,.93f);
    P.Box(26,{16,16,5,62},Sun);
    P.Text(26,{33,21,226,19},FString::Printf(TEXT("ROUTE  %02d    /    10"),S.route+1),11,Sun);
    P.Text(26,{33,40,226,33},Label(Sim::Name(S.route)),16,Paper);
    for(int I=0;I<4;++I)P.Sprite(26,P.Art.Extras.Get()?&P.Art.Heart:nullptr,287.f+I*33,47,31,30,I<S.hp?1.f:.23f);
    P.Icon(26,2,441,47,41);
    P.Text(26,{471,21,100,19},TEXT("DONUTS"),11,Chalk);
    P.Text(26,{471,40,100,33},FString::Printf(TEXT("%d / %d"),Rings,Target),17,Rings>=Target?Mint:Paper);
    P.Text(26,{591,21,127,19},TEXT("SCORE"),11,Chalk);
    P.Text(26,{591,40,127,33},FString::FromInt(S.score),17,Paper);
    P.Text(26,{740,21,151,19},FString::Printf(TEXT("PAR  %s"),*Stamp(C.par)),11,Chalk);
    P.Text(26,{740,40,151,33},Stamp(S.tick),17,S.tick>C.par?Pink:Mint);
    P.Text(26,{909,21,213,19},FString::Printf(TEXT("CHECKPOINT  %d / 2"),S.checkpoint),11,Chalk);
    const float Done=Unit(float(S.x)/FMath::Max(1,C.finish));
    P.Box(26,{910,49,207,10},Denim);
    P.Box(27,{910,49,207*Done,10},Sun);
    P.Box(28,{907+207*Done,45,6,18},Paper);
    P.Press(26,Quit,TEXT("ESC   EXIT"),Denim,Enabled(PC,Quit),13);
    if(S.tick>Sim::Duration-30*Sim::Hz)
    {
        P.Box(29,{483,88,314,35},Ink,.87f);
        P.Text(30,{487,89,306,33},FString::Printf(TEXT("Time left    %s"),*Stamp(Sim::Duration-S.tick)),16,Pink,true);
    }

    P.Box(25,{0,633,Width,87},Ink,.95f);
    for(int I=0;I<Sim::Heroes;++I)
    {
        const int Key=FirstSwap+I;
        const Tile B=Bounds(Key);
        const bool On=I==S.hero;
        P.Box(26,B,On?Tones[I]:P.Hover==Key?Paper:Denim);
        P.Box(27,B.Pad(2),On?Denim:Panel);
        P.Runner(28,I,FamilyCast::Pose(false,false,false,P.Time),B.CX()+4,B.y+58,I==Sim::Maggie?48.f:63.f);
        P.Box(29,{B.x+1,B.y+1,15,18},On?Tones[I]:Ink);
        P.Text(30,{B.x+1,B.y+1,15,18},FString::FromInt(I+1),10,On?Ink:Paper,true);
    }
    P.Text(27,{350,642,207,31},Label(Sim::HeroName(S.hero)),19,Tones[S.hero]);
    P.Text(27,{350,674,207,30},Label(Sim::Ability(S.hero)),14,Paper);
    const bool Cooling=S.cooldown>0 && S.hero!=Sim::Marge && S.hero!=Sim::Bart;
    const FString Status=S.active>0?FString(TEXT("ACTIVE")):Cooling?
        FString::Printf(TEXT("Ready in %.1f s"),double(S.cooldown)/Sim::Hz):FString(TEXT("ABILITY"));
    P.Text(27,{571,642,394,27},Status,13,Cooling?Pink:Mint);
    P.Text(27,{571,674,394,30},Label(Sim::Hint(S.hero)),13,Paper);
    P.Text(27,{997,641,254,31},TEXT("A / D    Move      Space    Jump"),13,Paper);
    P.Text(27,{997,675,254,29},TEXT("1 - 5    Change runner"),13,Chalk);
}

static void ConfirmQuit(const FDraw& P,const Driver& PC)
{
    P.Box(34,{0,0,Width,Height},Ink,.71f);
    P.Box(35,{362,222,556,268},Ink);
    P.Box(36,{366,226,548,260},Panel);
    P.Box(37,{366,226,548,6},Pink);
    P.Text(37,{390,247,500,48},TEXT("Leave this run?"),25,Paper,true);
    P.Text(37,{384,307,512,31},TEXT("You will lose this run's score and checkpoints."),15,Chalk,true);
    P.Text(37,{384,344,512,29},TEXT("The clock is still running."),14,Pink,true);
    P.Press(38,Stay,TEXT("ESC   KEEP PLAYING"),Mint,Enabled(PC,Stay),14);
    P.Press(38,Abandon,TEXT("ENTER   LEAVE"),Pink,Enabled(PC,Abandon),14);
}

static void DrawReport(const FDraw& P,const Driver& PC,float Age)
{
    const auto& S=PC.Family;
    const int Stars=Sim::Stars(S),Rings=Sim::Donuts(S),Goal=Sim::Target(S.route);
    const bool Won=S.outcome>0,First=Won && PC.FamilyPreviousStars==0;
    const bool Last=Won && !Another(PC);
    const auto& Course=Sim::Map(S.route);
    P.Box(25,{0,0,Width,Height},Ink,.61f);
    if(Won)
    {
        for(int I=0;I<77;++I)
        {
            const float X=17+(I*211)%1220+16*FMath::Sin(I+P.Time*3);
            const float Y=Height*Part(.147f*P.Time+I*.083f);
            P.Box(26,{X,Y,3+5*Beat(P.Time*4+I),10},Tones[I%5]);
        }
    }
    P.Box(27,{271,89,738,546},Ink);
    P.Box(28,{275,93,730,538},Won?Sun:Pink);
    P.Box(29,{278,96,724,532},Panel);
    P.Text(30,{308,110,664,30},FString::Printf(TEXT("ROUTE  %02d     /     %s"),S.route+1,*Label(Sim::Name(S.route))),15,Mint,true);
    const FString Result=Last?TEXT("Road trip complete!") : Won ? (Stars==3?TEXT("Three-star finish!"):TEXT("Route clear!")) :
        S.hp<=0?TEXT("Out of hearts!"):TEXT("Time's up!");
    P.Text(30,{302,142,676,57},Result,29,Paper,true);
    P.Runner(30,S.hero,FamilyCast::Pose(false,Won,false,P.Time),385,276+5*Beat(P.Time*4),FMath::Min(141.f,FamilyCast::Sizes[S.hero]));
    P.Stars(30,640,241,72,Stars);
    if(Won)P.Icon(30,8,902,227,83);
    for(int I=0;I<Stars;++I)
    {
        const float Radius=Unit((Age-I*.18f)*2);
        if(Radius<=0 || Radius>=1)continue;
        for(int J=0;J<10;++J)
        {
            const float A=Tau*J/10,R=28+28*Radius;
            P.Spark(32,640+79.2f*(I-1)+R*FMath::Cos(A),241+R*FMath::Sin(A),8,1-Radius);
        }
    }
    P.Box(30,{302,292,676,66},Night);
    P.Text(31,{314,296,201,22},TEXT("SCORE"),11,Chalk,true);
    P.Text(31,{314,318,201,34},FString::FromInt(S.score),18,Paper,true);
    P.Text(31,{534,296,200,22},TEXT("DONUT GOAL"),11,Chalk,true);
    P.Text(31,{534,318,200,34},FString::Printf(TEXT("%d / %d"),Rings,Goal),18,Rings>=Goal?Mint:Pink,true);
    P.Text(31,{744,296,215,22},FString::Printf(TEXT("PAR   %s"),*Stamp(Course.par)),11,Chalk,true);
    P.Text(31,{744,318,215,34},Stamp(S.tick),18,S.tick<=Course.par?Mint:Pink,true);
    Reward(P,31,S.route,302,373,412,Won || PC.FamilyPreviousStars>0,First);
    P.Box(31,{726,373,252,78},Night);
    P.Icon(32,4,764,412,51);
    P.Text(32,{801,382,167,32},FString::Printf(TEXT("+%d tickets"),PC.FamilyEarned),17,Sun);
    P.Text(32,{801,416,167,24},PC.Town.familyPending>0 ?
        FString::Printf(TEXT("%d held for you"),PC.Town.familyPending) : FString(TEXT("For new stars")),11,Chalk);
    const FString Hint=Last?TEXT("All ten stops cleared. Build Channel 6 Studios back in town.") :
        Won?FString::Printf(TEXT("Next stop     %s"),*Label(Sim::Name(S.route+1))):
        FString(TEXT("Try a different runner with 1 - 5 during your next run."));
    P.Text(31,{302,467,676,51},Hint,16,Mint,true);
    P.Press(32,Routes,Last?TEXT("ENTER   ROUTES"):TEXT("ESC   ROUTES"),Denim,Enabled(PC,Routes));
    P.Press(32,Retry,Won?TEXT("R   REPLAY"):TEXT("ENTER   RETRY"),Won?Pink:Sun,Enabled(PC,Retry));
    if(Another(PC))P.Press(32,Next,TEXT("ENTER   NEXT ROUTE"),Sun,Enabled(PC,Next));
    else P.Text(32,Bounds(Next),Last?TEXT("10 / 10 routes clear"):TEXT("R   Quick retry"),14,Chalk,true);
}

class SFamilyRoadTrip final : public SLeafWidget
{
public:
    SLATE_BEGIN_ARGS(SFamilyRoadTrip) {}
    SLATE_END_ARGS()

    void Construct(const FArguments&,Driver* PC)
    {
        Owner=PC;
        SetClipping(EWidgetClipping::ClipToBounds);
        ForceVolatile(true);
    }
    virtual FVector2D ComputeDesiredSize(float)const override{return FVector2D(Width,Height);}
    virtual void Tick(const FGeometry& Geo,const double Now,const float Delta)override
    {
        SLeafWidget::Tick(Geo,Now,Delta);
        const auto* PC=Owner.Get();
        if(!PC || !PC->bShowFamily)return;
        if(!Loaded)
        {
            Art.Load();
            Loaded=true;
        }
        const float DT=FMath::Clamp(Delta,0.f,.1f);
        Clock=FMath::Fmod(Clock+DT,3600.f);
        if(LastSession!=PC->FamilyRun || LastView!=Mode(*PC))
        {
            LastSession=PC->FamilyRun;
            LastView=Mode(*PC);
            Pressed=Hovered=Nothing;
            Age=0.f;
            SeenTick=-1;
        }
        Age+=DT;
        // The host owns all contacts and rewards. Advance visible poses only,
        // up to two ticks between consecutive network snapshots.
        if(SeenTick!=PC->Family.tick)
        {
            SeenTick=PC->Family.tick;
            Interpolant=0;
        }
        else Interpolant=FMath::Min(2.f,Interpolant+DT*Sim::Hz);
    }
    virtual FReply OnMouseMove(const FGeometry& Geo,const FPointerEvent& E)override
    {
        const auto* PC=Owner.Get();
        if(!PC || !PC->bShowFamily)return FReply::Unhandled();
        Hovered=Hit(*PC,Geo,E);
        return FReply::Handled();
    }
    virtual void OnMouseLeave(const FPointerEvent& E)override
    {
        Hovered=Nothing;
        SLeafWidget::OnMouseLeave(E);
    }
    virtual FReply OnMouseButtonDown(const FGeometry& Geo,const FPointerEvent& E)override
    {
        const auto* PC=Owner.Get();
        if(!PC || !PC->bShowFamily || E.GetEffectingButton()!=EKeys::LeftMouseButton)return FReply::Unhandled();
        Hovered=Hit(*PC,Geo,E);
        Pressed=Nothing;
        if(!Enabled(*PC,Hovered))return FReply::Handled();
        Pressed=Hovered;
        AtPress=Mode(*PC);
        PressSession=PC->FamilyRun;
        PressCourse=PC->FamilySelection;
        return FReply::Handled().CaptureMouse(SharedThis(this));
    }
    virtual FReply OnMouseButtonDoubleClick(const FGeometry& Geo,const FPointerEvent& E)override
    {
        return OnMouseButtonDown(Geo,E);
    }
    virtual FReply OnMouseButtonUp(const FGeometry& Geo,const FPointerEvent& E)override
    {
        if(E.GetEffectingButton()!=EKeys::LeftMouseButton || !HasMouseCapture())return FReply::Unhandled();
        auto* PC=Owner.Get();
        const int Key=Pressed;
        Pressed=Nothing;
        if(PC && PC->bShowFamily && PressSession==PC->FamilyRun && PressCourse==PC->FamilySelection &&
            AtPress==Mode(*PC) && Enabled(*PC,Key) && Hit(*PC,Geo,E)==Key)
        {
            if(Key>=FirstRoute && Key<=LastRoute)PC->FamilyCommand(1,Key-FirstRoute);
            else if(Key>=FirstHero && Key<=LastHero)PC->FamilyCommand(2,Key-FirstHero);
            else if(Key>=FirstSwap && Key<=LastSwap)PC->FamilyCommand(2,Key-FirstSwap);
            else switch(Key)
            {
                case Town:PC->CloseFamily();break;
                case Start:PC->FamilyCommand(3);break;
                case Routes:PC->FamilyCommand(4);break;
                case Retry:PC->FamilyCommand(5);break;
                case Next:PC->FamilyCommand(6);break;
                case Stay:case Quit:PC->FamilyCommand(7);break;
                case Abandon:PC->FamilyCommand(8);break;
                default:break;
            }
        }
        return FReply::Handled().ReleaseMouseCapture();
    }
    virtual int32 OnPaint(const FPaintArgs&,const FGeometry& Geo,const FSlateRect&,
        FSlateWindowElementList& Out,int32 LayerId,const FWidgetStyle&,bool)const override
    {
        const auto* PC=Owner.Get();
        if(!PC || !PC->bShowFamily)return LayerId;
        const FDraw P{Geo,Out,LayerId,FLayout(Geo),FCoreStyle::Get().GetBrush(TEXT("WhiteBrush")),
            Art,Clock,Hovered,HasMouseCapture()?Pressed:Nothing};
        const auto Size=Geo.GetLocalSize();
        const float PadX=P.Layout.Offset.X/P.Layout.Scale.X,PadY=P.Layout.Offset.Y/P.Layout.Scale.Y;
        P.Box(0,{-PadX,-PadY,float(Size.X)/P.Layout.Scale.X,float(Size.Y)/P.Layout.Scale.Y},Night);
        const auto Screen=Mode(*PC);
        if(Screen==View::Select)DrawSelection(P,*PC);
        else if(Sim::IsHero(PC->Family.hero))
        {
            const bool Playing=Screen==View::Run || Screen==View::Confirm;
            Scene(P,*PC,Playing?Interpolant:0.f);
            if(Playing)HUD(P,*PC);
            if(Screen==View::Confirm)ConfirmQuit(P,*PC);
            if(!Playing)DrawReport(P,*PC,Age);
        }
        // Mask overflow from the scrolling panorama on ultrawide and portrait displays.
        if(PadX>.001f)
        {
            P.Box(44,{-PadX,0,PadX,Height},Ink);
            P.Box(44,{Width,0,PadX,Height},Ink);
        }
        if(PadY>.001f)
        {
            P.Box(44,{0,-PadY,Width,PadY},Ink);
            P.Box(44,{0,Height,Width,PadY},Ink);
        }
        return LayerId+44;
    }
private:
    TWeakObjectPtr<Driver> Owner;
    FTripArt Art;
    bool Loaded=false;
    int Pressed=Nothing,Hovered=Nothing,PressSession=0,PressCourse=-1,LastSession=-1,SeenTick=-1;
    View LastView=View::Select,AtPress=View::Select;
    float Age=0.f,Clock=0.f,Interpolant=0.f;
};
}

TSharedRef<SWidget> MakeFamilyUI(ADreamController* PC)
{
    return SNew(SpringfieldTrip::SFamilyRoadTrip,PC);
}
