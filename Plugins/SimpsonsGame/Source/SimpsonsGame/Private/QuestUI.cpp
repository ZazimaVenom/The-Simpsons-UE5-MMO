#include "QuestUI.h"

#include "DreamHost.h"
#include "DreamTown.h"
#include "MidwayArt.h"
#include "QuestBoard.h"
#include "QuestClues.h"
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

namespace SpringfieldJournal
{
using namespace QuestBoard;
using V=FVector2f;
using Book=DreamTown::Town;
static_assert(Missions==DreamTown::QuestCount && Chapters==DreamTown::QuestChapters);
constexpr uint32 Ink=0x080F28, Night=0x121B40, Panel=0x222F5C, Denim=0x354B80, Pale=0xC4D5F4,
    Sun=0xFFDB35, Mint=0x75EAD8, Paper=0xFFFCF3;

static FString Copy(const char* Value){return FString(UTF8_TO_TCHAR(Value));}
static FLinearColor Colour(uint32 RGB,float Alpha=1.f)
{
    auto Result=FLinearColor::FromSRGBColor(FColor(uint8(RGB>>16),uint8(RGB>>8),uint8(RGB)));
    Result.A=Alpha;
    return Result;
}
static Viewport LayoutOf(const FGeometry& Geo)
{
    const auto Size=Geo.GetLocalSize();
    return Viewport(float(Size.X),float(Size.Y));
}
static int ControlAt(const FGeometry& Geo,const FPointerEvent& E)
{
    const auto Local=Geo.AbsoluteToLocal(E.GetScreenSpacePosition());
    return Pick(LayoutOf(Geo),float(Local.X),float(Local.Y));
}

struct FIllustration
{
    TStrongObjectPtr<UTexture2D> Source;
    FSlateBrush Image;
    void Load(const FString& Stem,float Aspect,float CropBias)
    {
        const FString Path=FString::Printf(TEXT("/Game/Simpsons/Art/%s.%s"),*Stem,*Stem);
        Source.Reset(LoadObject<UTexture2D>(nullptr,*Path,nullptr,LOAD_NoWarn));
        if (!Source.IsValid()) return;
        Image.SetResourceObject(Source.Get());
        Image.DrawAs=ESlateBrushDrawType::Image;
        const float W=float(FMath::Max(1,Source->GetSizeX())),H=float(FMath::Max(1,Source->GetSizeY()));
        Image.SetImageSize(V(W,H));
        if (Aspect<=0.f) return;
        const V Half(.5f*FMath::Min(1.f,Aspect*H/W),.5f*FMath::Min(1.f,W/(H*Aspect)));
        // Keep each chapter's subject clear of the caption.
        const V Centre(.5f,.5f+(.5f-Half.Y)*CropBias);
        Image.SetUVRegion(FBox2f(Centre-Half,Centre+Half));
    }
    const FSlateBrush* Get()const{return Source.IsValid()?&Image:nullptr;}
};
struct FBookArt
{
    FMidwayArt Arcade;
    FQuestClues Collectibles;
    FIllustration Scenery[Chapters];
    void Load()
    {
        Arcade.Load();
        Collectibles.Load();
        constexpr float Bias[Chapters]={.85f,.98f,-.25f,0.f,-1.f};
        for (int I=0;I<Chapters;++I)
            Scenery[I].Load(FString::Printf(TEXT("Quest_%d"),I+1),796.f/243.f,Bias[I]);
    }
    const FSlateBrush* Clue(int C) const {return Collectibles.Icon(C) ? Collectibles.Icon(C) : Arcade.Icon(9);}
};

struct FJournalPaint
{
    const FGeometry& Geo;
    FSlateWindowElementList& List;
    int32 FirstLayer;
    Viewport View;
    const FSlateBrush* White;
    const FBookArt& Art;
    int Over,Down;
    float Time;
    V Point(float X,float Y) const {return V(View.ToX(X),View.ToY(Y));}
    void Image(int Layer,Box R,const FSlateBrush* Brush,FLinearColor Tint=FLinearColor::White) const
    {
        if (!Brush || R.w<=0.f || R.h<=0.f) return;
        const auto G=Geo.ToPaintGeometry(V(R.w,R.h)*View.scale,FSlateLayoutTransform(Point(R.x,R.y)));
        FSlateDrawElement::MakeBox(List,FirstLayer+Layer,G,Brush,ESlateDrawEffect::NoPixelSnapping,Tint);
    }
    void Fill(int Layer,Box R,uint32 Tone,float A=1.f) const
    {
        Image(Layer,R,White,Colour(Tone,A));
    }
    void Icon(int Layer,Box R,const FSlateBrush* Brush) const
    {
        if (!Brush) return;
        const auto Size=Brush->GetImageSize();
        const float Ratio=FMath::Min(R.w/FMath::Max(1.f,float(Size.X)),R.h/FMath::Max(1.f,float(Size.Y)));
        const float W=float(Size.X)*Ratio,H=float(Size.Y)*Ratio;
        Image(Layer,{R.CX()-W*.5f,R.CY()-H*.5f,W,H},Brush);
    }
    void Text(int Layer,Box R,const FString& Value,int Points,uint32 Tone,bool Centre=false) const
    {
        if (Value.IsEmpty() || R.w<=0 || R.h<=0) return;
        const auto Font=FCoreStyle::GetDefaultFontStyle(TEXT("Bold"),Points);
        const auto Ext=FSlateApplication::Get().GetRenderer()->GetFontMeasureService()->Measure(Value,Font);
        const V Size(FMath::Max(1.f,float(Ext.X)),FMath::Max(1.f,float(Ext.Y)));
        const float Fit=FMath::Min(1.f,FMath::Min(R.w/Size.X,R.h/Size.Y));
        const V At=Point(R.x+(Centre?.5f*(R.w-Fit*Size.X):0.f),R.CY()-.5f*Size.Y*Fit);
        const auto G=Geo.ToPaintGeometry(Size,FSlateLayoutTransform(Fit*View.scale,At));
        FSlateDrawElement::MakeText(List,FirstLayer+Layer,G,Value,Font,ESlateDrawEffect::None,Colour(Tone));
    }
    // Break on words, then fit the measured text to each available line. A
    // longer translation can use the entire last line without being clipped.
    void Paragraph(int Layer,Box R,const FString& Value,int Points,uint32 Tone,int Limit,int Capacity) const
    {
        FString Lines[3];
        int N=0,Offset=0;
        while (N<Capacity && Offset<Value.Len())
        {
            int End=Value.Len();
            if (N<Capacity-1 && End-Offset>Limit)
            {
                // Balance the final two lines rather than leaving an orphan word.
                const int Left=End-Offset;
                int Split=Offset+(Left<=2*Limit ? FMath::Min(Limit,Left/2+9) : Limit);
                while (Split>Offset && Value[Split]!=TCHAR(' ')) --Split;
                if (Split>Offset) End=Split;
            }
            Lines[N++]=Value.Mid(Offset,End-Offset);
            Offset=End+1;
        }
        const float Pitch=FMath::Min(R.h/FMath::Max(N,1),float(Points)*1.68f);
        for (int I=0;I<N;++I)
            Text(Layer,{R.x,R.CY()+Pitch*(I-N*.5f),R.w,Pitch},Lines[I],Points,Tone);
    }
    void Action(int Key,const FString& Title,uint32 Background,int Size) const
    {
        const bool Hover=Over==Key;
        auto R=Bounds(Key);
        Fill(11,R.Move(0,3),Ink);
        if (Hover && Down==Key) R.y+=2;
        Fill(12,R,Hover?Paper:Ink);
        Fill(13,R.Pad(2),Background);
        if (Hover) Fill(14,R.Pad(2),Paper,.2f);
        Text(15,R.Pad(9),Title,Size,Background==Denim?Paper:Ink,true);
    }
    void Check(int Layer,float X,float Y,uint32 Tone) const
    {
        TArray<V> Path{Point(X-8,Y),Point(X-2,Y+6),Point(X+9,Y-7)};
        FSlateDrawElement::MakeLines(List,FirstLayer+Layer,Geo.ToPaintGeometry(),MoveTemp(Path),
            ESlateDrawEffect::None,Colour(Tone),true,3.1f*View.scale);
    }
    void Header(int Step,int ChapterId) const
    {
        const int Done=Cleared(Step);
        Fill(1,{0,0,Width,74},Ink);
        Text(3,{26,12,474,50},TEXT("SPRINGFIELD STORIES"),29,Sun);
        Text(3,{565,7,440,32},Done==Missions ? FString(TEXT("All 25 missions complete")) :
            FString::Printf(TEXT("%d / 25 missions complete"),Done),14,Paper);
        for (int I=0;I<Missions;++I)
        {
            const float X=565.f+16.f*I+7.f*(I/PerChapter);
            Fill(3,{X,45,13,8},I<Done?Mint:I==Done?Sun:Denim);
        }
        Action(ExitBook,TEXT("Q    MY TOWN"),Denim,15);
        for (int C=0;C<Chapters;++C)
        {
            const int Key=FirstTab+C;
            const auto B=Bounds(Key);
            const bool On=C==ChapterId;
            Fill(2,B.Move(0,3),Ink);
            Fill(3,B,Over==Key?Paper:Ink);
            Fill(4,B.Pad(2),On?Sun:Over==Key?Denim:Panel);
            Icon(5,{B.x+9,B.y+5,43,42},Art.Clue(C));
            Text(5,{B.x+58,B.y+4,146,44},Copy(DreamTown::QuestChapter(First(C))),14,On?Ink:Paper);
            if (Done>=First(C)+PerChapter-1) Check(6,B.x+217,B.CY(),On?Ink:Mint);
            else if (C==Chapter(Step))
            {
                const float FloatY=1.7f*FMath::Sin(3.3f*Time);
                Icon(6,{B.x+200,B.y+10+FloatY,31,31},Art.Collectibles.Icon(5));
            }
        }
    }
    void Index(int Selected,int Step,int C) const
    {
        const int Done=FMath::Clamp(Cleared(Step)-C*PerChapter,0,PerChapter);
        Fill(2,{24,150,412,548},Ink);
        Text(4,{43,160,272,27},FString::Printf(TEXT("CHAPTER  %02d"),C+1),13,Mint);
        Text(4,{326,160,90,27},FString::Printf(TEXT("%d / 5"),Done),14,Mint,true);
        Text(4,{43,183,373,39},Copy(DreamTown::QuestArc(First(C))),18,Paper);
        for(int I=0;I<PerChapter;++I)
        {
            const int Key=FirstRow+I,Id=First(C)+I;
            const auto B=Bounds(Key);
            const auto& Item=DreamTown::Quest(Id);
            const auto State=Status(Id,Step);
            const bool On=Id==Selected,Closed=State==Page::Locked,Passed=State==Page::Completed;
            const uint32 Accent=Passed?Mint:Closed?Pale:Sun;
            const uint32 Txt=On?Ink:Closed?Pale:Paper;
            Fill(3,B,On?Sun:Over==Key?Denim:Closed?Night:Panel);
            if (Over==Key) Fill(4,B,Paper,.1f);
            Fill(4,{B.x+12,B.y+16,44,44},On?Ink:Closed?Panel:Night);
            Text(5,{B.x+12,B.y+16,44,44},FString::Printf(TEXT("%02d"),Id),16,Accent,true);
            Text(5,{B.x+70,B.y+7,289,34},Copy(Item.title),16,Txt);
            Text(5,{B.x+70,B.y+40,166,26},Copy(Item.speaker),12,On?Night:Pale);
            if (Passed) Check(6,B.x+361,B.y+51,On?Ink:Mint);
            else Text(5,{B.x+256,B.y+40,123,26},Closed?TEXT("LOCKED"):Step?TEXT("ACTIVE"):TEXT("START HERE"),10,On?Ink:Accent,true);
        }
        Text(3,{38,651,384,35},TEXT("Left / Right    Browse       Enter    Choose"),12,Pale,true);
    }
    void Detail(const Book& Home,int Selected,int C) const
    {
        const int Step=Home.questStep;
        const auto State=Status(Selected,Step);
        const bool Current=State==Page::Current,Intro=State==Page::Introduction;
        const bool Done=State==Page::Completed,Locked=State==Page::Locked;
        const bool Finale=Step>Missions && Selected==Missions;
        const auto& Entry=Current?DreamTown::QuestFor(Home):DreamTown::Quest(Selected);
        const uint32 Accent=Done?Mint:Locked?Pale:Sun;
        const int Goal=FMath::Max(Entry.goal,1);
        const int Progress=Done?Goal:Current?FMath::Clamp(DreamTown::QuestDoneUnits(Home),0,Goal):0;
        Fill(2,{452,150,804,548},Ink);
        Fill(3,{456,154,796,540},Panel);
        Image(4,{456,154,796,243},Art.Scenery[C].Get());
        const float Caption=C<2?154.f:346.f;
        Fill(5,{456,Caption,796,51},Ink,.87f);
        Text(6,{467,Caption+7,99,38},FString::Printf(TEXT("%02d / 25"),Selected),15,Accent,true);
        Fill(6,{572,Caption+11,2,29},Denim);
        Text(6,{591,Caption+2,495,47},Finale?FString(TEXT("The founder is home!")):Copy(Entry.title),21,Paper);
        Fill(6,{1108,Caption+10,130,31},Accent);
        Text(7,{1113,Caption+10,120,31},Done?TEXT("COMPLETE"):Locked?TEXT("LOCKED"):
            Intro?TEXT("NEW STORY"):TEXT("ACTIVE"),12,Ink,true);
        Fill(5,{456,397,796,74},Paper);
        Fill(6,{456,397,144,74},Sun);
        Text(7,{463,404,130,60},Copy(Entry.speaker),14,Ink,true);
        Paragraph(6,{614,400,624,67},Copy(Entry.story),14,Ink,64,3);
        Text(6,{476,479,750,35},Finale?FString(TEXT("Jebediah is back on your town lawn!")):Copy(Entry.objective),17,Accent);
        Paragraph(6,{476,514,751,49},Finale?
            FString(TEXT("Visit your town to see the bronze statue. You can return here to read any of the 25 missions.")):
            Copy(Entry.guide),14,Paper,75,2);
        const float Ratio=float(Progress)/Goal;
        Fill(4,{476,577,573,14},Ink);
        if (Progress>0) Fill(5,{478,579,569.f*Ratio,10},Accent);
        if (Goal<=10)
            for (int I=1;I<Goal;++I) Fill(6,{477.f+569.f*I/Goal,578,2,12},Ink);
        const FString Meter=Locked?FString::Printf(TEXT("Finish mission %02d"),Selected-1):
            Done?FString(TEXT("Completed")):FString::Printf(TEXT("%d / %d"),Progress,Goal);
        Text(6,{1060,567,171,33},Meter,14,Accent,true);
        Fill(4,{476,602,756,2},Denim);
        const bool Pending=Home.questTickets>0 || Home.questCash>0;
        if (Finale)
        {
            Icon(7,{474,610,72,76},Art.Clue(4));
            Text(7,{562,613,332,29},TEXT("TOWN REWARD"),12,Mint);
            Text(7,{562,638,332,41},TEXT("Jebediah Springfield"),17,Paper);
        }
        else
        {
            Text(7,{477,612,419,25},Done?TEXT("REWARD EARNED"):TEXT("MISSION REWARD"),11,Pale);
            Text(7,{477,638,143,39},FString::Printf(TEXT("+$%d"),Entry.cash),19,Mint);
            Icon(7,{615,638,53,38},Art.Arcade.Icon(4));
            Text(7,{680,638,217,39},FString::Printf(TEXT("+%d tickets"),Entry.tickets),16,Sun);
        }
        if (Pending)
        {
            Text(8,{557,53,445,20},FString::Printf(TEXT("Held until you spend    $%d    %d tickets"),
                Home.questCash,Home.questTickets),10,Pale,true);
        }
        const FString CTA=Step>Missions?FString(TEXT("BACK TO TOWN")):
            Intro?FString(TEXT("START THE STORY")):Current?Copy(Entry.action):
            Step==0?FString(TEXT("VIEW FIRST MISSION")):FString::Printf(TEXT("VIEW MISSION %02d"),Step);
        Action(Primary,CTA,Step>Missions || Current || Intro ? Sun:Mint,16);
    }
    void Draw(const Book& Home,int Selection) const
    {
        const int Selected=Focus(Selection),C=Chapter(Selected);
        const float X=View.offsetX/View.scale,Y=View.offsetY/View.scale;
        Fill(0,{-X,-Y,Width+2.f*X,Height+2.f*Y},Night);
        Header(Home.questStep,C);
        Index(Selected,Home.questStep,C);
        Detail(Home,Selected,C);
    }
};

class SStoryJournal final : public SLeafWidget
{
public:
    SLATE_BEGIN_ARGS(SStoryJournal) {}
    SLATE_END_ARGS()
    void Construct(const FArguments&,ADreamController* Controller,TFunction<void(int32)> Navigate)
    {
        Owner=Controller;
        Follow=MoveTemp(Navigate);
        SetClipping(EWidgetClipping::ClipToBounds);
        ForceVolatile(true);
        SetCursor(EMouseCursor::Hand);
    }
    virtual FVector2D ComputeDesiredSize(float) const override {return FVector2D(Width,Height);}
    virtual void Tick(const FGeometry& Geo,double Now,float Delta) override
    {
        SLeafWidget::Tick(Geo,Now,Delta);
        const auto* PC=Owner.Get();
        if (!PC || !PC->bShowQuests) return;
        if (!Loaded)
        {
            Images.Load();
            Loaded=true;
        }
        Clock=FMath::Fmod(Clock+FMath::Clamp(Delta,0.f,.1f),3600.f);
    }
    virtual FReply OnMouseMove(const FGeometry& Geo,const FPointerEvent& E) override
    {
        OverId=ControlAt(Geo,E);
        return FReply::Handled();
    }
    virtual void OnMouseLeave(const FPointerEvent& E) override
    {
        OverId=NoneSelected;
        SLeafWidget::OnMouseLeave(E);
    }
    virtual FReply OnMouseButtonDown(const FGeometry& Geo,const FPointerEvent& E) override
    {
        const auto* PC=Owner.Get();
        if (!PC || !PC->bShowQuests || E.GetEffectingButton()!=EKeys::LeftMouseButton) return FReply::Unhandled();
        OverId=ControlAt(Geo,E);
        PressId=OverId;
        if (!PressId) return FReply::Handled();
        PressStep=PC->Town.questStep;
        PressSelection=PC->QuestSelection;
        PressDestination=Target(PC->Town);
        return FReply::Handled().CaptureMouse(SharedThis(this));
    }
    virtual FReply OnMouseButtonDoubleClick(const FGeometry&,const FPointerEvent&) override
    {
        // A double-click cannot both start the story and launch a new mission.
        return FReply::Handled();
    }
    virtual FReply OnMouseButtonUp(const FGeometry& Geo,const FPointerEvent& E) override
    {
        if (E.GetEffectingButton()!=EKeys::LeftMouseButton || !HasMouseCapture()) return FReply::Unhandled();
        auto* PC=Owner.Get();
        const int Key=PressId;
        PressId=NoneSelected;
        if (PC && PC->Panel==5 && PC->bShowQuests &&
            SamePress(Key,ControlAt(Geo,E),PressStep,PC->Town.questStep,PressSelection,PC->QuestSelection))
        {
            if (Key>=FirstTab || (Key==Primary && PressStep<=Missions && PressSelection!=Focus(PressStep)))
                PC->MenuSound(false);
            if (Key>=FirstTab && Key<=LastTab)
                PC->QuestSelection=TabTarget(Key-FirstTab,PressStep);
            else if (Key>=FirstRow && Key<=LastRow)
                PC->QuestSelection=First(Chapter(PressSelection))+Key-FirstRow;
            else if (Key==ExitBook || PressStep>Missions)
            {
                if (Follow) Follow(-1);
            }
            else if (PressSelection!=Focus(PressStep))
                PC->QuestSelection=Focus(PressStep);
            else if (Follow && Target(PC->Town)==PressDestination)
                Follow(PressDestination);
        }
        return FReply::Handled().ReleaseMouseCapture();
    }
    virtual int32 OnPaint(const FPaintArgs&,const FGeometry& Geo,const FSlateRect&,
        FSlateWindowElementList& Out,int32 LayerId,const FWidgetStyle&,bool) const override
    {
        const auto* PC=Owner.Get();
        if (!PC || !PC->bShowQuests) return LayerId;
        const Viewport View=LayoutOf(Geo);
        if (View.scale<=0.f) return LayerId;
        const FJournalPaint PaintBook{Geo,Out,LayerId,View,FCoreStyle::Get().GetBrush(TEXT("WhiteBrush")),
            Images,OverId,HasMouseCapture()?PressId:NoneSelected,Clock};
        PaintBook.Draw(PC->Town,PC->QuestSelection);
        return LayerId+15;
    }
private:
    static int Target(const Book& Home)
    {
        return Home.questStep>Missions?-1:Home.questStep?DreamTown::QuestFor(Home).destination:0;
    }
    FBookArt Images;
    TWeakObjectPtr<ADreamController> Owner;
    TFunction<void(int32)> Follow;
    int OverId=NoneSelected,PressId=NoneSelected,PressStep=-1,PressSelection=0,PressDestination=-1;
    float Clock=0.f;
    bool Loaded=false;
};
}

