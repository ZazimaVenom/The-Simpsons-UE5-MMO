#pragma once
#include "CoreMinimal.h"

class ADreamController;
class SWidget;

// Navigate receives an accepted journal navigation event. The widget can
// browse any entry but never awards credit, spends currency or modifies saves.
TSharedRef<SWidget> MakeQuestUI(ADreamController* Controller,TFunction<void(int32)> Navigate);
