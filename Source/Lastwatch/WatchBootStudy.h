#pragma once

#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "InputCoreTypes.h"
class AWatchController;

// Only controller inputs drive the study. No simulation state is written.
struct FWatchBootStudy
{
    static bool Enabled();
    void Update(AWatchController& Controller,float DeltaTime);

private:
    enum class EStep : uint8 { Title, Town, Walk, Meet, Inspect, Board, Finish };
    EStep Stage=EStep::Title;
    int32 Leg=0,Frames=0,Settled=0;
    float Elapsed=0;
    uint32 Seed=0;
    bool bDone=false,bSole=false;
    FDateTime Started;
    FString Directory;
    TArray<FString> Captures;
    TArray<FKey> Held;
};
#endif
