#include "ShopUI.h"

#include "DreamHost.h"
#include "DreamTown.h"
#include "MidwayArt.h"
#include "TownArt.h"
#include "ShopArt.h"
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

#include "QuestBoard.h"

// Share the journal's 16:9 virtual canvas, including its letterbox transform.
// Every actionable rectangle comes from Cell(), also used for pointer picking.
namespace SpringfieldStore
{
using Box=QuestBoard::Box;
using Viewport=QuestBoard::Viewport;
using V=FVector2f;
using Book=DreamTown::Town;
constexpr uint32 Ink=0x080F28, Night=0x121B40, Panel=0x222F5C, Denim=0x354B80, Pale=0xC4D5F4,
    Sun=0xFFDB35, Mint=0x75EAD8, Pink=0xFF9ABA, Paper=0xFFFCF3;
static_assert(DreamTown::ShopItems==12 && DreamTown::ShopServices==4 && DreamTown::ShopSpots==3);
enum Selector : int
{
    Blank, ReturnHome, UpgradeList, DecorationList, Purchase, LeftLawn, RightLawn, FrontLawn,
    CardOne, LastCard=CardOne+7, LandList, ConfirmLand
};
constexpr int FirstItem(bool Garden) { return Garden?5:1; }
constexpr int CardCount(bool Garden) { return Garden?8:4; }
constexpr Box Cell(int Key,bool Garden)
{
    if (Key==ReturnHome) return {1063,15,192,51};
    if (Key==UpgradeList || Key==DecorationList || Key==LandList)
        return {24.f+259.f*(Key==LandList?2:Key-UpgradeList),97,250,53};
    if (Key==ConfirmLand) return {829,482,406,60};
    if (Key==Purchase) return {829,559,406,65};
    if (Key>=LeftLawn && Key<=FrontLawn) return {829.f+137.f*(Key-LeftLawn),510,132,114};
    if (Key<CardOne || Key>=CardOne+CardCount(Garden)) return {};
    const int Index=Key-CardOne,Columns=Garden?4:2;
    const float Pitch=Garden ? 194.f:388.f;
    return {24.f+Pitch*(Index%Columns),164.f+244.f*(Index/Columns),Pitch-8.f,233.f};
}
static int Wallet(const Book& Home,int Item) { return Item<=4 ? Home.donuts:Home.tickets; }
static bool ActiveKey(const Book& Home,int Item,int Key)
{
    if (Key==LandList || Key==UpgradeList || Key==DecorationList || Key==ReturnHome) return true;
    if (Item==DreamTown::LandItem)
    {
        const int Cost=DreamTown::LandCost(Home.expansion);
        return (Key==Purchase || Key==ConfirmLand) && Cost>0 && Home.donuts>=Cost;
    }
    if (Key==Purchase) return !DreamTown::Owned(Home,Item) && Wallet(Home,Item)>=DreamTown::Product(Item).price;
    if (Key>=LeftLawn && Key<=FrontLawn) return Item>4 && DreamTown::Owned(Home,Item);
    return (Key>=ReturnHome && Key<=DecorationList) || (Key>=CardOne && Key<CardOne+CardCount(Item>4));
}
static int PickStore(const Viewport& View,float X,float Y,const Book& Home,int Item,bool Armed=false)
{
    if (View.scale<=0.f) return Blank;
    const float PX=(X-View.offsetX)/View.scale,PY=(Y-View.offsetY)/View.scale;
    for (int Key=ReturnHome;Key<=ConfirmLand;++Key)
        if ((Key!=ConfirmLand || Armed) && Cell(Key,Item>4).Has(PX,PY) && ActiveKey(Home,Item,Key)) return Key;
    return Blank;
}
static int Placed(const Book& Home,int Item)
{
    if (Item>4) for (int I=0;I<3;++I) if (DreamTown::Decor(Home,I)==Item-4) return I;
    return -1;
}
static const TCHAR* PlaceName(int Slot)
{
    return Slot==0?TEXT("Top left"):Slot==1?TEXT("Top right"):TEXT("Lower left");
}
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
static int KeyAt(const FGeometry& Geo,const FPointerEvent& E,const Book& Home,int Item,bool Armed)
{
    const auto Local=Geo.AbsoluteToLocal(E.GetScreenSpacePosition());
    return PickStore(LayoutOf(Geo),float(Local.X),float(Local.Y),Home,Item,Armed);
}
struct FStoreArt
{
    FMidwayArt Currency;
    FTownArt Town;
    FShopArt Garden;
    TStrongObjectPtr<UTexture2D> Park;
    FSlateBrush Landscape;
    void Load()
    {
        Currency.Load(); Town.Load(); Garden.Load();
        Park.Reset(LoadObject<UTexture2D>(nullptr,TEXT("/Game/Simpsons/Art/Crew_Green.Crew_Green")));
        if (Park.IsValid())
        {
            Landscape.SetResourceObject(Park.Get());
            Landscape.SetImageSize(V(1774,887));
            Landscape.DrawAs=ESlateBrushDrawType::Image;
        }
    }
    const FSlateBrush* ProductIcon(int Item) const
    {
        const int ArtId=DreamTown::Product(Item).art;
        return Item<=4 ? Town.Building(ArtId) : Garden.Icon(ArtId);
    }
    const FSlateBrush* Money(bool Tickets) const { return Currency.Icon(Tickets?4:2); }
};

struct FStorePaint
{
    const FGeometry& Geo;
    FSlateWindowElementList& List;
    int32 FirstLayer;
    Viewport View;
    const FSlateBrush* White;
    const FStoreArt& Art;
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
    void Control(int Key,bool Garden,const FString& Label,uint32 Tone,bool Enabled=true) const
    {
        auto R=Cell(Key,Garden);
        const bool Hot=Enabled && Key==Over;
        Fill(9,R.Move(0,4),Ink);
        if (Hot && Down==Key) R.y+=2.f;
        Fill(10,R,Hot?Paper:Ink);
        Fill(11,R.Pad(2),Tone);
        if (Hot) Fill(12,R.Pad(2),Paper,.12f);
        Text(13,R.Pad(9),Label,Key==Purchase?19:15,Enabled?(Tone==Denim?Paper:Ink):Pale,true);
    }
    void Header(const Book& Home,bool Garden,bool Land) const
    {
        Fill(1,{0,0,1280,80},Ink);
        Text(2,{24,11,504,58},TEXT("SPRINGFIELD EXCHANGE"),27,Sun);
        for (int I=0;I<2;++I)
        {
            const float X=566.f+242.f*I;
            Fill(2,{X,11,231,58},Night);
            Icon(3,{X+13,19,49,42},Art.Money(I>0));
            Text(3,{X+75,16,137,19},I?TEXT("TICKETS"):TEXT("DONUTS"),11,I?Mint:Pink);
            Text(3,{X+74,32,142,33},FString::FromInt(I?Home.tickets:Home.donuts),20,Paper);
        }
        Control(ReturnHome,Garden,TEXT("B    MY TOWN"),Denim);
        for (int I=0;I<2;++I)
        {
            int Count=0;
            for (int J=0;J<CardCount(I>0);++J)
                if (DreamTown::Owned(Home,FirstItem(I>0)+J)) ++Count;
            Control(I+UpgradeList,Garden,FString::Printf(TEXT("%s      %d / %d"),
                I?TEXT("DECORATIONS"):TEXT("TOWN UPGRADES"),Count,CardCount(I>0)),!Land && Garden==(I>0)?Sun:Denim);
        }
        Control(LandList,Garden,FString::Printf(TEXT("EXPAND TOWN    %d / 3"),Home.expansion),Land?Sun:Denim);
    }
    void Survey(const Book& Home,bool Armed) const
    {
        const int Stage=Home.expansion,Side=DreamTown::SideOf(Home);
        const int Price=DreamTown::LandCost(Stage),Current=DreamTown::Lots(Home);
        const int Next=Price?(Side+1)*(Side+1):Current;
        const bool Funds=Price>0 && Home.donuts>=Price;
        Fill(1,{24,164,767,481},Ink);
        if (Art.Park.IsValid()) Image(2,{28,168,759,379},&Art.Landscape);
        Fill(3,{43,180,348,43},Ink,.95f);
        Text(4,{55,181,324,41},TEXT("EVERGREEN TERRACE LAND OFFICE"),15,Sun);
        Fill(3,{36,446,744,90},Ink,.93f);
        Text(4,{55,450,695,44},Price?FString::Printf(TEXT("Add %d new building lots"),Next-Current):
            FString(TEXT("Welcome to Greater Springfield!")),23,Paper);
        Text(4,{55,493,700,34},TEXT("All your buildings stay in place. The new streets open immediately."),14,Mint);
        const TCHAR* Titles[]={TEXT("The East End"),TEXT("Evergreen Heights"),TEXT("Greater Springfield")};
        for(int I=0;I<3;++I)
        {
            const float X=30.f+253*I;
            const int N=6+I;
            Fill(3,{X,551,247,87},I<Stage?0x184954:I==Stage?Denim:Night);
            Fill(4,{X,551,247,4},I<Stage?Mint:I==Stage?Sun:Denim);
            Text(5,{X+4,560,239,29},Titles[I],15,I==Stage?Sun:Paper,true);
            const FString Status=I<Stage?FString(TEXT("OWNED")):FString::Printf(TEXT("%d donuts"),DreamTown::LandCost(I));
            Text(5,{X+5,593,237,32},FString::Printf(TEXT("%d plots    /    %s"),N*N,*Status),13,I<Stage?Mint:Pale,true);
        }
        Fill(1,{807,97,449,548},Ink);
        Fill(2,{810,100,443,542},Panel);
        Text(3,{830,112,402,49},Price?FString::Printf(TEXT("%d plots   to   %d plots"),Current,Next):
            FString(TEXT("All 64 plots unlocked")),23,Sun,true);
        const int N=Price?Side+1:Side;
        const float Pitch=232.f/N;
        for(int Y=0;Y<N;++Y)
        for(int X=0;X<N;++X)
        {
            const int K=DreamTown::Lot(X,Y);
            const bool Added=K>=Current;
            const auto R=Box{916.f+Pitch*X,172.f+Pitch*Y,Pitch-3,Pitch-3};
            Fill(3,R,Added?Mint:Home.kind[K]?Sun:Denim);
            if(Added) Text(4,R,TEXT("+"),14,Ink,true);
            else if(Home.kind[K]) Icon(4,R.Pad(1),Art.Town.Building(Home.kind[K]));
        }
        Text(4,{826,412,410,27},Price?TEXT("Mint squares are new. Gold squares are built."):
            TEXT("Every street is open."),13,Pale,true);
        if(!Price)
        {
            Text(4,{830,453,402,64},TEXT("Largest town size reached"),18,Mint,true);
            Fill(5,Cell(Purchase,false),0x184954);
            Text(6,Cell(Purchase,false),TEXT("8 x 8     COMPLETE"),18,Mint,true);
            return;
        }
        if(Armed)
        {
            Text(5,{829,445,406,29},FString::Printf(TEXT("Permanent purchase. You will have %d donuts left."),Home.donuts-Price),13,Paper,true);
            Control(ConfirmLand,false,FString::Printf(TEXT("CONFIRM    %d DONUTS"),Price),Sun);
            Control(Purchase,false,TEXT("CANCEL"),Denim);
        }
        else
        {
            Text(5,{829,455,406,74},Funds?FString::Printf(TEXT("Unlock %d lots for %d donuts"),Next-Current,Price):
                FString::Printf(TEXT("Collect %d more donuts"),Price-Home.donuts),17,Funds?Paper:Pink,true);
            Control(Purchase,false,FString::Printf(TEXT("EXPAND FOR %d DONUTS"),Price),Funds?Sun:Denim,Funds);
        }
    }
    void Card(const Book& Home,int Item,int Selected) const
    {
        const bool Garden=Item>4;
        const auto& Info=DreamTown::Product(Item);
        const int Key=CardOne+Item-FirstItem(Garden);
        const bool Bought=DreamTown::Owned(Home,Item),On=Selected==Item,Hot=Key==Over;
        const auto R=Cell(Key,Garden);
        const int Location=Placed(Home,Item);
        const uint32 Accent=On?Sun:Hot?Paper:Ink;
        Fill(1,R.Move(0,4),Ink);
        Fill(2,R,Accent);
        Fill(3,R.Pad(3),On?Denim:Panel);
        Fill(4,{R.x+6,R.y+6,R.w-12,136},On?0x253862:Night);
        // The cards stay still while a hovered sprite lifts slightly.
        const float Lift=(Hot||On)?1.7f*FMath::Sin(Time*3.f+Item):0.f;
        Icon(5,{R.x+12,R.y+11+Lift,R.w-24,126},Art.ProductIcon(Item));
        Text(5,{R.x+10,R.y+145,R.w-20,39},Copy(Info.name),Garden?15:17,On?Sun:Paper,true);
        const auto Band=Box{R.x+8,R.y+184,R.w-16,40};
        Fill(4,Band,Bought?0x164055:Ink);
        if (Bought)
        {
            Text(5,Band.Pad(4),!Garden?TEXT("ACTIVE"):Location<0?TEXT("OWNED"):PlaceName(Location),13,Mint,true);
        }
        else
        {
            Icon(5,{Band.CX()-50,Band.y+4,36,32},Art.Money(Garden));
            Text(5,{Band.CX()-8,Band.y,69,40},FString::FromInt(Info.price),17,
                Wallet(Home,Item)>=Info.price?Paper:Pink);
        }
    }
    void Spots(const Book& Home,int Item) const
    {
        Text(6,{829,470,408,34},TEXT("Choose a garden spot"),14,Mint);
        const int Current=Placed(Home,Item);
        for (int I=0;I<3;++I)
        {
            const auto R=Cell(LeftLawn+I,true);
            const int Prior=DreamTown::Decor(Home,I);
            const bool Hot=Over==LeftLawn+I;
            Fill(6,R.Move(0,3),Ink);
            Fill(7,R,Hot?Paper:Current==I?Mint:Ink);
            Fill(8,R.Pad(2),Hot?Denim:Night);
            Text(9,{R.x+4,R.y+5,R.w-8,23},PlaceName(I),12,Paper,true);
            if (Prior) Icon(9,{R.x+4,R.y+31,R.w-8,47},Art.Garden.Icon(Prior));
            else Text(9,{R.x,R.y+27,R.w,48},TEXT("+"),24,Mint,true);
            const uint32 Tone=I==Current?Pink:Prior?Sun:Mint;
            Fill(9,{R.x+4,R.y+81,R.w-8,29},Tone);
            Text(10,{R.x+6,R.y+81,R.w-12,29},Current==I?TEXT("CLEAR"):Prior?(Current<0?TEXT("REPLACE"):TEXT("SWAP")):
                Current<0?TEXT("PLACE"):TEXT("MOVE HERE"),11,Ink,true);
        }
    }
    void Detail(const Book& Home,int Item) const
    {
        const auto& Info=DreamTown::Product(Item);
        const bool Garden=Item>4,Bought=DreamTown::Owned(Home,Item);
        Fill(1,{807,97,449,548},Ink);
        Fill(2,{810,100,443,542},Panel);
        // Use the same town scene and the same art that appears on the lawn.
        Image(3,{814,104,435,263},Art.Town.Backdrop());
        Icon(4,{846,137,371,211},Art.ProductIcon(Item));
        const float Chip=Garden?152.f:210.f;
        Fill(5,{825,115,Chip,31},Ink,.92f);
        Text(6,{829,116,Chip-8,29},Garden?TEXT("DECORATION"):TEXT("PERMANENT UPGRADE"),12,Garden?Mint:Sun,true);
        Text(6,{829,375,406,44},Copy(Info.name),23,Paper);
        Paragraph(6,{829,417,406,51},Copy(Info.description),14,Pale,38,2);
        if (Garden && Bought)
        {
            Spots(Home,Item);
            return;
        }
        const bool CanBuy=ActiveKey(Home,Item,Purchase);
        const int Balance=Wallet(Home,Item);
        const TCHAR* Unit=Garden?TEXT("tickets"):TEXT("donuts");
        if (Bought)
        {
            Fill(5,{829,489,406,2},Denim);
            Text(6,{829,497,406,53},TEXT("This upgrade is already in effect."),14,Mint,true);
            Fill(6,Cell(Purchase,false),0x164055);
            Text(7,Cell(Purchase,false).Pad(8),TEXT("ACTIVE IN TOWN"),18,Mint,true);
            return;
        }
        const bool HasRoom=!DreamTown::Decor(Home,0) || !DreamTown::Decor(Home,1) || !DreamTown::Decor(Home,2);
        const auto Hint=Garden?(HasRoom?TEXT("Appears in the first free garden spot."):TEXT("Stored in your collection until you place it.")):
            TEXT("Applies to your whole town, permanently.");
        Fill(5,{829,481,406,2},Denim);
        Text(6,{829,486,406,29},Hint,12,Mint);
        const FString Cost=CanBuy?FString::Printf(TEXT("Your balance    %d %s"),Balance,Unit):
            FString::Printf(TEXT("You need %d more %s."),Info.price-Balance,Unit);
        Text(6,{829,517,406,31},Cost,14,CanBuy?Paper:Pink);
        Control(Purchase,Garden,FString::Printf(TEXT("BUY FOR %d %s"),Info.price,Garden?TEXT("TICKETS"):TEXT("DONUTS")),
            CanBuy?(Garden?Mint:Sun):Denim,CanBuy);
    }
    void Draw(const Book& Home,int Selected,const FString& Notice,bool Armed) const
    {
        const auto Size=Geo.GetLocalSize();
        Fill(0,{-View.offsetX/View.scale,-View.offsetY/View.scale,float(Size.X)/View.scale,float(Size.Y)/View.scale},Night);
        const bool Garden=Selected>4;
        const bool Land=Selected==DreamTown::LandItem;
        Header(Home,Garden,Land);
        if (Land)
        {
            Survey(Home,Armed);
            Fill(6,{24,659,1232,44},Ink);
            Text(7,{40,661,1200,40},Notice.IsEmpty()?FString(TEXT("Buy land in order. Collect donuts from your town or trade tickets in Krustyland.")):Notice,14,Mint);
            return;
        }
        for (int I=0;I<CardCount(Garden);++I) Card(Home,FirstItem(Garden)+I,Selected);
        Detail(Home,Selected);
        Fill(6,{24,659,1232,44},Ink);
        Fill(7,{24,659,5,44},Mint);
        const bool Placing=Garden && DreamTown::Owned(Home,Selected);
        const TCHAR* Hint=Placing?(Placed(Home,Selected)<0 ? TEXT("Pick a spot. Anything replaced goes back into your collection.") :
            TEXT("Move or swap for free. Clear returns the decoration to your collection.")):
            Garden?TEXT("Earn tickets from Springfield Stories, Krustyland and Family Road Trip."):
            TEXT("Collect donuts from town payouts. Each upgrade is a one-time purchase.");
        if (Notice.IsEmpty()) Text(8,{43,662,1192,38},Hint,14,Pale);
        else
        {
            Text(8,{43,662,476,38},Notice,14,Mint);
            Fill(8,{533,668,2,26},Denim);
            Text(8,{552,662,686,38},Hint,13,Pale);
        }
    }
};

class SSpringfieldExchange final : public SLeafWidget
{
public:
    SLATE_BEGIN_ARGS(SSpringfieldExchange){}
    SLATE_END_ARGS()
    void Construct(const FArguments&,ADreamController* Controller)
    {
        Owner=Controller;
        SetClipping(EWidgetClipping::ClipToBounds);
        ForceVolatile(true);
        SetCursor(EMouseCursor::Hand);
    }
    virtual FVector2D ComputeDesiredSize(float) const override {return FVector2D(1280,720);}
    virtual void Tick(const FGeometry& Geo,double Now,float Delta) override
    {
        SLeafWidget::Tick(Geo,Now,Delta);
        const auto* PC=Owner.Get();
        if (!PC || !PC->bShowShop) return;
        if (!Loaded) { Images.Load(); Loaded=true; }
        if (Session!=PC->ShopSession || PC->Town.expansion!=ArmedTier)
        {
            Session=PC->ShopSession;
            ArmedTier=-1;
        }
        Clock=FMath::Fmod(Clock+FMath::Clamp(Delta,0.f,.1f),3600.f);
    }
    virtual FReply OnMouseMove(const FGeometry& Geo,const FPointerEvent& E) override
    {
        const auto* PC=Owner.Get();
        OverId=PC ? KeyAt(Geo,E,PC->Town,Selected,IsArmed(*PC)) : Blank;
        return FReply::Handled();
    }
    virtual void OnMouseLeave(const FPointerEvent& E) override
    {
        OverId=Blank;
        SLeafWidget::OnMouseLeave(E);
    }
    virtual FReply OnMouseButtonDown(const FGeometry& Geo,const FPointerEvent& E) override
    {
        const auto* PC=Owner.Get();
        if (!PC || !PC->bShowShop || E.GetEffectingButton()!=EKeys::LeftMouseButton) return FReply::Unhandled();
        PressId=OverId=KeyAt(Geo,E,PC->Town,Selected,IsArmed(*PC));
        if (PressId==Blank) return FReply::Handled();
        PressTier=PC->Town.expansion;
        PressSession=PC->ShopSession;
        PressItem=Selected;
        PressOwned=PC->Town.shopOwned;
        PressDisplay=PC->Town.shopDisplay;
        return FReply::Handled().CaptureMouse(SharedThis(this));
    }
    virtual FReply OnMouseButtonDoubleClick(const FGeometry&,const FPointerEvent&) override
    {
        // In particular, a second click on Buy must never become a Place click.
        return FReply::Handled();
    }
    virtual FReply OnMouseButtonUp(const FGeometry& Geo,const FPointerEvent& E) override
    {
        if (E.GetEffectingButton()!=EKeys::LeftMouseButton || !HasMouseCapture()) return FReply::Unhandled();
        auto* PC=Owner.Get();
        const int Key=PressId;
        PressId=Blank;
        if (PC && PC->Panel==5 && PC->bShowShop && PressItem==Selected && Key!=Blank && PressSession==PC->ShopSession && PressTier==PC->Town.expansion &&
            KeyAt(Geo,E,PC->Town,Selected,IsArmed(*PC))==Key)
        {
            if (Key!=Purchase && Key!=ConfirmLand) ArmedTier=-1;
            if (Key==ReturnHome) PC->ShowTownShop(false);
            else if (Key==LandList) {Selected=DreamTown::LandItem; PC->TownNotice.Reset();}
            else if (Selected==DreamTown::LandItem && Key==Purchase) ArmedTier=IsArmed(*PC)?-1:PressTier;
            else if (Selected==DreamTown::LandItem && Key==ConfirmLand && IsArmed(*PC))
            {
                ArmedTier=-1;
                if (PC->Town.shopOwned==PressOwned && PC->Town.shopDisplay==PressDisplay)
                    PC->ServerShop(DreamTown::LandItem,PressTier,PressOwned,PressDisplay);
            }
            else if (Key==UpgradeList) Selected=1;
            else if (Key==DecorationList) Selected=5;
            else if (Key>=CardOne && Key<=LastCard) Selected=FirstItem(Selected>4)+Key-CardOne;
            else if (PC->Town.shopOwned==PressOwned && PC->Town.shopDisplay==PressDisplay)
            {
                if (Key==Purchase) PC->ServerShop(Selected,-1,PressOwned,PressDisplay);
                else if (Key>=LeftLawn && Key<=FrontLawn)
                {
                    const int Slot=Key-LeftLawn;
                    PC->ServerShop(Placed(PC->Town,Selected)==Slot?0:Selected,Slot,PressOwned,PressDisplay);
                }
            }
            OverId=Blank;
        }
        return FReply::Handled().ReleaseMouseCapture();
    }
    virtual int32 OnPaint(const FPaintArgs&,const FGeometry& Geo,const FSlateRect&,
        FSlateWindowElementList& Out,int32 LayerId,const FWidgetStyle&,bool) const override
    {
        const auto* PC=Owner.Get();
        if (!PC || !PC->bShowShop) return LayerId;
        const Viewport View=LayoutOf(Geo);
        if (View.scale<=0.f) return LayerId;
        const FStorePaint Store{Geo,Out,LayerId,View,FCoreStyle::Get().GetBrush(TEXT("WhiteBrush")),
            Images,OverId,HasMouseCapture()?PressId:Blank,Clock};
        Store.Draw(PC->Town,Selected,PC->TownNotice,IsArmed(*PC));
        return LayerId+13;
    }
private:
    int ArmedTier=-1,PressTier=-1,Session=-1,PressSession=-1;
    bool IsArmed(const ADreamController& PC) const
    {
        return Selected==DreamTown::LandItem && Session==PC.ShopSession &&
            ArmedTier==PC.Town.expansion && ActiveKey(PC.Town,Selected,ConfirmLand);
    }
    FStoreArt Images;
    TWeakObjectPtr<ADreamController> Owner;
    int Selected=1,OverId=Blank,PressId=Blank,PressItem=0,PressOwned=0,PressDisplay=0;
    float Clock=0.f;
    bool Loaded=false;
};
}

