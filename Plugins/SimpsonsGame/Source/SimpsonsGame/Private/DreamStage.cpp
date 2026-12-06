#include "DreamStage.h"
#include "Camera/CameraComponent.h"
#include "Components/SceneComponent.h"
#include "Engine/Texture2D.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "ProceduralMeshComponent.h"

namespace
{
constexpr const TCHAR* Backdrops[]={
    TEXT("Street"),TEXT("Bartman"),TEXT("City"),TEXT("Tower"),TEXT("Blood"),
    TEXT("Temple"),TEXT("Temple2"),TEXT("Itchy"),TEXT("Itchy2")};
constexpr const TCHAR* Heroes[]={
    TEXT("Bart"),TEXT("HeroBart"),TEXT("Bartzilla"),TEXT("TowerBart"),TEXT("BloodBart"),
    TEXT("TempleBart"),TEXT("TempleBart"),TEXT("ItchyBart"),TEXT("ItchyBart")};
constexpr int32 Frames[]={8,4,4,4,4,4,4,4,4};
constexpr float Heights[]={43,35,82,55,25,37,37,50,50};
// Slot order follows Dream::Kind. See Docs/Scope.md for the art substitutions.
constexpr const TCHAR* Props[]={
    TEXT("Page"),TEXT("Mailbox"),TEXT("Television"),TEXT("Basketball"),TEXT("BlueZ"),TEXT("Door"),
    TEXT("Airship"),TEXT("Boss"),TEXT("Hazard"),TEXT("Life"),TEXT("Building"),TEXT("Rotor"),
    TEXT("Window"),TEXT("Debris"),TEXT("Virus"),TEXT("GreenRival"),TEXT("Shield"),TEXT("FloorTile"),
    TEXT("Hit"),TEXT("Egg"),TEXT("Imp"),TEXT("Mouse"),TEXT("Cat"),TEXT("Vacuum"),TEXT("Tool"),
    TEXT("Television"),TEXT("Projectile"),TEXT("Hit"),TEXT("FloorTile"),TEXT("Radar"),TEXT("Page")};
static_assert(UE_ARRAY_COUNT(Props)==Dream::KGoal+1);

}

