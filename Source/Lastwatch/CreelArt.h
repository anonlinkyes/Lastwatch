#pragma once
#include "ArtTypes.h"

namespace Watch::CreelArt
{
    // Both brushes share the valley's origin. Append the fixed dock once.
    // Reuse the moving brush's instance slots for every seed and frame.
    void station(Brush& Village,unsigned Seed);
    void rig(Brush& Moving,unsigned Seed,float Clock,bool Active,float Dip,float Progress,bool Reel);

    // Gate local. Attach to the reinforced gate at its usual lane position.
    void bait(Brush& Bundle,int Lane);
}
