#pragma once

#include "../../WatchGame.h"
#include "../../WatchPacket.h"
#include "../../WorldArt.h"
#include <cmath>

// Deterministic scenarios shared by Unreal Automation and the headless rules
// checks. Null means success, otherwise return the first violated invariant.
namespace LastwatchTests
{
    constexpr float Step = 1.f / 60.f;

    inline void Advance(Watch::Match& Game, int Frames)
    {
        for (int Frame = 0; Frame < Frames; ++Frame) Game.tick(Step);
    }

    inline void InteractAt(Watch::Match& Game, int Slot, float X, float Y)
    {
        Game.players[Slot].x = X;
        Game.players[Slot].y = Y;
        Game.act(Slot, Watch::Action::Use);
    }

    inline const char* Cooperation()
    {
        Watch::Match Game;
        static_assert(Watch::PlayerCount >= 10, "Ten player slots are required");
        for (int Slot = 0; Slot < Watch::PlayerCount; ++Slot)
        {
            if (!Game.join(Slot)) return "Failed to fill an available slot";
        }
        if (Game.join(Watch::PlayerCount) || Game.join(-1) || Game.count() != Watch::PlayerCount)
            return "Joining outside the roster must not create another player";
        Advance(Game, 60 * 180);
        if (Game.phase != Watch::Phase::Day || Game.day != 1)
            return "An unready team must be able to prepare without a timer";

        const int StartingWood = Game.wood;
        InteractAt(Game, 0, 3, 4);
        InteractAt(Game, 1, 3, 4);
        if (Game.ripe || Game.wood != StartingWood + 4)
            return "Two players must not both collect the same harvest";
        for (int Lane = 0; Lane < 3; ++Lane)
        {
            InteractAt(Game, Lane, 9, (Lane-1)*6.f);
            if (Game.stage(Lane) == 0) return "One player should be able to build each gate";
        }
        if (Game.wood != 0) return "Building three gates must spend six shared wood";
        InteractAt(Game, 0, 2, -4);
        const int Gift = Game.players[0].charges;
        InteractAt(Game, 0, 2, -4);
        InteractAt(Game, 1, 2, -4);
        if (Gift <= 0 || Game.players[0].charges != Gift || Game.players[1].charges != Gift)
            return "A villager's gift should be available once per day to each player";
        if (!Game.players[0].notice || Game.players[0].noticeTime <= 0 || Game.hud(0).notice.empty())
            return "The villager's clue was not shown";

        for (int Slot = 0; Slot < Watch::PlayerCount / 2; ++Slot) Game.ready(Slot);
        if (Game.phase != Watch::Phase::Day) return "Half the team cannot force night";
        Game.ready(Watch::PlayerCount / 2);
        if (Game.phase != Watch::Phase::Night || Game.remaining() == 0)
            return "A majority should start the attack";
        Game.leave(2);
        if (Game.count() != Watch::PlayerCount - 1 || Game.fire(2, 0, 0))
            return "A disconnected player cannot fire";
        if (!Game.join(2) || Game.phase != Watch::Phase::Night)
            return "A replacement player should join the existing night";
        return nullptr;
    }

    inline bool ShootPoint(Watch::Match& Game, int Slot, float X, float Y, float Z)
    {
        const Watch::Player& Shooter = Game.players[Slot];
        const float Dx = X - Shooter.x, Dy = Y - Shooter.y;
        constexpr float ToDegrees = 57.29577951f;
        return Game.fire(Slot, ToDegrees * std::atan2(Dy, Dx),
            ToDegrees * std::atan2(Z - Shooter.eyeZ(), std::sqrt(Dx * Dx + Dy * Dy)));
    }

    inline Watch::Enemy& PlaceEnemy(Watch::Match& Game, int Index, int Kind, float X, float Y)
    {
        Watch::Enemy& Target = Game.enemies[Index];
        Target.alive = true;
        Target.kind = Kind;
        Target.x = X;
        Target.y = Y;
        Target.hp = 250;
        return Target;
    }

