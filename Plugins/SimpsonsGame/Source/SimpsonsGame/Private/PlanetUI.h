#pragma once

#include "CoreMinimal.h"

class ADreamController;
class SWidget;

// Native planet controls on the HUD's 1280 x 720 design surface.
TSharedRef<SWidget> MakePlanetUI(ADreamController* PC);

struct FPlanetNode;
// Unmatched markers stay visible at reduced brightness for navigational context.
bool PlanetMatches(const ADreamController& PC, const FPlanetNode& Node);
