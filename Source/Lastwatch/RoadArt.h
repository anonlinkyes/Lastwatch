#pragma once

#include "CoreMinimal.h"
#include "ArtTypes.h"
#include "Road.h"

namespace Valley { struct FCanvasMesh; }

namespace Watch::Road
{
    enum Group : int32
    {
        Trail, Satchel, Spark, Halo, Hearth, WagonFire, CrossingFire, Motes, Count
    };

    // Groups use the same world origin as Mercy. Keep Satchel and Spark /
    // Halo individually hideable as the traveler makes discoveries.
    void Build(Brush* Art, unsigned seed = 0);
    void Sample(float Seconds, FTransform* Pose);
    void ApplyTerrain(Valley::FCanvasMesh& Ground, Valley::FCanvasMesh& Trees, unsigned seed = 0);
}
