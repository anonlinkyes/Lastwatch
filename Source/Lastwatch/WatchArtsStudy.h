#pragma once

#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "InputCoreTypes.h"

class AWatchController;

// Isolated controller input study. The match, UI and key bindings are read-only
// observations. Even the temporary key changes go through the in-game options.
struct FWatchArtsStudy
{
    static bool Enabled();
    void Update(AWatchController& Controller,float DeltaTime);

private:
    enum class EStep : uint8
    {
        Title, NewGame, Town, FirstSchool, Bind, Reopen, Higher, Refuse, Photograph,
        Lower, Again, Next, Wrap, Reverse, MenuKeys, Cancel, CastBlood, Miss, Cycle,
        TooEarly, Recover, Ward, Guide, FromGuide, Flame, Equip, Remap, OldKeys,
        OpenAgain, RemappedBook, Close, NewCycle, Frost, Conflicts, ConflictingKeys, Finish
    };
    EStep Step=EStep::Title;
    int32 Frames=0, School=0, BoundMask=0, RefusedMask=0, BeforeCast=0;
    float Elapsed=0, PreviousRecovery=0;
    bool bDone=false;
    FDateTime Started;
    FString Directory;
    TArray<FString> Captures;
    TArray<FKey> Held;
};
#endif