ADreamStage::ADreamStage()
{
    PrimaryActorTick.bCanEverTick=false;
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Board")));
    Camera=CreateDefaultSubobject<UCameraComponent>(TEXT("Overhead"));
    Camera->SetupAttachment(RootComponent);
    Camera->SetRelativeLocation(FVector(0,0,500));
    Camera->SetRelativeRotation(FRotator(-90,0,0));
    Camera->ProjectionMode=ECameraProjectionMode::Orthographic;
    Camera->OrthoWidth=256;
    Camera->AspectRatio=256.f/224.f;
    Camera->bConstrainAspectRatio=true;
    Camera->bAutoCalculateOrthoPlanes=false;
    Camera->OrthoNearClipPlane=1;
    Camera->OrthoFarClipPlane=1000;
    Camera->bUsePawnControlRotation=false;
    Camera->PostProcessSettings.bOverride_VignetteIntensity=true;
    Camera->PostProcessSettings.VignetteIntensity=0;
    Camera->PostProcessSettings.bOverride_ToneCurveAmount=true;
    Camera->PostProcessSettings.ToneCurveAmount=0;
    Camera->PostProcessSettings.bOverride_ExpandGamut=true;
    Camera->PostProcessSettings.ExpandGamut=0;
}
void ADreamStage::BeginPlay()
{
    Super::BeginPlay();
    Base=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Simpsons/Art/M_Dream.M_Dream"));
    if (!Base) UE_LOG(LogTemp,Error,TEXT("Missing M_Dream. Complete Simpsons Setup before playing."));
}
UTexture2D* ADreamStage::Art(const FString& Name)
{
    if (auto* Existing=Textures.Find(Name)) return Existing->Get();
    const auto Path=FString::Printf(TEXT("/Game/Simpsons/Art/%s.%s"),*Name,*Name);
    auto* Texture=LoadObject<UTexture2D>(nullptr,*Path,nullptr,LOAD_NoWarn);
    Textures.Add(Name,Texture);
    return Texture;
}
void ADreamStage::Quad(const FString& Name,float X,float Y,float W,float H,float Z,FLinearColor Tint,bool bFlip)
{
    if (!Base || W<=0 || H<=0 || X+W*.5f<0 || X-W*.5f>256 || Y+H*.5f<0 || Y-H*.5f>224) return;
    UTexture2D* Texture=Art(Name);
    if (!Texture) return;
    if (!Planes.IsValidIndex(Cursor))
    {
        auto* Plane=NewObject<UProceduralMeshComponent>(this);
        Plane->SetupAttachment(RootComponent);
        Plane->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Plane->SetGenerateOverlapEvents(false);
        Plane->SetCastShadow(false);
        Plane->SetCanEverAffectNavigation(false);
        Plane->SetMobility(EComponentMobility::Movable);
        // With pitch -90, +Y projects right and -X projects down.
        const TArray<FVector> V={{.5,-.5,0},{.5,.5,0},{-.5,.5,0},{-.5,-.5,0}};
        const TArray<int32> T={0,1,2,0,2,3};
        const TArray<FVector2D> UV={{0,0},{1,0},{1,1},{0,1}};
        Plane->CreateMeshSection_LinearColor(0,V,T,TArray<FVector>(),UV,TArray<FLinearColor>(),TArray<FProcMeshTangent>(),false,false);
        auto* Mat=UMaterialInstanceDynamic::Create(Base,this);
        Plane->SetMaterial(0,Mat);
        Plane->RegisterComponent();
        Planes.Add(Plane); Materials.Add(Mat); Bound.Add(nullptr); Colors.Add(FLinearColor::White);
    }
    auto* P=Planes[Cursor].Get();
    auto* M=Materials[Cursor].Get();
    if (Bound[Cursor]!=Texture)
    {
        Bound[Cursor]=Texture;
        M->SetTextureParameterValue(TEXT("Art"),Texture);
    }
    if (Colors[Cursor]!=Tint)
    {
        Colors[Cursor]=Tint;
        M->SetVectorParameterValue(TEXT("Tint"),Tint);
    }
    const float L=FMath::RoundToFloat(X-W*.5f), Top=FMath::RoundToFloat(Y-H*.5f);
    P->SetRelativeTransform(FTransform(FQuat::Identity,
        FVector(112.f-Top-H*.5f,L+W*.5f-128.f,Z+.005f*Cursor),FVector(H,bFlip?-W:W,1.f)));
    P->SetVisibility(true);
    ++Cursor;
}
void ADreamStage::ActorArt(int32 Level,float X,float Y,float Z,int32 Frame,bool bFlip,FLinearColor Tint,float Scale)
{
    FString Name=Heroes[Level];
    if (Frames[Level] && Frame>=0)
    {
        FString Pose=Name+FString::Printf(TEXT("Run%d"),Frame%Frames[Level]);
        if (Art(Pose)) Name=Pose;
    }
    UTexture2D* Tex=Art(Name);
    if (!Tex) return;
    const float H=FMath::RoundToFloat(Heights[Level]*Scale);
    const float W=FMath::RoundToFloat(H*Tex->GetSizeX()/float(FMath::Max(1,Tex->GetSizeY())));
    Quad(Name,X,Y-H*.5f,W,H,Z,Tint,bFlip);
}
void ADreamStage::Present(const Dream::Runner& R,const TArray<FDreamGhost>& Nearby,float Dt)
{
    if (!Base || R.level<0 || R.level>=Dream::LevelCount) return;
    Animate+=FMath::Min(Dt,.1f);
    Cursor=0;
    const bool bReset=LastLevel!=R.level || R.age<LastAge || R.race!=bWasRanked;
    const float Foot=Dream::FeetY(R);
    if (bReset)
    {
        LastPositions.Reset();
        FocusX=R.x; FocusY=Foot;
    }
    const float DeltaX=R.x-FocusX, DeltaY=Foot-FocusY;
    const float Blend=1.f-FMath::Exp(-24.f*Dt);
    FocusX=FMath::Lerp(FocusX,R.x,Blend); FocusY=FMath::Lerp(FocusY,Foot,Blend);
    Dream::Runner View=R;
    View.x=FocusX;
    const float Cam=FMath::RoundToFloat(Dream::CameraX(View));
    const int32 Frame=int32(FMath::Fmod(Animate*10.f,10000.f));
    LastLevel=R.level; LastAge=R.age; bWasRanked=R.race;
    const float Shift=FMath::Fmod(FMath::RoundToFloat(Cam*(R.level==1?.3f:1.f)),256.f);
    const float Rise=R.level==3 ? float(R.stage%224) : 0.f;
    Quad(Backdrops[R.level],128-Shift,112+Rise,256,224,0);
    if (Shift>0) Quad(Backdrops[R.level],384-Shift,112,256,224,0);
    if (Rise>0) Quad(Backdrops[R.level],128,112+Rise-224,256,224,0);
    Dream::Visit(R,[&](int Kind,float X,float Y,float W,float H)
    {
        if (Kind<0 || Kind>Dream::KGoal) return;
        FString Name=Props[Kind];
        FLinearColor Tint=FLinearColor::White;
        float Z=4;
        if (Kind==Dream::KPage) Name=FString::Printf(TEXT("PageFlutter%d"),Frame%8);
        if (Kind==Dream::KFloorTile || Kind==Dream::KLava || Kind==Dream::KWindow || Kind==Dream::KSwitchPad) Z=1;
        if (Kind==Dream::KSwitchPad) Tint=FLinearColor(.25f,2.5f,2.f);
        if (Kind==Dream::KLava) Tint=FLinearColor(1.2f,.48f,.22f);
        if (Kind==Dream::KDoor) Z=12;
        if (Kind==Dream::KHit || Kind==Dream::KProjectile) Z=15;
        if (Kind==Dream::KMailbox) { H=28; W=14; Y-=4; }
        if (Kind==Dream::KProjectile && R.level==0) { Name=TEXT("White"); W=4; H=2; Tint=FLinearColor(.06f,.025f,.08f); }
        if (Kind==Dream::KHazard && R.level==2) Name=R.stage%2 ? TEXT("Plane") : TEXT("Tank");
        if (Kind==Dream::KBoss && R.level==1 && R.stage==1) Name=TEXT("Apu");
        if (Kind==Dream::KAirship && R.stage==3) Name=TEXT("FairyLisa");
        if (Kind==Dream::KWindow && R.level==3 && (int32(X/24)+int32((Y-R.stage%36)/36))%5!=0) return;
        if (Kind==Dream::KBlueZ) Tint=FLinearColor(1.2f,1.2f,2.2f);


        Quad(Name,X-Cam,Y,W,H,Z,Tint);
    });
    TMap<int32,FVector2D> NextPositions;
    TArray<FVector2D,TInlineAllocator<48>> Seen;
    for (const auto& G:Nearby)
    {
        const FVector2D Target(G.X,G.Y);
        FVector2D Pos=Target;
        if (const auto* Prior=LastPositions.Find(G.Id)) Pos=*Prior+(Target-*Prior)*double(Blend);
        NextPositions.Add(G.Id,Pos);
        // Cull redundant bot silhouettes sharing almost the same pixels.
        if (G.bBot && !G.bOpponent && (FVector2D::DistSquared(Pos,FVector2D(FocusX,FocusY))<225 ||
            Seen.ContainsByPredicate([&](const FVector2D& P){return FVector2D::DistSquared(P,Pos)<256;}))) continue;
        Seen.Add(Pos);
        const auto Tint=G.bOpponent ? FLinearColor(1.35f,.38f,.6f) :
            G.bBot ? FLinearColor(.32f,.48f,.68f) : FLinearColor(.52f,1.05f,1.1f);
        ActorArt(R.level,float(Pos.X)-Cam,float(Pos.Y),G.bOpponent?8.f:6.f,Frame+(G.Id%8),G.bLeft,Tint,1.f);
        if (G.bOpponent)
            Quad(TEXT("White"),FMath::Clamp(float(Pos.X)-Cam,5.f,251.f),FMath::Clamp(float(Pos.Y)+2.f,2.f,222.f),10,2,10,FLinearColor(1,.1f,.4f));
    }
    LastPositions=MoveTemp(NextPositions);
    const bool bMoving=FMath::Abs(DeltaX)+FMath::Abs(DeltaY)>.45f || R.level==1 || R.level==4;
    if (R.level==0 || R.level>=5)
        Quad(TEXT("Shadow"),FocusX-Cam,R.y,19,5,7);
    if (R.invuln<=0 || Frame%3!=0)
        ActorArt(R.level,FocusX-Cam,FocusY,10,bMoving ? Frame : -1,R.facing<0,FLinearColor::White,1.f);
    Quad(TEXT("White"),FocusX-Cam,FocusY+2,9,1,11,FLinearColor(1,.85f,.08f));
    for (int32 I=Cursor;I<Planes.Num();++I) Planes[I]->SetVisibility(false);
}
