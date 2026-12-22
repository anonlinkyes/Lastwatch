#pragma once

#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS
namespace Watch { struct Match; }

// Pass a separate presentation-only match. No inputs or world state are
// advanced. The normal scene drives its smoothing, pose and fall caches.
struct FWatchGaitFilm
{
    bool Step(Watch::Match& Bench, int32 Slot, float Dt, float& OutYaw, float& OutPitch);
    void Capture();

private:
    int32 Frame = 0, Rate = 0;
    FString Directory;
    bool bAll = false, bBrace = false, bDetail=false, bVespers=false;
};
#endif
