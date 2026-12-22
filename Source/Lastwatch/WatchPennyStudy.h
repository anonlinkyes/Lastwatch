#pragma once

#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "InputCoreTypes.h"
class AWatchController;

// Only controller inputs drive the study. No simulation state is written.
struct FWatchPennyStudy
{
    static bool Enabled();
    void Update(AWatchController& Controller,float DeltaTime);

private:
    enum class EStep : uint8
    {
        Title, Town, Walk, Supply, Build, Refuse, Train, Open, Spend, Heads, Wait, Tails, Finish
    };
    EStep Stage=EStep::Title;
    int32 Waypoint=0,Frames=0,Settled=0,BeforeCharges=0,BeforeGift=-1,BeforeGate=0;
    float Elapsed=0;
    uint32 Seed=0;
    bool bDone=false;
    FDateTime Started;
    FString Directory;
    TArray<FString> Captures;
    TArray<FKey> Held;
};
#endif