    inline const char* Marksmanship()
    {
        for (int Kind = 0; Kind < 3; ++Kind)
        {
            // Hit volumes remain in the simulation only. Independent probes
            // land on the rib cage, shoulder and horn root respectively.
            Watch::Brush Art;
            Watch::foe(Art, Kind);
            constexpr float Points[3][3] = {{.16f,0,1.3f},{.12f,.36f,1.6f},{.12f,-.39f,2.62f}};
            for (const Watch::Piece& Part : Art.pieces)
            {
                if (Part.glow) return "Enemy art should never reveal a damage zone";
            }
            Watch::Match Game;
            Game.join(0);
            Game.day = Kind + 1;
            Game.ready(0);
            const std::string Goal = Game.hud(0).objective;
            if (Goal.find("glow") != std::string::npos || Goal.find("bright") != std::string::npos ||
                Goal.find("weak spot") != std::string::npos)
                return "Night instructions must not advertise a visible target";
            Watch::Player& Shooter = Game.players[0];
            Watch::Enemy& Enemy = PlaceEnemy(Game, 0, Kind, 16, 2);
            if (!ShootPoint(Game, 0, Enemy.x - Points[Kind][0], Enemy.y - Points[Kind][1], Points[Kind][2]) ||
                !Shooter.crit || Enemy.hp != 250 - 2 * 32)
                return "All three unmarked species-specific zones must deal 2x FMJ damage";
            if (Game.fire(0, 0, 0) || Shooter.ammo != Watch::Magazine - 1)
                return "A second trigger pull cannot bypass the fire interval";
            Game.reload(0);
            Advance(Game, 25);
            if (Shooter.reload <= 0 || Game.fire(0, 0, 0))
                return "A rifle cannot fire during reload";
            Advance(Game, 120);
            if (Shooter.reload > 0 || Shooter.ammo != Watch::Magazine)
                return "Reload must restore the magazine";
        }
        Watch::Match Game;
        Game.join(0);
        Game.ready(0);
        const auto& Far = PlaceEnemy(Game, 0, 0, 19, 0);
        const auto& Near = PlaceEnemy(Game, 1, 0, 9, 0);
        if (!ShootPoint(Game, 0, Near.x, Near.y, .9f) || Game.players[0].crit ||
            Near.hp != 250 - 32 || Far.hp != 250)
            return "FMJ body hits must resolve against the nearest enemy, not array order";

        Watch::Match Cover;
        Cover.join(0);
        Cover.players[0].x = -2;
        auto& Obscured = PlaceEnemy(Cover, 0, 0, 10, 0);
        if (!ShootPoint(Cover, 0, 10, 0, 1.3f) || Obscured.hp != 250)
            return "The beacon must stop a shot aimed at a weak point behind it";
        Advance(Cover, 12);
        InteractAt(Cover, 0, 9, 0);
        Cover.players[0].x = 2;
        Obscured.x = 11;
        if (!ShootPoint(Cover, 0, 11, 0, .35f) || Obscured.hp != 250)
            return "A shot at an enemy's legs cannot pass through a barricade";
        Advance(Cover, 12);
        if (!ShootPoint(Cover, 0, 11, 0, 1.3f) || !Cover.players[0].crit || Obscured.hp != 250 - 2 * 32)
            return "A shot over the planks should still hit the exposed chest";
        return nullptr;
    }

    inline const char* Locations()
    {
        for (int Kind = 0; Kind < 3; ++Kind)
        {
            Watch::Match Game;
            Game.join(0);
            Game.ready(0);
            auto& Target = PlaceEnemy(Game,0,Kind,20,0);
            const auto H = Watch::Head[Kind];
            if (!ShootPoint(Game,0,Target.x-H.x,-H.y,H.z) || Target.hp != 250-48 || Target.crippled)
                return "An unmarked headshot should do 1.5x normal damage";
            Advance(Game,12);
            if (!ShootPoint(Game,0,Target.x,-.16f-Kind*.1f,.33f) || !Target.crippled || Target.hp != 250-48-32)
                return "Leg shots must cripple even large attackers";
            const float Before = Target.x;
            Advance(Game,30);
            if (Before-Target.x < .08f || Before-Target.x > .25f)
                return "A crippled enemy should limp at 18 percent speed";
            Watch::Match View;
            const auto Data = Watch::encode(Game);
            if (!Watch::decode(Data.data(),int(Data.size()),View) || !View.enemies[0].crippled)
                return "Clients should see the limp";
        }
        return nullptr;
    }

