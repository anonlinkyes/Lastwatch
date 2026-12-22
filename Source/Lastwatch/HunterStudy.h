#pragma once

#if WITH_DEV_AUTOMATION_TESTS
#include "CoreMinimal.h"

namespace Watch::Foley { struct Frame; }
namespace Watch::HunterStudy
{
    // Guard Capture around one Present on the game thread. Read the
    // rendered transforms independently of the footfall detector.
    struct FSample
    {
        int32 Index=0, Kind=INDEX_NONE;
        Foley::Frame* Audio=nullptr;
        float Cycle=0.f;
        FVector Boot[2]={}, Sole[2]={};
        double Height[2]={};
        int32 StepSide=INDEX_NONE;
        FVector StepPoint=FVector::ZeroVector;
    };

    inline FSample* Capture=nullptr;
}
#endif