TSharedRef<SWidget> MakeQuestUI(ADreamController* Controller,TFunction<void(int32)> Navigate)
{
    return SNew(SpringfieldJournal::SStoryJournal,Controller,MoveTemp(Navigate));
}

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSpringfieldQuestBoardTest,"TheSimpsonsUE5.Quests.Board",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSpringfieldQuestBoardTest::RunTest(const FString&)
{
    for (int32 I=QuestBoard::ExitBook;I<QuestBoard::ControlCount;++I)
    {
        const auto Button=QuestBoard::Bounds(I);
        const QuestBoard::Viewport Wide(2560.f,1080.f);
        TestTrue(TEXT("Wide journal hit testing"),QuestBoard::Pick(Wide,Wide.ToX(Button.CX()),Wide.ToY(Button.CY()))==I);
    }
    for (int32 N=1;N<=QuestBoard::Missions;++N)
    {
        TestTrue(TEXT("The current mission is actionable"),QuestBoard::Status(N,N)==QuestBoard::Page::Current);
        TestTrue(TEXT("Return to the current chapter"),QuestBoard::TabTarget(QuestBoard::Chapter(N),N)==N);
        TestTrue(TEXT("Stale presses never open the next mission"),!QuestBoard::SamePress(QuestBoard::Primary,QuestBoard::Primary,N,N+1,N,N));
    }
    return true;
}
#endif
