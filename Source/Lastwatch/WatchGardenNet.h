#pragma once

#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS
class AWatchController;
namespace Watch { struct Match; }

// The same local controller runs in each process. The only commands sent
// to the host are ordinary movement, Use, Cast, trigger and Ready inputs.
struct FWatchGardenNet
{
    static bool Enabled();
    void Update(AWatchController& PC,const Watch::Match& W,float DeltaTime);
private:
    enum class ECheck : uint8
    {
        Plot, Harvest, Grubs, Rush, Repeat, Mint, Dusk, Spend, Light, Fight,
        Return, Reap, Till, Guard, Divide, Outer, Centre, Build, Second,
        SpendAgain, Baseline, Hit, Complete
    };
    ECheck Next=ECheck::Plot;
    int32 Slot=INDEX_NONE, Samples=0, MaxBytes=0, Lane=-1, Kind=-1, Lost=0;
    uint32 Seed=0;
    bool bSent=false;
    float Started=0, Entered=0, Settled=-1.f, SampleAt=-1.f, ExitIn=-1.f, LastNight=0;
    float MintSeconds=0, BasicSeconds=0;
    double Deadline=0;
    bool Observe(const Watch::Match& W);
    void Fail(const Watch::Match& W,const TCHAR* Reason);
    void Mark(const Watch::Match& W,const TCHAR* Name);
};
#endif
