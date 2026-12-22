#pragma once

#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "InputCoreTypes.h"

class AWatchController;

// One solo night, from the title screen to the first earned weapon effect.
// Only the controller's normal key and mouse events can affect the watch.
struct FWatchPracticeStudy
{
    static bool Enabled();
    void Update(AWatchController& Controller,float DeltaTime);

private:
    enum class EStep : uint8
    {
        Title, NewGame, Town, OpenBook, Bind, Vote, MissCast, CheckMiss,
        Train, CheckCast, FinishFoe, ConfirmKill, ReadyHud, OpenAgain,
        ReadyBook, CloseBook, MissShot, Kept, FreshFoe, Track, Spent,
        Settle, Measure, ControlShot, ControlHit, Finish
    };
    EStep Step=EStep::Title;
    int32 Frames=0, Hits=0, Target=INDEX_NONE;
    float Age=0, FromX=0, FromTime=0, NormalSpeed=0, SlowedSpeed=0;
    bool bDone=false;
    FKey Held;
    FDateTime Started;
    FString Directory;
    TArray<FString> Captures;
};
#endif
