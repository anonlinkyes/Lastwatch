#pragma once

#include <string>

namespace Watch::Oilskin
{
    // The coat hangs from the inside of the plank fence at gate A. Its
    // anatomy is the planted stance of a Drowned, with no live actor.
    inline constexpr float X=8.20f, Y=-11.45f, Yaw=90.f, BladeY=-9.80f, LineY=-2.45f;
    inline constexpr int Kind=1;
    inline constexpr float Duration=2.6f;
    enum class Zone : int { None, Body, Head, Shoulder, Leg, Blade, Spell };

    // The existing notice byte identifies the contact and pellet count.
    // Just two more bytes carry the server's direct result in tenths of HP.
    inline constexpr int First=94, Last=127;
    inline constexpr int Blade=First, Spell=First+1, Single=First+2, Spread=Single+4;
    // Seven Coach Gun pellets, all at 2x, maximum power of 254.
    inline constexpr int MaxTenths=59809;
    inline constexpr bool tagged(int notice) { return notice>=First && notice<=Last; }
    inline constexpr Zone zone(int notice)
    {
        if(!tagged(notice)) return Zone::None;
        if(notice==Blade) return Zone::Blade;
        if(notice==Spell) return Zone::Spell;
        return Zone(int(Zone::Body)+(notice-Single)%4);
    }
    inline constexpr int pellets(int notice)
    {
        return tagged(notice) && notice>=Spread ? 1+(notice-Spread)/4 : 0;
    }
    inline constexpr int shot(bool shoulder,bool head,bool leg,int grouped)
    {
        // Long gun groups report their strongest contact, while the total
        // damage retains the separate multiplier of each connecting pellet.
        return Single+4*grouped+(shoulder ? 2 : head ? 1 : leg ? 3 : 0);
    }
    static_assert(shot(false,false,true,7)==Last);

    inline std::string describe(int notice,int tenths)
    {
        if(!tagged(notice) || tenths<=0 || tenths>MaxTenths) return {};
        const int hits=pellets(notice);
        std::string line="Bram's practice coat   /   "+std::to_string(tenths/10)+"."+
            std::to_string(tenths%10)+" direct   /   ";
        if(hits) line+=std::to_string(hits)+" of 7 pellets   /   ";
        switch(zone(notice))
        {
        case Zone::Head: return line+(hits ? "1.5x on a pellet" : "Head hit, 1.5x");
        case Zone::Shoulder: return line+(hits ? "2x on a pellet" : "Double impact");
        case Zone::Leg: return line+"Leg hits slow pursuit";
        case Zone::Blade: return line+"In reach";
        case Zone::Spell: return line+"Spell impact";
        default: return line+"Standard impact";
        }
    }
}