    inline const char* Movement()
    {
        Watch::Match Game;
        Game.join(0);
        auto& P = Game.players[0];
        if (Game.pace(0,true,false,false,false) <= 5.4f || !P.sprinting) return "Sprint is slower than walking";
        Game.act(0,Watch::Action::Jump);
        Advance(Game,18);
        const auto Data = Watch::encode(Game);
        Watch::Match View;
        if (P.z < .8f || !Watch::decode(Data.data(),int(Data.size()),View) || View.players[0].z < .8f ||
            !View.players[0].sprinting) return "Running jump must replicate";
        Game.act(0,Watch::Action::Jump);
        Advance(Game,22);
        if (P.z != 0 || P.vertical != 0 || P.landing <= 0) return "Airborne jump repeated or landing missing";
        if (Game.pace(0,true,true,false,false) > 3 || P.sprinting) return "Crouch overrides sprint";
        Advance(Game,15);
        if (P.eyeZ() > 1.1f || P.crouch != 1) return "Crouch must lower the camera";
        auto& Target = PlaceEnemy(Game,0,0,16,0);
        if (!ShootPoint(Game,0,16,0,1.72f) || Target.hp != 202) return "Shots must leave the crouched player's eye";
        Game.pace(0,true,false,true,false);
        Advance(Game,20);
        if (P.sprinting || P.crouch != 0 || P.eyeZ() != 1.65f) return "Aim and stand";
        return nullptr;
    }

    inline const char* Elements()
    {
        for (int Round = 1; Round <= 3; ++Round)
        {
            Watch::Match Game;
            Game.join(0);
            InteractAt(Game, 0, 2, -4);
            Watch::Player& Shooter = Game.players[0];
            const int Before = Shooter.charges;
            Game.ready(0);
            Game.select(0, Round);
            auto& Target = PlaceEnemy(Game, 0, 1, 14, -4);
            const auto& Adjacent = PlaceEnemy(Game, 1, 0, 14, -2);
            const auto& Distant = PlaceEnemy(Game, 2, 0, 30, 6);
            if (!ShootPoint(Game, 0, Target.x, Target.y, 1.f) || Shooter.charges != Before - 1)
                return "One elemental shot must consume one charge";
            if (Round == 1)
            {
                if (Target.burn <= 0) return "A fire round must ignite its target";
                const float InitialHp = Target.hp;
                Advance(Game, 30);
                if (Target.hp >= InitialHp) return "Fire must damage the victim after impact";
            }
            if (Round == 2 && Target.chill <= 0) return "Ice must chill its target";
            if (Round == 3 && (Adjacent.hp >= 250 || Distant.hp != 250))
                return "Thunder must hit a nearby enemy without damaging distant enemies";
        }
        return nullptr;
    }

    inline const char* SkillChoice()
    {
        Watch::Match Power;
        Power.join(0);
        Power.ready(0);
        for (int Kill = 0; Kill < 5; ++Kill)
        {
            auto& Target = PlaceEnemy(Power, Kill, 0, 14, 0);
            Target.hp = 60;
            ShootPoint(Power, 0, Target.x, 0, 1.3f);
            Advance(Power, 10);
        }
        if (Power.players[0].rank != 2) return "Five skeleton kills should grant a skill point";
        Watch::Match Speed = Power;
        Power.act(0, Watch::Action::Power);
        Power.act(0, Watch::Action::Speed);
        Speed.act(0, Watch::Action::Speed);
        Speed.act(0, Watch::Action::Power);
        if (Speed.players[0].power || Power.players[0].speed)
            return "A single earned point cannot be spent twice";
        auto& PowerVictim = PlaceEnemy(Power, 0, 1, 14, 0);
        auto& SpeedVictim = PlaceEnemy(Speed, 0, 1, 14, 0);
        ShootPoint(Power, 0, 14, 0, 1);
        ShootPoint(Speed, 0, 14, 0, 1);
        Power.reload(0);
        Speed.reload(0);
        if (PowerVictim.hp >= SpeedVictim.hp || Power.players[0].reload <= Speed.players[0].reload)
            return "The same earned point should trade more damage for faster reloading";
        return nullptr;
    }

