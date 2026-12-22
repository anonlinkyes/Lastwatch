#pragma once

#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS
class AWatchController;
namespace Watch { struct Match; }

// One controller per process. Decisions use replicated line codes and the
// visible gauge only. The test has no access to the authoritative cast clock.
struct FWatchCreelNet
{
    static bool Enabled();
    void Update(AWatchController& PC,const Watch::Match& W,float DeltaTime);

private:
    enum class ECheck : uint8
    {
        Plot, Harvest, Grubs, Corner, Bend, Bank, First, Both, Abort,
        GuestHook, GuestKeep, Return, Fresh, HostHook, HostKeep,
        Back, West, Road, Gate, Build, Cap, Hang, Refuse, Stand, Dusk, Night, Dawn, Complete
    };
    ECheck Next=ECheck::Plot;
    int32 Slot=INDEX_NONE, Samples=0, MaxBytes=0, Press=0;
    uint32 Seed=0;
    bool bSent=false, bBand=false;
    float Started=0, Entered=0, Settled=-1.f, SampleAt=-1.f, ExitIn=-1.f, LastNight=0;
    double Deadline=0;
    bool Observe(const Watch::Match& W);
    void Fail(const Watch::Match& W,const TCHAR* Reason);
    void Mark(const Watch::Match& W,const TCHAR* Name);
};
#endif
