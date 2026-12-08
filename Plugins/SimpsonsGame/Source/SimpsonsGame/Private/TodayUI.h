#pragma once
#include "CoreMinimal.h"

class ADreamController;
class SWidget;

// The caller owns the town tab selection. Each press navigates locally and
// never submits a purchase, payout or task counter.
TSharedRef<SWidget> MakeTodayUI(ADreamController* Controller,TFunction<void(int32)> Navigate);
