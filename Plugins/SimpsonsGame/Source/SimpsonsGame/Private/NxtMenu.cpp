#include "NxtMenu.h"
#include "NxtMenuDraw.h"
#include "DreamHost.h"
#include "DreamAccounts.h"
#include "DreamSettings.h"
#include "Engine/Texture2D.h"
#include "Brushes/SlateColorBrush.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "Layout/Geometry.h"
#include "Math/TransformCalculus2D.h"
#include "Rendering/DrawElements.h"
#include "Rendering/DrawElementTypes.h"
#include "Rendering/SlateRenderer.h"
#include "Styling/CoreStyle.h"
#include "UObject/StrongObjectPtrTemplates.h"
#include "UObject/UObjectGlobals.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/SOverlay.h"
#include "Widgets/SNullWidget.h"

namespace NxtMenu
{
static FLinearColor Tint(uint32 Value,float Alpha=1.f)
{
    FLinearColor Result=FLinearColor::FromSRGBColor(FColor(uint8(Value>>16),uint8(Value>>8),uint8(Value)));
    Result.A=Alpha;
    return Result;
}

struct Image
{
    TStrongObjectPtr<UTexture2D> Source;
    FSlateBrush Brush;
    void Load(const TCHAR* Stem)
    {
        const FString Path=FString::Printf(TEXT("/Game/Simpsons/Art/%s.%s"),Stem,Stem);
        Source.Reset(LoadObject<UTexture2D>(nullptr,*Path,nullptr,LOAD_NoWarn));
        if (Source.IsValid())
        {
            Brush.SetResourceObject(Source.Get());
            Brush.SetImageSize(FVector2f(float(Source->GetSizeX()),float(Source->GetSizeY())));
            Brush.DrawAs=ESlateBrushDrawType::Image;
        }
    }
};
struct PanelCanvas
{
    const FGeometry& Geo;
    FSlateWindowElementList& List;
    int32 Layer;
    const TArray<FSlateBrush>& Corners;
    const Image& Backdrop;
    const Image& Emblem;

    void Blit(Rect R,const FSlateBrush& Brush,FLinearColor Colour)
    {
        const auto G=Geo.ToPaintGeometry(FVector2f(R.w,R.h),FSlateLayoutTransform(FVector2f(R.x,R.y)));
        FSlateDrawElement::MakeBox(List,Layer++,G,&Brush,ESlateDrawEffect::NoPixelSnapping,Colour);
    }
    void box(Rect R,unsigned RGB,float Radius,float Opacity)
    {
        Blit(R,Corners[FMath::Clamp(FMath::RoundToInt(Radius),0,Corners.Num()-1)],Tint(RGB,Opacity));
    }
    void art(Rect R,const char* Key,float Opacity)
    {
        const Image& Item=FCStringAnsi::Strcmp(Key,"NXT_Logo")==0 ? Emblem : Backdrop;
        if (Item.Source.IsValid()) Blit(R,Item.Brush,FLinearColor(1,1,1,Opacity));
    }
    void text(Rect R,const char* Caption,int Pt,unsigned RGB,bool Bold,int Align)
    {
        const FString Value(UTF8_TO_TCHAR(Caption));
        if (Value.IsEmpty()) return;
        if (R.h==43.f && Value.Len()>45)
        {
            int32 Split=Value.Len()/2;
            while(Split>0 && Value[Split]!=' ') --Split;
            if (Split>0)
            {
                const FString First=Value.Left(Split), Second=Value.Mid(Split+1);
                text({R.x,R.y,R.w,21},TCHAR_TO_UTF8(*First),Pt,RGB,Bold,Align);
                text({R.x,R.y+21,R.w,21},TCHAR_TO_UTF8(*Second),Pt,RGB,Bold,Align);
                return;
            }
        }
        const auto Face=FCoreStyle::GetDefaultFontStyle(Bold?TEXT("Bold"):TEXT("Regular"),Pt);
        const auto Measured=FSlateApplication::Get().GetRenderer()->GetFontMeasureService()->Measure(Value,Face);
        const FVector2f D(FMath::Max(1.f,float(Measured.X)),FMath::Max(1.f,float(Measured.Y)));
        const float K=FMath::Min(1.f,FMath::Min(R.w/D.X,R.h/D.Y));
        const FVector2f At(R.x+float(Align)*.5f*(R.w-D.X*K),R.y+.5f*(R.h-D.Y*K));
        FSlateDrawElement::MakeText(List,Layer++,Geo.ToPaintGeometry(D,FSlateLayoutTransform(K,At)),
            Value,Face,ESlateDrawEffect::None,Tint(RGB));
    }
};

class SFrontDoor final : public SCompoundWidget
{
public:
    SLATE_BEGIN_ARGS(SFrontDoor) {}
    SLATE_END_ARGS()

