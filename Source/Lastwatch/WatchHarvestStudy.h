#pragma once

#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "InputCoreTypes.h"

class AWatchController;

// From the title to a plated gate, using only the local player's input
// device events. No direct movement, editing of stores or free supplies.
struct FWatchHarvestStudy
{
    static bool Enabled();
    void Update(AWatchController& Controller,float DeltaTime);

private:
    struct FLeg { float X,Y; int32 Site; };
    enum class EStep : uint8
    {
        Title, NewGame, Town, Walk, Settle, Refuse, Draw, Look, Pose,
        Swing, Impact, Recover, Read, Receipt, Finish
    };
    EStep Step=EStep::Title;
    int32 Frames=0, Leg=0, Uses=0, Contacts=0, Windups=0;
    float Age=0, HeldStill=0;
    uint32 Seed=0;
    bool bDone=false, bWindup=false, bTurning=false;
    TArray<FLeg> Route;
    TArray<FKey> Held;
    FDateTime Started;
    FString Directory;
    TArray<FString> Captures;
};
#endif
