#pragma once

#include "CoreMinimal.h"

class ADreamController;
class SWidget;

// Both widgets use the same atlas and animation clock convention. Theme 0
// is a town, themes 1..6 are the host's six kinds of planet installation.
TSharedRef<SWidget> MakePlanetBoard(ADreamController* PC);
TSharedRef<SWidget> MakePlanetSiteIcon(int32 Theme, float Size);
