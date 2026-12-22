#pragma once
#include "CoreMinimal.h"
#include "ArtTypes.h"

namespace Watch::YardArt
{
    // Sibling groups under one root at Oilskin::X, Y and Yaw. All five
    // are drawn in their rest positions. Hide the whole rig at night.
    enum Joint : int32 { Rack, Coat, Headgear, LeftSlat, RightSlat, Count };
    void make(Brush (&Parts)[Count]);

    // Local-space deltas in cm. HitAge is seconds since the last
    // confirmed impact, or negative before the first one.
    void pose(FTransform (&Out)[Count],float Clock,float HitAge,int Zone);
}
