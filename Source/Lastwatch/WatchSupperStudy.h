#pragma once

#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "InputCoreTypes.h"

class AWatchController;

// Follow the visible kitchen clue, play through the dialogue and cast
// a spell with the night-time benefit. Real controller inputs only.
struct FWatchSupperStudy
{
    static bool Enabled();
    void Update(AWatchController& Controller,float DeltaTime);

private:
    enum class EStep : uint8 { Title,Town,Walk,Ask,Bowl,Chair,Radio,Answer,Read,Book,Cast,Finish };
    EStep Stage=EStep::Title;
    int32 Waypoint=0,Frames=0,Settled=0;
    float Elapsed=0;
    uint32 Seed=0;
    bool bDone=false;
    FDateTime Started;
    FString Directory;
    TArray<FString> Captures;
    TArray<FKey> Held;
};
#endif
