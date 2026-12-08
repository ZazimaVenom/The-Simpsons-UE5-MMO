#include "DreamStage.h"
#include "DreamSettings.h"
#include "AdventureUV.h"
#include "DreamStageDraw.h"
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
// Slots through KGoal follow Dream::Kind. The original texture is also the
// fallback when previewing a project that has not yet imported the new atlas.
const FString Props[]={
    TEXT("Page"),TEXT("Mailbox"),TEXT("Television"),TEXT("Basketball"),TEXT("BlueZ"),TEXT("Door"),
    TEXT("Airship"),TEXT("Boss"),TEXT("Hazard"),TEXT("Life"),TEXT("Building"),TEXT("Rotor"),
    TEXT("Window"),TEXT("Debris"),TEXT("Virus"),TEXT("GreenRival"),TEXT("Shield"),TEXT("FloorTile"),
    TEXT("Hit"),TEXT("Egg"),TEXT("Imp"),TEXT("Mouse"),TEXT("Cat"),TEXT("Vacuum"),TEXT("Tool"),
    TEXT("Television"),TEXT("Projectile"),TEXT("Hit"),TEXT("FloorTile"),TEXT("Radar"),TEXT("Page"),
    TEXT("Shadow"),TEXT("White"),TEXT("Plane"),TEXT("Tank"),TEXT("Apu"),TEXT("FairyLisa"),
    TEXT("PageFlutter0"),TEXT("PageFlutter1"),TEXT("PageFlutter2"),TEXT("PageFlutter3"),
    TEXT("PageFlutter4"),TEXT("PageFlutter5"),TEXT("PageFlutter6"),TEXT("PageFlutter7"),
    TEXT("Twins"),TEXT("Barney"),TEXT("Smithers"),TEXT("SmithersEncore"),TEXT("Burns")};
