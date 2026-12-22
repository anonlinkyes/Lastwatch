#pragma once

#include <algorithm>
#include <cmath>

// Orran heat, cold and charge travel through the same connection as the
// village well. The watch can spend that power on a weapon, a spell or cover.
// Simulation only. The match owns target selection, damage credit and VFX.
namespace Watch::Resonance
{
    // Element numbers coincide with the four existing ammunition slots.
    inline constexpr int SpellCount = 10, EnergyCap = 100;
    inline constexpr float MaxCooldown = 6.f, MaxWard = 5.f;

    struct Spell
    {
        const char* name;
        const char* perk;
        int element;                // 0 ward, 1 fire, 2 frost, 3 thunder, 4 blood
        int cost, rank, relics;     // energy, minimum watch rank, party relic count
        float damage, range;        // HP before bonuses, metres
        float cooldown, ward;       // seconds, common cooldown across all spells
    };

    inline constexpr Spell Spells[SpellCount] = {
        {"Lamplight", "Halve hits on you and allies within the light.",
            0,30,1,0, 0,0, 5.f,2.8f},
        {"Coal spark", "Light a target for three seconds. Ice turns to scalding steam.",
            1,22,1,0, 40,35, 1.25f,0},
        {"Rime needle", "Slow a pursuer. Sudden cold fractures a burning target.",
            2,17,1,0, 34,42, 1.45f,0},
        {"Signal arc", "Chain a discharge through foes within 7.5 m of the hit.",
            3,29,1,0, 38,31, 2.1f,0},
        {"Station shelter", "Hold a ward four seconds, or five with a shared spring.",
            0,44,2,1, 0,0, MaxCooldown,4.f},
        {"Kiln breath", "Burst on impact. The hotter blast costs some reach.",
            1,32,2,0, 56,26, 1.8f,0},
        {"Winter signal", "Chill one foe and scatter ice shards within 4 m.",
            2,28,3,1, 46,38, 2.2f,0},
        {"Rolling thunder", "Bridge a 10 m gap between invaders with a heavier arc.",
            3,41,3,2, 57,34, 3.f,0},
        {"Red thread", "Risk 6 HP. A hit draws back up to 18 HP through the bond.",
            4,24,1,0, 39,24, 2.4f,0},
        {"Blood oath", "Risk 10 HP. Draw up to 30 HP and share half with allies within 5 m.",
            4,36,3,2, 61,28, 3.6f,0}
    };

    inline constexpr bool validSpell(int id) { return id >= 0 && id < SpellCount; }
    inline constexpr const Spell& spell(int id) { return Spells[validSpell(id) ? id : 0]; }

    inline constexpr int Schools=5;
    inline constexpr int atPage(int school,int tier)
    {
        if(school<0 || school>=Schools || tier<0 || tier>1) return -1;
        return school==4 ? 8+tier : school+tier*4;
    }
    inline constexpr int bloodPrice(int id) { return id==8?6:id==9?10:0; }
    inline constexpr float strength(int rank,int recovered,int choice);
    inline constexpr bool unlocked(int id, int rank, int recovered)
    {
        return validSpell(id) && rank >= spell(id).rank && rank <= 255 &&
               recovered >= spell(id).relics && recovered <= 3;
    }

    // Optional one-key casting. Explicit spell IDs still allow a cheaper
    // version after mastery. Invalid elements are never coerced into a cast.
    inline constexpr int bestSpell(int element, int rank, int recovered)
    {
        if (element < 0 || element > 3 || !unlocked(element,rank,recovered)) return -1;
        return unlocked(element+4,rank,recovered) ? element+4 : element;
    }

    struct Passive
    {
        float regen;                 // energy per second
        float power;                 // spell damage multiplier
        float radius;                // ward coverage in metres
        const char* perk;
    };

    // Each recovered instrument stabilizes the transfer. The well decision
    // changes how Mercy uses that connection for the remaining nights.
    inline constexpr Passive passive(int recovered, int choice)
    {
        const int relics = std::clamp(recovered,0,3);
        const float rate = 2.f + .75f*relics;
        const float power = 1.f + .06f*relics;
        switch (choice)
        {
        case 1: return {rate,power,6.f,"Shared spring. Wards reach 6 m and last one second longer."};
        case 2: return {rate+2.f,power,3.f,"Reserve. The village pump restores 2 extra energy per second."};
        case 3: return {rate,power*1.22f,1.5f,"Forced labor. Spells hit 22% harder. Wards reach only 1.5 m."};
        default: return {rate,power,3.f,"Each relic adds 6% spell power and 0.75 energy per second."};
        }
    }

    inline constexpr float strength(int rank,int recovered,int choice)
    {
        return (1.f+.03f*std::clamp(rank-1,0,5))*passive(recovered,choice).power;
    }