    inline const char* Barricade()
    {
        Watch::Match Game;
        Game.join(0);
        auto& Defender = Game.players[0];
        InteractAt(Game, 0, 3, 4);
        InteractAt(Game, 0, 10, 0);
        if (Defender.x >= 9.38f) return "A new gate must not trap its builder";
        Game.move(0, .2f, 0);
        if (Defender.x >= 9.38f) return "A closed gate should block movement";
        Game.ready(0);
        PlaceEnemy(Game, 0, 0, 11, 0);
        Defender.hp = 10;
        Game.tick(Step);
        if (Game.gates[1] != 50 || Defender.hp != 10 || Game.core != 100)
            return "The barricade must absorb the first blow";
        for (int Frame = 0; Frame < 60 * 10 && Defender.hp > 0; ++Frame) Game.tick(Step);
        if (Game.stage(1) != 0 || Defender.down <= 0 || Game.fire(0, 0, 0))
            return "A broken barricade must expose the defender to incapacitation";
        Advance(Game, 60 * 5 + 2);
        if (Defender.down > 0 || Defender.hp <= 0 || Game.core >= 100)
            return "The village stays at risk while a defender recovers";
        const float DamageBeforeRepair = 100 - Game.core;
        const int WoodBeforeRepair = Game.wood;
        InteractAt(Game, 0, -1.8f, 0);
        if (Game.wood != WoodBeforeRepair - 2 || 100 - Game.core >= DamageBeforeRepair)
            return "Spending wood at the damaged beacon must restore its health";
        return nullptr;
    }

    inline const char* CompleteCampaign(int TeamSize)
    {
        // Exercise actual spawns, aiming, ammunition, recovery and dawn. Never
        // kill enemies directly, skip a wave or assign a victory state.
        Watch::Match Game;
        for (int Slot = 0; Slot < TeamSize; ++Slot) Game.join(Slot);
        Game.upgrade(0, 0);
        if (Game.players[0].power != 0) return "Skill choices require experience";
        int ExpectedKills = 0;
        for (int Day = 1; Day <= 3; ++Day)
        {
            if (Game.phase != Watch::Phase::Day || Game.day != Day || !Game.ripe)
                return "Each dawn should restore the plot and start the next day";
            InteractAt(Game, 0, 3, 4);
            for (int Lane = 0; Lane < 3; ++Lane) InteractAt(Game, 0, 9, (Lane - 1) * 6.f);
            Game.players[0].x = 2;
            Game.players[0].y = 0;
            for (int Slot = 0; Slot < TeamSize; ++Slot) Game.ready(Slot);
            if (Game.phase != Watch::Phase::Night) return "Defenders could not start night";
            ExpectedKills += Game.remaining();
            for (int Frame = 0; Frame < 60 * 180 && Game.phase == Watch::Phase::Night; ++Frame)
            {
                Game.tick(Step);
                if (Frame % 10 == 0)
                {
                    Watch::Match Client;
                    const auto Packet = Watch::encode(Game);
                    if (!Watch::decode(Packet.data(), int(Packet.size()), Client) ||
                        Client.remaining() != Game.remaining() || Client.hud(0).ammo != Game.hud(0).ammo)
                        return "A live combat snapshot lost an enemy or changed the ammo display";
                }
                for (int Index = 0; Index < TeamSize; ++Index)
                {
                    // Rotate priority so the first slot does not claim every target.
                    const int Slot = (Frame + Index) % TeamSize;
                    const auto& Shooter = Game.players[Slot];
                    if (Shooter.ammo == 0) Game.reload(Slot);
                    if (Shooter.reload > 0 || Shooter.cooldown > 0) continue;
                    const Watch::Enemy* Closest = nullptr;
                    for (const auto& Enemy : Game.enemies)
                    {
                        if (Enemy.alive && (!Closest || Enemy.x < Closest->x)) Closest = &Enemy;
                    }
                    if (!Closest) break;
                    const auto& Point = Watch::Weak[Closest->kind];
                    ShootPoint(Game, Slot, Closest->x - Point.x, Closest->y - Point.y, Point.z);
                }
            }
            if (Game.phase == Watch::Phase::Night || Game.phase == Watch::Phase::Lost)
                return "A fully defended wave should be winnable with accurate rifle fire";
        }
        if (Game.phase != Watch::Phase::Won || Game.core <= 0 || ExpectedKills <= 0)
            return "Clearing the third wave must end the match in victory";
        int Kills = 0;
        for (const auto& Player : Game.players) Kills += Player.kills;
        if (Kills != ExpectedKills) return "Each kill should be credited exactly once";
        return nullptr;
    }

