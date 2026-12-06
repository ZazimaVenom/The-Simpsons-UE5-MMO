#pragma once

#include "CoreMinimal.h"

class ADreamController;
class SWidget;

// The HUD supplies the 1280 x 720 design surface and owns panel visibility.
TSharedRef<SWidget> MakeWorldMapUI(ADreamController* PC);
void HandleWorldMapInput(ADreamController* PC);
