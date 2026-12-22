#pragma once

#include "Arsenal.h"

// Seconds after ignition. The acoustic lock varies slightly between takes.
// The mechanism follows the mean, so neither recoil nor case motion depends
// on which recording plays. No timings here change the actual rate of fire.
namespace Watch::GunCycle
{
    struct Timing
    {
        float start=0, rear=0, forward=0, lock=0, eject=0, jitter=0;
    };

    // On a hinge or a cylinder, cases stay put until the reload opens.
    inline constexpr float OpenAction=.225f; // normalized reload phase
    inline constexpr bool retained(int id) { return id>=5 && id<=8; }

    inline constexpr Timing timing(int id)
    {
        switch (id)
        {
        case 0: return {.008f,.044f,.055f,.0935f,.041f,.0095f}; // Mercy
        case 1: return {.110f,.196f,.235f,.305f,.190f};         // Saltglass
        case 2: return {.016f,.081f,.090f,.143f,.075f};         // Rail Lance
        case 3: case 4: return {.002f,.024f,.032f,.0785f,.023f,.0075f};
        case 5: return {.006f,.019f,.054f,.102f,0,.008f};       // cylinder pawl
        case 6: case 7: case 8: return {0,.042f,0,.066f,0,.008f}; // latch only
        case 9: case 10: case 11:
            return {.002f,.016f,.024f,Arsenal::get(id).delay*.77f,.016f};
        default: return {};
        }
    }

    inline constexpr float frameStep(float dt) { return std::clamp(dt,.0001f,.1f); }

    inline constexpr float firstFrame(float dt)
    {
        return std::min(.014f,frameStep(dt)*.65f);
    }

    inline constexpr float action(int id,float seconds)
    {
        const Timing t=timing(id);
        // The break-action models recoil as a unit. The repeater's lever
        // finishes its travel after each audible catch inside the receiver.
        if (!(t.forward>0.f && seconds>t.start)) return 0.f;
        const float back=id==0 ? .052f : t.rear;
        const float rest=id==0 ? .126f : t.lock;
        if (!(seconds<rest)) return 0.f;
        if (seconds>=back && seconds<=t.forward) return 1.f;
        const bool opening=seconds<back;
        const float a=opening ? (seconds-t.start)/(back-t.start)
                              : (seconds-t.forward)/(rest-t.forward);
        const float eased=a*a*(3.f-2.f*a);
        return opening ? eased : 1.f-eased;
    }
}