    inline const char* Campaign() { return CompleteCampaign(1); }
    inline const char* FullRoster() { return CompleteCampaign(Watch::PlayerCount); }

    inline const char* ChangingRoster()
    {
        // Drive this night only through normal actions, with no fixture edits.
        Watch::Match Game, Client;
        for (int Slot = 0; Slot < 4; ++Slot) Game.join(Slot);
        for (int Frame = 0; Frame < 280; ++Frame)
        {
            Game.move(0, 5.4f * Step, 0);
            if (Frame < 32)
            {
                Game.move(1, 0, 5.4f * Step);
                Game.move(2, 0, -5.4f * Step);
            }
            Game.tick(Step);
        }
        for (int Slot : {1, 2}) { Game.use(Slot); Game.use(Slot); Game.ready(Slot); }
        if (Game.wood != 6 || Game.players[2].charges != 8 || Game.phase != Watch::Phase::Day)
            return "Repeated use must not duplicate rewards, and two of four is not a majority";
        Game.leave(3);
        if (Game.phase != Watch::Phase::Night) return "The remaining majority should start night";
        const int Wave = Game.remaining();
        bool Replaced = false, Recovered = false, Fell = false, Reloaded = false;
        for (int Frame = 0; Frame < 60 * 60 && Game.phase == Watch::Phase::Night; ++Frame)
        {
            Game.tick(Step);
            // A departing watcher's fire round should finish burning without
            // awarding the replacement a kill or restoring the original gift.
            const auto& Burning = Game.enemies[1];
            if (!Replaced && Burning.alive)
            {
                Game.act(2, Watch::Action::Fire);
                if (!ShootPoint(Game, 2, Burning.x, Burning.y, .9f) || Burning.burn <= 0)
                    return "The second attacker did not ignite";
                Game.leave(2);
                if (!Game.join(2) || !Game.join(3) || Burning.source != -1 || Game.players[2].charges)
                    return "Reusing a slot must clear inherited damage credit and items";
                Replaced = true;
            }
            if (Game.players[0].down > 0) Fell = true;
            else if (Fell && Game.players[0].hp > 0 && Game.phase == Watch::Phase::Night) Recovered = true;
            if (Replaced && Game.remaining() < Wave)
            {
                // Hold the side approaches while the forward scout draws the
                // centre lane. Both shooters can target the same enemy at once.
                for (const auto& E : Game.enemies)
                {
                    if (!E.alive || (!Fell && E.lane == 1)) continue;
                    for (int Slot : {1, 3})
                    {
                        if (!ShootPoint(Game, Slot, E.x, E.y, 1.3f)) continue;
                        if (Slot == 1 && !Reloaded)
                        {
                            Game.reload(Slot);
                            Reloaded = Game.players[Slot].reload > 0;
                        }
                    }
                    break;
                }
            }
            const auto Bytes = Watch::encode(Game);
            if (!Watch::decode(Bytes.data(), int(Bytes.size()), Client) || Client.count() != Game.count() ||
                Client.remaining() != Game.remaining() || Client.phase != Game.phase ||
                !std::isfinite(Client.clock) || !std::isfinite(Client.core))
                return "Changing roster produced an invalid or inconsistent frame";
        }
        if (!Replaced || !Recovered || !Reloaded || Game.phase != Watch::Phase::Day || Game.day != 2)
            return "The replacement, reload and recovery must all finish before the second day";
        if (Game.players[2].kills || Game.players[2].xp ||
            Game.players[1].kills + Game.players[3].kills != Wave - 1)
            return "One unclaimed burn kill and one credit per remaining attacker were expected";
        return nullptr;
    }

    inline void MeetPip(Watch::Match& Game, int Slot)
    {
        InteractAt(Game, Slot, 2, -4);
        Game.players[Slot].x = 4.3f;
        Game.players[Slot].y = -3;
        Game.act(Slot, Watch::Action::Bond);
    }

    inline bool FoxReplicates(const Watch::Match& Server)
    {
        const auto Bytes = Watch::encode(Server);
        Watch::Match Client;
        if (!Watch::decode(Bytes.data(), int(Bytes.size()), Client)) return false;
        const auto& A = Server.fox;
        const auto& B = Client.fox;
        return B.owner == A.owner && B.points == A.points && B.scout == A.scout &&
            B.guard == A.guard && B.bell == A.bell;
    }

