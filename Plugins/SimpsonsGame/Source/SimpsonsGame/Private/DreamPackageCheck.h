#pragma once

#include "CoreMinimal.h"

class ADreamWorldMode;
class UDreamInstance;

namespace DreamPackageCheck
{
bool Active();
void Finish(bool bPassed,const FString& Detail);
void CheckWorld(ADreamWorldMode* Mode,UDreamInstance* Instance);
}
