#pragma once
#include "CoreMinimal.h"

class ADreamController;
class SWidget;

// The HUD handles scaling and panel visibility. All battle coordinates
// inside the board remain in the same 820 x 560 space at every resolution.
TSharedRef<SWidget> MakeRaidUI(ADreamController* PC);