static_assert(UE_ARRAY_COUNT(Props)==DreamStageDraw::ArtCount);
static_assert(UE_ARRAY_COUNT(DreamAdventureArt::Rect)+1==DreamStageDraw::RegionCount);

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
void ADreamStage::Quad(const FString& Name,float X,float Y,float W,float H,float Z,FLinearColor Tint,bool bFlip,int32 Region,bool bSubpixel)
{
    if (!Base || W<=0 || H<=0 || X+W*.5f<0 || X-W*.5f>256 || Y+H*.5f<0 || Y-H*.5f>224) return;
    static_assert(sizeof(Pools)/sizeof(Pools[0])==DreamStageDraw::RegionCount);
    static const FString AtlasName(TEXT("AdventureProps"));
    UTexture2D* Texture=Region>0 && Region<DreamStageDraw::RegionCount ? Art(AtlasName) : nullptr;
    if (!Texture) { Region=0; Texture=Art(Name); }
    if (!Texture) return;
    FDreamQuadPool& Pool=Pools[Region];
    if (Pool.Used==Pool.Slots.Num())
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
        double MinU=0, MinV=0, MaxU=1, MaxV=1;
        if (Region>0)
        {
            const auto& Bounds=DreamAdventureArt::Rect[Region-1];
            // Exclusive right/bottom bounds with a half texel inset for bilinear sampling.
            MinU=(Bounds[0]+.5)/DreamAdventureArt::Width;
            MinV=(Bounds[1]+.5)/DreamAdventureArt::Height;
            MaxU=(Bounds[2]-.5)/DreamAdventureArt::Width;
            MaxV=(Bounds[3]-.5)/DreamAdventureArt::Height;
        }
        const TArray<FVector2D> UV={{MinU,MinV},{MaxU,MinV},{MaxU,MaxV},{MinU,MaxV}};
        Plane->CreateMeshSection_LinearColor(0,V,T,TArray<FVector>(),UV,TArray<FLinearColor>(),TArray<FProcMeshTangent>(),false,false);
        auto* Mat=UMaterialInstanceDynamic::Create(Base,this);
        Plane->SetMaterial(0,Mat);
        Plane->RegisterComponent();
        Pool.Slots.Add(Planes.Num());
        Planes.Add(Plane); Materials.Add(Mat); Bound.Add(nullptr); Colors.Add(FLinearColor::White);
    }
    const int32 Slot=Pool.Slots[Pool.Used++];
    auto* P=Planes[Slot].Get();
    auto* M=Materials[Slot].Get();
    if (Bound[Slot]!=Texture)
    {
        Bound[Slot]=Texture;
        M->SetTextureParameterValue(TEXT("Art"),Texture);
    }
    if (Colors[Slot]!=Tint)
    {
        Colors[Slot]=Tint;
        M->SetVectorParameterValue(TEXT("Tint"),Tint);
    }
    const float L=bSubpixel ? X-W*.5f : FMath::RoundToFloat(X-W*.5f);
    const float Top=bSubpixel ? Y-H*.5f : FMath::RoundToFloat(Y-H*.5f);
    P->SetRelativeTransform(FTransform(FQuat::Identity,
        FVector(112.f-Top-H*.5f,L+W*.5f-128.f,Z+.005f*Cursor),FVector(H,bFlip?-W:W,1.f)));
    if (!P->IsVisible()) P->SetVisibility(true);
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
    const float H=Heights[Level]*Scale;
    const float W=H*Tex->GetSizeX()/float(FMath::Max(1,Tex->GetSizeY()));
    Quad(Name,X,Y-H*.5f,W,H,Z,Tint,bFlip);
}
void ADreamStage::Present(const Dream::Runner& R,const TArray<FDreamGhost>& Nearby,float Dt)
{
    if (!Base || R.level<0 || R.level>=Dream::LevelCount) return;
    const float StepTime=FMath::Clamp(Dt,0.f,.1f);
    Animate=FMath::Fmod(Animate+StepTime,1000.f);
    Cursor=0;
    for (FDreamQuadPool& Pool:Pools) Pool.Used=0;
    const int32 Room=R.level>=7 ? FMath::Min(3,R.stage) : -1;
    const float Foot=Dream::FeetY(R);
    // Only the active painting is looked up. Art caches failed lookups too, so
    // a missing panorama uses the compact illustrated plate.
    const bool bWantHD=GetDefault<UDreamSettings>()->bRemasteredBackgrounds;
    const FString Painting=bWantHD ? FString(UTF8_TO_TCHAR(DreamBackdrop::Name(R.level,R.stage))) : FString();
    UTexture2D* Landscape=bWantHD ? Art(Painting) : nullptr;
    const bool bIllustrated=Landscape && Landscape->GetSizeX()>0 && Landscape->GetSizeY()>0;
    const bool bReset=LastLevel!=R.level || R.age<LastAge || R.race!=bWasRanked ||
        LastRoom!=Room || bIllustrated!=bWasIllustrated || FMath::Abs(FocusX-R.x)>48.f;
    bWasIllustrated=bIllustrated;
    LastRoom=Room;
    const bool bDamaged=R.hp<PriorHealth;
    const bool bReward=R.hp>PriorHealth || R.score-PriorScore>=100;
    ImpactTime=bReset ? 0.f : (bDamaged ? .24f : FMath::Max(0.f,ImpactTime-StepTime));
    PickupTime=bReset ? 0.f : (bReward ? .32f : FMath::Max(0.f,PickupTime-StepTime));
    PriorHealth=R.hp;
    PriorScore=R.score;
    if (bReset)
    {
        LastPositions.Reset();
        FocusX=R.x; FocusY=Foot;
    }
    const float DeltaX=R.x-FocusX, DeltaY=Foot-FocusY;
    const float Blend=1.f-FMath::Exp(-24.f*StepTime);
    FocusX=bIllustrated ? TravelX.Follow(R.x,StepTime,bReset) : FMath::Lerp(FocusX,R.x,Blend);
    FocusY=FMath::Lerp(FocusY,Foot,Blend);
    Dream::Runner View=R;
    View.x=FocusX;
    const float Cam=bIllustrated ? DreamBackdrop::Camera(View) : FMath::RoundToFloat(Dream::CameraX(View));
    const int32 Frame=int32(FMath::Fmod(Animate*10.f,10000.f));
    LastLevel=R.level; LastAge=R.age; bWasRanked=R.race;
    if (bIllustrated)
    {
        const float Altitude=Climb.Follow(R.height,StepTime,bReset);
        const auto Layout=DreamBackdrop::Frame(R.level,Landscape->GetSizeX(),Landscape->GetSizeY(),Cam,Altitude,Animate);
        Quad(Painting,Layout.x+.5f*Layout.w,Layout.y+.5f*Layout.h,Layout.w,Layout.h,0,
             FLinearColor::White,false,0,true);
    }
    else
    {
        // Compact plates are full camera compositions. Panning a non-tileable
        // scene would put a moving seam across the player's path.
        Quad(Backdrops[R.level],128,112,256,224,0);
    }
    FString Stone;
    if (bIllustrated && (R.level==5 || R.level==6))
    {
        Stone=UTF8_TO_TCHAR(DreamScenery::Stones[R.level-5]);
        if (!Art(Stone)) Stone.Reset();
    }
    DreamStageDraw::Paint(R,Cam,Animate,[this,&Stone](const DreamStageDraw::Sprite& Sprite)
    {
        // The painted tower already has windows. All interactive props stay live.
        if (Sprite.art==Dream::KWindow) return;
        const bool bStone=Sprite.art==Dream::KFloorTile && Sprite.region==DreamStageDraw::Original && !Stone.IsEmpty();
        Quad(bStone ? Stone : Props[Sprite.art],Sprite.x,Sprite.y,Sprite.w,Sprite.h,Sprite.z,
             FLinearColor(Sprite.tint.red,Sprite.tint.green,Sprite.tint.blue),Sprite.flip,Sprite.region,true);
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
    // Damage feedback never makes the player disappear into a crowd of ghosts.
    const FLinearColor HeroTint=ImpactTime>.12f ? FLinearColor(1.35f,.33f,.36f) :
        R.invuln>0 && Frame%3==0 ? FLinearColor(.66f,.86f,1.3f) : FLinearColor::White;
    ActorArt(R.level,FocusX-Cam,FocusY,10,bMoving ? Frame : -1,R.facing<0,HeroTint,1.f);
    Quad(TEXT("White"),FocusX-Cam,FocusY+2,9,1,11,FLinearColor(1,.85f,.08f));
    if (ImpactTime>0 || PickupTime>0)
    {
        const bool bHit=ImpactTime>0;
        const float Life=bHit ? ImpactTime/.24f : PickupTime/.32f;
        const float Spread=18.f-9.f*Life, Size=4.f+Life*5.f;
        const FLinearColor Accent=bHit ? FLinearColor(1,.24f,.16f) : FLinearColor(1,1.2f,.58f);
        for (int32 Side=-1;Side<=1;Side+=2)
            Quad(TEXT("Hit"),FocusX-Cam+Side*Spread,FocusY-Heights[R.level]-10.f+Life*13.f,
                 Size,Size,14,Accent,Side<0,DreamStageDraw::Spark);
    }
    for (const FDreamQuadPool& Pool:Pools)
        for (int32 I=Pool.Used;I<Pool.Slots.Num();++I)
        {
            auto* Spare=Planes[Pool.Slots[I]].Get();
            if (Spare->IsVisible()) Spare->SetVisibility(false);
        }
}
