#pragma once

#include "CoreMinimal.h"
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
        if (!Sky.IsValid())
            Sky.Reset(LoadObject<UTexture2D>(nullptr,TEXT("/Game/Simpsons/Art/TownSky.TownSky"),nullptr,LOAD_NoWarn));
        if (Sky.IsValid())
        {
            Back.SetResourceObject(Sky.Get());
            Back.SetImageSize(FVector2f(1536,1024));
            Back.DrawAs=ESlateBrushDrawType::Image;
        }
        if (!Sheet.IsValid()) return;
        // Hand-aligned to each silhouette, with clear gutters. A uniform
        // division into thirds would show pieces of adjacent buildings.
        static constexpr int32 Rect[9][4]={
            {7,55,399,411},{412,82,812,401},{833,49,1246,409},
            {13,436,391,831},{424,435,793,832},{824,482,1246,835},
            {9,877,397,1228},{404,861,823,1233},{836,872,1248,1242}
        };
        for (int32 I=0;I<9;++I)
        {
            FSlateBrush& Brush=Buildings[I];
            const int32* R=Rect[I];
            Brush.SetResourceObject(Sheet.Get());
            Brush.DrawAs=ESlateBrushDrawType::Image;
            Brush.SetImageSize(FVector2f(float(R[2]-R[0]),float(R[3]-R[1])));
            Brush.SetUVRegion(FBox2f(FVector2f(R[0]/1254.f,R[1]/1254.f),FVector2f(R[2]/1254.f,R[3]/1254.f)));
        }
    }
    const FSlateBrush* Building(int32 Kind) const
    {
        return Sheet.IsValid() && Kind>=1 && Kind<=9 ? &Buildings[Kind-1] : nullptr;
    }
    const FSlateBrush* Backdrop() const { return Sky.IsValid() ? &Back : nullptr; }
private:
    TStrongObjectPtr<UTexture2D> Sheet,Sky;
    FSlateBrush Buildings[9],Back;
};
