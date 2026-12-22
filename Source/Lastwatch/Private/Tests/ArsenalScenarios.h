#pragma once

#include "../../Arsenal.h"
#include <cmath>
#include <cstring>
#include <limits>

namespace LastwatchTests
{
    inline const char* ArsenalCatalog()
    {
        namespace A = Watch::Arsenal;
        int counts[5]{}, enchanted = 0;
        for (int id = 0; id < A::Count; ++id)
        {
            const auto& w = A::get(id);
            if (!*w.name || !*w.perk || w.element < 0 || w.element > 3 || (w.energy > 0) != (w.element > 0))
                return "Every weapon must describe its role and its actual elemental cost";
            for (int prior = 0; prior < id; ++prior)
                if (!std::strcmp(w.name,A::get(prior).name)) return "Repeated weapon name";
            if (int(w.family) != std::min(4,id/3)) return "The roster drifted from its art and equipment IDs";
            ++counts[int(w.family)];
            if (w.element) ++enchanted;
            if (w.magazine < 0 || w.magazine > A::MaxMagazine || (w.magazine == 0) != A::melee(id) ||
                (w.reload == 0) != A::melee(id) || w.reload > A::MaxReload ||
                w.delay <= 0 || w.delay > A::MaxDelay || w.range <= 0 || w.damage <= 0 || w.noise <= 0)
                return "Impossible magazine, cooldown, range or damage";
            const auto longGun = A::stats(id,1,1,1,0,0);
            const auto shortGun = A::stats(id,0,2,0,0,0);
            const auto trained = A::stats(id,0,0,0,1,1);
            if (trained.damage <= w.damage) return "A stronger attack must benefit every family";
            if (A::melee(id))
            {
                if (trained.delay >= w.delay || longGun.damage != w.damage || longGun.noise != w.noise ||
                    longGun.raise || longGun.kick || shortGun.range != w.range || shortGun.spread != w.spread)
                    return "A melee weapon should benefit from handling but never from gun parts";
            }
            else if (trained.reload >= w.reload || longGun.kick >= shortGun.kick ||
                     longGun.noise >= shortGun.noise || w.raise <= shortGun.raise)
                return "Gun handling, length and recoil trade-offs were lost";
            if (w.family != A::Family::Rifle && A::stats(id,1).damage != w.damage)
                return "Rifle chamberings cannot change other families";

            // Co-op lets a single keeper earn a very large share of the
            // available points. Check the entire accepted stat range.
            float previous = A::melee(id) ? w.delay : w.reload;
            float lastGain = previous;
            for (int level=1; level<=254; ++level)
            {
                const auto practiced = A::stats(id,0,0,0,0,level);
                const float current = A::melee(id) ? practiced.delay : practiced.reload;
                const float gain = previous-current;
                if (!(gain>0) || gain>lastGain+.000002f)
                    return "Handling must keep helping with diminishing returns";
                if (A::melee(id) ? current<w.delay/1.30f :
                    (current<.36f+.39f*w.reload || practiced.delay!=w.delay))
                    return "High handling cannot skip the action or change a gun's fire rate";
                if (practiced.damage!=w.damage || practiced.raise!=w.raise)
                    return "Handling changed power or sight alignment";
                previous = current;
                lastGain = gain;
            }
            const auto starting = A::stats(id,0,0,0,0,-1);
            const auto capped = A::stats(id,0,0,0,0,999);
            if (starting.delay!=w.delay || starting.reload!=w.reload ||
                (A::melee(id) ? capped.delay : capped.reload)!=previous)
                return "Handling must clamp outside the accepted range";
        }
        if (counts[4] != 4 || enchanted != 11) return "Expected four hand weapons and eleven enchantments";
        for (int family = 0; family < 4; ++family)
            if (counts[family] != 3) return "Every gun family needs three choices";

        // Check both chamberings, all mounts and the three-point reload.
        for (int caliber : {0,1}) for (int barrel : {0,1,2}) for (int optic : {0,1})
        {
            const auto old = A::stats(0,caliber,barrel,optic,2,3);
            const float kick = (caliber ? .83f : 1.f)*(barrel == 1 ? .81f : barrel == 2 ? 1.18f : 1.f);
            const float raise = (.216f + (barrel == 1 ? .046f : barrel == 2 ? -.043f : 0.f))*(optic ? .9f : 1.f);
            if (old.magazine != 12 || old.damage != (caliber ? 36 : 40) || old.delay != (caliber ? .13f : .155f) ||
                old.kick != kick || old.raise != raise || std::abs(old.reload-1.2621f)>.00001f ||
                old.noise != (barrel == 1 ? 31 : barrel == 2 ? 44 : 37) || old.range != 70)
                return "The starter repeater changed its expected combat behavior";
        }
        return nullptr;
    }

