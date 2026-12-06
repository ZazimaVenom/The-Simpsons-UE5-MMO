#pragma once

#include "CoreMinimal.h"

class ADreamController;
class SWidget;

/** One local viewport overlay. Remove its shared reference from the viewport on travel. */
TSharedRef<SWidget> MakeDreamUI(ADreamController* PC, bool bMenu);