    inline const char* FoxBond()
    {
        Watch::Match Game;
        constexpr int Owner = Watch::PlayerCount - 1;
        Game.join(0);
        Game.join(Owner);
        Game.players[Owner].x = 4.3f;
        Game.players[Owner].y = -3;
        Game.act(Owner, Watch::Action::Bond);
        if (Game.fox.owner != -1) return "Pip needs Mira's introduction";
        InteractAt(Game, Owner, 2, -4);
        Game.players[Owner].x = -3;
        Game.act(Owner, Watch::Action::Bond);
        if (Game.fox.owner != -1) return "Bonding requires proximity to Pip";
        MeetPip(Game, Owner);
        MeetPip(Game, 0);
        Game.act(0, Watch::Action::Guard);
        Game.act(Owner, Watch::Action::Bond);
        if (Game.fox.owner != Owner || Game.fox.points != 1 || Game.fox.guard || !FoxReplicates(Game))
            return "Pip needs one owner and one starting point even after competing requests";
        Watch::Match AtNight = Game;
        AtNight.ready(0);
        AtNight.ready(Owner);
        AtNight.act(Owner, Watch::Action::Scout);
        AtNight.leave(Owner);
        AtNight.act(0, Watch::Action::Bond);
        if (AtNight.fox.owner != -1 || AtNight.fox.scout || AtNight.fox.points != 1)
            return "Training and taking a new companion must wait for daylight";

        Game.act(Owner, Watch::Action::Guard);
        Game.leave(Owner);
        if (Game.fox.owner != -1 || !FoxReplicates(Game)) return "Disconnect must release Pip for the party";
        Game.act(0, Watch::Action::Bond);
        if (Game.fox.owner != 0 || Game.fox.guard != 1 || Game.fox.points != 0 || !FoxReplicates(Game))
            return "Rebonding should retain training without creating a new point";
        Game.leave(0);
        if (Game.fox.owner != -1 || Game.fox.guard || Game.fox.points)
            return "An empty village must not retain the previous party's fox";
        return nullptr;
    }

    // A one-enemy wave isolates the effect of each tier while exercising the
    // real votes, damage, kill attribution, dusk and dawn transitions.
    inline const char* FoxTraining()
    {
        for (auto Choice : {Watch::Action::Guard, Watch::Action::Scout})
        {
            Watch::Match Game;
            Game.join(0);
            Game.join(1);
            MeetPip(Game, 1);
            InteractAt(Game, 0, 3, 4);
            for (int Tier = 1; Tier <= 2; ++Tier)
            {
                const bool Guard = Choice == Watch::Action::Guard;
                Game.act(1, Choice);
                if (Game.fox.points || (Guard ? Game.fox.guard : Game.fox.scout) != Tier)
                    return "A training point must buy exactly one tier";
                const int Charges = Game.players[1].charges;
                Game.ready(1);
                Game.ready(0);
                if (Game.players[0].charges || Game.players[1].charges != Charges + (Guard ? 0 : Tier*4))
                    return "Scout should restock only Pip's owner at dusk";
                Game.pending = 0;
                auto& Attacker = PlaceEnemy(Game, Tier, 0, 1.3f, 0);
                Attacker.hp = 30;
                const float Before = Game.core;
                Game.tick(Step);
                if (Before - Game.core != 10 - (Guard ? Tier*3 : 0))
                    return "Guard must absorb three damage per tier on a beacon strike";
                if (!ShootPoint(Game, 1, Attacker.x, Attacker.y, .88f) || Attacker.alive)
                    return "Could not finish the training wave";
                Advance(Game, 30);
                if (Game.phase != Watch::Phase::Day || Game.day != Tier+1 ||
                    Game.fox.points != 1 || !FoxReplicates(Game))
                    return "Each bonded dawn must add just one point, visible to clients";
            }
            Game.act(1, Choice);
            if (Game.fox.points != 1) return "A capped branch should not consume a third point";
            Game.act(1, Choice == Watch::Action::Guard ? Watch::Action::Scout : Watch::Action::Guard);
            if (Game.fox.points || Game.fox.guard+Game.fox.scout != 3 || !FoxReplicates(Game))
                return "The remaining point must still be usable on the other branch";
        }
        return nullptr;
    }

