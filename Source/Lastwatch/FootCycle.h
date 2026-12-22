#pragma once
// Distance and gait are the only inputs. The view and the sound director
// may run separately (including muted) without exchanging per-frame events.
// One full cycle is two footfalls. Changing gait retains the current phase.
namespace Watch
{
struct FootCycle
{
    double phase=.48;
    bool grounded=true;

    static bool ground(float height,float vertical)
    {
        return height<=.022f && vertical<=.05f;
    }

    bool left() const { return phase>=1.; }

    bool travel(double metres,bool onGround,bool running,bool low)
    {
        const bool standing=grounded;
        grounded=onGround;
        if (!onGround) return false;
        // Landing gets its own sound and compression. Discard a crossing
        // at touchdown, and start the next stride on the grounded foot.
        if (!standing)
        {
            phase=left() ? 1. : 0.;
            return false;
        }
        if (metres<=0.) return false;
        if (metres>=1.25)
        {
            phase=.48;
            return false;
        }
        const double distance=low ? 1.06 : running ? 2.17 : 1.64;
        const double next=phase+metres/distance;
        const bool contact=next>=(left() ? 2. : 1.);
        phase=next>=2. ? next-2. : next;
        return contact;
    }
};
}
