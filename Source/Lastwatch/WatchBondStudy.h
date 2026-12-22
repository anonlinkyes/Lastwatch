#pragma once

#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "InputCoreTypes.h"

class AWatchController;

// Local development probe. The game receives ordinary key and aim events.
// The study has no write access to the match, controller controls or bindings.
struct FWatchBondStudy
{
    static bool Enabled();
    void Update(AWatchController& Controller,float DeltaTime);

private:
    enum class EStage : uint8
    {
        Welcome, Town, Approach, Refuse, Talk, Bond, Open, First, Guard, Close, Beacon,
        Stand, Night, Remap, OldBond, NewBond, OldScout, Scout, Trail, Field,
        Dusk, Dawn, LastPoint, Holdfast, Return, Finish
    };
    EStage Stage=EStage::Welcome;
    int32 Frames=0, WatchDay=1, BeforeKills=0, BeforeCharges=0;
    float Elapsed=0;
    bool bDone=false;
    FString Directory;
    FDateTime Started;
    TArray<FString> Captures;
    TArray<FKey> Held;
};
#endif
