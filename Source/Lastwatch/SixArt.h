#pragma once
#include "WatchGame.h"
#include "Mercy.h"
#include "ArtTypes.h"
#include <cmath>

namespace Watch::Six
{
    inline constexpr int Lamps=5, Motes=6, Parts=7;
    inline constexpr float Cycle=10.4f;
    inline constexpr float Steps[Lamps]={.2f,.83f,1.46f,3.17f,3.8f};
    inline constexpr float Lights[Lamps]={-8.35f,-5.5f,-2.65f,3.60f,6.45f};
    // A train of five lamp pulls travels out along the carriage. The first
    // three are followed by a gap, then the reply. Leave the lamps on long
    // enough for the player to actually count them.
    inline float pulse(float clock,int lamp)
    {
        if(lamp<0 || lamp>=Lamps || !(clock>=0.f) || !std::isfinite(clock)) return 0;
        const float phase=std::fmod(clock,Cycle);
        const float rise=(phase-Steps[lamp])*3.75f;
        const float fall=(8.34f+.19f*lamp-phase)*.89f;
        const float a=rise<fall ? rise:fall;
        return a<=0.f ? 0.f : a>=1.f ? 1.f : a*a*(3.f-2.f*a);
    }
    void coach(Brush& b);
    void signal(Brush& b);
    void pollen(Brush& b);

    // The bell echoes for the keeper who put all four memories together.
    inline bool visible(const Match& State,int Slot)
    {
        return State.seed && !State.wayline && Slot>=0 && Slot<PlayerCount
            && State.players[Slot].active && State.players[Slot].memories==Mercy::All;
    }
}