    struct Cast
    {
        bool ok = false;
        int element = 0, id = -1;
        float damage = 0, range = 0;
    };

    struct State
    {
        // Snapshot fields. The sub-point accumulator is server-only.
        int energy = EnergyCap;              // 0..100
        float cooldown = 0, ward = 0;         // 0..6 s, 0..5 s
        double recharge = 0;

        bool valid() const
        {
            return energy >= 0 && energy <= EnergyCap && cooldown >= 0 && cooldown <= MaxCooldown &&
                   ward >= 0 && ward <= MaxWard && recharge >= 0 && recharge < 1.;
        }

        bool spend(int cost)
        {
            if (cost <= 0 || cost > energy) return false;
            energy -= cost;
            return true;
        }

        void gain(int amount)
        {
            if (amount <= 0) return;
            energy += std::min(EnergyCap-energy,amount);
            if (energy == EnergyCap) recharge = 0;
        }

        void tick(float dt, int recovered, int choice, float bonus=0.f)
        {
            if (!std::isfinite(dt) || dt <= 0) return;
            cooldown = std::max(0.f,cooldown-dt);
            ward = std::max(0.f,ward-dt);
            if (energy >= EnergyCap) { recharge = 0; return; }
            // Even the slowest rate fills an empty pool in 50 seconds.
            recharge += double(std::min(dt,50.f))*(passive(recovered,choice).regen+std::clamp(bonus,0.f,1.f));
            const int whole = int(recharge);
            recharge -= whole;
            gain(whole);
        }

        // Call once at confirmed death, including a delayed fire kill. A
        // pellet, splash or hit by itself never provides a refund.
        void reward(int kind)
        {
            if (kind >= 0 && kind <= 2) gain(kind == 2 ? 14 : kind == 1 ? 6 : 3);
        }

        Cast cast(int id, int rank, int recovered, int choice)
        {
            if (cooldown > 0 || choice < 0 || choice > 3 || !unlocked(id,rank,recovered)) return {};
            const auto& art = spell(id);
            if (!spend(art.cost)) return {};
            cooldown = art.cooldown;
            if (art.element == 0) ward = art.ward + (choice == 1 ? 1.f : 0.f);
            return {true,art.element,id,art.damage*strength(rank,recovered,choice),art.range};
        }

        // Query from the caster to the protected point. For overlapping
        // wards take the minimum of the results against the original damage.
        float protect(float incoming, float distanceM, int choice) const
        {
            return ward > 0 && distanceM >= 0 && distanceM <= passive(0,choice).radius
                ? incoming*.5f : incoming;
        }
    };

    enum Reaction : int { None, Steam, Fracture, Flashover, Conduction };
    inline constexpr const char* reaction(int combo)
    {
        switch (combo)
        {
        case Steam: return "Steam burst";
        case Fracture: return "Thermal fracture";
        case Flashover: return "Flashover";
        case Conduction: return "Ice conduction";
        default: return "";
        }
    }

    struct Hit
    {
        float damage = 0;             // direct HP before location multiplier
        float splash = 0, radius = 0; // HP per nearby enemy, metres
        int combo = None;
    };

    // Resolve one hit per victim, after grouping pellets. Splash never
    // recurses. Opposite elements consume a prior condition only once.
    inline Hit impact(int element, float base, float& burn, float& chill, bool spellHit = false)
    {
        if (element < 0 || element > 3 || !std::isfinite(base) || base <= 0) return {};
        Hit result{base};
        if (element == 1)
        {
            if (chill > 0)
            {
                chill = 0;
                result = {base*1.2f,base*.55f,3.f,Steam};
            }
            burn = 3.f;
        }
        else if (element == 2)
        {
            if (burn > 0)
            {
                burn = 0;
                result = {base*1.65f,0,0,Fracture};
            }
            chill = 3.5f;
        }
        else if (element == 3)
        {
            result = {base,base*.8f,7.5f,None};
            if (burn > 0)
            {
                burn = 0;
                result = {base*1.45f,base,7.5f,Flashover};
            }
            else if (chill > 0)
            {
                chill = 0;
                result = {base*1.15f,base*.9f,9.f,Conduction};
            }
        }
        if (spellHit && result.combo != None) result.damage += base*.15f;
        return result;
    }

    inline Hit impact(const Cast& cast, float& burn, float& chill)
    {
        if (!cast.ok || cast.element == 0) return {};
        if (cast.element==4) return Hit{cast.damage};
        Hit hit = impact(cast.element,cast.damage,burn,chill,true);
        switch (cast.id)
        {
        case 5:
            hit.splash += cast.damage*.45f;
            hit.radius = 3.5f;
            break;
        case 6:
            hit.splash = cast.damage*.55f;
            hit.radius = 4.f;
            break;
        case 7:
            hit.splash += cast.damage*.15f;
            hit.radius = 10.f;
            break;
        }
        return hit;
    }
}
