#pragma once

#include "CoreMinimal.h"

class SWidget;
namespace DreamTown { struct Town; }

// These delegates read a snapshot only for the duration of a Slate event.
// The map never changes resources or buildings. Only the host can do that.
TSharedRef<SWidget> MakeTownMap(
    TFunction<const DreamTown::Town*()> GetTown,
    TFunction<int32()> GetSelected,
    TFunction<void(int32)> OnSelect,
    TFunction<bool()> IsRival);

TSharedRef<SWidget> MakeTownBuildingIcon(int32 Kind, float Size);
