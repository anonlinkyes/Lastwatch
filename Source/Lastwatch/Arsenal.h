#pragma once

#include "Resonance.h"
#include <algorithm>
#include <cmath>

// Stable IDs are shared with geometry, menus and saved loadout bits. All
// damage, crafting, accuracy and reach decisions run on the authority.
namespace Watch::Arsenal
{
    enum class Family : int { Rifle, Pistol, Shotgun, SMG, Melee };
    inline constexpr int Count = 16, Starter = (1 << 0) | (1 << 12);
    inline constexpr int All = (1 << Count)-1, MaxMagazine = 30;
    inline constexpr float MaxDelay = 1.25f, MaxReload = 3.f;

    struct Weapon
    {
        const char* name;
        const char* perk;
        Family family;
        int element;            // 0 plain, 1 fire, 2 frost, 3 thunder
        int cost, relics, rank; // charges, recovered party relics, personal rank
        int energy;             // per enchanted trigger or swing
        int magazine;           // 0 only for melee, otherwise 1..30
        float damage;           // total HP for a trigger pull, or per melee victim
        float delay, reload;    // seconds, including the whole melee swing
        float kick, raise;      // recoil multiplier and ADS duration in seconds
        float range, noise;     // effective distance and hearing radius in metres
        int pellets = 1;
        float spread = 0;       // half-angle in degrees for buckshot or melee
        int targets = 1;        // maximum distinct enemies in one melee swing
    };
    using Stats = Weapon;

    inline constexpr Weapon Roster[Count] = {
        // The old repeater preserves both original chamberings. Changing to
        // a marksman's rifle or a coil salvaged from the line costs cadence.
        {"Mercy Repeater","Fast follow-ups and a twelve-round box. Takes all four rounds.",
            Family::Rifle,0, 0,0,1, 0,12, 32,.155f,1.65f, 1,.216f, 70,37},
        {"Saltglass","A cold lens off a salvage boat. Five heavy shots slow distant targets.",
            Family::Rifle,2, 5,1,1, 8,5, 67,.52f,2.25f, 1.48f,.276f, 76,39},
        {"Rail Lance","The station coil carries a hit across a group. Listen for the report.",
            Family::Rifle,3, 6,2,2, 11,9, 40,.29f,2.05f, 1.19f,.244f, 60,47},

        // Low report and fast handling for searching a village on foot.
        {"Bellman's Pistol","A quiet sidearm for slipping past the next patrol.",
            Family::Pistol,0, 2,0,1, 0,11, 27,.20f,1.08f, .59f,.136f, 33,15},
        {"Hearthbrand","The bakery's pilot flame fits a pistol. Let a hit burn while you move.",
            Family::Pistol,1, 3,0,1, 5,7, 33,.29f,1.24f, .74f,.145f, 30,21},
        {"Icehouse","Six deep bites of frost from the fishers' old cold store.",
            Family::Pistol,2, 4,1,2, 7,6, 51,.38f,1.64f, .99f,.18f, 38,24},

        // Seven pellets share the trigger budget. A narrow pattern keeps
        // more of the load on a single enemy at distance.
        {"Coach Gun","Two quick shots. Devastating up close, wide at the end of the road.",
            Family::Shotgun,0, 3,0,1, 0,2, 119,.42f,1.46f, 1.65f,.222f, 20,42, 7,6.6f},
        {"Kiln Mouth","Five loads of hot cinders. Sweep a lane to set several foes alight.",
            Family::Shotgun,1, 5,1,1, 10,5, 84,.58f,2.35f, 1.38f,.235f, 23,38, 7,5.3f},
        {"Storm Bell","Three tight loads ring the tower bell through a packed gate.",
            Family::Shotgun,3, 7,3,2, 15,3, 91,.62f,2.48f, 1.8f,.257f, 28,49, 7,3.5f},

        // A fast mechanism drains a reservoir much sooner than a sidearm.
        {"Stitcher","Thirty light rounds. Hold the road while a friend reloads.",
            Family::SMG,0, 3,0,1, 0,30, 14,.074f,1.88f, .43f,.17f, 27,28},
        {"Sleet","Scatter cold across a rush. Each shot draws only two energy.",
            Family::SMG,2, 4,0,2, 2,24, 11,.066f,1.66f, .38f,.158f, 24,25},
        {"Firefly","A pocket furnace. Stronger bursts, fewer rounds before reloading.",
            Family::SMG,1, 5,2,2, 3,20, 18,.11f,1.8f, .56f,.174f, 31,32},

        // A short tool can sweep a crowd. A long haft gives a safer,
        // narrower thrust. No magazine, reload, optic or barrel.
        {"Wood Axe","Quiet and always ready. A short swing catches two invaders.",
            Family::Melee,0, 0,0,1, 0,0, 76,.64f,0, 0,0, 2.f,4, 1,38,2},
        {"Cinder Saber","A smith's hot edge. Cut across three attackers and leave them burning.",
            Family::Melee,1, 4,0,1, 7,0, 45,.41f,0, 0,0, 2.18f,6, 1,51,3},
        {"Rime Pike","Hold one enemy at the tip. A narrow thrust reaches past a warden's grasp.",
            Family::Melee,2, 4,1,1, 8,0, 102,.92f,0, 0,0, 3.5f,5, 1,13,1},
        {"Toll Hammer","A bell clapper on an oak haft. Slow, loud, and charged with thunder.",
            Family::Melee,3, 6,2,3, 16,0, 110,1.17f,0, 0,0, 2.25f,17, 1,46,3}
    };

