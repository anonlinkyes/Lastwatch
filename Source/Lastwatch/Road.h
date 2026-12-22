#pragma once

#include <algorithm>
#include <cmath>

// Bracken gorge and the old road into Mercy. All coordinates in metres.
// No seed, render state or platform types enter the movement calculation.
namespace Watch::Road
{
    inline constexpr float Start = 142.f, End = 145.f, Finish = 31.f;
    inline constexpr float SatchelX = 132.f, JumpX = 114.f, DuckX = 90.f, SparkX = 68.f;
    inline constexpr float CartHeight = .52f, CartHalfWidth = 1.49f;
    inline constexpr float LogClearance = 1.32f, LogHalfWidth = 1.61f;
    inline constexpr float SatchelOffset = 1.30f;

    inline constexpr float ramp(float x, float from, float to)
    {
        const float p = std::clamp((x-from)/(to-from),0.f,1.f);
        return p*p*(3.f-2.f*p);
    }

    inline constexpr float center(float x)
    {
        // Straight approaches to both barriers. The final bend opens onto
        // the toll ruins, matching the village's center road exactly.
        if (x >= 141.f || x <= 55.f) return 0.f;
        if (x <= 68.f) return 3.65f*ramp(x,55.f,68.f);
        if (x < DuckX) return 3.65f-7.85f*ramp(x,68.f,87.f);
        if (x < JumpX) return -4.2f+7.95f*ramp(x,93.f,110.f);
        if (x < SatchelX) return 3.75f-5.95f*ramp(x,118.f,SatchelX);
        return -2.2f+2.2f*ramp(x,SatchelX,141.f);
    }

    // Half-width for the player's centre. The verge beyond this is for
    // lamps, exposed roots, cliffs and fallen timber rather than traversal.
    inline constexpr float width(float x)
    {
        if (x <= 55.f) return 1.88f+.19f*ramp(x,34.f,44.f);
        return 2.07f+1.12f*ramp(x,55.f,64.f)+.61f*ramp(x,133.f,142.f)
               -.54f*ramp(x,71.f,78.f)*(1.f-ramp(x,79.f,85.f));
    }

    // Resolve from the previous side when entering an obstacle. If a player
    // stops crouching or lands inside it, use the nearest free face instead.
    // A walking bypass with at least 1.5 m of clearance exists on either side.
    inline void clamp(float& x, float& y, float feetHeight, float crouch, float oldX)
    {
        if (!std::isfinite(oldX)) oldX = Start;
        x = std::clamp(std::isfinite(x) ? x : oldX,Finish,End);
        if (!std::isfinite(y)) y = center(x);
        auto barrier = [&](float at, float depth, float lateral)
        {
            if (std::abs(y-center(at)) >= lateral) return;
            if (oldX >= at+depth && x < at+depth) x = at+depth;
            else if (oldX <= at-depth && x > at-depth) x = at-depth;
            else if (x > at-depth && x < at+depth) x = x < at ? at-depth : at+depth;
        };
        if (!(feetHeight >= CartHeight)) barrier(JumpX,.56f,CartHalfWidth);
        const float head = feetHeight+1.74f-.57f*std::clamp(crouch,0.f,1.f);
        if (!(head <= LogClearance)) barrier(DuckX,.59f,LogHalfWidth);
        y = std::clamp(y,center(x)-width(x),center(x)+width(x));
    }
}
