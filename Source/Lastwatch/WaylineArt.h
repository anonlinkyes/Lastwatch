#pragma once

#include "ArtTypes.h"
#include "Wayline.h"

namespace Watch::WaylineArt
{
    // Use in place of a pedestal at the corresponding relic site.
    // Anchor at ground level. Local +X faces the passing watchkeeper.
    void site(Brush& b,int index,bool active);
}
