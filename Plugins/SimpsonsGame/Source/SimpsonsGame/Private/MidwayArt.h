#pragma once

#include "CoreMinimal.h"
#include "Engine/Texture2D.h"
#include "Styling/SlateBrush.h"
#include "UObject/StrongObjectPtrTemplates.h"
#include "UObject/UObjectGlobals.h"

// The sheet and crops are separate from the cartridge extraction pipeline.
// Keep strong ownership for as long as Slate may paint any of the brushes.
struct FMidwayArt
{
    void Load()
    {
        if (!Sheet.IsValid())
            Sheet.Reset(LoadObject<UTexture2D>(nullptr,TEXT("/Game/Simpsons/Art/MidwayIcons.MidwayIcons"),nullptr,LOAD_NoWarn));
        if (!Sky.IsValid())
            Sky.Reset(LoadObject<UTexture2D>(nullptr,TEXT("/Game/Simpsons/Art/Krustyland.Krustyland"),nullptr,LOAD_NoWarn));
        if (Sky.IsValid())
        {
            Back.SetResourceObject(Sky.Get());
            Back.SetImageSize(FVector2f(1672,941));
            Back.DrawAs=ESlateBrushDrawType::Image;
        }
        if (!Sheet.IsValid()) return;
        // Hand-aligned to each silhouette, with clear gutters. A uniform
        // division into thirds would show pieces of adjacent icons.
        static constexpr int32 Rect[9][4]={
            {45,9,349,468},
            {430,52,812,388},
            {873,2,1243,415},
            {11,490,399,780},
            {436,411,796,830},
            {895,435,1230,828},
            {12,875,386,1216},
            {416,843,841,1246},
            {842,846,1240,1230}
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
