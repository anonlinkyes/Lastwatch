#pragma once

#include "WatchGame.h"

// A paper exercise in the spellbook. These selections are local to the page
// and never stand in for a binding, an unlocked tier or a loaded round.
namespace Watch::ArtPrimer
{
    inline constexpr int Closed=-1, Loads=4;
    inline constexpr int preview(int id,int load)
    {
        return Resonance::validSpell(id) && load>=0 && load<Loads ? id*Loads+load : Closed;
    }
    inline constexpr bool open(int value) { return value>=0 && value<Resonance::SpellCount*Loads; }
    inline constexpr int binding(int value) { return open(value)?value/Loads:0; }
    inline constexpr int roundIndex(int value) { return open(value)?value%Loads:0; }
    inline constexpr int school(int value) { return Resonance::spell(binding(value)).element; }
    inline constexpr int tier(int value) { return binding(value)==Resonance::atPage(school(value),1) ? 1:0; }

    enum class Source { Hand, Sling, Example };
    struct Firearm
    {
        Source source;
        Arsenal::Stats stats;
    };

    inline Firearm gun(const Player& keeper)
    {
        if(keeper.armed())
        {
            if(!keeper.melee()) return {Source::Hand,keeper.gear()};
            if(!Arsenal::melee(keeper.other))
            {
                const int code=keeper.otherParts;
                return {Source::Sling,Arsenal::stats(keeper.other,code&1,code>>2,(code>>1)&1,keeper.power,keeper.speed)};
            }
        }
        return {Source::Example,Arsenal::stats(0,0,0,0,keeper.power,keeper.speed)};
    }

    struct Sequence
    {
        Resonance::Hit first,second;
        float burn=0, chill=0;
        float direct() const { return first.damage+second.damage; }
        int reaction() const { return second.combo; }
    };

    // Both impacts on one surviving target, immediately in succession. Use
    // the same stateful hit routines as Match::connectHit. Keep both blast
    // radii since two different bystanders can take different totals.
    inline Sequence pair(const Resonance::Cast& spell,int element,float damage,bool castFirst)
    {
        Sequence path{};
        const auto shot=[&]() { return Resonance::impact(element,damage,path.burn,path.chill); };
        const auto cast=[&]() { return Resonance::impact(spell,path.burn,path.chill); };
        path.first=castFirst ? cast():shot();
        path.second=castFirst ? shot():cast();
        return path;
    }

    // Healing is limited by the victim's remaining health before the cast.
    // Show potential transfers before capping each receiver at full health.
    struct Transfer
    {
        int paid;
        float drawn, shared;
        float net() const { return drawn-float(paid); }
    };
    inline Transfer blood(const Resonance::Cast& spell,float remaining)
    {
        if(!spell.ok || spell.element!=4) return {};
        const float dealt=std::min(spell.damage,std::max(0.f,remaining));
        const float drawn=std::min(spell.id==9?30.f:18.f,dealt*.5f);
        return {Resonance::bloodPrice(spell.id),drawn,spell.id==9?drawn*.5f:0.f};
    }

    struct Trial
    {
        Firearm arm;
        Resonance::Cast spell;
        int element,shotLight;
        Sequence castFirst,shotFirst;
        bool lowHealth,needsCharge;
    };
    inline Trial study(const Player& keeper,int value,int recovered,int choice)
    {
        const auto arm=gun(keeper);
        const int id=binding(value),load=roundIndex(value);
        const auto& art=Resonance::spell(id);
        // Preview even a locked binding at the reader's current power.
        // A paid elemental round overrides the gun's enchantment. A fully
        // provisioned FMJ example lets the gun spend light as usual.
        const Resonance::Cast spell{true,art.element,id,
            art.damage*Resonance::strength(keeper.rank,recovered,choice),art.range};
        const int element=load?load:arm.stats.element;
        const int price=Resonance::bloodPrice(id);
        return {arm,spell,element,load?0:arm.stats.energy,
            pair(spell,element,arm.stats.damage,true),pair(spell,element,arm.stats.damage,false),
            price>0 && keeper.hp<=float(price),load!=0 && keeper.charges<=0};
    }
}
