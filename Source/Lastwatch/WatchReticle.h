#pragma once

#include "WatchGame.h"

namespace Watch::Reticle
{
    inline bool clear(const Player& p)
    {
        return p.reload<=0 && !p.sprinting && p.switching<=0 && p.castLock<=0;
    }

    // The optic is an empty window. Its projected point belongs to the gun.
    // Use the local lens on both host and guest. A network snapshot can be a
    // few frames behind the keeper's input. The lens closes from 88 to 48
    // degrees as the sight comes up, so wait until the window is on centre.
    inline bool hiddenDot(const Player& p,bool aiming,float fieldOfView)
    {
        return aiming && p.active && p.hp>0 && p.down<=0 && p.armed() && p.optic==1 &&
            !p.melee() && !p.creel.active() && clear(p) && fieldOfView>0 && fieldOfView<=50.f;
    }
}
