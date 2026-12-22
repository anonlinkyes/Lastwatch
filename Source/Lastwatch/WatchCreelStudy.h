#pragma once

#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "InputCoreTypes.h"
class AWatchController;

// Follow a solo keeper from the title through a second day's catch.
// Feed the player controller only. Never grant a bite, item or wound here.
struct FWatchCreelStudy
{
    static bool Enabled();
    void Update(AWatchController& Controller,float DeltaTime);

private:
    enum class EStep : uint8 { Title, Town, Guide, Walk, Till, Bank, Dip, Pull, Land, Gate, Night, Finish };
    struct FLeg { float X,Y; EStep Stop; };
    void Plan(int32 Day);
    EStep Stage=EStep::Title;
    TArray<FLeg> Path;
    TArray<FKey> Held;
    TArray<FString> Captures;
    FString Directory;
    FDateTime Started;
    uint32 Seed=0;
    int32 Frames=0,At=0,Composed=0,Shift=1;
    float Elapsed=0;
    bool bDone=false,bMiss=false,bWait=false,bBite=false,bReel=false,bBait=false;
};
#endif