    inline const char* ArsenalWorkshop()
    {
        namespace A = Watch::Arsenal;
        int owned = A::Starter, wallet = 8;
        if (!A::has(owned,0) || !A::has(owned,12) || A::has(owned,15) || A::validOwned(1) ||
            A::validOwned(-1) || A::validOwned(A::All+1)) return "Invalid starting equipment mask";
        for (int id : {-1,0,12,A::Count,65535})
            if (A::craft(id,owned,wallet,1,0) || wallet != 8 || owned != A::Starter)
                return "An invalid or duplicate request spent a charge";
        int firstDay = 0;
        for (int id = 0; id < A::Count; ++id)
        {
            if (A::has(owned,id)) continue;
            const auto& w = A::get(id);
            if (A::canCraft(id,owned,8,1,0)) ++firstDay;
            if (w.cost <= 0 || w.cost > 8 || w.rank < 1 || w.rank > 3 || w.relics < 0 || w.relics > 3)
                return "Recipe requires more than a full daily gift or unavailable progression";
            wallet = w.cost-1;
            const int before = owned;
            if (A::craft(id,owned,wallet,3,3) || wallet != w.cost-1 || owned != before)
                return "Failed crafting spent partial resources";
            wallet = w.cost;
            if (A::craft(id,owned,wallet,w.rank-1,w.relics) ||
                A::craft(id,owned,wallet,w.rank,w.relics-1) || owned != before || wallet != w.cost)
                return "A recipe skipped its required mastery or relic count";
            if (!A::craft(id,owned,wallet,w.rank,w.relics) || wallet || owned != (before | (1<<id)))
                return "An exact-cost recipe must unlock precisely one weapon";
            wallet = 8;
            if (A::craft(id,owned,wallet,3,3) || wallet != 8) return "A duplicate unlock took another payment";
        }
        if (firstDay < 5 || owned != A::All) return "The workshop lacks accessible early or final choices";
        return nullptr;
    }

    inline const char* ArsenalReach()
    {
        namespace A = Watch::Arsenal;
        for (int id : {6,7,8})
        {
            const auto shotgun = A::stats(id);
            if (shotgun.pellets != 7 || A::stats(id,0,1).spread >= A::stats(id,0,2).spread)
                return "Choke and barrel length must change the shot pattern";
            float sumX = 0, sumY = 0, damage = 0;
            for (int ray = 0; ray < shotgun.pellets; ++ray)
            {
                float yaw = 10, pitch = -1, replayYaw = yaw, replayPitch = pitch;
                A::pellet(shotgun,29,ray,yaw,pitch);
                A::pellet(shotgun,29,ray,replayYaw,replayPitch);
                if (yaw != replayYaw || pitch != replayPitch) return "The same shot produced two patterns";
                const float dx = yaw-10, dy = pitch+1;
                const float radius = std::sqrt(dx*dx+dy*dy);
                if (std::abs(radius-(ray ? shotgun.spread : 0.f)) > .0001f)
                    return "Buckshot must keep a centered ray and a controlled outer cone";
                sumX += dx;
                sumY += dy;
                damage += shotgun.damage/shotgun.pellets;
                yaw = 359;
                pitch = 89;
                A::pellet(shotgun,2,ray,yaw,pitch);
                if (std::abs(yaw) > 360 || std::abs(pitch) > 90) return "A ray exceeded aim limits";
            }
            if (std::abs(sumX)+std::abs(sumY) > .001f || std::abs(damage-shotgun.damage) > .001f)
                return "A multi-pellet shot gained damage or systematic drift";
        }
        for (int id = 12; id < A::Count; ++id)
        {
            const auto weapon = A::stats(id);
            if (!A::inArc(weapon,0,weapon.range,0) || !A::inArc(weapon,-90,0,-1) ||
                A::inArc(weapon,0,-1,0) || A::inArc(weapon,0,weapon.range+.01f,0) ||
                A::inArc(weapon,0,0,1)) return "A hand weapon struck outside the aimed arc";
        }
        if (!A::inArc(A::stats(13),0,1,1) || A::inArc(A::stats(14),0,1,1) ||
            !A::inArc(A::stats(14),0,3,0) || A::inArc(A::stats(12),0,3,0))
            return "The saber needs a wide sweep while the pike needs a narrow reach";
        int gates[3] = {60,0,120};
        if (!A::blocked(9,-6,11,-6,gates) || !A::blocked(11,6,9,6,gates) ||
            A::blocked(9,0,11,0,gates) || A::blocked(11,6,13,6,gates) ||
            !A::blocked(-1.4f,0,1.4f,0,gates) || A::blocked(1.4f,0,3.f,0,gates))
            return "A melee hit crossed the beacon or a standing gate, or missed an opening";
        return nullptr;
    }