    void Construct(const FArguments&,ADreamController* InOwner)
    {
        Owner=InOwner;
        BackgroundArt.Load(TEXT("NXT_Springfield"));
        LogoArt.Load(TEXT("NXT_Logo"));
        for(int32 I=0;I<=38;++I)
            Corners.Add(FSlateRoundedBoxBrush(FLinearColor::White,float(I)));
        const FSlateColorBrush Clear(FLinearColor::Transparent);
        Transparent.SetNormal(Clear).SetHovered(Clear).SetPressed(Clear).SetDisabled(Clear);
        Transparent.SetNormalPadding(FMargin(0)).SetPressedPadding(FMargin(0));
        const auto Layout=SNew(SOverlay);
        auto Place=[&](Rect R,TSharedRef<SWidget> Item)
        {
            Layout->AddSlot().HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(R.x,R.y,0,0)
                [SNew(SBox).WidthOverride(R.w).HeightOverride(R.h)[Item]];
        };
        const auto Available=TAttribute<bool>::CreateLambda([this](){return Owner.IsValid() && !Owner->bConnecting;});
        const auto FieldInk=FSlateColor(Tint(0x191832));
        for(int32 I=0;I<Count;++I)
        {
            if (I==Join)
            {
                for(int32 J=0;J<2;++J)
                {
                    const bool bPassword=J==1;
                    Fields[J]=SNew(SEditableTextBox)
                        .Padding(FMargin(0)).BackgroundColor(FLinearColor::Transparent)
                        .ForegroundColor(FieldInk).FocusedForegroundColor(FieldInk)
                        .Font(FCoreStyle::GetDefaultFontStyle(TEXT("Regular"),16))
                        .HintText(FText::FromString(bPassword ? TEXT("At least 8 characters") : TEXT("3 to 20 characters")))
                        .Text(bPassword || !InOwner ? FText::GetEmpty() : FText::FromString(InOwner->UserName))
                        .IsPassword(bPassword).MaximumLength(bPassword?128:20)
                        .ClearKeyboardFocusOnCommit(false).RevertTextOnEscape(false).SelectAllTextWhenFocused(!bPassword)
                        .IsEnabled(Available)
                        .OnTextCommitted_Lambda([this,bPassword](const FText&,ETextCommit::Type Why)
                        {
                            if(Why!=ETextCommit::OnEnter || !Owner.IsValid() || Owner->bConnecting) return;
                            if(!bPassword) FSlateApplication::Get().SetKeyboardFocus(Fields[1],EFocusCause::SetDirectly);
                            else FSlateApplication::Get().SetKeyboardFocus(Keys[Join],EFocusCause::SetDirectly);
                        });
                    Place(Field(J),Fields[J].ToSharedRef());
                }
            }
            Keys[I]=SNew(SButton).ButtonStyle(&Transparent).ContentPadding(FMargin(0))
                .IsFocusable(true).IsEnabled(Available).OnClicked_Lambda([this,I]()
                {
                    Activate(I);
                    return FReply::Handled();
                })[SNullWidget::NullWidget];
            Place(Hit(I),Keys[I].ToSharedRef());
        }
        ChildSlot[Layout];
    }
    virtual void Tick(const FGeometry& Geo,const double Now,const float Delta) override
    {
        SCompoundWidget::Tick(Geo,Now,Delta);
        if(Owner.IsValid() && Owner->bTitleMotion) Elapsed+=FMath::Clamp(Delta,0.f,.1f);
        Invalidate(EInvalidateWidgetReason::Paint);
    }
    virtual int32 OnPaint(const FPaintArgs& Args,const FGeometry& Geo,const FSlateRect& Cull,
        FSlateWindowElementList& Elements,int32 BaseLayer,const FWidgetStyle& Style,bool ParentEnabled) const override
    {
        const ADreamController* PC=Owner.Get();
        State S;
        S.clock=Elapsed;
        S.create=bCreate;
        S.busy=!PC || PC->bConnecting;
        S.music=PC && PC->bSoundtrack;
        S.motion=PC && PC->bTitleMotion;
        S.scenic=BackgroundArt.Source.IsValid();
        S.logo=LogoArt.Source.IsValid();
        const FString Status=PC ? PC->Notice : FString();
        FTCHARToUTF8 Encoded(*Status);
        S.notice=Encoded.Get();
        for(int32 I=0;I<Count;++I)
        {
            if(Keys[I]->HasKeyboardFocus() || Keys[I]->IsHovered()) S.hover=I;
            if(Keys[I]->IsPressed()) S.pressed=I;
        }
        for(int32 I=0;I<2;++I)
            if(Fields[I]->HasKeyboardFocus() || Fields[I]->HasFocusedDescendants()) S.focus=I;
        PanelCanvas C{Geo,Elements,BaseLayer,Corners,BackgroundArt,LogoArt};
        Draw(S,C);
        return SCompoundWidget::OnPaint(Args,Geo,Cull,Elements,C.Layer,Style,ParentEnabled);
    }
private:
    TWeakObjectPtr<ADreamController> Owner;
    Image BackgroundArt,LogoArt;
    TArray<FSlateBrush> Corners;
    FButtonStyle Transparent;
    TSharedPtr<SEditableTextBox> Fields[2];
    TSharedPtr<SButton> Keys[Count];
    float Elapsed=0;
    bool bCreate=false;

