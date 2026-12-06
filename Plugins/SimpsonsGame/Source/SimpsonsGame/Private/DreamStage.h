#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "DreamHost.h"
#include "DreamStage.generated.h"

class UProceduralMeshComponent;
class UMaterialInterface;
class UMaterialInstanceDynamic;
class UCameraComponent;
class UTexture2D;

// One non-replicated presentation actor per local player. All game objects lie on XY.
UCLASS(Transient, NotBlueprintable)
class ADreamStage final : public AActor
{
    GENERATED_BODY()
public:
    ADreamStage();
    virtual void BeginPlay() override;
    void Present(const Dream::Runner& State,const TArray<FDreamGhost>& Nearby,float DeltaSeconds);
private:
    UPROPERTY(Transient) TObjectPtr<UCameraComponent> Camera;
    UPROPERTY(Transient) TObjectPtr<UMaterialInterface> Base;
    UPROPERTY(Transient) TArray<TObjectPtr<UProceduralMeshComponent>> Planes;
    UPROPERTY(Transient) TArray<TObjectPtr<UMaterialInstanceDynamic>> Materials;
    UPROPERTY(Transient) TMap<FString,TObjectPtr<UTexture2D>> Textures;
    TArray<UTexture2D*> Bound;
    TArray<FLinearColor> Colors;
    TMap<int32,FVector2D> LastPositions;
    int32 Cursor=0, LastLevel=-1;
    float Animate=0, LastAge=-1, FocusX=0, FocusY=0;
    bool bWasRanked=false;
    UTexture2D* Art(const FString& Name);
    void Quad(const FString& Name,float X,float Y,float W,float H,float Z,
              FLinearColor Tint=FLinearColor::White,bool bFlip=false);
    void ActorArt(int32 Level,float X,float Y,float Z,int32 Frame,bool bFlip,FLinearColor Tint,float Scale);
};
