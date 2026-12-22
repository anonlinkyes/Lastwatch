#pragma once
#if WITH_DEV_AUTOMATION_TESTS
#include "WatchGame.h"

namespace Watch::HouseViews
{
    // One street view and one closer, opposite-angle lantern view per lot.
    // All camera positions are inside player bounds on the supervised map.
    inline void stage(Match& M,int Case,float& Yaw,float& Pitch)
    {
        struct Angle { float X,Y,Facing,Look; };
        static constexpr Angle Views[]={
            {-4.71f,-5.21f,-179.f,8.f}, {-5.86f,-2.95f,-167.f,3.f},
            {-4.93f, 5.73f,-165.f,6.f}, {-5.84f, 4.83f, 166.f,3.f},
            {13.79f,-9.58f,-114.f,7.f}, {10.12f,-10.89f,-74.f,4.f},
            {20.13f,-9.12f,-71.f, 8.f}, {22.28f,-10.92f,-108.f,5.f},
            { 4.75f, 9.86f,109.f, 8.f}, { 3.47f,10.84f,  83.f,2.f},
            {23.18f, 9.14f,100.f, 7.f}, {22.83f,10.81f,  79.f,3.f},
            { 1.54f,-9.47f,-72.f, 4.f}, { 3.61f,-10.78f,-104.f,2.f},
            {13.27f, 9.79f,107.f, 3.f}, {13.32f,10.29f, 114.f,3.f}
        };
        if(Case<0 || Case>=16) return;
        const auto& View=Views[Case];
        M.players[0].x=View.X;
        M.players[0].y=View.Y;
        Yaw=View.Facing;
        Pitch=View.Look;
        M.clock=17.f;
        if(Case&1)
        {
            M.phase=Phase::Night;
            M.nightLeft=23.f;
            M.twilight=1.f;
        }
    }
}
#endif