    void Activate(int32 I)
    {
        ADreamController* PC=Owner.Get();
        if(!PC || PC->bConnecting) return;
        if(I==Music || I==Motion)
        {
            PC->TogglePresentation(I==Music);
            return;
        }
        if(I==LoginTab || I==CreateTab)
        {
            if(bCreate!=(I==CreateTab))
            {
                bCreate=I==CreateTab;
                PC->Notice.Reset();
                PC->MenuSound(false);
            }
            FSlateApplication::Get().SetKeyboardFocus(Fields[0],EFocusCause::SetDirectly);
            return;
        }
        const FString Name=Fields[0]->GetText().ToString().TrimStartAndEnd();
        if(!UDreamAccounts::ValidName(Name))
        {
            PC->Notice=TEXT("Use 3 to 20 letters, digits or underscores. The bot_ prefix is reserved.");
            FSlateApplication::Get().SetKeyboardFocus(Fields[0],EFocusCause::SetDirectly);
            return;
        }
        FString Secret=Fields[1]->GetText().ToString();
        if(Secret.Len()<8 || Secret.Len()>128)
        {
            UDreamAccounts::Wipe(Secret);
            PC->Notice=TEXT("Your password needs 8 to 128 characters.");
            FSlateApplication::Get().SetKeyboardFocus(Fields[1],EFocusCause::SetDirectly);
            return;
        }
        Fields[1]->SetText(FText::GetEmpty());
        PC->MenuSound(true);
        PC->Connect(I==Host,bCreate,Name,Secret);
        UDreamAccounts::Wipe(Secret);
    }
};
}

TSharedRef<SWidget> MakeNxtMenu(ADreamController* PC)
{
    return SNew(NxtMenu::SFrontDoor,PC);
}

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "NxtSound.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNxtFrontDoorTest,"TheSimpsonsUE5.NXT.Menu",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FNxtFrontDoorTest::RunTest(const FString&)
{
    // SlateRenderer.h also forward-declares a global Rect in editor builds.
    const auto Inside=[](NxtMenu::Rect A)
    {
        return A.x>=0 && A.y>=0 && A.w>0 && A.h>0 && A.x+A.w<=1280 && A.y+A.h<=720;
    };
    const auto Separate=[](NxtMenu::Rect A,NxtMenu::Rect B)
    {
        return A.x+A.w<=B.x || B.x+B.w<=A.x || A.y+A.h<=B.y || B.y+B.h<=A.y;
    };
    for(int32 I=0;I<NxtMenu::Count;++I)
    {
        TestTrue(TEXT("NXT control stays on screen"),Inside(NxtMenu::Hit(I)));
        for(int32 J=I+1;J<NxtMenu::Count;++J)
            TestTrue(TEXT("Distinct buttons"),Separate(NxtMenu::Hit(I),NxtMenu::Hit(J)));
        for(int32 J=0;J<2;++J)
            TestTrue(TEXT("Field accepts clicks independently"),Separate(NxtMenu::Hit(I),NxtMenu::InputBox(J)));
    }
    TestTrue(TEXT("Distinct fields"),Inside(NxtMenu::Field(0)) && Inside(NxtMenu::Field(1)) &&
        Separate(NxtMenu::Field(0),NxtMenu::Field(1)));
    TestTrue(TEXT("Title music loops but single-use sounds do not"),NxtSound::Loop("NXT_Menu") &&
        !NxtSound::Loop("NXT_Switch") && !NxtSound::Loop("NXT_Welcome") && !NxtSound::Loop("TV_Welcome"));
    return true;
}
#endif