    inline const char* ArsenalMastery()
    {
        namespace R = Watch::Resonance;
        for (int element = 0; element < 4; ++element)
        {
            if (R::bestSpell(element,1,0) != element || R::bestSpell(element,3,3) != element+4)
                return "The watch should learn an advanced form of each starting spell";
        }
        for (int id = 0; id < R::SpellCount; ++id)
        {
            const auto& definition = R::spell(id);
            R::State pool;
            if (!*definition.name || !*definition.perk || !pool.valid() ||
                pool.cast(id,definition.rank-1,3,0).ok || pool.cast(id,definition.rank,definition.relics-1,0).ok ||
                pool.energy != 100 || pool.cooldown || pool.ward)
                return "A locked spell changed the caster's state";
            pool.energy = definition.cost-1;
            if (pool.cast(id,3,3,0).ok || pool.cooldown || pool.energy != definition.cost-1)
                return "Insufficient energy must not create a cooldown";
            pool.energy = definition.cost;
            const auto cast = pool.cast(id,definition.rank,definition.relics,0);
            if (!cast.ok || cast.id != id || cast.element != definition.element || pool.energy ||
                pool.cooldown != definition.cooldown || pool.ward != definition.ward || !pool.valid())
                return "An exact-cost cast did not consume its cost and start its timers";
            pool.gain(100);
            if (pool.cast(0,3,3,1).ok || pool.energy != 100) return "Spells did not share their cooldown";
            pool.tick(pool.cooldown,3,0);
            if (pool.ward || pool.cooldown || !pool.cast(id,3,3,1).ok || !pool.valid())
                return "A recovered spell could not be cast again";
        }
        R::State field;
        if (!field.cast(4,3,3,1).ok || field.ward != 5 || field.protect(20,6,1) != 10 ||
            field.protect(20,6.1f,1) != 20) return "The shared spring should extend a ward to nearby defenders";
        field.tick(5,3,1);
        if (field.protect(20,0,1) != 20) return "A spent ward kept blocking damage";
        R::State harsh, common;
        if (harsh.cast(1,3,3,3).damage <= common.cast(1,3,3,1).damage ||
            R::passive(3,3).radius >= R::passive(3,1).radius ||
            R::passive(3,2).regen <= R::passive(3,1).regen ||
            R::passive(3,0).power <= R::passive(0,0).power)
            return "A relic or a well decision had no effect on the conduit";
        for (int fps : {30,60,144})
        {
            R::State pool;
            pool.energy = 0;
            for (int frame = 0; frame < fps*4; ++frame) pool.tick(1.f/fps,3,2);
            if (!pool.valid() || pool.energy != 25) return "Energy regeneration depended on the frame rate";
            pool.reward(0);
            pool.reward(1);
            pool.reward(2);
            if (pool.energy != 48) return "Kill rewards did not preserve the three salvage values";
            pool.tick(100.f,3,2);
            pool.reward(2);
            if (pool.energy != 100 || pool.recharge != 0) return "A full reservoir banked extra energy";
        }
        R::State invalid;
        invalid.energy = 10;
        invalid.tick(std::numeric_limits<float>::infinity(),3,1);
        if (invalid.spend(-8) || invalid.cast(-1,3,3,0).ok || invalid.cast(R::SpellCount,3,3,0).ok ||
            invalid.energy != 10 || !invalid.valid()) return "A malformed action credited energy";
        return nullptr;
    }

    inline const char* ArsenalElements()
    {
        namespace R = Watch::Resonance;
        namespace A = Watch::Arsenal;
        for (int id = 0; id < A::Count; ++id)
        {
            const auto& weapon = A::get(id);
            R::State pool;
            if (A::imbue(id,pool) != weapon.element || pool.energy != 100-weapon.energy)
                return "One enchanted trigger must cost exactly its stated energy";
            if (weapon.element)
            {
                pool.energy = weapon.energy-1;
                if (A::imbue(id,pool) || pool.energy != weapon.energy-1 || A::stats(id).damage <= 0)
                    return "An exhausted enchantment must leave a physical attack";
            }
        }
        float burn = 0, chill = 0;
        const auto ball = R::impact(0,40,burn,chill);
        const auto arc = R::impact(3,40,burn,chill);
        if (burn || chill || ball.damage != 40 || ball.splash || arc.splash != 32 || arc.radius != 7.5f)
            return "Ordinary and thunder ammunition must retain existing behavior";
        R::impact(2,40,burn,chill);
        if (chill != 3.5f) return "Frost must apply a bounded slow";
        const auto steam = R::impact(1,40,burn,chill);
        if (steam.combo != R::Steam || !steam.splash || chill || burn != 3)
            return "Fire should consume frost and release steam";
        const auto fracture = R::impact(2,40,burn,chill);
        if (fracture.combo != R::Fracture || fracture.damage <= steam.damage || burn || !chill)
            return "Rime on a burning target must trade area for direct damage";
        const auto conduction = R::impact(3,40,burn,chill);
        if (conduction.combo != R::Conduction || conduction.radius <= arc.radius || chill ||
            R::impact(3,40,burn,chill).combo != R::None)
            return "One cold primer must not extend two consecutive arcs";
        R::impact(1,40,burn,chill);
        const auto flash = R::impact(3,40,burn,chill);
        if (flash.combo != R::Flashover || flash.splash <= arc.splash || burn)
            return "A lit target should produce a stronger secondary discharge";
        for (int id = 5; id <= 7; ++id)
        {
            R::State pool;
            burn = chill = 0;
            const auto art = pool.cast(id,3,3,1);
            const auto burst = R::impact(art,burn,chill);
            if (burst.splash <= 0 || burst.radius <= 0 || burst.damage <= 0)
                return "Mastered offensive spells should burst on a successful hit";
        }
        return nullptr;
    }
}
