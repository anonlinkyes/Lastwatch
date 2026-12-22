#pragma once

#if WITH_DEV_AUTOMATION_TESTS
#include "WatchRoster.h"

// This is a presentation fixture for the unattended standalone gallery.
// It uses only a private Match and does not create a multiplayer session.
namespace Watch::Roster::Gallery
{
    constexpr int32 First=130;
    constexpr int32 Count=6;
    inline bool contains(int32 Id) { return Id>=First && Id<First+Count; }
    inline bool sight(int32 Id) { return Id==First+4; }
    inline bool menu(int32 Id) { return Id==First+1 || Id==First+5; }
    inline const TCHAR* caption(int32 Id)
    {
        static const TCHAR* Names[]={TEXT("Pair"),TEXT("Voting"),TEXT("Wounded"),
            TEXT("Returning"),TEXT("Aiming"),TEXT("Night-Roster")};
        static_assert(UE_ARRAY_COUNT(Names)==Count);
        return contains(Id) ? Names[Id-First] : TEXT("Unknown");
    }

    inline void prepare(Match& M,int32 Id)
    {
        const bool Night=Id>=First+2;
        M.phase=Night ? Phase::Night : Phase::Day;
        M.day=Night ? 3:1;
        M.nightLeft=Night ? 7.84f:0.f;
        M.twilight=Night ? 1.f:0.f;
        M.clock=Night ? 149.f:24.f;
        M.core=Night ? 47.f:100.f;
        M.gates[0]=84;
        M.gates[2]=55;
        auto& Local=M.players[0];
        Local.x=2.38f;
        Local.y=0;
        Local.aiming=sight(Id);
        Local.charges=4;
        Local.talked=M.day;
        Local.spell=2;
        if (Night) { M.relics=3; Local.practice.marks[2]=3; Local.practice.ready=2; }
        constexpr float Positions[][3]={
            { 5.8f,-1.9f,144.f},{ 7.1f, 2.3f,  2.f},{15.2f,-5.9f, -9.f},
            {-4.1f, 1.2f,  3.f},{24.3f, 5.7f,  8.f},{-2.8f,-5.2f,-21.f},
            { 3.1f, 4.4f, 79.f},{ 6.4f,-6.4f, -2.f},{18.2f, 4.6f,112.f}
        };
        static_assert(UE_ARRAY_COUNT(Positions)==PlayerCount-1);
        for (int32 I=1; I<(Id==First ? 2:PlayerCount); ++I)
        {
            M.join(I);
            auto& P=M.players[I];
            const auto& Pose=Positions[I-1];
            P.x=Pose[0]; P.y=Pose[1]; P.yaw=Pose[2];
            P.ready=!Night && I%2!=0;
            if (Night && I==1) P.magic.ward=1.8f;
            if (Night && I==2) P.hp=59;
            if (Night && I==4) { P.hp=68; P.hurt=.26f; }
            if (Night && I==5) P.hp=23;
            if ((Id==First+3 || Id==First+5) && I==9) { P.hp=0; P.down=3.8f; }
        }
    }
}
#endif