    inline constexpr bool valid(int id) { return id >= 0 && id < Count; }
    inline constexpr const Weapon& get(int id) { return Roster[valid(id) ? id : 0]; }
    inline constexpr bool melee(int id) { return valid(id) && get(id).family == Family::Melee; }
    inline constexpr bool validOwned(int owned)
    {
        return owned >= 0 && owned <= All && (owned & Starter) == Starter;
    }
    inline constexpr bool has(int owned, int id)
    {
        return valid(id) && validOwned(owned) && (owned & (1 << id)) != 0;
    }
    inline constexpr bool unlocked(int id, int rank, int recovered)
    {
        return valid(id) && rank >= get(id).rank && rank <= 255 &&
               recovered >= get(id).relics && recovered <= 3;
    }
    inline constexpr bool canCraft(int id, int owned, int charges, int rank, int recovered)
    {
        return validOwned(owned) && !has(owned,id) && unlocked(id,rank,recovered) &&
               charges >= get(id).cost;
    }
    inline bool craft(int id, int& owned, int& charges, int rank, int recovered)
    {
        if (!canCraft(id,owned,charges,rank,recovered)) return false;
        charges -= get(id).cost;
        owned |= 1 << id;
        return true;
    }

    inline constexpr const char* familyName(Family family)
    {
        switch (family)
        {
        case Family::Rifle: return "Rifle";
        case Family::Pistol: return "Pistol";
        case Family::Shotgun: return "Shotgun";
        case Family::SMG: return "SMG";
        case Family::Melee: return "Melee";
        }
        return "";
    }

    // No heap state. Derive values locally from the replicated loadout.
    // Mounts fit any gun. Only rifles have the two alternative chamberings.
    inline Stats stats(int id, int caliber = 0, int barrel = 0, int optic = 0,
                       int power = 0, int speed = 0)
    {
        Stats out = get(id);
        const bool original = !valid(id) || id == 0;
        if (out.family == Family::Rifle && caliber == 1)
        {
            out.damage *= .875f;
            out.delay = original ? .13f : out.delay*.84f;
            out.kick *= .83f;
        }
        const int strength = std::clamp(power,0,254), handling = std::clamp(speed,0,254);
        out.damage += strength*(original ? 4.f : out.damage*.095f);
        if (out.family == Family::Melee)
        {
            // First two lessons teach the full recovery. Further practice
            // approaches the old +30% ceiling without wasting later points.
            const float extra = float(std::max(0,handling-2));
            const float recovery = float(std::min(2,handling)) + 4.f*extra/(4.f+extra);
            out.delay /= 1.f + .05f*recovery;
            return out;
        }
        // A base cost for bringing the hand back, plus the mechanism's
        // share of the work. Practice only removes the recoverable time.
        const float limit = .36f + .39f*out.reload;
        out.reload -= (out.reload-limit)*float(handling)/(2.f+float(handling));
        if (barrel == 1 || barrel == 2)
        {
            const bool longer = barrel == 1;
            out.kick *= longer ? .81f : 1.18f;
            out.raise += longer ? .046f : -.043f;
            out.noise += longer ? -6.f : 7.f;
            out.spread *= longer ? .79f : 1.20f;
            if (!original) out.range *= longer ? 1.12f : .86f;
        }
        if (optic == 1) out.raise *= .9f;
        return out;
    }

    // Call once per trigger, after an explicitly loaded elemental round has
    // taken precedence. A dry enchantment never locks the physical attack.
    inline int imbue(int id, Resonance::State& magic)
    {
        const auto& weapon = get(id);
        return weapon.element && magic.spend(weapon.energy) ? weapon.element : 0;
    }

    // Central ray stays on the sights. Rotate six outer rays as a group per
    // shot. Start each ray from the original view, never the previous pellet.
    inline void pellet(const Stats& weapon, int shot, int index, float& yaw, float& pitch)
    {
        if (index <= 0 || index >= weapon.pellets) return;
        const float angle = (index-1)*1.047197551f + (shot%24)*.261799388f;
        yaw = std::remainder(yaw + weapon.spread*std::cos(angle),360.f);
        pitch = std::clamp(pitch + weapon.spread*std::sin(angle),-90.f,90.f);
    }

    inline bool inArc(const Stats& weapon, float yaw, float dx, float dy)
    {
        if (weapon.family != Family::Melee || !std::isfinite(yaw)) return false;
        constexpr float radians = .01745329252f;
        const float d2 = dx*dx + dy*dy;
        if (d2 > weapon.range*weapon.range) return false;
        const float forward = dx*std::cos(yaw*radians) + dy*std::sin(yaw*radians);
        return forward >= std::sqrt(d2)*std::cos(weapon.spread*radians);
    }

    // A swinging blade cannot reach over closed boards or through the
    // beacon. Test the segment, so an obstacle beyond the victim is ignored.
    inline bool blocked(float x, float y, float tx, float ty, const int (&gates)[3])
    {
        const float dx = tx-x, dy = ty-y, d2 = dx*dx+dy*dy;
        if (d2 <= .000001f) return false;
        const float along = std::clamp(-(x*dx+y*dy)/d2,0.f,1.f);
        const float bx = x+along*dx, by = y+along*dy;
        if (bx*bx+by*by < .64f*.64f) return true;
        if ((x < 10) == (tx < 10)) return false;
        const float crossing = y+(10.f-x)*dy/dx;
        for (int lane = 0; lane < 3; ++lane)
            if (gates[lane] > 0 && std::abs(crossing-(lane-1)*6.f) < 2.52f) return true;
        return false;
    }
}
