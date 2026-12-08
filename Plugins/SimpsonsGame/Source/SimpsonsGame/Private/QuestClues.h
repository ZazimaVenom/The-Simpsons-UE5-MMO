#pragma once

#include "CoreMinimal.h"
#include "Engine/Texture2D.h"
#include "Styling/SlateBrush.h"
#include "UObject/StrongObjectPtrTemplates.h"
#include "UObject/UObjectGlobals.h"

// One atlas for the journal and the owner's lawn. Indices 0..4 are the
// chapter souvenirs, and 5 is the star. Keep the texture alive through paint.
struct FQuestClues
{
    void Load()
    {
        if (Sheet.IsValid()) return;
        Sheet.Reset(LoadObject<UTexture2D>(nullptr,TEXT("/Game/Simpsons/Art/Quest_Clues.Quest_Clues"),nullptr,LOAD_NoWarn));
        if (!Sheet.IsValid()) return;

        // Crops include a clear gutter. The statue rises above the lower row
        // and the fish's bubble is a separate island in the alpha channel.
        static constexpr int32 Crops[6][4]={
            {42,39,481,480},{589,9,942,470},{1035,60,1525,450},
            {26,585,483,954},{553,490,971,1023},{1071,524,1496,1002}
        };
        for (int32 I=0;I<6;++I)
        {
            const int32* R=Crops[I];
            FSlateBrush& Brush=Icons[I];
            Brush.SetResourceObject(Sheet.Get());
            Brush.DrawAs=ESlateBrushDrawType::Image;
            Brush.SetImageSize(FVector2f(float(R[2]-R[0]),float(R[3]-R[1])));
            Brush.SetUVRegion(FBox2f(FVector2f(R[0]/1536.f,R[1]/1024.f),FVector2f(R[2]/1536.f,R[3]/1024.f)));
        }
    }

    const FSlateBrush* Icon(int32 Index) const
    {
        return Sheet.IsValid() && Index>=0 && Index<6 ? &Icons[Index] : nullptr;
    }

private:
    TStrongObjectPtr<UTexture2D> Sheet;
    FSlateBrush Icons[6];
};
