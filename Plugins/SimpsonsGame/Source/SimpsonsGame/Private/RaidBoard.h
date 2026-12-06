#pragma once

#include "CoreMinimal.h"

class ADreamController;
class SWidget;

// Presentation only. The host owns deployment, damage, cooldowns and results.
TSharedRef<SWidget> MakeRaidBoard(ADreamController* PC);
