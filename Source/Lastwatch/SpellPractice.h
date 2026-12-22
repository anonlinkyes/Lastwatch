#pragma once

#include "Resonance.h"
#include <algorithm>

namespace Watch::SpellPractice
{
    // A watchkeeper learns a school by helping, not by emptying a pool
    // against a wall. The next useful weapon contact can carry ONE effect.
    constexpr int Needed=3;
    constexpr int MarkMask=(1<<(2*Resonance::Schools))-1;
    constexpr int Restore=14, ArcHit=18;
    constexpr float Reach=5.f, FlameDuration=1.6f, IceDuration=3.5f, Drain=8.f;

    struct Description { const char* name; const char* note; const char* spent; };
    constexpr Description Ledger[Resonance::Schools]={
        {"Lamplighter","Block a hit on three ward casts. Your next weapon hit restores 14 light.",
         "Lamplighter   /   Your weapon returned light."},
        {"Kindling","Land three fire spells. Your next weapon hit ignites a nearby dry foe.",
         "Kindling   /   The spark caught."},
        {"Deep frost","Land three ice spells. Your next weapon hit chills a foe for 3.5 seconds.",
         "Deep frost   /   The ice has slowed a pursuer."},
        {"Live wire","Land three lightning spells. Your next weapon hit arcs for 18 damage to a second foe.",
         "Live wire   /   The current found another target."},
        {"Blood return","Land three blood spells. Your next weapon hit restores up to 8 health.",
         "Blood return   /   Your weapon drew back health."}
    };

    struct Record
    {
        int marks[Resonance::Schools]={};
        int ready=-1;
        bool countedWard=false; // server only, reset by the next ward
        bool valid() const
        {
            for(int m:marks) if(m<0 || m>Needed) return false;
            return ready==-1 || (ready>=0 && ready<Resonance::Schools && marks[ready]==Needed);
        }
        int packed() const
        {
            int result=0;
            for(int i=0;i<Resonance::Schools;++i) result|=marks[i]<<(2*i);
            return result;
        }
        bool unpack(int value)
        {
            if(value<0 || value>MarkMask) return false;
            for(int i=0;i<Resonance::Schools;++i) marks[i]=(value>>(i*2))&3;
            return valid();
        }
        void confirm(int school)
        {
            if(school<0 || school>=Resonance::Schools || (school==0 && countedWard)) return;
            if(school==0) countedWard=true;
            marks[school]=std::min(Needed,marks[school]+1);
            // A successful trained cast replaces the previous charge. Misses keep it.
            if(marks[school]==Needed) ready=school;
        }
    };

    inline bool eligible(int school,bool primary,float burn,float chill)
    {
        if(school==1) return burn<=0 && chill<=0;
        if(school==2) return burn<=0 && chill<IceDuration-.05f;
        return school==3 && !primary;
    }
}
