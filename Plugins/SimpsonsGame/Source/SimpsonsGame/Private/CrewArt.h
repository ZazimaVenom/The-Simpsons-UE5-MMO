#pragma once

#include "CoreMinimal.h"
#include "Engine/Texture2D.h"
#include "Styling/SlateBrush.h"
#include "UObject/StrongObjectPtrTemplates.h"
#include "UObject/UObjectGlobals.h"

// Shared pivot and sampling rules for the town, training and live invasion boards.
// Frames are idle, four strides, action, celebration and reaction, in that order.
struct FSpringfieldCrewArt
{
    TStrongObjectPtr<UTexture2D> Sheet;
    FSlateBrush Tiles[7][8][2];
    void Load()
    {
        if (Sheet.IsValid()) return;
        Sheet.Reset(LoadObject<UTexture2D>(nullptr,TEXT("/Game/Simpsons/Art/Crew_Cast.Crew_Cast")));
        if (!Sheet.IsValid()) return;
        for (int32 Row=0;Row<7;++Row)
        for (int32 Frame=0;Frame<8;++Frame)
        for (int32 Left=0;Left<2;++Left)
        {
            auto& B=Tiles[Row][Frame][Left];
            B.SetResourceObject(Sheet.Get());
            B.SetImageSize(FVector2f(256,256));
            B.SetUVRegion(FBox2f(FVector2f((Frame+.004f)/8.f,(Row+.004f)/7.f),
                FVector2f((Frame+.996f)/8.f,(Row+.996f)/7.f)));
            B.DrawAs=ESlateBrushDrawType::Image;
            if (Left) B.Mirroring=ESlateBrushMirrorType::Horizontal;
        }
    }
    const FSlateBrush* Get(int32 Role,int32 Frame=0,bool bLeft=false) const
    {
        return Sheet.IsValid() && Role>=3 && Role<10 && Frame>=0 && Frame<8 ?
            &Tiles[Role-3][Frame][int(bLeft)] : nullptr;
    }
};
