#pragma once

#include "CoreMinimal.h"
#include "ArtTypes.h"

namespace Watch::OutpostArt
{
    // Only for the second settlement. Append the landmark and its insignia
    // after TownWorks. Build the machinery once as a child of the valley.
    void dress(Brush& Village,unsigned Seed);
    void moving(Brush& Machine,unsigned Seed);

    // Local to the valley root, in Unreal centimetres. Restored means all
    // three lines are connected, including the third night of the watch.
    FTransform pose(unsigned Seed,float Clock,bool Restored=false);
}
