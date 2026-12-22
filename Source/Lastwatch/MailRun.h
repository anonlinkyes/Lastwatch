#pragma once

#include "LandscapeRegions.h"
#include "Road.h"
#include "Valley.h"
#include <cmath>

// The Last Pickup. Only the step is shared state. The seed already carried
// by the town determines the three places where the old post stopped.
namespace Watch::MailRun
{
    enum Step : int { Closed, Offered, First, Second, Pouch, Return, Delivered };

    inline constexpr float Reach=2.35f;
    inline constexpr Wild::Point Post{31.60f,-2.62f};
    inline constexpr float Stops[3][2]={{61.f,76.f},{99.f,107.f},{122.f,134.5f}};

    inline constexpr Wild::Point spot(unsigned seed,int step)
    {
        if(step==Delivered) return {0,0};
        if(step<First || step>Pouch) return Post;
        // Each pair of stopping places is clear of the old road lamps,
        // timber crossing, cart, fallen pine and the traveller's satchel.
        // Take high bits after mixing to vary the route within one biome.
        const unsigned route=(seed*0x9e3779b9u)>>28u;
        const float x=Stops[step-First][(route>>(step-First))&1u];
        const float side=((route&8u)!=0u)!=(step==Second) ? 1.f:-1.f;
        return {x,Road::center(x)+side*(Road::width(x)+.60f)};
    }

    inline bool nearStep(unsigned seed,int step,float x,float y)
    {
        if(!seed || step<Offered || step>Return || !std::isfinite(x) || !std::isfinite(y)) return false;
        const auto p=spot(seed,step);
        const float dx=p.x-x, dy=p.y-y;
        return dx*dx+dy*dy<=Reach*Reach;
    }

    // Face across the road, turned a little towards the uphill traveller.
    // A fixed heading would hide the letter slots on the tighter bends.
    inline float yaw(unsigned seed,int step)
    {
        if(step==Delivered) return 0.f;
        if(step<First || step>Pouch) return 122.f;
        const auto p=spot(seed,step);
        const float s=p.y>Road::center(p.x) ? 1.f:-1.f;
        const float slope=Road::center(p.x+.5f)-Road::center(p.x-.5f)+
            s*(Road::width(p.x+.5f)-Road::width(p.x-.5f));
        return std::atan(slope)*57.29577951f-s*100.f;
    }

    inline constexpr const char* prompt(int step)
    {
        switch(step)
        {
        case Offered: return "E   The Last Pickup  /  take June's round";
        case First:   return "E   Read the child's letter";
        case Second:  return "E   Unwind the second letter";
        case Pouch:   return "E   Take June's posthorn";
        case Return:  return "E   Finish the round  /  sound the horn";
        default:      return "";
        }
    }

    // Left and right are as seen walking out of Mercy. Once carrying
    // the pouch the player is facing the opposite way on the same road.
    inline constexpr const char* hint(unsigned seed,int step)
    {
        const auto p=spot(seed,step);
        const bool right=p.y>Road::center(p.x);
        switch(step)
        {
        case Offered: return "The Last Pickup  /  red box at the stripes";
        case First:
            switch(Regions::biome(seed))
            {
            case Regions::Boreal: return right ? "Snowbound mail tin on the right":"Snowbound mail tin on the left";
            case Regions::Desert: return right ? "Clay mail jar on the right":"Clay mail jar on the left";
            case Regions::Island: return right ? "Mail float on the right":"Mail float on the left";
            default:              return right ? "Oak leaf mail tin on the right":"Oak leaf mail tin on the left";
            }
        case Second:    return right ? "Wire reel on the right, past the log":"Wire reel on the left, past the log";
        case Pouch:     return right ? "June's pouch on the right, past the cart":"June's pouch on the left, past the cart";
        case Return:    return "Back to Mercy  /  red box at the stripes";
        case Delivered: return "June's posthorn is on the beacon";
        default:        return "";
        }
    }

    // A notice describes the action just taken, keyed by the resulting
    // step. The adult's reply completes the two notes. Her child cannot.
    inline constexpr const char* discovery(unsigned seed,int afterStep)
    {
        switch(afterStep)
        {
        case Offered: return "Mira found a note in the red postbox. June used to walk that road looking for her daughter.";
        case First: return "June's note. 'My girl could whistle the two notes of my posthorn before she could say my name.'";
        case Second:
            switch(Regions::biome(seed))
            {
            case Regions::Boreal: return "Frozen in the tin, a letter from Orra. 'Mum, I lost a tooth. Only the first note comes out. Will you know me?'";
            case Regions::Desert: return "Sealed in the jar, a letter from Orra. 'Mum, I lost a tooth. Only the first note comes out. Will you know me?'";
            case Regions::Island: return "Tied to the float, a letter from Orra. 'Mum, I lost a tooth. Only the first note comes out. Will you know me?'";
            default: return "Under an oak leaf, a letter from Orra. 'Mum, I lost a tooth. Only the first note comes out. Will you know me?'";
            }
        case Pouch: return "Same hand, nearly twenty years later. 'Mum, my little girl's lost hers now. Will you teach her our call?'";
        case Return: return "Every day June wrote 'No answer.' Her horn is wrapped in a sketch of Mercy's beacon. 'Try here next.'";
        case Delivered: return "Two notes from Mercy. A woman whistles both back. A child tries too, missing the same note her mother did.";
        default: return "";
        }
    }
}
