#pragma once

#include "Arsenal.h"

namespace Watch::Shoulder
{
    // One fixed 60 Hz simulation clock. Raising the sights
    // happens concurrently. Melee already has a delayed impact of its own.
    inline constexpr int ticks(int weapon)
    {
        switch(Arsenal::get(weapon).family)
        {
            case Arsenal::Family::Pistol: return 7;
            case Arsenal::Family::SMG: return 8;
            case Arsenal::Family::Rifle: return 9;
            case Arsenal::Family::Shotgun: return 10;
            default: return 8;
        }
    }
    inline constexpr float seconds(int weapon) { return ticks(weapon)/60.f; }

    struct Gate
    {
        int weapon=-1;
        int left=0;
        bool queued=false;

        // Call once per authority tick, prior to resolving this step's pace.
        // Releasing Shift and then firing pays only the unfinished motion.
        // A tap survives button release and uses the aim at the trigger break.
        bool step(int model,bool running,bool trigger,bool available)
        {
            if(weapon!=model || !available || Arsenal::melee(model))
            {
                *this={};
                if(!available || Arsenal::melee(model)) return available && trigger;
                weapon=model;
            }
            if(running) left=ticks(model);
            if(left>0)
            {
                queued|=trigger;
                --left;
                return false;
            }
            const bool press=queued || trigger;
            queued=false;
            return press;
        }
    };
}
