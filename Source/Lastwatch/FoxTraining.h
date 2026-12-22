#pragma once

#include "WatchGame.h"
#include <algorithm>
#include <cmath>

// The two learned levels and the unspent points are already in the world
// snapshot. All perks, including the two possible final ranks, derive from
// those values. Passing the bond to another watcher cannot reroll a path.
namespace Watch::FoxTraining
{
    inline constexpr int TierCap = 2, RankCap = 3;
    inline constexpr float NoseRange = 10.f; // metres

    struct Skills
    {
        int rank = 0;             // learned points, 0 through 3
        int beacon = 0, gate = 0; // incoming hit reduction in HP
        int charges = 0;          // elemental rounds for the owner at dusk
        int refund = 0, energy = 0; // per direct, lethal weak-point shot
        float delay = 0;          // seconds of chill after biting a gate
        float chill = 0;          // seconds of chill when the bell rings
        bool trail = false;       // nearby pump relics, by day
    };

    inline constexpr bool valid(const Fox& fox)
    {
        return fox.owner >= -1 && fox.owner < PlayerCount &&
               fox.guard >= 0 && fox.guard <= TierCap && fox.scout >= 0 && fox.scout <= TierCap &&
               fox.points >= 0 && fox.points <= RankCap && fox.guard+fox.scout+fox.points <= RankCap;
    }

    inline constexpr Skills skills(const Fox& fox)
    {
        Skills result;
        if (!valid(fox)) return result;
        result.rank = fox.guard+fox.scout;
        if (fox.owner < 0) return result; // remember training, suspend all benefits
        result.beacon = 3*fox.guard;
        result.gate = fox.guard == 2 ? 2 : 0;
        result.charges = 4*fox.scout;
        result.refund = fox.scout == 2 ? 1 : 0;
        result.trail = fox.guard > 0 && fox.scout > 0;
        if (result.rank == RankCap)
        {
            if (fox.guard == 2) result.delay = .5f;
            else result.energy = 8;
        }
        if (fox.bell && result.rank > 0) result.chill = 2.f;
        return result;
    }

    // The match checks phase, connection and health before calling spend.
    // A branch learned twice leaves the final point for the other skill.
    inline constexpr bool canSpend(const Fox& fox, int slot, bool guard)
    {
        return valid(fox) && slot >= 0 && fox.owner == slot && fox.points > 0 &&
               (guard ? fox.guard : fox.scout) < TierCap;
    }

    inline bool spend(Fox& fox, int slot, bool guard)
    {
        if (!canSpend(fox,slot,guard)) return false;
        ++(guard ? fox.guard : fox.scout);
        --fox.points;
        return true;
    }

    // Dispatch once from the direct-hit path, after pellets have been
    // grouped by enemy. Damage-over-time and chaining never dispatch here.
    inline void precision(const Fox& fox, int slot, Player& owner)
    {
        if (slot < 0 || slot != fox.owner || !owner.active || owner.hp <= 0 || owner.melee()) return;
        const auto perk = skills(fox);
        if (perk.refund && owner.charges < 65535) owner.charges += perk.refund;
        if (perk.energy) owner.magic.gain(perk.energy);
    }

    // One coarse direction, relative to the owner's view. This does not
    // reveal any coordinates, identify a relic, fill the chart or measure
    // distance. The powered detector still supplies the close-range signal.
    inline const char* scent(const Match& match, int viewer)
    {
        if (viewer < 0 || viewer >= PlayerCount || viewer != match.fox.owner ||
            !match.seed || match.phase != Phase::Day || !skills(match.fox).trail) return nullptr;
        const auto& p = match.players[viewer];
        if (!p.active || p.hp <= 0 || p.onRoad() || !std::isfinite(p.yaw)) return nullptr;
        float nearest = NoseRange*NoseRange, dx = 0, dy = 0;
        bool found = false;
        for (int i = 0; i < 3; ++i)
        {
            if (match.fieldMask() & (1<<i)) continue;
            const float x = match.map.relics[i].x-p.x, y = match.map.relics[i].y-p.y;
            const float distance = x*x+y*y;
            if (distance <= nearest)
            {
                found = true;
                nearest = distance;
                dx = x;
                dy = y;
            }
        }
        if (!found) return nullptr;
        if (nearest < .0001f) return "At your feet";
        constexpr float Radians = .01745329252f;
        const float yaw = p.yaw*Radians;
        const float c = std::cos(yaw), s = std::sin(yaw);
        const float forward = c*dx+s*dy, right = c*dy-s*dx;
        constexpr float Sector = .41421356237f; // tangent of half a 45 degree sector
        if (std::abs(right) <= Sector*std::abs(forward))
            return forward >= 0 ? "Straight ahead" : "Behind you";
        if (std::abs(forward) <= Sector*std::abs(right))
            return right >= 0 ? "To your right" : "To your left";
        if (forward > 0) return right > 0 ? "Ahead on the right" : "Ahead on the left";
        return right > 0 ? "Behind on the right" : "Behind on the left";
    }
}
