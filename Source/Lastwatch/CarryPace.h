#pragma once
#include <algorithm>
#include <cmath>

namespace Watch
{
    // A host moves on fixed simulation ticks. A peer interpolates every
    // display frame. Keep the last tick velocity between host updates.
    struct CarryPace
    {
        float stamp=-1, held=0;
        double x=0, y=0;

        void sample(double dx,double dy,float dt,float clock,bool peer)
        {
            const float gap=clock-stamp;
            if (peer || stamp<0 || gap!=0 || dx!=0 || dy!=0)
            {
                const float span=!peer && stamp>=0 && gap>.001f && gap<=.1f ? gap : dt;
                x=dx/span;
                y=dy/span;
                stamp=clock;
                held=0;
            }
            else if ((held+=dt)>.034f) x=y=0;
        }

        float stride() const { return std::min(1.65f,float(std::hypot(x,y)/540.)); }
    };
}