TSharedRef<SWidget> MakeShopUI(ADreamController* PC)
{
    return SNew(SpringfieldStore::SSpringfieldExchange,PC);
}

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSpringfieldShopBoardTest,"TheSimpsonsUE5.Shop.Board",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FSpringfieldShopBoardTest::RunTest(const FString&)
{
    DreamTown::Town Home{};
    DreamTown::Start(Home,11);
    const QuestBoard::Viewport Wide(2560.f,1080.f);
    for (int32 Item=1;Item<=DreamTown::ShopItems;++Item)
    {
        const int32 Key=SpringfieldStore::CardOne+Item-SpringfieldStore::FirstItem(Item>4);
        const auto R=SpringfieldStore::Cell(Key,Item>4);
        TestTrue(TEXT("Product card maps back to itself"),SpringfieldStore::PickStore(Wide,Wide.ToX(R.CX()),Wide.ToY(R.CY()),Home,Item)==Key);
        Home.donuts=Home.tickets=0;
        TestTrue(TEXT("No money blocks purchase"),!SpringfieldStore::ActiveKey(Home,Item,SpringfieldStore::Purchase));
        Home.donuts=Home.tickets=DreamTown::Product(Item).price;
        TestTrue(TEXT("Exact price enables purchase"),SpringfieldStore::ActiveKey(Home,Item,SpringfieldStore::Purchase));
        Home.shopOwned|=1<<(Item-1);
        TestTrue(TEXT("No repeat purchase"),!SpringfieldStore::ActiveKey(Home,Item,SpringfieldStore::Purchase));
        for (int32 Spot=0;Spot<3;++Spot)
            TestTrue(TEXT("Only owned decorations use spots"),SpringfieldStore::ActiveKey(Home,Item,SpringfieldStore::LeftLawn+Spot)==(Item>4));
    }
    Home.donuts=82;
    const auto Confirm=SpringfieldStore::Cell(SpringfieldStore::ConfirmLand,false);
    for (int Stage=0; Stage<DreamTown::MaxExpansion; ++Stage)
    {
        const auto Pick=[&](bool Armed)
        {
            return SpringfieldStore::PickStore(Wide,Wide.ToX(Confirm.CX()),Wide.ToY(Confirm.CY()),
                                               Home,DreamTown::LandItem,Armed);
        };
        TestTrue(TEXT("A purchase needs a separate confirmation"),Pick(false)==SpringfieldStore::Blank);
        TestTrue(TEXT("The confirmation is available for this parcel"),Pick(true)==SpringfieldStore::ConfirmLand);
        TestTrue(TEXT("Buy the next parcel"),DreamTown::Expand(Home,Stage));
        TestTrue(TEXT("The active plot count grows"),DreamTown::Lots(Home)==(Stage+6)*(Stage+6));
        TestTrue(TEXT("A stale order cannot buy more land"),!DreamTown::Expand(Home,Stage));
    }
    TestTrue(TEXT("All land owned"),Home.donuts==0 && DreamTown::Lots(Home)==64);
    Home.donuts=100;
    TestTrue(TEXT("Expansion stops at 64 lots"),!SpringfieldStore::ActiveKey(Home,DreamTown::LandItem,SpringfieldStore::Purchase));
    return true;
}
#endif
