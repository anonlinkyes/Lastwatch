#pragma once

#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS
class AWatchController;
namespace Watch { struct Match; }

// Two isolated processes. The guest walks Jo's route. The keeper who
// stayed at home then asks for the same ward outside and inside the circle.
struct FWatchSupperNet
{
    static bool Enabled();
    void Update(AWatchController& PC,const Watch::Match& W,float DeltaTime);
private:
    enum class ECheck : uint8
    {
        Ask,Chair,Radio,Reply,Park,Rime,Spend,Ward,Vote,Far,Close,Help,Again,Empty,Complete
    };
    ECheck Next=ECheck::Ask;
    int32 Slot=INDEX_NONE, Leg=0, Samples=0, MaxBytes=0;
    bool bSent=false;
    float Started=0, Entered=0, Settled=-1.f, SampleAt=-1.f, ExitIn=-1.f;
    double Deadline=0;
    bool Observe(const Watch::Match& W);
    void Fail(const Watch::Match& W,const TCHAR* Reason);
    void Mark(const Watch::Match& W,const TCHAR* Name);
};
#endif
