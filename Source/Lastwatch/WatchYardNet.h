#pragma once

#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS
class AWatchController;
namespace Watch { struct Match; }

// Run in two separate Unreal processes. All changes are ordinary controls,
// casts, swaps and votes. Read-only snapshots are the only evidence source.
struct FWatchYardNet
{
    static bool Enabled();
    void Update(AWatchController& PC,const Watch::Match& W,float DeltaTime);
private:
    enum class ECheck : uint8
    {
        Approach, Line, Bind, Body, Head, Shoulder, Leg, Spark, Dusk,
        Defense, Carry, Draw, Close, Blade, Pair, Reset, Complete
    };
    ECheck Next=ECheck::Approach;
    int32 Slot=INDEX_NONE, Samples=0, MaxBytes=0, NightKills=0, NightShots=0, HostKills=0, HostShots=0;
    uint32 Seed=0;
    bool bSent=false;
    float Started=0, Entered=0, Settled=-1.f, SampleAt=-1.f, ExitIn=-1.f, LastNight=0;
    double Deadline=0;
    bool Observe(const Watch::Match& W);
    void Fail(const Watch::Match& W,const TCHAR* Reason);
    void Mark(const Watch::Match& W,const TCHAR* Name);
};
#endif