    inline const char* FoxBell()
    {
        Watch::Match Game;
        Game.join(0);
        MeetPip(Game, 0);
        Game.ready(0);
        Game.pending = 0;
        PlaceEnemy(Game, 0, 0, 14, 0).hp = 30;
        Watch::Match Body = Game;
        ShootPoint(Body, 0, 14, 0, .9f);
        Body.tick(Step);
        if (Body.day != 2 || Body.fox.bell) return "A clean night with only a body kill cannot earn the bell";
        Watch::Match Friend = Game;
        Friend.join(1);
        ShootPoint(Friend, 1, 14, 0, 1.3f);
        Friend.tick(Step);
        if (Friend.day != 2 || Friend.fox.bell) return "A teammate's critical kill cannot earn the owner's bell";

        Watch::Match Burn = Game;
        Burn.enemies[0].hp = 69;
        Burn.act(0, Watch::Action::Fire);
        ShootPoint(Burn, 0, 14, 0, 1.3f);
        Advance(Burn, 30);
        if (Burn.day != 2 || !Burn.players[0].crit || Burn.fox.bell)
            return "A delayed burn after a weak-point hit is not a direct critical kill";

        Watch::Match Departed = Game;
        Departed.join(1);
        PlaceEnemy(Departed, 1, 0, 14, 6).hp = 30;
        ShootPoint(Departed, 0, 14, 0, 1.3f);
        Departed.leave(0);
        ShootPoint(Departed, 1, 14, 6, 1.3f);
        Departed.tick(Step);
        MeetPip(Departed, 1);
        if (Departed.day != 2 || Departed.fox.owner != 1 || Departed.fox.bell || Departed.fox.points != 1)
            return "A broken bond cannot convey an unfinished challenge or a bonus dawn point";

        Watch::Match Repaired = Game;
        Repaired.enemies[0].x = 1.3f;
        Repaired.tick(Step);
        if (Repaired.core >= 100) return "The unprotected beacon should have taken a hit";
        InteractAt(Repaired, 0, 2, 0);
        ShootPoint(Repaired, 0, 1.11f, 0, 1.3f);
        Repaired.tick(Step);
        if (Repaired.core != 100 || Repaired.day != 2 || !Repaired.players[0].crit || Repaired.fox.bell)
            return "Repairing the beacon must not erase a hit for the flawless defense reward";

        ShootPoint(Game, 0, 14, 0, 1.3f);
        Game.tick(Step);
        if (Game.day != 2 || !Game.fox.bell || !FoxReplicates(Game))
            return "A flawless bonded night with an owner weak-point kill should unlock the bell";
        for (int Day = 2; Day <= 3; ++Day)
        {
            Game.ready(0);
            Game.pending = 0;
            auto& Attacker = PlaceEnemy(Game, Day, 0, 1.3f, 0);
            Attacker.hp = 30;
            const float Before = Game.core;
            Game.tick(Step);
            if (Game.core != Before || !FoxReplicates(Game)) return "The bell should stop each night's first strike";
            Advance(Game, 70);
            if (Game.core != Before-10) return "The bell cannot block the second strike";
            ShootPoint(Game, 0, Attacker.x, Attacker.y, .88f);
            Game.tick(Step);
        }
        if (Game.phase != Watch::Phase::Won) return "The bell scenario must complete the campaign";
        Game.restart(0);
        if (Game.fox.owner != -1 || Game.fox.points || Game.fox.bell || !FoxReplicates(Game))
            return "Restart must clear Pip's bond, points and special ability on all clients";
        return nullptr;
    }

