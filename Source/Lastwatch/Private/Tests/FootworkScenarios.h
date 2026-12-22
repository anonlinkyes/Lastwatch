#pragma once

#include "../../Footwork.h"
#include <cmath>

namespace LastwatchTests
{
    inline const char* FootworkGround()
    {
        using Motion = Watch::Footwork::State;
        float baselineX = 0, baselineY = 0;
        for (int hz : {20,30,60,120})
        {
            Motion motion;
            const float dt = 1.f/hz;
            float x = 0, y = 0;
            const auto advance = [&](float wx, float wy, float pace)
            {
                const auto d = motion.step(wx,wy,pace,true,dt);
                x += d.x; y += d.y;
                motion.resolve(d.x,d.y);
                return d;
            };
            if (advance(1,0,5.4f).x <= 0 || motion.speed() >= 5.4f)
                return "The first step must respond immediately without reaching full pace";
            for (int n=1; n<hz/2; ++n) advance(1,0,5.4f);
            if (std::abs(motion.speed()-5.4f) > .01f) return "Walk speed failed to settle";
            advance(1,0,8.5f);
            if (motion.speed() <= 5.4f || motion.speed() >= 8.5f)
                return "Switching to sprint must accelerate through intermediate speeds";
            for (int n=1; n<hz/2; ++n) advance(1,0,8.5f);
            if (std::abs(motion.speed()-8.5f) > .01f) return "Sprint speed failed to settle";
            const auto turn = advance(0,1,8.5f);
            if (turn.x <= 0 || turn.y <= 0 || motion.speed() >= 8.5f)
                return "A turn must carry momentum while lateral friction takes effect";
            for (int n=1; n<hz/2; ++n) advance(0,1,8.5f);
            if (advance(0,-1,5.4f).y <= 0) return "A reversal cannot instantly flip the velocity";
            for (int n=1; n<hz/2; ++n) advance(0,-1,5.4f);
            const float release = y;
            for (int n=0; n<hz/2; ++n) advance(0,0,5.4f);
            if (motion.speed() > .001f || release-y < .1f || release-y > .40f)
                return "Releasing a walking input should brake in a fraction of a metre";
            if (hz==20) { baselineX=x; baselineY=y; }
            else if (std::abs(x-baselineX) > .002f || std::abs(y-baselineY) > .002f)
                return "The same acceleration and braking path must match at different tick rates";
        }

        Motion wall;
        for (int n=0; n<1200; ++n) wall.step(1,1,8.5f,true,1.f/60.f);
        if (std::abs(wall.speed()-8.5f) > .01f)
            return "Sprinting diagonally must keep the same pace without a stamina limit";
        const auto diagonal = wall.step(1,1,8.5f,true,1.f/60.f);
        wall.resolve(0,diagonal.y);
        const auto slide = wall.step(0,1,5.4f,true,1.f/60.f);
        if (std::abs(slide.x)>.0001f || slide.y<.08f) return "A wall should preserve the sliding axis";
        for (int n=0; n<60; ++n)
        {
            wall.step(1,0,8.5f,true,1.f/60.f);
            wall.resolve(0,0);
        }
        if (wall.speed()>.01f || wall.step(1,0,8.5f,true,1.f/60.f).x>.012f)
            return "Leaning on a wall must not store a burst of forward speed";
        return nullptr;
    }

    inline const char* FootworkAir()
    {
        for (int hz : {20,30,60,120})
        {
            Watch::Footwork::State motion;
            const float dt = 1.f/hz;
            for (int n=0; n<hz; ++n) motion.step(1,0,8.5f,true,dt);
            float glide = 0;
            for (int n=0; n<hz/2; ++n) glide += motion.step(0,0,5.4f,false,dt).x;
            if (glide<4.09f || glide>4.12f || motion.speed()>=8.5f)
                return "A jump with released movement should coast with light drag";
            for (int n=0; n<hz/5; ++n)
            {
                const auto d = motion.step(0,1,8.5f,false,dt);
                if (d.y<=0 || d.x<d.y || motion.speed()>8.5f)
                    return "Air steering must bend the trajectory without instant redirection";
            }
            for (int n=0; n<hz/2; ++n) motion.step(0,0,5.4f,true,dt);
            if (motion.speed()>.001f) return "Landing must restore ground friction";
            const auto start = motion.step(1,0,8.5f,false,dt);
            if (start.x<=0 || motion.speed() > 6.51f*dt)
                return "A standing jump must not grant grounded sprint acceleration";
        }
        return nullptr;
    }
}
