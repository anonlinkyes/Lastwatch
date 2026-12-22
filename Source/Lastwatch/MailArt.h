#pragma once

#include "ArtTypes.h"
#include "MailRun.h"

namespace Watch::MailArt
{
    // Local +X is the face of the post. Place the four sites using
    // MailRun::spot / yaw for Offered, First, Second and Pouch.
    void site(Brush& b,unsigned seed,int step);

    // Already offset from the beacon's origin, between the relic sockets.
    void horn(Brush& b);
}
