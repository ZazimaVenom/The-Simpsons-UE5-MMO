#pragma once

#include "CoreMinimal.h"
#include "TownFootprints.h"
#include "Engine/Texture2D.h"
#include "Styling/SlateBrush.h"
#include "UObject/StrongObjectPtrTemplates.h"
#include "UObject/UObjectGlobals.h"

// The sheet and crops are separate from the cartridge extraction pipeline.
// Keep strong ownership for as long as Slate may paint any of the brushes.
struct FTownArt
{
    void Load()
    {
        if (!Sheet.IsValid())
            Sheet.Reset(LoadObject<UTexture2D>(nullptr,TEXT("/Game/Simpsons/Art/TownBuildings.TownBuildings"),nullptr,LOAD_NoWarn));
        if (!Landmarks.IsValid())
            Landmarks.Reset(LoadObject<UTexture2D>(nullptr,TEXT("/Game/Simpsons/Art/Trip_Landmarks.Trip_Landmarks"),nullptr,LOAD_NoWarn));
        if (!Sky.IsValid())
            Sky.Reset(LoadObject<UTexture2D>(nullptr,TEXT("/Game/Simpsons/Art/TownSky.TownSky"),nullptr,LOAD_NoWarn));
        if (Sky.IsValid())
        {
            Back.SetResourceObject(Sky.Get());
            Back.SetImageSize(FVector2f(1536,1024));
            Back.DrawAs=ESlateBrushDrawType::Image;
        }
        // Hand-aligned to each silhouette, with clear gutters. A uniform
        // division into thirds would show pieces of adjacent buildings.
        static constexpr int32 Rect[9][4]={
            {7,55,399,411},{412,82,812,401},{833,49,1246,409},
            {13,436,391,831},{424,435,793,832},{824,482,1246,835},
            {9,877,397,1228},{404,861,823,1233},{836,872,1248,1242}
        };
        for (int32 I=0;I<TownFootprints::BuildingCount;++I)
        {
            const bool bRoadTrip=I>=TownFootprints::FirstLandmark-1;
            UTexture2D* Texture=bRoadTrip ? Landmarks.Get() : Sheet.Get();
            if (!Texture) continue;
            const int* R=bRoadTrip ? TownFootprints::LandmarkRects[I-(TownFootprints::FirstLandmark-1)] : Rect[I];
            const float Width=bRoadTrip ? float(TownFootprints::LandmarkWidth) : 1254.f;
            const float Height=bRoadTrip ? float(TownFootprints::LandmarkHeight) : 1254.f;
            FSlateBrush& Brush=Buildings[I];
            Brush.SetResourceObject(Texture);
            Brush.DrawAs=ESlateBrushDrawType::Image;
            Brush.SetImageSize(FVector2f(float(R[2]-R[0]),float(R[3]-R[1])));
            Brush.SetUVRegion(FBox2f(FVector2f(R[0]/Width,R[1]/Height),FVector2f(R[2]/Width,R[3]/Height)));
        }
    }
    const FSlateBrush* Building(int32 Kind) const
    {
        if (Kind<1 || Kind>TownFootprints::BuildingCount) return nullptr;
        const bool bLoaded=Kind>=TownFootprints::FirstLandmark ? Landmarks.IsValid() : Sheet.IsValid();
        return bLoaded ? &Buildings[Kind-1] : nullptr;
    }
    const FSlateBrush* Backdrop() const { return Sky.IsValid() ? &Back : nullptr; }
private:
    TStrongObjectPtr<UTexture2D> Sheet,Landmarks,Sky;
    FSlateBrush Buildings[TownFootprints::BuildingCount],Back;
};
