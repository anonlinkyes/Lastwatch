#pragma once

#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS
class AWatchController;
namespace Watch { struct Match; }

// Two local processes. Only the guest tags the first foe. The host
// finishes it, then guards Mercy alone for the rest of both nights.
struct FWatchSupportNet
{
    static bool Enabled();
    void Update(AWatchController& PC,const Watch::Match& W,float DeltaTime);
private:
    enum class ECheck : uint8 { FirstVote, Tag, Finish, Defend, SecondVote, Idle, Confirm };
    ECheck Next=ECheck::FirstVote;
    int32 Slot=INDEX_NONE, Samples=0, MaxBytes=0;
    int32 Tagged=INDEX_NONE, TaggedShots=0, TapAt=INDEX_NONE, DawnKills=0;
    bool bVoted=false;
    float Started=0, Entered=0, LastNight=0, RetryAt=0, SampleAt=-1.f, ExitIn=-1.f;
    double Deadline=0;
    bool Observe(const Watch::Match& W);
    void Fail(const Watch::Match& W,const TCHAR* Reason);
    void Mark(const Watch::Match& W,const TCHAR* Name);
};
#endif
