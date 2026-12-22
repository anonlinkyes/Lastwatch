#pragma once

#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS
class AWatchController;
namespace Watch { struct Match; }

struct FWatchPickupNet
{
    static bool Enabled();
    void Update(AWatchController& PC,const Watch::Match& W,float DeltaTime);

private:
    enum class Step : uint8
    {
        Offer, Post, First, Guest, Vote, Withdraw, Second, Pouch, Split,
        Deliver, Petition, Recall, Night, Horn, Complete
    };
    Step Next=Step::Offer;
    int32 Slot=INDEX_NONE, Samples=0, MaxBytes=0, ReturnFrames=0, Bands=0, Rings=0;
    uint32 Seed=0;
    float Start=0, Entered=0, SampleAt=0, LastTime=0, LastX=0, ExitIn=-1;
    double Deadline=0;
    bool bSent=false;
    void Mark(const Watch::Match& W,const TCHAR* Name);
    void Fail(const Watch::Match& W,const TCHAR* Reason);
    bool Observe(const Watch::Match& W);
};
#endif
