#pragma once
#include "CoreMinimal.h"

class ADreamController;
class SWidget;

// The parent HUD owns the 1280 x 720 content scale and panel visibility.
TSharedRef<SWidget> MakeTownUI(ADreamController* PC);
