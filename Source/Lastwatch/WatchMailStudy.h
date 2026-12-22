#pragma once

#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "InputCoreTypes.h"

class AWatchController;

// A single local player, driven through the same keys and mouse events
// as a normal visit. The authored path targets this seed's real stops.
struct FWatchMailStudy
{
    static bool Enabled();
    void Update(AWatchController& Controller,float DeltaTime);

private:
    struct FLeg { float X,Y; int32 Task; };
    enum class EStep : uint8
    {
        Title, NewGame, Town, Walk, BackUp, Settle, Interact, Receipt, Open,
        Select, Fit, NextEntry, Page, Close, Resume, Finish
    };
    EStep Step=EStep::Title;
    int32 Frames=0, Leg=0, Uses=0, Retries=0, Charts=0;
    float Age=0, HeldStill=0, JumpAt=-1, Peak=0, FarX=0;
    uint32 Seed=0;
    bool bDone=false, bRunning=false, bUnder=false, bOver=false;
    bool bPastCart=false, bPastLog=false, bGuide=false, bJournal=false;
    TArray<FLeg> Route;
    TArray<FKey> Held;
    FDateTime Started;
    FString Directory;
    TArray<FString> Captures;
};
#endif
