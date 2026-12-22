#pragma once

#include "WatchGame.h"

namespace Watch::Penny
{
    // Each of Will's pennies is a rubbing of a memory. One school can
    // answer at one gate per watch. The copper stays behind after it rings.
    enum School : int { Ward, Fire, Ice, Lightning, Blood };
    inline constexpr int Cost=2, Mend=12, Shock=18;
    inline constexpr float Heat=2.4f, Cold=3.5f, Circle=4.f, Reach=5.f, Return=18.f;
    inline constexpr int Count=Resonance::Schools, Radix=1+2*Count;
    inline constexpr int MaxPacked=Radix*Radix*Radix*32-1;
    static_assert(Count==5 && MaxPacked<=65535);

    struct Mark { const char* name; const char* effect; const char* clue; };
    inline constexpr Mark Marks[Count]={
        {"Ward","Stops one blow and mends 12 gate HP.",
            "Will presses his thumb over the crown. 'That side goes against the wood.'"},
        {"Fire","Burns one foe for 2.4 s (up to 46 HP). Waits out fire and frost.",
            "The boy warms the penny between his palms. The smell of hot ink comes back."},
        {"Ice","Chills foes within 4 m of the striker for 3.5 seconds. Spares burning foes.",
            "Ivo stamped a heel into the rim for Will. Frost fills the little print."},
        {"Lightning","Deals 18 damage each to the striker and up to two foes within 5 m.",
            "Will taps the penny twice. A third tap comes back from the nail."},
        {"Blood","Drains up to 18 HP for the weakest injured keeper within 5 m of the gate. Waits for one.",
            "A red thread holds this one. Will tied the knot the way his mother showed him."}
    };

    inline constexpr bool known(int family) { return family>=0 && family<Count; }
    inline constexpr int school(int code) { return code>0 && code<Radix ? (code-1)%Count:-1; }
    inline constexpr bool spent(int code) { return code>Count && code<Radix; }
    inline constexpr int coin(int family,bool used=false) { return known(family) ? 1+family+(used?Count:0) : 0; }
    inline constexpr bool validLane(int lane) { return lane>=0 && lane<3; }

    inline int laneOf(const Match& world,int family)
    {
        if(known(family))
            for(int lane=0;lane<3;++lane) if(school(world.pennies[lane])==family) return lane;
        return -1;
    }

    inline bool valid(const Match& world)
    {
        int schools=0;
        for(int lane=0;lane<3;++lane)
        {
            const int code=world.pennies[lane];
            if(!code) continue;
            const int family=school(code);
            if(!known(family) || !world.seed || world.epilogue || world.phase==Phase::Won ||
                (spent(code) ? world.phase==Phase::Day : !world.gates[lane]) ||
                (schools&(1<<family))) return false;
            schools|=1<<family;
        }
        return true;
    }

    // Relics and the well vote occupy five bits in the same two bytes as
    // three base-eleven gate states. Validate before multiplying any fields.
    inline int pack(const Match& world)
    {
        if(world.relics<0 || world.relics>7 || world.choice<0 || world.choice>3 || !valid(world)) return -1;
        const auto& gates=world.pennies;
        return world.relics+8*world.choice+32*(gates[0]+Radix*(gates[1]+Radix*gates[2]));
    }

    inline void unpack(Match& world,int raw)
    {
        world.relics=raw&7;
        world.choice=(raw>>3)&3;
        raw>>=5;
        for(int& code:world.pennies) { code=raw%Radix; raw/=Radix; }
    }

    // The request carries the lane as well as the school. A late command
    // cannot hang a coin on another gate or spend another keeper's charges.
    inline constexpr Action request(int lane,int family)
    {
        return validLane(lane) && known(family) ?
            Action(int(Action::PennyA)+lane*Count+family) : Action::Count;
    }

    enum class Status { Away, Placed, Taken, Train, Supply, Available };
    inline Status placement(const Match& world,int slot,int lane,int family)
    {
        if(!validLane(lane) || !known(family) || world.pennyGate(slot)!=lane) return Status::Away;
        if(world.pennies[lane]) return Status::Placed;
        if(laneOf(world,family)>=0) return Status::Taken;
        const auto& p=world.players[slot];
        if(p.practice.marks[family]!=SpellPractice::Needed) return Status::Train;
        return p.charges<Cost ? Status::Supply : Status::Available;
    }
}
