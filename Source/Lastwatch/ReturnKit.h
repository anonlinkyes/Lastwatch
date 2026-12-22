#pragma once

#include "WatchGame.h"
#include "JoSong.h"
#include <algorithm>

namespace Watch::ReturnKit
{
    // One short-lived handoff per departed keeper. No vacant post is
    // reserved. The alias, model and spawn always belong to the actual slot.
    inline constexpr double WindowSeconds=120.;
    inline constexpr int Capacity=PlayerCount-1;

    // A final vote can restart on the identical seed, including as a
    // consequence of a guest leaving. A new map also starts a new locker.
    struct WatchPoint
    {
        unsigned seed;
        float clock;
        Phase phase;
        explicit WatchPoint(const Match& world):seed(world.seed),clock(world.clock),phase(world.phase) {}
        bool changed(const Match& world) const
        {
            return world.seed!=seed || world.clock<clock ||
                ((phase==Phase::Won || phase==Phase::Lost) && world.phase==Phase::Day);
        }
    };

    // Copy the keeper's possessions and history onto a fresh body. Starting
    // from defaults deliberately excludes votes, positions, action events,
    // wards, notices, fishing attempts and solo opening state.
    inline Player carried(const Player& from)
    {
        Player p;
        p.rank=from.rank; p.kills=from.kills; p.xp=from.xp;
        p.power=from.power; p.speed=from.speed;
        p.owned=from.owned; p.weapon=from.weapon; p.other=from.other;
        p.setParts(from.parts()); p.otherParts=from.otherParts; p.alternate=from.alternate;
        p.ammo=from.ammo; p.otherAmmo=from.otherAmmo;
        for(int i=0;i<Arsenal::Count;++i) p.stored[i]=from.stored[i];
        p.charges=from.charges; p.round=from.round;
        p.slate=from.slate; p.letters=from.letters; p.memories=from.memories; p.link=from.link;
        p.boot=from.boot; p.song=from.song;
        p.creel=from.creel; p.creel.cancel(); p.talked=from.talked;
        p.spell=from.spell; p.practice=from.practice; p.practice.countedWard=false;
        p.magic=from.magic; p.magic.ward=0;
        p.hp=from.hp; p.down=from.down; p.cooldown=from.cooldown;
        return p;
    }

    // The host supplies an already admitted, opaque guest identity. A null
    // identity always takes the ordinary fresh join path. Nothing in this
    // locker is part of Match, world snapshots or saved game data.
    template<class Guest>
    class Locker
    {
        struct Pack
        {
            Guest keeper{};
            int slot=-1;
            double until=0;
            unsigned seed=0;
            int day=0;
            float clock=0;
            bool away=false, epilogue=false;
            Phase phase=Phase::Day;
            Player body;

            void wear(Match& world,int target) const
            {
                Player& p=world.players[target];
                const float x=p.x,y=p.y;
                p=body;
                p.active=true;
                p.x=x; p.y=y;

                // Disconnect time gives no free mana, daily gifts, team
                // payouts or practice credit. Existing timers may run down.
                const float elapsed=std::max(0.f,world.clock-clock);
                p.cooldown=std::max(0.f,p.cooldown-elapsed);
                p.magic.cooldown=std::max(0.f,p.magic.cooldown-elapsed);
                if(p.down>0)
                {
                    p.down=std::max(0.f,p.down-elapsed);
                    if(p.down==0) { p.hp=100; p.topUp(); }
                }

                // Dawn after night three leaves the day counter at three.
                if(world.day>day || (world.epilogue && !epilogue))
                {
                    p.hp=world.choice==3 ? std::max(40.f,p.hp) : 100.f;
                    p.down=0;
                    p.creel.dawn();
                    JoSong::dawn(p);
                    p.topUp();
                }
                else if(phase==Phase::Day && (world.phase==Phase::Night || world.phase==Phase::Lost))
                {
                    // Dusk restocks the two carried weapons only.
                    p.topUp();
                    p.cooldown=0;
                }
            }
        };
        Pack packs[Capacity];

    public:
        void clear()
        {
            for(auto& pack:packs) pack=Pack{};
        }

        void expire(const Match& world,double now)
        {
            for(auto& pack:packs)
                if(pack.slot>0 && (now>=pack.until || !world.players[0].active ||
                    world.seed!=pack.seed || world.wayline!=pack.away || world.day<pack.day ||
                    world.clock<pack.clock || (pack.epilogue && !world.epilogue)))
                    pack=Pack{};
        }

        // Called before the regular leave. Pip, burn ownership, votes and
        // ongoing world events are resolved once, exclusively by Match.
        void hold(const Match& world,int slot,const Guest* guest,double now)
        {
            if(!guest || !guest->IsValid() || slot<=0 || slot>=PlayerCount || !world.seed ||
                !world.players[0].active || !world.players[slot].active || world.players[slot].quest) return;
            expire(world,now);
            Pack* target=&packs[0];
            for(auto& pack:packs)
            {
                if(pack.slot>0 && pack.keeper==*guest) { target=&pack; break; }
                if(pack.until<target->until) target=&pack;
            }
            *target={*guest,slot,now+WindowSeconds,world.seed,world.day,world.clock,
                world.wayline,world.epilogue,world.phase,carried(world.players[slot])};
        }

        int join(Match& world,const Guest* guest,double now)
        {
            expire(world,now);
            Pack* found=nullptr;
            if(guest && guest->IsValid())
                for(auto& pack:packs)
                    if(pack.slot>0 && pack.keeper==*guest) { found=&pack; break; }
            int slot=-1;
            if(found && world.join(found->slot)) slot=found->slot;
            else for(int i=0;i<PlayerCount;++i)
                if(world.join(i)) { slot=i; break; }
            if(found && slot>0)
            {
                found->wear(world,slot);
                *found=Pack{};
            }
            return slot;
        }
    };
}
