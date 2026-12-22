#pragma once

#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "InputCoreTypes.h"

class AWatchController;

// Run two fresh processes with the same isolated run id, write then read.
// No live Match is assigned or advanced by the study.
struct FWatchDawnStudy
{
    static bool Enabled();
    void Update(AWatchController& Controller,float DeltaTime);

private:
    enum class EStep : uint8 { Title,Town,Walk,Supply,Build,Book,Defend,Inspect,Continue,Resume,Finish };
    EStep Stage=EStep::Title;
    int32 Waypoint=0,Frames=0;
    float Elapsed=0;
    uint32 Seed=0;
    bool bDone=false;
    FDateTime Started;
    FString Directory;
    TArray<FString> Captures;
    TArray<FKey> Held;
};
#endif
