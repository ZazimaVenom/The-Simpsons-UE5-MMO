#pragma once

#include "CoreMinimal.h"
#include "Engine/Texture2D.h"
#include "Styling/SlateBrush.h"
#include "UObject/StrongObjectPtrTemplates.h"
#include "UObject/UObjectGlobals.h"

// The sheet and crops are separate from the cartridge extraction pipeline.
// Keep strong ownership for as long as Slate may paint any of the brushes.
struct FPlanetArt
{
    void Load()
    {
        if (!Sheet.IsValid())
            Sheet.Reset(LoadObject<UTexture2D>(nullptr,TEXT("/Game/Simpsons/Art/PlanetIcons.PlanetIcons"),nullptr,LOAD_NoWarn));
        if (!Sky.IsValid())
            Sky.Reset(LoadObject<UTexture2D>(nullptr,TEXT("/Game/Simpsons/Art/PlanetSky.PlanetSky"),nullptr,LOAD_NoWarn));
        if (Sky.IsValid())
        {
            Back.SetResourceObject(Sky.Get());
            Back.SetImageSize(FVector2f(1586,992));
            Back.DrawAs=ESlateBrushDrawType::Image;
        }
        if (!Sheet.IsValid()) return;
        // Hand-aligned to each silhouette, with clear gutters. A uniform
        // division into thirds would show pieces of adjacent buildings.
        static constexpr int32 Rect[9][4]={
            {3,25,415,417},
            {426,8,830,414},
            {844,30,1253,416},
            {3,431,416,806},
            {424,435,828,801},
            {837,436,1253,801},
            {1,879,426,1224},
            {428,864,828,1222},
            {841,882,1244,1189}
        };
        for (int32 I=0;I<9;++I)
        {
            FSlateBrush& Brush=Icons[I];
            const int32* R=Rect[I];
            Brush.SetResourceObject(Sheet.Get());
            Brush.DrawAs=ESlateBrushDrawType::Image;
            Brush.SetImageSize(FVector2f(float(R[2]-R[0]),float(R[3]-R[1])));
            Brush.SetUVRegion(FBox2f(FVector2f(R[0]/1254.f,R[1]/1254.f),FVector2f(R[2]/1254.f,R[3]/1254.f)));
        }
    }
    const FSlateBrush* Icon(int32 Kind) const
    {
        return Sheet.IsValid() && Kind>=1 && Kind<=9 ? &Icons[Kind-1] : nullptr;
    }
    const FSlateBrush* Backdrop() const { return Sky.IsValid() ? &Back : nullptr; }
private:
    TStrongObjectPtr<UTexture2D> Sheet,Sky;
    FSlateBrush Icons[9],Back;
};
