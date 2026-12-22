#pragma once

#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "InputCoreTypes.h"

class AWatchController;

// Walk all four personal sites, follow Annie's directions and read the
// changed entry on an unmodified journal using real input events.
struct FWatchSixStudy
{
    static bool Enabled();
    void Update(AWatchController& Controller,float DeltaTime);

private:
    enum class EStep : uint8 { Title,Town,Walk,Chair,Dispatch,Case,Radio,Sight,CloseView,Read,Axe,ReturnRifle,Run,Aim,Finish };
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
