#pragma once

#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS
class AWatchController;
namespace Watch { struct Match; }

// This controller owns one participant only. Both processes independently
// advance from their own observed worksite, loadout and town stock.
struct FWatchHarvestNet
{
    static bool Enabled();
    void Update(AWatchController& PC,const Watch::Match& W,float DeltaTime);

private:
    enum class ECheck : uint8
    {
        Axes, Road, Pine, Nick, Timber, Vein, Chip, Ore, Return, East, Cache,
        Pry, Hoard, Tally, West, Bram, Cut, Mine, Cancel, Recut, Remine,
        Gate, Build, Plate, Stow, Complete
    };
    ECheck Next=ECheck::Axes;
    int32 Slot=INDEX_NONE, Overlap=0, Recipient=INDEX_NONE, Samples=0, MaxBytes=0;
    uint32 Seed=0;
    bool bSent=false;
    float Started=0, Entered=0, Settled=-1.f, SampleAt=-1.f, ExitIn=-1.f;
    double Deadline=0;
    bool Observe(const Watch::Match& W);
    void Fail(const Watch::Match& W,const TCHAR* Reason);
    void Mark(const Watch::Match& W,const TCHAR* Name);
};
#endif
