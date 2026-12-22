#pragma once

#include <algorithm>
#include <cmath>

// Three wheel tracks share the same old road bed. The packed dirt and
// surviving stones follow the banks, which are independent of the combat
// navigation. At the gate sill and toll posts all three treads line up.
namespace Watch::WagonRoad
{
    struct Profile
    {
        float middle,scale;
        float at(float lateral) const { return middle+scale*lateral; }
    };

    inline float ease(float t)
    {
        t=std::clamp(t,0.f,1.f);
        return t*t*(3.f-2.f*t);
    }

    inline Profile course(unsigned seed,float x,int lane)
    {
        if(!seed) return {6.f*lane,1.f};
        const float phase=float(((seed>>2)*7919u)%1021u)*.006153952f;
        const float gate=ease((std::abs(x-10.f)-.55f)/4.1f);
        const float posts=ease((std::abs(x-31.84f)-.66f)/5.3f);
        const float span=gate*posts*ease((x-3.95f)/4.31f)*ease((46.f-x)/6.1f);
        const float curve=.92f*std::sin(.287f*x+phase)+.41f*std::cos(.55f*x-1.7f*phase);
        const float edge=.31f*std::sin(.497f*x+2.21f*lane+.4f*phase);
        const float wear=.765f+.107f*std::cos(.672f*x+.79f*lane+phase)
            +.06f*std::sin(x*1.46f-lane);
        return {6.f*lane+span*(curve+edge),1.f-span*(1.f-wear)};
    }
}