    inline const char* Snapshot()
    {
        Watch::Match Server, Client;
        Server.day = 3;
        Server.ripe = false;
        Server.gates[1] = 84;
        Server.phase = Watch::Phase::Night;
        Server.clock = 62.625f;
        Server.twilight = .9f;
        for (int i = 0; i < Watch::PlayerCount; ++i)
        {
            Server.join(i);
            auto& P = Server.players[i];
            P.x = -5.678f + i;
            P.yaw = -179.89f + 25.f*i;
            P.pitch = 84.999f;
            P.charges = 18;
            P.round = i % 4;
            P.cooldown = .0001f;
            P.noticeTime = 8.9f;
            P.notice = 1;
            P.shots = 70000;
            P.crit = true;
        }
        for (int i = 0; i < Watch::EnemyCount; ++i)
        {
            auto& E = PlaceEnemy(Server, i, i%3, i+1.024f, 5.9f);
            E.hp = 1102.5f;
            E.chill = 1.501f;
            E.source = i % Watch::PlayerCount;
        }
        const auto Bytes = Watch::encode(Server);
        if (Bytes.empty() || Bytes.size() >= 1100) return "Full packet exceeds the network budget";
        if (!Watch::decode(Bytes.data(), int(Bytes.size()), Client))
            return "Could not decode a full roster with every enemy slot alive";
        if (Client.phase != Server.phase || Client.clock != Server.clock || Client.gates[1] != 84 ||
            Client.ripe || Client.hud(9).notice != Server.hud(9).notice)
            return "Snapshot lost world or dialogue state";
        for (int i = 0; i < Watch::PlayerCount; ++i)
        {
            const auto& A = Server.players[i];
            const auto& B = Client.players[i];
            if (!B.active || !B.crit || B.cooldown <= 0 || B.shots != A.shots || B.round != A.round ||
                B.charges != A.charges || std::abs(A.x-B.x) > .002f || std::abs(A.y-B.y) > .002f ||
                std::abs(A.yaw-B.yaw) > .008f || std::abs(A.pitch-B.pitch) > .008f)
                return "Player snapshot lost precision, feedback or ammunition";
        }
        for (int i = 0; i < Watch::EnemyCount; ++i)
        {
            const auto& A = Server.enemies[i];
            const auto& B = Client.enemies[i];
            if (!B.alive || B.kind != A.kind || B.source != A.source || B.hp != A.hp ||
                std::abs(A.x-B.x) > .002f || std::abs(A.chill-B.chill) > .01f)
                return "Enemy position, type, attribution or status failed to round trip";
        }
        Server.leave(3);
        Server.enemies[17].alive = false;
        const auto Sparse = Watch::encode(Server);
        if (Sparse.size() >= Bytes.size() || !Watch::decode(Sparse.data(), int(Sparse.size()), Client) ||
            Client.players[3].active || Client.enemies[17].alive || !Client.enemies[31].alive)
            return "Inactive slots must disappear on the next client update";
        return nullptr;
    }

    inline const char* SnapshotValidation()
    {
        Watch::Match Server, Client;
        Server.join(0);
        Client.join(1);
        Client.wood = 55;
        auto Bytes = Watch::encode(Server);
        if (Bytes.size() < 3) return "No packet to validate";
        if (Watch::decode(nullptr, 1, Client)) return "Accepted a missing packet";
        for (int n = 0; n < int(Bytes.size()); ++n)
            if (Watch::decode(Bytes.data(), n, Client)) return "Accepted a truncated packet";
        Bytes.push_back(0);
        if (Watch::decode(Bytes.data(), int(Bytes.size()), Client)) return "Accepted trailing data";
        Bytes.pop_back();
        Bytes[2] = 255; // Invalid phase, immediately after the format tag.
        if (Watch::decode(Bytes.data(), int(Bytes.size()), Client)) return "Accepted an invalid phase";
        Bytes[0] ^= 1;
        Bytes[2] = 0;
        if (Watch::decode(Bytes.data(), int(Bytes.size()), Client)) return "Accepted an unknown protocol";
        if (Client.wood != 55 || !Client.players[1].active || Client.players[0].active)
            return "A rejected packet must leave the previous client snapshot intact";
        return nullptr;
    }

    inline const char* Defeat()
    {
        Watch::Match Game;
        Game.join(0);
        Game.join(1);
        Game.ready(0);
        Game.ready(1);
        for (int Frame = 0; Frame < 60 * 180 && Game.phase == Watch::Phase::Night; ++Frame)
            Game.tick(Step);
        if (Game.phase != Watch::Phase::Lost || Game.core > 0)
            return "An undefended beacon must eventually fall";
        Game.restart(0);
        if (Game.phase != Watch::Phase::Lost) return "One of two players cannot force a restart";
        Game.restart(1);
        if (Game.phase != Watch::Phase::Day || Game.day != 1 || Game.count() != 2 ||
            Game.core != 100 || Game.remaining() != 0)
            return "Restart must preserve the roster but reset the village";
        return nullptr;
    }
}
