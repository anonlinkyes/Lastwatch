#pragma once

#include <string>
#include "FieldSlate.h"
#include "Arsenal.h"
#include "StrikeMotion.h"
#include "SpellPractice.h"
#include "Reclamation.h"
#include "MailRun.h"
#include "Wayline.h"
#include "Creel.h"
#include "Oilskin.h"
#include "KitchenGarden.h"
#include "RuthsAnswer.h"

namespace Watch
{
    constexpr int PlayerCount = 10;
    constexpr int EnemyCount = 32;
    constexpr int Magazine = 12;
    enum class Phase { Day, Night, Won, Lost };
    enum class Action { Use, Ready, Reload, Normal, Fire, Ice, Thunder, Power, Speed, Restart, Bond, Guard, Scout, Jump,
                        MakeSlate, MakeLog, MakeChart, MakeDetector, Share, Reserve, Demand, Swap, Cast, NextSpell,
                        LendLink, KeepLink, FitSole, FitSplint,
                        PennyA, PennyB=int(PennyA)+Resonance::Schools, PennyC=int(PennyB)+Resonance::Schools,
                        Count=int(PennyC)+Resonance::Schools };
    const char* rumor(int index);

    struct Fox
    {
        int owner = -1;
        int guard = 0, scout = 0, points = 0;
        bool bell = false;
    };

    struct Player
    {
        bool active = false, ready = false, depart = false, crit = false;
        float x = 1.7f, y = 0, hp = 100, yaw = 0, pitch = 0;
        float cooldown = 0, reload = 0, hurt = 0, hit = 0, down = 0, noticeTime = 0;
        int ammo = Magazine, round = 0, charges = 0, kills = 0, rank = 1, xp = 0;
        int power = 0, speed = 0, talked = 0, notice = 0, shots = 0;
        int caliber = 0, barrel = 0, optic = 0;
        int weapon = 0, other = 12, otherAmmo = 0, otherParts = 0;
        int owned = Arsenal::Starter;
        int spell = 0, lastSpell = 0, casts = 0, lastRound = 0, reaction = 0;
        // Last accepted action's primary contact. Separate from the longer
        // HUD notice, which may refer to a different enemy or a prior shot.
        int combo = 0, parries = 0;
        int impact = 0; // 0 miss, 1 terrain, 2 target
        int bladeTarget = -1; // nearest enemy actually struck by the leading edge
        int coat = 0;   // Direct training damage in tenths, only while a tagged notice is visible.
        float aimDistance = 70, castDistance = 0, switching = 0, castLock = 0, windup = 0;
        bool alternate = false, aiming = false, castHit = false;
        Resonance::State magic;
        SpellPractice::Record practice;
        // Server-only condition of equipment left in the village locker.
        int stored[Arsenal::Count] = {};
        float swingYaw = 0;
        int quest = 0, lessons = 0;
        bool armed() const { return !quest || quest>=3; }
        bool onRoad() const { return quest==1; }
        bool outside() const { return x>Road::Finish; }
        bool melee() const { return Arsenal::melee(weapon); }
        Arsenal::Stats gear() const { return Arsenal::stats(weapon,caliber,barrel,optic,power,speed); }
        int capacity() const { return Arsenal::get(weapon).magazine; }
        int parts() const { return caliber + 2*optic + 4*barrel; }
        void setParts(int code) { caliber = code&1; optic = (code>>1)&1; barrel = code>>2; }
        void topUp() { ammo = capacity(); otherAmmo = Arsenal::get(other).magazine; }
        FieldSlate slate;
        Creel::Line creel;
        int memories = 0, letters = 0, wellVote = 0, link = 0, boot = 0, song = 0;
        float stepTravel = 0;
        float reloadSeconds() const { return melee() ? 1.f : gear().reload; }
        float z = 0, vertical = 0, crouch = 0, landing = 0;
        bool sprinting = false, duck = false;
        // Local jump height is separate from the floor, derived from the
        // layout on both the server and the receiving peer.
        float floorZ=0;
        float feet() const { return floorZ+z; }
        float eyeZ() const { return feet() + 1.65f - .57f*crouch; }
        float raiseTime() const { return melee() ? .2f : gear().raise; }
        float kick() const { return gear().kick; }
        float shotDelay() const { return gear().delay; }
        float shotDamage() const { return gear().damage; }
    };

    struct Enemy
    {
        bool alive = false;
        bool crippled = false;
        float yaw = 180;
        Wild::Mind mind;
        StrikeMotion::Reaction recoil;
        bool engaged = false;
        int kind = 0, lane = 1, source = -1;
        float x = 40, y = 0, hp = 60, chill = 0, burn = 0, flash = 0, attack = 0;
    };

    struct Target
    {
        float x, y, z, radius;
    };
    // Local volumes rotate with the enemy. They have no rendered markers.
    constexpr Target Weak[3] = {{.19f,0,1.30f,.19f},{.10f,.33f,1.62f,.21f},{.15f,-.38f,2.58f,.24f}};
    constexpr Target Head[3] = {{.11f,0,1.73f,.215f},{.08f,-.09f,1.79f,.264f},{.14f,0,2.41f,.325f}};

