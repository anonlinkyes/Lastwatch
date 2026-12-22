#pragma once

#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "InputCoreTypes.h"

class AWatchController;

// Development-only, in-process controller input. The study reads the same
// local view used by the HUD and never receives writable simulation state.
struct FWatchJourneyStudy
{
    static bool Enabled();
    void Update(AWatchController& Controller, float DeltaTime);

private:
    enum class EStage : uint8
    {
        Welcome, SelectWorld, Ferry, Wake, RoadSign, Satchel, Cart, Takeoff, Retry,
        Jump, Timber, Duck, Spark, Learn, Ward, Vista, Arrival, Locker, Equip,
        Guide, GuidePage, Bench, Fit, Turn, Spell, Cast, Sight, Trigger, Fire,
        Reload, Swap, Axe, Swing, Return, Craft, Purchase, Night, Engage, Finish
    };
    EStage Stage = EStage::Welcome;
    int32 Frames = 0, Cue = 0, Attempts = 0, Shots = 0, Region = 0;
    uint32 Seed = 0;
    float Elapsed = 0, Peak = 0;
    bool bRunning = false, bCrouched = false, bLoading = false, bSwapping = false;
    bool bFailed = false, bDone = false;
    FVector Origin = FVector::ZeroVector;
    FDateTime Started;
    FString Directory;
    TArray<FString> Captures;
    TArray<FKey> Held;
};
#endif
