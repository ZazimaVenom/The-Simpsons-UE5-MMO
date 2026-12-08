#pragma once

#include "CoreMinimal.h"
#include "Engine/Texture2D.h"
#include "Styling/SlateBrush.h"
#include "UObject/StrongObjectPtrTemplates.h"
#include "UObject/UObjectGlobals.h"

// Inventory IDs are 1..8. Zero clears a garden spot. Both the shop and the
// town use the source silhouettes, retaining the fountain's detached drops.
struct FShopArt
{
    void Load()
    {
        if (Sheet.IsValid()) return;
        Sheet.Reset(LoadObject<UTexture2D>(nullptr,TEXT("/Game/Simpsons/Art/Shop_Decor.Shop_Decor"),nullptr,LOAD_NoWarn));
        if (!Sheet.IsValid()) return;
        static constexpr int32 Crops[8][4]={
            {40,10,397,443},{474,3,851,440},{975,0,1238,439},{1355,25,1746,434},
            {55,446,388,887},{433,530,874,839},{922,444,1282,881},{1372,456,1729,884}
        };
        for (int32 I=0;I<8;++I)
        {
            const int32* R=Crops[I];
            FSlateBrush& Brush=Icons[I];
            Brush.SetResourceObject(Sheet.Get());
            Brush.DrawAs=ESlateBrushDrawType::Image;
            Brush.SetImageSize(FVector2f(float(R[2]-R[0]),float(R[3]-R[1])));
            Brush.SetUVRegion(FBox2f(FVector2f(R[0]/1774.f,R[1]/887.f),FVector2f(R[2]/1774.f,R[3]/887.f)));
        }
    }

    const FSlateBrush* Icon(int32 Index) const
    {
        return Sheet.IsValid() && Index>=1 && Index<=8 ? &Icons[Index-1] : nullptr;
    }

private:
    TStrongObjectPtr<UTexture2D> Sheet;
    FSlateBrush Icons[8];
};