    // Read-only acting direction for notices already delivered to this player.
    enum class Speaker { Nobody, Mira, Ada, Jo, Bram };
    enum class Delivery { Neutral, Warm, Worried, Resolve };
    struct Speech
    {
        Speaker actor=Speaker::Nobody;
        Delivery tone=Delivery::Neutral;
        float seconds=0;
    };
    Speech dialogue(const Player& p,int day=1);

    struct Hud
    {
        std::string title, objective, prompt, notice, skill, ammo, resources, health;
        std::string companion, training;
    };

    struct Match
    {
        Player players[PlayerCount];
        Enemy enemies[EnemyCount];
        Fox fox;
        int gates[3] = {};
        int day = 1, wood = 2, pending = 0, spawned = 0;
        float core = 100, clock = 0, twilight = 0, spawnTimer = 0;
        int coreParries = 0; // accepted ward deflections, modulo four
        bool ripe = true;
        bool grubs = false;
        int crop = KitchenGarden::Empty;
        bool atBed(int slot) const;
        int bait = 0;
        int pennies[3] = {}; // Empty, one of five schools, or its spent copper.
        int pennyGate(int slot) const;
        Phase phase = Phase::Day;
        unsigned seed = 0; // zero selects the original three-wave scenario
        Wild::Layout map{};
        Reclaim::Stores stores;
        unsigned marketBook=0; // one signature per market counter per day
        float nightLeft = 0;
        int relics = 0, choice = 0;
        bool epilogue = false;
        int mail = MailRun::Closed;
        bool recall = false, hornUsed = false;
        bool postNearby(int slot) const;
        // The relief expedition is a second act on the same server. The old
        // seed preserves the text and history of the watch that sent us.
        bool wayline=false, wagon=false;
        unsigned homeSeed=0;
        int relays=0, relayLane=-1;
        bool canDepart() const { return seed && !wayline && phase==Phase::Won && choice; }
        int worldDay() const { return wayline ? Wayline::worldDay(day) : day; }
        int fieldMask() const { return wayline ? relays : relics; }
        bool mustLight() const { return wayline && phase==Phase::Day && !Wayline::ready(relays,day); }
        int departures() const;
        bool yardActive() const { return seed && phase==Phase::Day && !remaining(); }
        bool yard(int slot) const;
        bool canFish(int slot) const;
        bool fishingBait() const { return grubs || (marketBook&(1u<<Market::Grain)); }
        Creel::Cast fishing(int slot) const { return {seed,worldDay(),slot,fishingBait()}; }
        void unpack(int slot);

        void setValley(unsigned value);
        int recovered() const { return (relics&1)+((relics>>1)&1)+((relics>>2)&1); }
        bool atWell(int slot) const;
        int worksite(int slot) const;
        bool pickReady(int slot) const;
        bool canChooseLink(int slot) const;
        bool configure(int slot, int caliber, int barrel, int optic);
        void begin(unsigned value, bool story);
        bool equip(int slot, int weapon, int parts);
        bool swap(int slot);
        bool cast(int slot, float yaw, float pitch);
        bool learn(int slot, int spellId);
        static constexpr float ChangeSeconds = .36f;
        static constexpr float BladeContact = .13f;
        static constexpr float CacheX = 16.25f, CacheY = .96f;
        int votesFor(int option) const;
        float duration() const { return wayline ? Wayline::duration(day) : 34.f+day*8.f; }

        bool join(int slot);
        void leave(int slot);
        void tick(float dt);
        void move(int slot, float dx, float dy);
        float pace(int slot, bool running, bool crouching, bool aiming, bool firing);
        bool fire(int slot, float yaw, float pitch);
        void reload(int slot);
        void select(int slot, int round);
        void use(int slot);
        void ready(int slot);
        void upgrade(int slot, int perk);
        void restart(int slot);
        void act(int slot, Action action);

        int stage(int lane) const;
        int remaining() const;
        int count() const;
        float night() const { return twilight; }
        Hud hud(int slot) const;

    private:
        // Night-long conditions live on the server. A repair cannot erase a hit.
        bool bellTrial = false, ownerWeakKill = false, bellReady = false;
        // A departure forfeits unfinished assists. Nothing in this tally is
        // copied to an open post, reconnect kit, snapshot or dawn checkpoint.
        struct NightAid
        {
            unsigned contributors[EnemyCount]={};
            int killXP[PlayerCount]={}, credits[PlayerCount]={};
        } aid;
        // A cast can briefly outlast dawn. Reset its credit on the next cast.
        bool wardAssisted[PlayerCount]={};
        void forgetAid(int slot);
        void trainFox(int slot, Action action);
        bool enabled(int slot) const;
        int nearSite(int slot) const;
        void resolveVotes();
        void takeRoad();
        void useRelay(int slot,int id);
        float returnSide[PlayerCount]{};
        void returnHome(float dt);
        void readPost();
        void signalHorn();
        void damage(Enemy& enemy, float amount, int slot);
        void advance(Enemy& enemy, float dt);
        bool ringPenny(Enemy& striker);
        void connectHit(int slot,int index,float amount,float factor,int element,
                        bool precision,bool legs,const Resonance::Cast* binding=nullptr,bool primary=true);
        void swing(int slot);
        void work(int slot,int id);
        float protect(float amount,float x,float y,const Player* recipient);
        void releasePractice(int slot,int index,float dealt,bool preciseArc);
        void spawn();
        void noise(const Player& p, float radius);
        void decide(int slot, int option);
        void dawn();
    };
}
