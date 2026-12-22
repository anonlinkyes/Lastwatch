#include "WatchGame.h"
#include "WatchCollision.h"
#include "FoxTraining.h"
#include "LastBoot.h"
#include "JoSong.h"
#include "MarketLedger.h"
#include "WillPenny.h"
#include "Mercy.h"
#include "LetterCache.h"
#include "FerryLink.h"
#include "Road.h"
#include "HordeMotion.h"
#include <algorithm>
#include <cmath>

namespace Watch
{
namespace
{
    constexpr float Degrees = .01745329252f;
    constexpr int Grove = 3;
    constexpr int Mira = 4;
    constexpr int Beacon = 5;
    constexpr int Well = 6, Camp = 7, Find = 8, Record = 11, Letter=Record+4;

    float squared(float x, float y) { return x*x + y*y; }
    float laneY(int lane) { return (lane-1)*6.f; }
    float strikeReach(int kind) { return kind==2 ? 2.6f : 1.45f; }
    bool validSlot(int slot) { return slot >= 0 && slot < PlayerCount; }

    // An attacker at the beacon can already be partway through a strike
    // when the new controller arrives. Leave its target and timer alone.
    // Keep the normal post if there's room, otherwise enter from the rear.
    void nightPost(const Match& town,Player& guest)
    {
        constexpr float buffer=2.f;
        const auto room=[&](float x,float y)
        {
            if(squared(x,y)<1.4f*1.4f || squared(x-3.f,y+4.f)<1.f ||
               (std::abs(x-3.f)<1.25f && std::abs(y-4.f)<1.25f)) return -100.f;
            float tx=x,ty=y;
            Wild::pushOut(town.map,tx,ty,.5f);
            if(tx!=x || ty!=y) return -100.f;
            for(const auto& other:town.players)
                if(other.active && &other!=&guest && squared(other.x-x,other.y-y)<1.f) return -100.f;
            float margin=buffer;
            for(const auto& foe:town.enemies)
                if(foe.alive)
                    margin=std::min(margin,std::sqrt(squared(foe.x-x,foe.y-y))-strikeReach(foe.kind));
            return margin;
        };
        float best=room(guest.x,guest.y);
        if(best>=buffer) return;

        // These strips face the approaches and stay inside the barricades.
        // In a complete encirclement retain the most space we can find.
        const float side=guest.y<0 ? -1.f:1.f;
        for(float row:{1.75f,3.f,4.25f,5.5f,6.625f})
        for(float sign:{side,-side})
        for(float x:{-1.75f,-3.f,-4.25f,0.f,1.25f})
        {
            const float y=sign*row;
            const float space=room(x,y);
            if(space<=best) continue;
            best=space;
            guest.x=x; guest.y=y;
            if(best>=buffer) return;
        }
    }

    void grantExperience(Player& p,int amount)
    {
        p.xp+=amount;
        if(p.xp>=5) { p.xp-=5; ++p.rank; }
    }
    bool besidePip(const Player& p) { return squared(p.x-4.3f, p.y+3.f) <= 2.45f*2.45f; }

    enum Message { Clue = 1, Harvest, Built, Stronger, Fix, Empty, NeedWood, OutOfMagic, RepairBeacon, Learned, Loot,
                   Bonded, GuardLesson, ScoutLesson, BellEarned, BellRang,
                   MadeSlate, MadeLog, MadeChart, MadeDetector, NoParts, CampWord,
                   Book, Regulator, Hinge, Chair, Dispatch, Case, Radio, ClassReply,
                   DryWell, WellVote, Water, Fitted, NoRefit, NoMarket, Later, ReadyWell,
                   ForgeLocked, Combust, LowCharge, Warded, Satchel, Wake, GunRack, GoRack, LearnedSpell, NoBlood, Mended, Stitch, BellSwitch, WinterBook, Ivo, LinkStory, LampReturn, KindlingHit, IceHit, WireHit, BloodReturn,
                   Chop, CutPine, Chip, Mined, Pry, Hoard, Ledger, RestOrder, CutOrder, MineOrder, NeedAxe, FaceSite, Plated, PostWord, PostHorn,
                   Arrival, NeedSignal, Broadcast, RelayBusy, Supplies, Departure,
                   FishBase=80, TurnBed=90, BaitHung, BaitTaken, Supper };
    static_assert(Departure==FishBase && FishBase+int(Creel::Already)<TurnBed && Supper+1==Oilskin::First);
    static_assert(Answer::Mounted==Oilskin::Last+1 && JoSong::ReceiveCoil<=255);
    void notify(Player& p, int message, float seconds = 2.4f)
    {
        p.coat=0;
        p.notice = message;
        p.noticeTime = seconds;
    }

    void clearCoat(Player& p)
    {
        if(p.coat) notify(p,0,0);
    }

    // Training only reports direct contact against a fresh target. No
    // combatant, persistent status, health transfer or reward pathway.
    void strikeCoat(Player& p,int code,float damage)
    {
        notify(p,code,Oilskin::Duration);
        p.coat=int(std::round(damage*10.f));
        p.hit=0;
        p.crit=false;
    }

    void stowRod(Player& p)
    {
        if(!p.creel.active()) return;
        p.creel.cancel();
        if(p.notice==FishBase+int(Creel::CastOff) || p.notice==FishBase+int(Creel::Hooked))
            p.noticeTime=0.f;
    }

    // A ray from the shooter's eye against an axis-aligned ellipsoid.
    // Return the entry distance so a closer attacker shields the ones behind it.
    float entry(float x, float y, float z, float vx, float vy, float vz,
                float rx, float ry, float rz)
    {
        x /= rx; y /= ry; z /= rz;
        vx /= rx; vy /= ry; vz /= rz;
        const float a = vx*vx + vy*vy + vz*vz;
        const float b = x*vx + y*vy + z*vz;
        const float c = x*x + y*y + z*z - 1.f;
        if (c <= 0) return 0;
        const float discriminant = b*b - a*c;
        if (b >= 0 || discriminant < 0) return 10000.f;
        return (-b - std::sqrt(discriminant))/a;
    }
}

Speech dialogue(const Player& p,int day)
{
    if(!p.active || p.hp<=0 || !(p.noticeTime>0)) return {};
    switch(p.notice)
    {
    case Clue: return {Speaker::Mira,Delivery::Resolve,9};
    case LinkStory:
        // The link also produces short non-dialogue messages during combat.
        if(p.link!=FerryLink::Asked && p.link!=FerryLink::Lent && p.link!=FerryLink::Kept) return {};
        return {Speaker::Mira,Delivery::Worried,10};
    case CampWord:
        return {Speaker::Ada,p.link==FerryLink::FrostUsed || p.link==FerryLink::MendUsed ?
            Delivery::Warm:Delivery::Worried,9};
    case RestOrder:
        if(day>=3) return {};
        return {Speaker::Bram,Delivery::Warm,5};
    case CutOrder: case MineOrder: return {Speaker::Bram,Delivery::Resolve,5};
    case LastBoot::SoleWord: case LastBoot::SplintWord: return {Speaker::Bram,Delivery::Warm,7};
    case JoSong::Question: return {Speaker::Jo,Delivery::Warm,JoSong::NoticeSeconds};
    case JoSong::Reply: return {Speaker::Jo,Delivery::Worried,JoSong::NoticeSeconds};
    case JoSong::Chorus: return {Speaker::Jo,Delivery::Warm,JoSong::NoticeSeconds};
    default: return {};
    }
}

bool Answer::earned(const Match& match,int slot)
{
    if(!match.seed || !(match.relics&Regulator) || !validSlot(slot)) return false;
    const auto& p=match.players[slot];
    return p.active && Arsenal::has(p.owned,Weapon) &&
        p.practice.marks[Lightning]==SpellPractice::Needed && p.practice.marks[Blood]==SpellPractice::Needed;
}

bool Answer::fitted(const Match& match,int slot,int weapon)
{
    return weapon==Weapon && earned(match,slot);
}

const char* Answer::clue(const Match& match,int slot)
{
    if(!match.seed || !validSlot(slot)) return "";
    const auto& p=match.players[slot];
    if(p.practice.marks[Lightning]!=SpellPractice::Needed) return "Recover Ruth's other call by training Lightning.";
    if(p.practice.marks[Blood]!=SpellPractice::Needed) return "Find the other end of the wire by training Blood.";
    if(!(match.relics&Regulator)) return "Find the station regulator. Its needle follows your pulse.";
    if(!Arsenal::has(p.owned,Weapon)) return "Build a Rail Lance. The two memories show how to wind its coil.";
    return "With Live Wire ready, a precise Arc shot heals one keeper within 5 m by up to 8 HP.";
}

namespace
{
    // Choose just one wounded keeper. Slot order breaks ties consistently
    // across hosts. The line cannot cross the beacon or a closed gate.
    int answerPulse(Match& match,int slot)
    {
        const auto& source=match.players[slot];
        int recipient=-1;
        float lowest=100.f;
        for(int i=0;i<PlayerCount;++i)
        {
            const auto& target=match.players[i];
            if(!target.active || target.hp<=0 || target.down>0 || target.hp>=lowest) continue;
            if(squared(source.x-target.x,source.y-target.y)>Answer::Reach*Answer::Reach) continue;
            if(Arsenal::blocked(source.x,source.y,target.x,target.y,match.gates)) continue;
            lowest=target.hp;
            recipient=i;
        }
        if(recipient>=0)
            match.players[recipient].hp=std::min(100.f,lowest+Answer::Heal);
        return recipient;
    }
}

const char* rumor(int index)
{
    static constexpr const char* Notes[] = {
        "Mira: A cord binds the bones inside their ribs. Fire burns through it. One of them walked the old rail line knocking pins into the ground.",
        "Mira: The drowned breathe through a sac under one shoulder. Frost slows them. Their charges still tick in time with the station clock.",
        "Mira: A warden's horn is brittle at the root. Thunder jumps between them. Bring back the timber they carry. We can use it at the well.",
        "Ada: At low water we hear schoolchildren through the pipes. Yesterday they read the roll. One of the teachers has Hal's last name."
    };
    return index >= 0 && index < 4 ? Notes[index] : "";
}

void Match::setValley(unsigned value)
{
    seed = homeSeed = value;
    marketBook=0;
    map = seed ? Wild::layout(seed) : Wild::Layout{};
}

bool Match::configure(int slot, int caliber, int barrel, int optic)
{
    if (!enabled(slot)) return false;
    auto& p = players[slot];
    if (!p.armed() || p.melee() || p.switching>0 || p.castLock>0 || phase != Phase::Day || p.reload > 0 || p.cooldown > 0 ||
        caliber < 0 || caliber > 1 || barrel < 0 || barrel > 2 || optic < 0 || optic > 1)
    {
        notify(p,NoRefit);
        return false;
    }
    p.caliber = caliber;
    p.barrel = barrel;
    p.optic = optic;
    notify(p,Fitted);
    return true;
}

bool Match::join(int slot)
{
    if (!validSlot(slot) || players[slot].active) return false;
    forgetAid(slot);
    Player& p = players[slot];
    p = Player{};
    p.active = true;
    p.y = ((slot+1)/2) * ((slot%2) ? 1.1f : -1.1f);
    if(seed && slot>0 && phase==Phase::Night) nightPost(*this,p);
    else if (wayline) notify(p,Arrival,10.f);
    return true;
}

void Match::forgetAid(int slot)
{
    for(auto& mask:aid.contributors) mask&=~(1u<<slot);
    aid.credits[slot]=aid.killXP[slot]=0;
    wardAssisted[slot]=false;
}

void Match::leave(int slot)
{
    if (!validSlot(slot)) return;
    forgetAid(slot);
    players[slot] = Player{};
    if (fox.owner == slot)
    {
        fox.owner = -1;
        bellTrial = ownerWeakKill = bellReady = false;
    }
    for (Enemy& e : enemies) if (e.source == slot) e.source = -1;
    if (!count()) *this = Match{};
    else resolveVotes();
}

int Match::count() const
{
    int n = 0;
    for (const Player& p : players) if (p.active) ++n;
    return n;
}

int Match::remaining() const
{
    int n = pending;
    for (const Enemy& e : enemies) if (e.alive) ++n;
    return n;
}

bool Match::enabled(int slot) const
{
    return validSlot(slot) && players[slot].active && players[slot].hp > 0
        && (phase == Phase::Day || phase == Phase::Night);
}

bool Match::yard(int slot) const
{
    if(!validSlot(slot)) return false;
    const auto& p=players[slot];
    return p.active && p.hp>0 && p.coat>0 && p.noticeTime>0 && Oilskin::tagged(p.notice) && yardActive();
}

int Match::stage(int lane) const
{
    if (lane < 0 || lane >= 3 || gates[lane] <= 0) return 0;
    return gates[lane] > 60 ? 2 : 1;
}

float Match::pace(int slot, bool running, bool crouching, bool aiming, bool firing)
{
    if (!enabled(slot)) return 0;
    Player& p = players[slot];
    if (recall && p.outside()) return 0;
    if(aiming || firing) stowRod(p);
    p.duck = crouching;
    p.aiming = aiming && p.armed() && !p.melee() && p.reload<=0 && p.switching<=0 && p.castLock<=0;
    p.sprinting = running && !crouching && p.crouch < .1f && !aiming && !firing &&
                  p.cooldown <= 0.f && p.reload <= 0.f && p.switching<=0 && p.castLock<=0;
    if (crouching || p.crouch > .5f) return aiming ? 1.65f : 2.25f;
    return p.sprinting ? 8.5f : aiming ? 2.6f : 5.4f;
}

void Match::move(int slot, float dx, float dy)
{
    if (!enabled(slot) || !std::isfinite(dx) || !std::isfinite(dy)) return;
    Player& p = players[slot];
    if (p.onRoad())
    {
        const float oldX=p.x;
        p.x+=dx; p.y+=dy;
        Road::clamp(p.x,p.y,p.z,p.crouch,oldX);
        if (!(p.lessons&2) && p.x<=Road::SparkX+2.f)
        {
            p.lessons|=2;
            p.spell=0;
            notify(p,Wake,7);
        }
        if (p.x<=Road::Finish+.001f)
        {
            p.quest=2;
            p.slate.visit(p.x,p.y,map);
            notify(p,GoRack,6);
        }
        return;
    }
    if (p.outside() && recall) return;
    // Re-open the same road at the striped posts. Enter through the mouth
    // of the pass only. The rest of the town retains its old boundaries.
    if (seed && !wayline && phase==Phase::Day && mail>=MailRun::First && !recall && p.armed() &&
        (p.outside() || (p.x+dx>Road::Finish && std::abs(p.y+dy)<=Road::width(Road::Finish))))
    {
        const float oldX=p.x;
        p.x+=dx; p.y+=dy;
        Road::clamp(p.x,p.y,p.z,p.crouch,oldX);
        return;
    }
    auto clear = [&](float x, float y)
    {
        if (squared(x,y) < 1.33f*1.33f || squared(x-3,y+4) < .66f*.66f) return false;
        for (int lane = 0; lane < 3; ++lane)
            if (gates[lane] && std::abs(y-laneY(lane)) < 2.52f && std::abs(x-10) < .62f) return false;
        return true;
    };
    const float oldX = p.x, oldY = p.y;
    const float sides=Wild::sideLimit(seed);
    const bool market=map.market() && (Market::outer(oldX,oldY) || Market::outer(oldX+dx,oldY+dy));
    // Bound travel in either local axis to less than a jamb thickness.
    // The normal 60 Hz sprint takes one step, a long knock cannot tunnel.
    const int steps=market ? int(std::clamp(std::ceil(std::max(std::abs(dx),std::abs(dy))/.15f),1.f,1024.f)):1;
    if(market && std::max(std::abs(dx),std::abs(dy))>150.f) return;
    for(int n=0;n<steps;++n)
    {
        float x = std::clamp(p.x+dx/steps,Wild::westLimit(seed),31.f);
        float y = std::clamp(p.y+dy/steps,-sides,sides);
        if(seed) Wild::pushOut(map,x,y);
        if(clear(x,p.y)) p.x=x;
        if(clear(p.x,y)) p.y=y;
    }
    if(market)
    {
        const auto ground=Market::support(p.x,p.y);
        if(p.z>0) p.z=std::clamp(p.feet()-ground.ground,0.f,1.f);
        p.floorZ=ground.ground;
        if(p.z==0 && p.vertical<0) p.vertical=0;
    }
    else p.floorZ=0;
    if (!seed) return;
    if(p.creel.active() && !Creel::inReach(p.x,p.y,Creel::Slack)) stowRod(p);
    p.slate.visit(p.x,p.y,map);
    if (phase == Phase::Night && p.z == 0)
    {
        p.stepTravel += std::sqrt(squared(oldX-p.x,oldY-p.y));
        if (p.stepTravel > (p.sprinting ? 1.38f : .93f))
        {
            noise(p,LastBoot::footsteps(p));
            p.stepTravel = 0;
        }
    }
}

void Match::noise(const Player& p, float radius)
{
    if (!seed || phase != Phase::Night) return;
    for (Enemy& e : enemies)
        if (e.alive) Wild::hear(e.mind,e.x,e.y,p.x,p.y,radius);
}

int Match::nearSite(int slot) const
{
    const Player& p = players[slot];
    float closest = 2.45f*2.45f;
    int result = -1;
    auto site = [&](int id, float x, float y)
    {
        const float d = squared(p.x-x, p.y-y);
        if (d < closest) { result = id; closest = d; }
    };
    for (int i = 0; i < 3; ++i) site(i,10,laneY(i));
    if (phase == Phase::Day) { site(Grove,3,4); site(Mira,3,-4); }
    if (core < 100) site(Beacon,0,0);
    if (seed)
    {
        const int memory = wayline ? -1 : Mercy::nearby(p.x,p.y);
        if (memory >= 0) return Record + memory;
        const int letter=wayline ? -1 : Letters::nearby(map,p.x,p.y);
        if(letter>=0) return Letter+letter;
        for (int i=0; i<3; ++i)
            if (wayline ? phase==Phase::Day : !(relics & (1<<i))) site(Find+i,map.relics[i].x,map.relics[i].y);
        if (phase == Phase::Day)
        {
            site(Well,Wild::Well.x,Wild::Well.y);
            site(Camp,map.camp.x,map.camp.y);
        }
    }
    return result;
}

bool Match::canChooseLink(int slot) const
{
    return seed && !wayline && phase==Phase::Day && enabled(slot) && players[slot].talked==day &&
        players[slot].link==FerryLink::Heard && nearSite(slot)==Mira;
}

bool Match::atWell(int slot) const
{
    return seed && phase == Phase::Day && enabled(slot) && nearSite(slot) == Well;
}

bool Match::atBed(int slot) const
{
    return seed && phase==Phase::Day && !epilogue && !recall && enabled(slot) && nearSite(slot)==Grove;
}

int Match::pennyGate(int slot) const
{
    if(!seed || phase!=Phase::Day || epilogue || recall || !enabled(slot)) return -1;
    const auto& p=players[slot];
    if(!p.armed() || p.ready || p.creel.active()) return -1;
    const int lane=nearSite(slot);
    return Penny::validLane(lane) && gates[lane]>0 ? lane : -1;
}

int Match::votesFor(int option) const
{
    int n = 0;
    for (auto& p : players) if (p.active && p.wellVote == option) ++n;
    return n;
}

void Match::decide(int slot, int option)
{
    if (!atWell(slot) || relics != 7 || choice || option < 1 || option > 3) return;
    auto& voter = players[slot];
    if (option == 1 && wood < 2) { notify(voter,NeedWood); return; }
    voter.wellVote = option;
    if (votesFor(option)*2 <= count()) { notify(voter,WellVote); return; }
    choice = option;
    if (choice == 1) wood -= 2;
    if (choice == 2) core = std::min(100.f,core+35);
    if (choice == 3) for (int& gate : gates) gate = 120;
    for (Player& p : players)
    {
        if (!p.active) continue;
        p.wellVote = 0;
        if (choice == 3 && std::abs(p.x-10) < .62f)
            for (int lane=0; lane<3; ++lane)
                if (std::abs(p.y-laneY(lane)) < 2.52f) p.x = p.x <= 10 ? 9.3f : 10.7f;
        notify(p,Water,9);
    }
    if (epilogue) phase = Phase::Won;
}

int Match::worksite(int slot) const
{
    if(!seed || !enabled(slot) || phase!=Phase::Day || epilogue) return -1;
    const auto& p=players[slot];
    if(!p.armed() || nearSite(slot)>=0) return -1;
    return Reclaim::nearby(map,p.x,p.y);
}

bool Match::pickReady(int slot) const
{
    if(worksite(slot)!=Reclaim::Vein) return false;
    const auto& p=players[slot];
    return p.weapon==Reclaim::Tool &&
        Reclaim::facing(map,Reclaim::Vein,p.x,p.y,p.yaw);
}

void Match::work(int slot,int id)
{
    auto& p=players[slot];
    if(id==Reclaim::Board)
    {
        if(day>=3) { notify(p,RestOrder); return; }
        stores.rotate();
        for(auto& ally:players) if(ally.active) notify(ally,RestOrder+stores.order,5);
        return;
    }
    if(id==Reclaim::Coffer)
    {
        if(!stores.strike(id,wood)) { notify(p,Ledger,8); return; }
        if(stores.stage[id]==1) { notify(p,Pry,7); return; }
        for(auto& ally:players) if(ally.active)
        {
            ally.charges=std::min(65535,ally.charges+Reclaim::CacheCharges);
            notify(ally,Hoard,8);
        }
        return;
    }
    if((id!=Reclaim::Pine && id!=Reclaim::Vein) || stores.stage[id]>=2) return;
    if(p.weapon!=Reclaim::Tool) { notify(p,NeedAxe); return; }
    if(!Reclaim::facing(map,id,p.x,p.y,p.yaw)) { notify(p,FaceSite); return; }
    // Use and primary attack both feed the normal swing. The server checks
    // reach, angle and remaining material again when the tool actually lands.
    fire(slot,p.yaw,p.pitch);
}

bool Match::postNearby(int slot) const
{
    if (!enabled(slot) || phase!=Phase::Day || recall || !seed || wayline) return false;
    const Player& p=players[slot];
    if (!p.armed() || !MailRun::nearStep(seed,mail,p.x,p.y)) return false;
    // At the edge of town an unclaimed relic can share the interaction
    // radius of the box. Leave the closer of the two available.
    const int site=nearSite(slot);
    if (site<0) return true;
    if (site>=Find && site<Record)
    {
        const auto& relic=map.relics[site-Find];
        return squared(p.x-MailRun::Post.x,p.y-MailRun::Post.y)<squared(p.x-relic.x,p.y-relic.y);
    }
    return false;
}

void Match::readPost()
{
    if (mail<MailRun::Offered || mail>=MailRun::Delivered) return;
    ++mail;
    for (Player& watcher:players) if (watcher.active) notify(watcher,PostWord,9.f);
}

void Match::signalHorn()
{
    if (!seed || mail!=MailRun::Delivered || hornUsed) return;
    int incoming=0;
    bool near=false;
    for (const Enemy& e:enemies) if (e.alive && e.x>11.f) { ++incoming; near|=e.x<20.f; }
    if (incoming<3 || (wayline && !near)) return;
    // June's call echoes off the old sorting shed. Sight and louder reports
    // still override the memory. The horn cannot force an enemy to turn.
    hornUsed=true;
    for (Enemy& e:enemies) if (e.alive && e.x>11.f)
        Wild::hear(e.mind,e.x,e.y,24.f,0.f,22.f);
    for (Player& watcher:players) if (watcher.active && watcher.noticeTime<=0)
        notify(watcher,PostHorn,4.f);
}

void Match::returnHome(float dt)
{
    bool outside=false;
    for (int i=0;i<PlayerCount;++i)
    {
        auto& p=players[i];
        if (!p.active || !p.outside()) continue;
        // Run back on the same road. In the two straight sections the path
        // goes around, never through, the overturned cart and fallen pine.
        const float old=p.x;
        const float x=std::max(Road::Finish,old-7.65f*dt);
        const float skirt=Road::ramp(x,81.f,87.f)*(1.f-Road::ramp(x,120.f,127.f));
        const float y=Road::center(x)+returnSide[i]*1.97f*skirt;
        p.y+=std::clamp(y-p.y,-7.7f*dt,7.7f*dt);
        p.x=x;
        Road::clamp(p.x,p.y,p.z,p.crouch,old);
        p.sprinting=p.outside();
        p.aiming=false;
        p.duck=std::abs(p.x-Road::DuckX)<.60f && std::abs(p.y-Road::center(Road::DuckX))<Road::LogHalfWidth;
        outside|=p.outside();
        if (!p.outside()) p.slate.visit(p.x,p.y,map);
    }
    if (outside) return;
    resolveVotes();
}

bool Match::canFish(int slot) const
{
    if(!seed || !enabled(slot) || phase!=Phase::Day || epilogue || recall) return false;
    const auto& p=players[slot];
    if(!p.armed() || p.aiming || p.reload>0 || p.switching>0 || p.castLock>0 || p.windup>0) return false;
    return p.creel.active() ? Creel::inReach(p.x,p.y,Creel::Slack) : Creel::facing(p.x,p.y,p.yaw);
}

void Match::use(int slot)
{
    if (!enabled(slot)) return;
    Player& p = players[slot];
    clearCoat(p);
    if(p.onRoad())
    {
        if(!(p.lessons&1) && squared(p.x-Road::SatchelX,p.y-Road::center(Road::SatchelX)-Road::SatchelOffset)<6.25f)
        {
            p.lessons|=1;
            p.charges+=4;
            notify(p,Satchel,8);
        }
        return;
    }
    if (p.quest==2 && squared(p.x-CacheX,p.y-CacheY)<6.25f)
    {
        p.quest=3; p.topUp();
        p.charges+=4;
        notify(p,GunRack,6);
        return;
    }
    if (canFish(slot))
    {
        const auto action=p.creel.use(fishing(slot));
        if(action!=Creel::None) notify(p,FishBase+int(action),action==Creel::Landed?5.f:2.4f);
        return;
    }
    if (postNearby(slot)) { readPost(); return; }
    if(const int market=Market::stall(*this,p); market>=0)
    {
        notify(p,Market::use(*this,p,market),7.f);
        return;
    }
    const int site = nearSite(slot);
    if (site < 0)
    {
        const int id=worksite(slot);
        if(id>=0) work(slot,id);
        else if(JoSong::hatch(*this,p)) notify(p,JoSong::visit(p),JoSong::NoticeSeconds);
        else if(LastBoot::trained(*this))
        {
            const int item=LastBoot::site(*this,p);
            if(item)
            {
                if(p.boot<LastBoot::Both) p.boot|=item;
                notify(p,item==LastBoot::Patterns ? LastBoot::RackWord:LastBoot::BeamWord,7.f);
            }
        }
        return;
    }
    if(site>=Letter)
    {
        const int id=site-Letter;
        const bool first=Letters::inspect(p.letters,id);
        notify(p,Stitch+(first && p.letters==Letters::All ? 3 : id),9.f);
    }
    else if (site >= Record)
    {
        const int id = site-Record;
        const bool first = Mercy::inspect(p.memories,id);
        if(!first && id==Mercy::Radio && FerryLink::listen(p.link,p.memories))
            notify(p,LinkStory,10.f);
        else notify(p,first && p.memories == Mercy::All ? ClassReply : Chair+id,9.f);
    }
    else if (site >= Find)
    {
        const int item = site-Find;
        if (wayline) { useRelay(slot,item); return; }
        relics |= 1 << item;
        for (Player& other : players) if (other.active) notify(other,Book+item,8.f);
    }
    else if (site == Well)
    {
        if (wayline) unpack(slot);
        else notify(p,choice ? Water : relics == 7 ? ReadyWell : DryWell,6);
    }
    else if (site == Camp)
    {
        if (choice == 2) { notify(p,NoMarket); return; }
        p.slate.hear(FieldSlate::CampStory);
        notify(p,CampWord,9);
    }
    else if (site == Grove)
    {
        if(!ripe && seed && !grubs && !epilogue)
        {
            grubs=true;
            for(auto& Other:players) if(Other.active) notify(Other,TurnBed,4.f);
            return;
        }
        if(grubs && atBed(slot))
        {
            const int pick=KitchenGarden::row(p.x,p.y,p.yaw);
            if(pick==KitchenGarden::Empty || pick==crop) { notify(p,TurnBed,4.f); return; }
            crop=pick;
            for(auto& keeper:players) if(keeper.active) notify(keeper,TurnBed,4.f);
            return;
        }
        if (!ripe) { notify(p,Empty); return; }
        ripe = false;
        wood += 4;
        notify(p,Harvest);
    }
    else if (site == Mira)
    {
        if (seed && !wayline && mail==MailRun::Closed) mail=MailRun::Offered;
        const bool daily=p.talked!=day;
        if (daily) { p.talked = day; p.charges += 8; }
        p.slate.hear(day-1);
        if(!daily && seed && !wayline && FerryLink::ask(p.link,p.letters)) notify(p,LinkStory,10);
        else notify(p,Clue,9);
    }
    else if (site == Beacon)
    {
        if (wood < 2) { notify(p,NeedWood); return; }
        wood -= 2;
        core = std::min(100.f,core+30);
        notify(p,RepairBeacon);
    }
    else if (gates[site] < 120)
    {
        const int before = stage(site);
        const bool plate=seed && before && stores.iron>0;
        if (!plate && wood < 2) { notify(p,NeedWood); return; }
        if(plate) --stores.iron;
        else wood -= 2;
        gates[site] = std::min(120,gates[site]+60);
        // Nobody can end up inside a newly constructed barrier.
        for (Player& other : players)
            if (other.active && std::abs(other.y-laneY(site)) < 2.52f && std::abs(other.x-10) < .62f)
                other.x = other.x <= 10 ? 9.3f : 10.7f;
        notify(p,plate ? Plated : before == 0 ? Built : (before == 1 ? Stronger : Fix));
    }
    else if(seed && phase==Phase::Day && !epilogue && gates[site]==120 && p.creel.dress(bait,site))
        notify(p,BaitHung,4.f);
}

int Match::departures() const
{
    int votes=0;
    for (const auto& p:players) if (p.active && p.depart) ++votes;
    return votes;
}

void Match::takeRoad()
{
    Match camp;
    camp.setValley(Wayline::nextSeed(seed));
    camp.wayline=true;
    camp.homeSeed=seed;
    camp.relics=relics;
    camp.choice=choice;
    camp.fox=fox;
    camp.mail=mail;
    for (int i=0;i<PlayerCount;++i)
    {
        const auto& from=players[i];
        if (!from.active) continue;
        camp.join(i);
        auto& to=camp.players[i];
        // Carry the permanent kit and personal history. Leave timers, stale
        // projectiles and input edges behind, including a half-finished swap.
        to.rank=from.rank; to.xp=from.xp; to.power=from.power; to.speed=from.speed;
        to.kills=from.kills;
        to.charges=std::clamp(from.charges,0,16);
        to.weapon=from.weapon; to.other=from.other; to.owned=from.owned;
        to.setParts(from.parts()); to.otherParts=from.otherParts;
        to.alternate=from.alternate;
        to.round=to.charges ? from.round : 0;
        to.topUp();
        to.spell=from.spell;
        to.practice=from.practice;
        to.creel.rank=from.creel.rank;
        to.practice.countedWard=false;
        to.memories=from.memories; to.letters=from.letters; to.link=from.link;
        to.boot=from.boot; to.song=from.song;
        to.slate.upgrades=from.slate.upgrades;
        notify(to,Arrival,10.f);
    }
    *this=camp;
}

void Match::useRelay(int slot,int id)
{
    if (!wayline || phase!=Phase::Day || !enabled(slot)) return;
    if (!Wayline::canLight(relays,day,id))
    {
        notify(players[slot],RelayBusy,5.f);
        return;
    }
    relays|=1<<id;
    relayLane=id;
    for (auto& p:players) if (p.active) notify(p,Broadcast,10.f);
}

void Match::unpack(int slot)
{
    if (!wayline || !atWell(slot)) return;
    if (wagon) { notify(players[slot],Departure,8.f); return; }
    wagon=true;
    if (choice==1) stores.iron=std::min(63,stores.iron+2);
    if (choice==3) wood+=4;
    for (auto& p:players) if (p.active)
    {
        if (choice==2) p.charges=std::min(65535,p.charges+8);
        notify(p,Supplies,7.f);
    }
}

void Match::ready(int slot)
{
    if (canDepart() && validSlot(slot) && players[slot].active)
    {
        auto& p=players[slot];
        p.ready=false;
        p.depart=!p.depart;
        resolveVotes();
        return;
    }
    if (!enabled(slot) || phase != Phase::Day || epilogue || recall) return;
    if (!players[slot].armed()) { notify(players[slot],GoRack); return; }
    if (mustLight()) { notify(players[slot],NeedSignal,5); return; }
    clearCoat(players[slot]);
    players[slot].ready = !players[slot].ready;
    resolveVotes();
}

void Match::restart(int slot)
{
    if (!validSlot(slot) || !players[slot].active || (phase != Phase::Lost && phase != Phase::Won)) return;
    players[slot].depart=false;
    players[slot].ready = !players[slot].ready;
    resolveVotes();
}

void Match::resolveVotes()
{
    if (phase == Phase::Night || (phase == Phase::Day && epilogue) || mustLight()) return;
    if (canDepart() && departures()*2>count()) { takeRoad(); return; }
    int votes = 0;
    for (const Player& p : players) if (p.active && p.ready) ++votes;
    if (!recall && votes*2 <= count()) return;
    if (phase != Phase::Day)
    {
        Match fresh;
        fresh.setValley(wayline ? homeSeed : seed);
        for (int i = 0; i < PlayerCount; ++i) if (players[i].active) fresh.join(i);
        *this = fresh;
        return;
    }
    if (seed && mail>=MailRun::First)
    {
        bool away=false;
        for (int i=0;i<PlayerCount;++i)
        {
            const Player& p=players[i];
            if (!p.active || !p.outside()) continue;
            if (!recall) returnSide[i]=(p.y>=Road::center(p.x)) ? 1.f : -1.f;
            away=true;
        }
        if (away) { recall=true; return; }
    }
    // A majority already called the watch. A late join does not strand the party.
    const bool carryHorn=recall && mail==MailRun::Return;
    recall=false;
    hornUsed=false;
    phase = Phase::Night;
    aid={};
    for(auto& PlayerState:players) PlayerState.creel.cancel();
    const bool bonded = validSlot(fox.owner) && players[fox.owner].active;
    bellTrial = bonded && !fox.bell;
    ownerWeakKill = false;
    bellReady = bonded && fox.bell;
    if (bonded) players[fox.owner].charges += FoxTraining::skills(fox).charges;
    pending = seed ? 0 : (6 + 4*day) * (count()+1) / 2;
    nightLeft = seed ? duration() : 0.f;
    spawned = 0;
    spawnTimer = 1.f;
    for (Player& p : players)
    {
        p.ready = false;
        p.wellVote = 0;
        p.topUp();
        clearCoat(p);
        p.cooldown=p.reload=p.windup=p.noticeTime=0;
    }
    if (carryHorn) readPost();
}

void Match::select(int slot, int round)
{
    if (!enabled(slot) || round < 0 || round > 3) return;
    Player& p = players[slot];
    if (round && !p.charges) { p.round = 0; notify(p,OutOfMagic); return; }
    clearCoat(p);
    p.round = round;
}

void Match::reload(int slot)
{
    if (!enabled(slot)) return;
    Player& p = players[slot];
    if (p.armed() && !p.melee() && p.switching<=0 && p.castLock<=0 && p.ammo < p.capacity() && p.reload <= 0)
    {
        clearCoat(p);
        p.reload=p.reloadSeconds();
    }
}

void Match::upgrade(int slot, int perk)
{
    if (!enabled(slot) || (perk != 0 && perk != 1)) return;
    Player& p = players[slot];
    if (p.rank <= p.power+p.speed+1) return;
    if (perk == 0) ++p.power;
    else
    {
        const float remaining = p.reload/p.reloadSeconds();
        ++p.speed;
        p.reload = remaining*p.reloadSeconds();
    }
    notify(p,Learned);
}

void Match::trainFox(int slot, Action action)
{
    if (phase != Phase::Day || !enabled(slot)) return;
    Player& p = players[slot];
    if (action == Action::Bond)
    {
        if (fox.owner != -1 || !p.talked || !besidePip(p)) return;
        fox.owner = slot;
        // Spending converts a point into a level. Their sum survives transfers,
        // so the party can claim the introductory point only once per run.
        if (fox.points + fox.guard + fox.scout == 0) ++fox.points;
        notify(p, Bonded, 7.f);
        return;
    }
    if (!FoxTraining::spend(fox,slot,action==Action::Guard)) return;
    notify(p, action == Action::Guard ? GuardLesson : ScoutLesson, 4.f);
}

void Match::act(int slot, Action action)
{
    switch (action)
    {
        case Action::Use: use(slot); break;
        case Action::Ready: ready(slot); break;
        case Action::Reload: reload(slot); break;
        case Action::Normal: case Action::Fire: case Action::Ice: case Action::Thunder:
            select(slot, static_cast<int>(action) - static_cast<int>(Action::Normal)); break;
        case Action::Power: upgrade(slot,0); break;
        case Action::Speed: upgrade(slot,1); break;
        case Action::Restart: restart(slot); break;
        case Action::Bond: case Action::Guard: case Action::Scout: trainFox(slot, action); break;
        case Action::Jump:
            if (enabled(slot))
            {
                Player& p = players[slot];
                if (p.z == 0 && p.vertical == 0 && !p.duck && p.crouch < .15f)
                    p.vertical = 5.5f;
            }
            break;
        case Action::MakeSlate: case Action::MakeLog: case Action::MakeChart: case Action::MakeDetector:
            if (seed && enabled(slot))
            {
                Player& p = players[slot];
                const int id = int(action)-int(Action::MakeSlate);
                if (p.slate.craft(1<<id,p.charges,phase==Phase::Day,p.x,p.y))
                {
                    p.slate.visit(p.x,p.y,map);
                    if (!p.charges) p.round = 0;
                    notify(p,MadeSlate+id);
                }
                else notify(p,NoParts);
            }
            break;
        case Action::Share: case Action::Reserve: case Action::Demand:
            decide(slot,1+int(action)-int(Action::Share));
            break;
        case Action::LendLink: case Action::KeepLink:
            if (canChooseLink(slot) && FerryLink::choose(players[slot].link,action==Action::LendLink))
                notify(players[slot],LinkStory,10);
            break;
        case Action::FitSole: case Action::FitSplint:
            if(enabled(slot) && LastBoot::canFit(*this,players[slot]))
            {
                auto& p=players[slot];
                p.boot=action==Action::FitSole ? LastBoot::Sole:LastBoot::Splint;
                notify(p,p.boot==LastBoot::Sole ? LastBoot::SoleWord:LastBoot::SplintWord,7.f);
            }
            break;
        case Action::Swap: swap(slot); break;
        case Action::Cast: if(enabled(slot)) cast(slot,players[slot].yaw,players[slot].pitch); break;
        case Action::NextSpell:
            if(enabled(slot))
            {
                auto& p=players[slot];
                for(int i=1;i<=Resonance::SpellCount;++i)
                {
                    const int next=(p.spell+i)%Resonance::SpellCount;
                    if(learn(slot,next)) { notify(p,LearnedSpell); break; }
                }
            }
            break;
        case Action::Count: break;
        default:
            if(action>=Action::PennyA && action<Action::Count)
            {
                const int offset=int(action)-int(Action::PennyA);
                const int lane=offset/Penny::Count, family=offset%Penny::Count;
                if(Penny::placement(*this,slot,lane,family)!=Penny::Status::Available) return;
                auto& p=players[slot];
                clearCoat(p);
                p.charges-=Penny::Cost;
                if(!p.charges) p.round=0;
                pennies[lane]=Penny::coin(family);
            }
            break;
    }
}

void Match::damage(Enemy& e, float amount, int slot)
{
    if (!e.alive) return;
    e.hp -= amount;
    const bool keeper=validSlot(slot) && players[slot].active;
    auto& contributors=aid.contributors[&e-enemies];
    if (e.hp > 0)
    {
        // Pellets, repeated strikes and burn ticks share one bit per foe.
        if(seed && phase==Phase::Night && amount>0 && keeper &&
           !(contributors&(1u<<slot)) && count()>1) contributors|=1u<<slot;
        return;
    }
    e.alive = false;
    const unsigned helpers=contributors;
    contributors=0;
    if (!keeper) return;
    Player& p = players[slot];
    ++p.kills;
    p.magic.reward(e.kind);
    const int reward=e.kind==2 ? 3:1;
    grantExperience(p,reward);
    if(seed && phase==Phase::Night)
    {
        aid.killXP[slot]+=reward;
        for(int i=0;i<PlayerCount;++i)
            if(i!=slot && (helpers&(1u<<i)) && players[i].active) ++aid.credits[i];
    }
    if (e.kind == 1) ++p.charges;
    if (e.kind == 2) { wood += 2; notify(p,Loot); }
}

namespace
{
    struct Contact
    {
        int index = -1;
        float distance = 0;
        bool critical = false, head = false, leg = false, blocked = false, coat = false;
    };

    // Only a server simulation may produce damage. The test uses the view ray,
    // never a camera-space tracer. Props and debris share a contact query.
    Contact trace(const Match& m,const Player& p,float yaw,float pitch,float reach)
    {
        const float vx = std::cos(yaw*Degrees)*std::cos(pitch*Degrees);
        const float vy = std::sin(yaw*Degrees)*std::cos(pitch*Degrees);
        const float vz = std::sin(pitch*Degrees);
        const float originZ = p.eyeZ();
        Contact hit;
        const auto cover=Collision::sweep(m,p.x,p.y,originZ,vx*reach,vy*reach,vz*reach);
        hit.distance=cover.fraction*reach;
        hit.blocked=cover.hit();
        const float limit=hit.distance;
        const auto test=[&](int index,float x,float y,float facing,int kind,bool planted)
        {
            const float depth=index>=0 && m.seed ? Wild::burial(x,kind) : 0.f;
            if(depth>=2.65f && kind!=2) return;
            if(depth>=3.65f) return;
            const float floor=m.map.market() ? Market::support(x,y).ground:0.f;
            const float eye=originZ+depth-floor;
            const float dx=p.x-x,dy=p.y-y;
            const float c=std::cos(facing*Degrees),s=std::sin(facing*Degrees);
            const auto sphere=[&](const Target& w)
            {
                return entry(dx-c*w.x+s*w.y,dy-s*w.x-c*w.y,eye-w.z,vx,vy,vz,w.radius,w.radius,w.radius);
            };
            const float spot=sphere(Weak[kind]), skull=sphere(Head[kind]);
            const float width=kind==2 ? .66f : (kind==1 ? .44f : .30f);
            const float tall=kind==2 ? 1.05f : .73f;
            const float half=kind==2 ? 1.5f : (kind==1 ? 1.04f : .96f);
            const float body=entry(dx,dy,eye-half,vx,vy,vz,width,width,half);
            const float shin=kind==2 ? .38f : (kind==1 ? .25f : .16f);
            const float radius=shin*.68f+.035f;
            float legs=10000.f;
            // Swept boots as the stride opens in the local forward direction.
            const float stride=planted ? 0.f : (kind==2 ? .24f : .16f);
            for (int side : {-1,1})
            {
                legs=std::min(legs,entry(c*dx+s*dy,-s*dx+c*dy-side*shin,eye-.5f*tall,
                    vx*c+vy*s,-vx*s+vy*c,vz,radius+stride,radius,.5f*tall));
            }
            const float distance=std::min({spot,skull,body,legs});
            if (distance>=hit.distance) return;
            hit.index=index;
            hit.coat=index<0;
            hit.distance=distance;
            hit.critical=spot<limit && spot<=distance+width+.1f;
            hit.head=!hit.critical && skull<limit && skull<=distance+width+.1f;
            hit.leg=!hit.critical && !hit.head && (legs<=distance+.01f || eye+distance*vz<tall);
        };
        if(m.yardActive() && p.armed())
            test(-1,Oilskin::X,Oilskin::Y,Oilskin::Yaw,Oilskin::Kind,true);
        else for(int i=0;i<EnemyCount;++i)
        {
            const Enemy& e=m.enemies[i];
            if(e.alive) test(i,e.x,e.y,e.yaw,e.kind,e.crippled || e.engaged);
        }
        return hit;
    }
}

void Match::begin(unsigned value,bool story)
{
    Match fresh;
    fresh.setValley(value);
    for(int i=0;i<PlayerCount;++i) if (players[i].active) fresh.join(i);
    if (story && value && fresh.count()==1 && fresh.players[0].active)
    {
        auto& p=fresh.players[0];
        p.quest=1;
        p.x=Road::Start; p.y=Road::center(p.x); p.yaw=180;
        p.ammo=0;
    }
    *this=fresh;
}

bool Match::equip(int slot,int weapon,int parts)
{
    if (!enabled(slot) || !Arsenal::valid(weapon) || parts<0 || parts>11) return false;
    auto& p=players[slot];
    if (!p.armed() || phase!=Phase::Day || p.switching>0 || p.reload>0 || p.castLock>0 ||
        p.cooldown>0 || weapon==p.other) { notify(p,NoRefit); return false; }
    const bool hadCoil=Answer::earned(*this,slot);
    if (!Arsenal::has(p.owned,weapon) && !Arsenal::craft(weapon,p.owned,p.charges,p.rank,recovered()))
    {
        notify(p,ForgeLocked);
        return false;
    }
    if (!p.charges) p.round=0;
    if (p.weapon!=weapon)
    {
        // Counts are saved with a bias so a fully spent weapon can be put
        // in the locker, then drawn again without making free ammunition.
        p.stored[p.weapon]=p.ammo+1;
        p.weapon=weapon;
        p.impact=0;
        p.bladeTarget=-1;
        p.ammo=p.stored[weapon] ? p.stored[weapon]-1 : p.capacity();
    }
    stowRod(p);
    p.setParts(p.melee() ? 0 : parts);
    if(!hadCoil && Answer::earned(*this,slot)) notify(p,Answer::Mounted,6.f);
    else notify(p,Fitted);
    return true;
}

bool Match::swap(int slot)
{
    if (!enabled(slot)) return false;
    auto& p=players[slot];
    if (!p.armed() || p.switching>0 || p.castLock>0 || p.cooldown>0 || p.windup>0) return false;
    p.reload=0;
    stowRod(p);
    clearCoat(p);
    p.switching=ChangeSeconds;
    p.sprinting=false;
    return true;
}

bool Match::learn(int slot,int spellId)
{
    if (!enabled(slot) || !Resonance::unlocked(spellId,players[slot].rank,recovered())) return false;
    if (players[slot].onRoad() && !(players[slot].lessons&2)) return false;
    clearCoat(players[slot]);
    players[slot].spell=spellId;
    return true;
}

float Match::protect(float amount,float x,float y,const Player* recipient)
{
    float best=amount;
    int shield=-1;
    float nearest=0;
    for(auto& p:players) if (p.active && p.hp>0 && p.magic.ward>0)
    {
        const float distance=squared(x-p.x,y-p.y);
        const float reduced=p.magic.protect(amount,std::sqrt(distance),choice);
        if(reduced<amount && amount>0 && phase==Phase::Night)
            p.practice.confirm(0);
        // Apply the same strongest reduction as before. If several wards
        // overlap, just the closest effective ward can assist this strike.
        if(reduced<best || (reduced==best && reduced<amount && distance<nearest))
        {
            best=reduced;
            nearest=distance;
            shield=int(&p-players);
        }
    }
    if(seed && phase==Phase::Night && shield>=0 && &players[shield]!=recipient &&
       !wardAssisted[shield] && count()>1)
    {
        ++aid.credits[shield];
        wardAssisted[shield]=true;
    }
    return best;
}

void Match::releasePractice(int slot,int index,float dealt,bool preciseArc)
{
    namespace S=SpellPractice;
    auto& p=players[slot];
    const int school=p.practice.ready;
    if(school<0 || school>=Resonance::Schools || dealt<=0 || phase!=Phase::Night) return;
    int recipient=-1;
    if(school==0)
    {
        if(p.magic.energy>=Resonance::EnergyCap) return;
        p.magic.gain(S::Restore);
    }
    else if(school==4)
    {
        if(p.hp>=100 || p.hp<=0) return;
        p.hp=std::min(100.f,p.hp+std::min(S::Drain,dealt));
    }
    else
    {
        const auto& centre=enemies[index];
        if(school==Answer::Lightning && preciseArc && Answer::fitted(*this,slot,p.weapon))
            recipient=answerPulse(*this,slot);
        float radius=S::Reach*S::Reach;
        Enemy* picked=nullptr;
        for(auto& other:enemies)
        {
            if(!other.alive || !S::eligible(school,&centre==&other,other.burn,other.chill)) continue;
            const float d=squared(centre.x-other.x,centre.y-other.y);
            if(d>radius || Arsenal::blocked(centre.x,centre.y,other.x,other.y,gates)) continue;
            picked=&other;
            radius=d;
            if(&other==&centre) break;
        }
        if(!picked && recipient<0) return;
        if(picked)
        {
            picked->flash=std::max(picked->flash,.102f);
            if(school==1) { picked->burn=S::FlameDuration; picked->source=slot; }
            else if(school==2) picked->chill=S::IceDuration;
            else damage(*picked,S::ArcHit,slot);
        }
    }
    p.practice.ready=-1;
    if(recipient>=0)
    {
        if(recipient!=slot) notify(p,Answer::Sent,2.6f);
        notify(players[recipient],Answer::Received,2.6f);
    }
    else if(!p.noticeTime || p.notice==Warded || p.notice==LearnedSpell)
        notify(p,LampReturn+school,1.9f);
}

void Match::connectHit(int slot,int index,float amount,float factor,int element,bool precision,bool legs,
                       const Resonance::Cast* binding,bool primary)
{
    if(index<0 || index>=EnemyCount) return;
    auto& e=enemies[index];
    if(!e.alive) return;
    auto& p=players[slot];
    p.crit |= precision;
    p.hit=.13f;
    e.flash=.09f;
    const auto contact=binding ? Resonance::impact(*binding,e.burn,e.chill)
                               : Resonance::impact(element,amount,e.burn,e.chill);
    if(primary) p.combo=contact.combo;
    if(element==1 && e.burn>0) e.source=slot;
    if(legs) e.crippled=true;
    const float dealt=std::min(e.hp,contact.damage*factor);
    damage(e,contact.damage*factor,slot);
    if(e.alive)
    {
        // Apply once per trigger or swing, independent of the damage bonus.
        const float shove=StrikeMotion::push(p.weapon,amount,p.shotDamage(),binding!=nullptr,
            element,contact.combo==Resonance::Fracture || contact.combo==Resonance::Steam);
        e.recoil.add(e.x-p.x,e.y-p.y,shove,e.kind);
    }
    if (phase==Phase::Night && slot==fox.owner && precision && !binding && !e.alive && !p.melee())
    {
        if (bellTrial) ownerWeakKill=true;
        FoxTraining::precision(fox,slot,p);
    }
    if (contact.combo!=Resonance::None) { p.reaction=contact.combo; notify(p,Combust,1.75f); }
    if(!binding) releasePractice(slot,index,dealt,precision && element==Answer::Lightning);
    if(contact.splash<=0) return;
    for(auto& other:enemies)
    {
        if(&other==&e || !other.alive || squared(other.x-e.x,other.y-e.y)>contact.radius*contact.radius) continue;
        other.flash=.13f;
        damage(other,contact.splash,slot);
        if(other.alive && contact.combo!=Resonance::Conduction)
            other.recoil.add(other.x-e.x,other.y-e.y,.101f,other.kind);
    }
}

bool Match::cast(int slot,float yaw,float pitch)
{
    if (!enabled(slot) || !std::isfinite(yaw) || !std::isfinite(pitch) ||
        std::abs(pitch)>90 || std::abs(yaw)>360) return false;
    auto& p=players[slot];
    if (p.onRoad() && !(p.lessons&2)) return false;
    if(p.reload>0 || p.switching>0 || p.cooldown>0 || p.castLock>0 || p.magic.cooldown>0) return false;
    const float cost=float(Resonance::bloodPrice(p.spell));
    if(cost && p.hp<=cost) { notify(p,NoBlood); return false; }
    // Try the ordinary transaction with exactly the missing light. A
    // rejected cast leaves both the caster and the donor's verse intact.
    const int missing=Resonance::spell(p.spell).cost-p.magic.energy;
    const int singer=JoSong::donor(*this,slot,missing);
    auto pool=p.magic;
    if(singer>=0) pool.energy+=missing;
    const auto result=pool.cast(p.spell,p.rank,recovered(),choice);
    if(!result.ok) { notify(p,LowCharge); return false; }
    p.magic=pool;
    if(singer>=0)
    {
        players[singer].song=JoSong::Spent;
        if(singer!=slot) notify(players[singer],JoSong::Share,4.f);
    }
    stowRod(p);
    clearCoat(p);
    p.hp-=cost;
    p.casts=(p.casts+1)&255;
    p.combo=Resonance::None;
    p.lastSpell=result.id;
    p.sprinting=false;
    p.castLock=.63f;
    p.castHit=false;
    p.castDistance=0;
    p.lessons|=4;
    noise(p,result.element==0 ? 9.f : 25.f);
    if (result.element==0)
    {
        wardAssisted[slot]=false;
        p.practice.countedWard=false;
        if(phase==Phase::Night && FerryLink::mend(p.link,players,p.x,p.y,Resonance::passive(recovered(),choice).radius))
            notify(p,singer<0 ? int(LinkStory):int(JoSong::ReceiveLink),5);
        else if(singer<0) notify(p,Warded);
        else notify(p,JoSong::Receive,4.f);
        return true;
    }
    const Contact hit=trace(*this,p,yaw,pitch,result.range);
    p.castDistance=hit.distance;
    p.castHit=hit.index>=0;
    if(hit.coat)
    {
        float burn=0,chill=0;
        strikeCoat(p,Oilskin::Spell,Resonance::impact(result,burn,chill).damage);
        return true;
    }
    if(hit.index>=0)
    {
        p.crit=false;
        const bool hadCoil=Answer::earned(*this,slot);
        if(phase==Phase::Night) p.practice.confirm(result.element);
        const float delivered=std::min(result.damage,enemies[hit.index].hp);
        connectHit(slot,hit.index,result.damage,1.f,result.element,false,false,&result);
        if(result.element==4)
        {
            // Never drain more strength than the target had left. A miss
            // still costs blood. Dead friends cannot be revived by this art.
            const float restored=std::min(result.id==9 ? 30.f : 18.f,delivered*.5f);
            p.hp=std::min(100.f,p.hp+restored);
            if(result.id==9)
                for(auto& ally:players)
                    if(&ally!=&p && ally.active && ally.hp>0 && squared(p.x-ally.x,p.y-ally.y)<=25.f)
                    {
                        ally.hp=std::min(100.f,ally.hp+restored*.5f);
                        if(singer<0 || &ally!=&players[singer]) notify(ally,Mended);
                    }
        }
        if(phase==Phase::Night && FerryLink::frost(p.link,enemies,enemies[hit.index].x,enemies[hit.index].y))
            notify(p,singer<0 ? int(LinkStory):int(JoSong::ReceiveLink),5);
        else if(!hadCoil && Answer::earned(*this,slot))
            notify(p,singer<0 ? Answer::Mounted:int(JoSong::ReceiveCoil),5.f);
        else if(singer>=0) notify(p,JoSong::Receive,4.f);
    }
    else if(singer>=0) notify(p,JoSong::Receive,4.f);
    return true;
}

void Match::swing(int slot)
{
    auto& p=players[slot];
    if(!p.active || p.hp<=0 || !p.melee()) return;
    if(p.weapon==Reclaim::Tool && seed && phase==Phase::Day)
    {
        const int site=worksite(slot);
        if((site==Reclaim::Pine || site==Reclaim::Vein) && Reclaim::facing(map,site,p.x,p.y,p.swingYaw)
            && stores.strike(site,wood))
        {
            const int note=site==Reclaim::Pine ? Chop:Chip;
            p.impact=1;
            p.aimDistance=std::sqrt(Reclaim::distance2(map,site,p.x,p.y));
            notify(p,note+stores.stage[site]-1,3.5f);
            return;
        }
    }
    const auto gear=p.gear();
    const auto reachable=[&](float x,float y)
    {
        if(!Arsenal::inArc(gear,p.swingYaw,x-p.x,y-p.y) || Arsenal::blocked(p.x,p.y,x,y,gates)) return false;
        // Use a low cut: a wide swing still needs clear space between
        // the hilt and its target. Do not sweep through a stone well.
        const float floor=map.market() ? Market::support(x,y).ground:0.f;
        return !seed || !Collision::sweep(*this,p.x,p.y,p.feet()+.775f,x-p.x,y-p.y,floor-p.feet(),.035f).hit();
    };
    // Give a tool weight when the blade meets an intact gate, well or
    // beacon. This does not damage friendly structures or grant harvest.
    const auto surface=[&]()
    {
        if(!seed) return;
        const float Reach=gear.range;
        const auto Hit=Collision::sweep(*this,p.x,p.y,p.feet()+.775f,
            Reach*std::cos(p.swingYaw*Degrees),Reach*std::sin(p.swingYaw*Degrees),-p.z,.035f);
        if(!Hit.hit()) return;
        p.impact=1;
        p.aimDistance=Reach*Hit.fraction;
    };
    if(yardActive())
    {
        const float dx=Oilskin::X-p.x,dy=Oilskin::Y-p.y;
        if(squared(dx,dy)<gear.range*gear.range+.001f && reachable(Oilskin::X,Oilskin::Y))
        {
            p.impact=1;
            p.aimDistance=std::sqrt(squared(dx,dy));
            float burn=0,chill=0;
            strikeCoat(p,Oilskin::Blade,Resonance::impact(p.lastRound,gear.damage,burn,chill).damage);
        }
        else surface();
        return;
    }
    bool struck[EnemyCount]={};
    for(int n=0;n<gear.targets;++n)
    {
        int target=-1;
        float nearest=gear.range*gear.range+.001f;
        for(int j=0;j<EnemyCount;++j)
        {
            const auto& e=enemies[j];
            if(!e.alive || struck[j]) continue;
            const float d=squared(e.x-p.x,e.y-p.y);
            if (d>=nearest || !reachable(e.x,e.y)) continue;
            nearest=d;
            target=j;
        }
        if(target<0) break;
        if(n==0)
        {
            p.aimDistance=std::sqrt(nearest);
            p.bladeTarget=target;
        }
        struck[target]=true;
        p.impact=2;
        connectHit(slot,target,gear.damage,1.f,p.lastRound,false,false,nullptr,n==0);
    }
    if(!p.impact) surface();
}

bool Match::fire(int slot,float yaw,float pitch)
{
    if (!enabled(slot) || !std::isfinite(yaw) || !std::isfinite(pitch) ||
        std::abs(pitch)>90 || std::abs(yaw)>360) return false;
    auto& p=players[slot];
    if(!p.armed() || p.cooldown>0 || p.reload>0 || p.switching>0 || p.castLock>0) return false;
    const auto spec=p.gear();
    if(!p.melee() && p.ammo<=0) { reload(slot); return false; }
    stowRod(p);
    clearCoat(p);
    p.shots=p.shots==2147483647 ? 1 : p.shots+1;
    p.combo=Resonance::None;
    p.sprinting=false;
    p.crit=false;
    p.cooldown=spec.delay;
    p.impact=0;
    p.bladeTarget=-1;
    p.aimDistance=spec.range;
    noise(p,spec.noise);
    if(!p.melee() && p.round && p.charges>0)
    {
        p.lastRound=p.round;
        if(--p.charges==0) p.round=0;
    }
    else p.lastRound=Arsenal::imbue(p.weapon,p.magic);
    if(p.melee())
    {
        p.windup=BladeContact;
        p.swingYaw=yaw;
        return true;
    }
    --p.ammo;
    p.lessons|=8;
    if(!p.ammo) reload(slot);

    // One ammunition debit per trigger. Cluster pellets by struck actor,
    // so they can combine status effects only once, without stacking
    // location multipliers onto any of their neighbours.
    struct Group { int count=0; float weight=0; bool precision=false,legs=false; };
    Group hits[EnemyCount];
    Group coat;
    int primary=-1;
    for(int shot=0;shot<spec.pellets;++shot)
    {
        float a=yaw,b=pitch;
        Arsenal::pellet(spec,p.shots,shot,a,b);
        const Contact h=trace(*this,p,a,b,spec.range);
        if(shot==0 || (h.index>=0 && p.impact!=2) || (h.coat && !coat.count))
        {
            p.impact=h.index>=0 ? 2 : (h.blocked || h.coat) ? 1 : 0;
            primary=h.index;
            p.aimDistance=h.distance;
        }
        if(h.index<0 && !h.coat) continue;
        auto& group=h.coat ? coat : hits[h.index];
        ++group.count;
        group.weight+=h.critical ? 2.f : h.head ? 1.5f : 1.f;
        group.precision |= h.critical;
        group.legs |= h.leg;
    }
    if(coat.count)
    {
        const int code=Oilskin::shot(coat.precision,coat.weight>coat.count,coat.legs,spec.pellets>1 ? coat.count : 0);
        float burn=0,chill=0;
        const auto direct=Resonance::impact(p.lastRound,spec.damage*coat.count/spec.pellets,burn,chill);
        strikeCoat(p,code,direct.damage*(coat.weight/coat.count));
        return true;
    }
    for(int i=0;i<EnemyCount;++i)
    {
        const auto& h=hits[i];
        if(h.count) connectHit(slot,i,spec.damage*h.count/spec.pellets,h.weight/h.count,
                               p.lastRound,h.precision,h.legs,nullptr,i==primary);
    }
    return true;
}

void Match::spawn()
{
    for (Enemy& e : enemies)
    {
        if (e.alive) continue;
        e = Enemy{};
        aid.contributors[&e-enemies]=0;
        e.alive = true;
        e.lane = (spawned*2 + day + spawned/3)%3;
        e.y = laneY(e.lane);
        e.x = 40;
        if (seed)
        {
            const Wild::Point at = Wild::spawn(e.mind,seed,spawned,day,e.lane);
            e.x = at.x;
            e.y = at.y;
        }
        const bool demon = day == 3 && (seed ? spawned%12 == 4 : pending == 1 || (spawned%15 == 8 && pending > 4));
        e.kind = wayline ? Wayline::kind(day,spawned) : demon ? 2 : (day >= 2 && spawned%3 == 0 ? 1 : 0);
        const float scale = wayline ? Wayline::health(day,count()) : (1+.10f*(day-1)+.10f*(count()-1));
        e.hp = (e.kind==2 ? 525.f : (e.kind == 1 ? 120.f : 60.f))*scale;
        if (wayline && spawned<3 && relayLane>=0)
        {
            // A broadcast leaves a location in memory. A player can divert
            // them with gunfire, by getting spotted or with June's horn.
            e.lane=relayLane;
            e.mind.search={5.875f,laneY(relayLane)*.82f+e.mind.flank};
            Wild::hear(e.mind,e.x,e.y,9.1f,laneY(relayLane),38.f);
        }
        ++spawned;
        if (seed)
        {
            // Independent arrivals continue through quiet stretches. A party
            // can win by keeping the beacon alive, even with foes in sight.
            Wild::Detail::Draws die{seed + unsigned(spawned)*40787u + unsigned(day)*887u};
            const float spacing = (wayline ? Wayline::spacing(day) : 4.65f - .63f*day) * (.58f + float(die.next()%100)*.009f);
            spawnTimer = spacing/(1.f+.28f*(count()-1));
        }
        else
        {
            --pending;
            spawnTimer = (2.60f - day*.41f) / (1.f + .34f*(count()-1));
        }
        return;
    }
}

// One school answers one unbaited strike. The gate owns the effect even
// after a disconnect. It never fires a player's weapon, awards practice,
// consumes a gift or redirects a kill to a new occupant of the old slot.
bool Match::ringPenny(Enemy& striker)
{
    namespace Coin=Penny;
    const int lane=striker.lane;
    int& mark=pennies[lane];
    if(!mark || Coin::spent(mark)) return false;
    const int family=Coin::school(mark);
    auto clear=[&](const Enemy& e)
    {
        return e.alive && !Arsenal::blocked(striker.x,striker.y,e.x,e.y,gates);
    };
    auto strike=[&](Enemy& e,float amount)
    {
        e.flash=std::max(e.flash,.125f);
        damage(e,amount,-1);
    };
    switch(family)
    {
    case Coin::Ward:
        gates[lane]=std::min(120,gates[lane]+Coin::Mend);
        break;
    case Coin::Fire:
        // Leave existing elemental reactions and burn credit intact.
        if(striker.burn>0 || striker.chill>0) return false;
        striker.burn=Coin::Heat;
        striker.source=-1;
        break;
    case Coin::Ice:
    {
        bool touched=false;
        for(auto& e:enemies)
        {
            if(!clear(e) || e.burn>0 || squared(e.x-striker.x,e.y-striker.y)>Coin::Circle*Coin::Circle) continue;
            e.chill=Coin::Cold;
            touched=true;
        }
        if(!touched) return false;
        break;
    }
    case Coin::Lightning:
    {
        // Nearest witnesses, then stable roster order for equal distances.
        Enemy* first=nullptr;
        for(int i=0;i<2;++i)
        {
            float closest=Coin::Reach*Coin::Reach;
            Enemy* next=nullptr;
            for(auto& e:enemies)
            {
                if(&e==&striker || &e==first || !clear(e)) continue;
                const float d=squared(e.x-striker.x,e.y-striker.y);
                if(d>closest || (next && d==closest)) continue;
                next=&e;
                closest=d;
            }
            if(!next) break;
            first=next;
            strike(*next,Coin::Shock);
        }
        strike(striker,Coin::Shock);
        break;
    }
    case Coin::Blood:
    {
        Player* recipient=nullptr;
        for(auto& p:players)
        {
            if(!p.active || p.hp<=0 || p.down>0 || p.hp>=100 || (recipient && p.hp>=recipient->hp)) continue;
            if(squared(p.x-10.f,p.y-laneY(lane))<=Coin::Reach*Coin::Reach) recipient=&p;
        }
        if(!recipient) return false;
        const float amount=std::min({Coin::Return,100.f-recipient->hp,striker.hp});
        recipient->hp+=amount;
        strike(striker,amount);
        break;
    }
    default: return false;
    }
    mark=Coin::coin(family,true);
    return family==Coin::Ward;
}

void Match::advance(Enemy& e, float dt)
{
    e.flash = std::max(0.f,e.flash-dt);
    e.chill = std::max(0.f,e.chill-dt);
    if (e.burn > 0)
    {
        damage(e,std::min(dt,e.burn)*19.f,e.source);
        e.burn = std::max(0.f,e.burn-dt);
        if (!e.alive) return;
    }
    const float balance=e.recoil.move(e.x,e.y,seed?&map:nullptr,gates,dt);
    const float rate = e.chill > 0 ? .32f : 1.f;
    e.attack = std::max(0.f,e.attack-dt*rate);
    const float speed = (e.kind == 0 ? 2.45f : (e.kind == 1 ? 1.82f : 1.64f))*
                        rate*balance*(1.f+.08f*(day-1))*(e.crippled ? .18f : 1.f);
    bool gate = false, reached = false;
    Player* target = nullptr;
    float range = strikeReach(e.kind);
    if (seed)
    {
        const auto d = Wild::step(e.mind,e.x,e.y,e.lane,gates,players,dt,speed,range,&map);
        e.yaw = d.yaw;
        if (d.player >= 0) target = &players[d.player];
        reached = d.core;
        if (d.gate >= 0) { gate = true; e.lane = d.gate; }
        if (!gate && !target && !reached) { e.engaged = false; return; }
        // Show the backswing before the first strike. Moving away during
        // the windup breaks contact and the attack must start again.
        if (!e.engaged) { e.engaged = true; e.attack = std::max(e.attack,.42f); }
    }
    else
    {
        gate = gates[e.lane] > 0 && e.x >= 10 && e.x <= 11.2f;
        reached = e.x <= 1.40f;
        for (Player& p : players)
        {
            if (!p.active || p.hp <= 0 || (gate && p.x < 10)) continue;
            const float dist = squared(p.x-e.x,p.y-e.y);
            if (dist < range*range) { range = std::sqrt(dist); target = &p; }
        }
    }
    if (!gate && !reached && !target)
    {
        float next = e.x-dt*speed;
        for (const Enemy& other : enemies)
            if (other.alive && other.lane == e.lane && other.x < e.x)
                next = std::max(next,std::min(e.x,other.x+1.05f));
        e.x = next;
        e.y = laneY(e.lane)*std::clamp(e.x/8.f,0.f,1.f);
        return;
    }
    if (e.attack > 0) return;
    e.attack = 1.05f;
    const int amount = e.kind == 0 ? 10 : (e.kind == 1 ? 15 : 32);
    const auto perks = FoxTraining::skills(fox);
    if (gate)
    {
        if(seed && Creel::snare(bait,e.lane,e.chill))
        {
            for(auto& Defender:players) if(Defender.active) notify(Defender,BaitTaken);
            return;
        }
        // Bait always goes first. Only a ward cancels the committed blow.
        const bool sheltered=seed && ringPenny(e);
        if(!sheltered)
            gates[e.lane] = std::max(0,gates[e.lane]-amount+(choice == 1 ? 4 : 0)+perks.gate+KitchenGarden::guard(crop));
        if(!gates[e.lane] && !Penny::spent(pennies[e.lane])) pennies[e.lane]=0;
        e.chill = std::max(e.chill,perks.delay);
    }
    else if (target)
    {
        const float wound=protect(float(amount),target->x,target->y,target);
        if(wound<float(amount)) target->parries=(target->parries+1)&3;
        target->hp = std::max(0.f,target->hp-wound);
        target->hurt = .48f;
        if(seed && target->creel.supper(target->hp)) notify(*target,Supper);
        if (target->hp <= 0) { target->down = LastBoot::recovery(*this,*target); target->reload = 0; }
    }
    else if (bellReady)
    {
        bellReady = false;
        e.chill = std::max(e.chill,perks.chill);
        for (Player& p : players) if (p.active) notify(p, BellRang);
    }
    else
    {
        bellTrial = false;
        const int blocked = perks.beacon + (choice==1 ? 2 : 0);
        const float incoming=float(amount-blocked);
        const float wound=protect(incoming,0,0,nullptr);
        if(wound<incoming) coreParries=(coreParries+1)&3;
        core = std::max(0.f, core-wound);
    }
}

void Match::tick(float dt)
{
    if (!std::isfinite(dt) || dt <= 0 || !count()) return;
    // Bound the integration step even when the editor stalls.
    if (dt > .034f)
    {
        for (float left = std::min(dt,1.f); left > 0; left -= .025f) tick(std::min(.025f,left));
        return;
    }
    clock += dt;
    const bool dark = phase == Phase::Night || phase == Phase::Lost;
    twilight = std::clamp(twilight + (dark ? dt : -dt)*.55f,0.f,1.f);
    if (phase == Phase::Lost || phase == Phase::Won) return;
    for (Player& p : players)
    {
        if (!p.active) continue;
        if (p.hp <= 0)
        {
            p.sprinting = p.duck = false;
            p.z = p.vertical = p.crouch = p.landing = 0;
        }
        p.crouch = std::clamp(p.crouch + (p.duck ? 1.f : -1.f)*dt*6.4f,0.f,1.f);
        p.landing = std::max(0.f,p.landing-dt*10.f);
        const auto support=map.market() ? Market::support(p.x,p.y):Market::Surface{};
        p.floorZ=support.ground;
        if (p.z > 0 || p.vertical > 0)
        {
            constexpr float Gravity = 17.5f;
            p.z += dt*(p.vertical-.5f*Gravity*dt);
            p.vertical -= Gravity*dt;
            const float limit=std::max(.02f,support.headroom-1.82f+.57f*p.crouch);
            if(p.z>limit) { p.z=limit; p.vertical=std::min(0.f,p.vertical); }
            if (p.z <= 0)
            {
                const float load=std::clamp(-p.vertical/5.5f,.18f,1.f);
                p.z = p.vertical = 0;
                p.landing = load;
                noise(p,5.f+8.f*load);
            }
        }
        if (p.switching>0)
        {
            const float mid=ChangeSeconds*.5f;
            const bool queued=p.switching>mid;
            p.switching=std::max(0.f,p.switching-dt);
            if(queued && p.switching<=mid)
            {
                const int was=p.parts();
                std::swap(p.weapon,p.other);
                p.impact=0;
                p.bladeTarget=-1;
                std::swap(p.ammo,p.otherAmmo);
                p.setParts(p.otherParts);
                p.otherParts=was;
                p.alternate=!p.alternate;
                p.lessons|=16;
            }
        }
        if (p.windup>0 && (p.windup-=dt)<=0)
        {
            p.windup=0;
            swing(int(&p-players));
        }
        p.castLock=std::max(0.f,p.castLock-dt);
        p.magic.tick(dt,recovered(),choice,phase==Phase::Night ? KitchenGarden::light(crop):0.f);
        p.hit = std::max(0.f,p.hit-dt);
        p.hurt = std::max(0.f,p.hurt-dt);
        p.cooldown = std::max(0.f,p.cooldown-dt);
        p.noticeTime = std::max(0.f,p.noticeTime-dt);
        if(p.noticeTime<=0) clearCoat(p);
        if(p.creel.active())
        {
            const int fisher=int(&p-players);
            if(!canFish(fisher)) stowRod(p);
            else
            {
                const auto event=p.creel.tick(fishing(fisher),dt);
                if(event!=Creel::None && event!=Creel::Nibble) notify(p,FishBase+int(event));
            }
        }
        if(seed && phase==Phase::Night && p.creel.supper(p.hp)) notify(p,Supper);
        if (p.reload > 0 && (p.reload -= dt) <= 0) { p.reload = 0; p.ammo = p.capacity(); p.lessons|=32; }
        if (p.down > 0 && (p.down -= dt) <= 0)
        {
            p.down = 0; p.hp = 100; p.x = -2.f; p.y = -2.f; p.topUp();
        }
    }
    if (recall) { returnHome(dt); return; }
    if (phase != Phase::Night) return;
    if (seed) nightLeft = std::max(0.f,nightLeft-dt);
    if ((seed || pending > 0) && (spawnTimer -= dt) <= 0) spawn();
    signalHorn();
    for (Enemy& e : enemies) if (e.alive) advance(e,dt);
    if (seed) Wild::spread(enemies,map,gates,dt);
    if (core <= 0) phase = Phase::Lost;
    else if (seed ? nightLeft <= 0.f : remaining() == 0) dawn();
}

void Match::dawn()
{
    // Also pay on the last dawn, before the victory panel and any transfer
    // to the next watch. A loss never reaches this point. Kills pay in full.
    if(seed) for(int i=0;i<PlayerCount;++i)
    {
        const int bonus=std::min({aid.credits[i],2,5-aid.killXP[i]});
        if(players[i].active && bonus>0 && players[i].rank<255) grantExperience(players[i],bonus);
    }
    aid={};
    for (Enemy& e : enemies) e = Enemy{};
    pending = 0;
    spawnTimer = nightLeft = 0;
    hornUsed=false;
    marketBook=0;
    grubs=false;
    crop=KitchenGarden::Empty;
    bait=0;
    for(int& mark:pennies) mark=0;
    for(auto& Keeper:players)
    {
        Keeper.creel.dawn();
        JoSong::dawn(Keeper);
    }
    epilogue = seed && day == 3;
    phase = day == 3 && (!seed || choice) ? Phase::Won : Phase::Day;
    if (phase == Phase::Day)
    {
        if (!epilogue)
        {
            ++day;
            relayLane=-1;
            if (validSlot(fox.owner) && fox.guard+fox.scout+fox.points<FoxTraining::RankCap) ++fox.points;
        }
        ripe = true;
        wood += 2;
        if(seed && !epilogue) stores.dawn(wood);
    }
    for (Player& p : players)
    {
        p.hp = choice == 3 ? std::max(40.f,p.hp) : 100.f;
        p.down = p.hurt = p.noticeTime = 0;
        p.topUp();
        p.windup = p.reload = 0;
        if(p.quest) p.quest=4;
        // The existing Later notice travels in the normal snapshot. Pip's
        // rare reward below takes precedence over this morning's news.
        if (seed && phase == Phase::Day && p.active) notify(p,Later,7.f);
    }
    if (bellTrial && ownerWeakKill)
    {
        fox.bell = true;
        for (Player& p : players) if (p.active) notify(p, BellEarned, 7.f);
    }
    bellTrial = ownerWeakKill = bellReady = false;
}
Hud Match::hud(int slot) const
{
    Hud h;
    if (!validSlot(slot) || !players[slot].active) return h;
    const Player& p = players[slot];
    const auto num = [](int n) { return std::to_string(n); };
    const char* names[] = {"FMJ","Fire","Frost","Thunder"};
    int votes = 0;
    for (const Player& other : players) if (other.active && other.ready) ++votes;
    const std::string vote = num(votes) + " of " + num(count()) + " ready";
    h.health = num(static_cast<int>(std::ceil(p.hp))) + " HP   /   " + num(p.kills) + " kills";
    h.ammo = (p.reload > 0 ? std::string("Reloading") : p.melee() ? std::string("Melee") : num(p.ammo)+" / "+num(p.capacity())) + "   " +
        names[p.melee() ? p.gear().element : p.round] + "   |   " + num(p.charges) + " charges";
    h.resources = "Beacon " + num(static_cast<int>(core)) + "%   /   " + num(wood) + " timber";
    h.skill = p.rank > p.power+p.speed+1 ? "Perk   Z Power   X Handling" :
        "Rank " + num(p.rank) + "   /   " + num(p.xp) + " of 5 XP";
    if (phase == Phase::Lost || phase == Phase::Won)
    {
        h.title = phase == Phase::Won ? "Valley reclaimed" : "Beacon extinguished";
        h.objective = phase == Phase::Won ? "You held all three nights." : "The crossing has fallen.";
        if (seed && phase == Phase::Won)
        {
            h.title = Mercy::outcome(choice).title;
            h.objective = Mercy::outcome(choice).notice;
            h.notice = Mercy::outcome(choice).text;
            if (wayline)
            {
                h.title=std::string(Wayline::outpost(seed))+" answers";
                h.objective="Six nights held. All three lines are carrying voices again.";
                h.notice=Wayline::reply(seed);
            }
        }
        h.prompt = std::string(p.ready ? "ENTER   Withdraw vote   /   " : "ENTER   Restart   /   ") + vote;
        h.skill = "Rank " + num(p.rank);
        return h;
    }
    if (phase == Phase::Day)
    {
        h.title = "Day " + num(day) + " / 3    " + vote;
        if (ripe) h.objective = "Harvest Sunreed on the right.   N when ready for night.";
        else if (p.talked != day) h.objective = "Talk to Mira for rounds and a clue.   N when ready.";
        else h.objective = "Fortify the three lanes.   N to vote for night.";
        if (seed)
        {
            h.title = epilogue ? "Dawn    /    Three nights held" :
                "Day " + num(day) + "    /    " + num(recovered()) + " of 3 relics";
            if (choice) h.objective = day == 1 ? "Hold the beacon for three nights." :
                day == 2 ? "Two nights left. Check the barricades." : "Hold the beacon for one last night.";
            else if (relics == 7) h.objective = "Decide who draws water at the well.";
            // The first relic is inside the fences. The next two can
            // swap sides, so leave precise bearings to the coil and Pip.
            else if (!(relics & 1)) h.objective = "Search near Mercy's side fences for a book.";
            else if (!(relics & 2)) h.objective = "Beyond the gates, look between the lanes.";
            else h.objective = "Search for a hinge near the far end of the road.";
        }
        if (wayline)
        {
            h.title=std::string(Wayline::outpost(seed))+"    /    Day "+num(worldDay());
            h.objective=mustLight() ? "Connect one dark relay before dusk." :
                std::string("Fortify gate ")+char('A'+relayLane)+". The first three will hear its signal.";
        }
        if (p.ready) h.objective = "Waiting for a majority.   N to withdraw your vote.";

        const std::string guard = "Guard " + num(fox.guard) + "/2";
        const std::string scout = "Scout " + num(fox.scout) + "/2";
        const std::string pip = fox.bell ? "Pip + bell" : "Pip";
        if (fox.owner == slot)
        {
            h.companion = pip + "   " + num(fox.points) + (fox.points == 1 ? " pt" : " pts");
            h.companion += "   /   G " + guard + "   H " + scout;
            if (fox.points > 0)
            {
                h.training = fox.guard == 2 ? "Guard maxed" : "Guard -3 per beacon hit";
                h.training += fox.scout == 2 ? "   Scout maxed" : "   Scout +4 charges at dusk";
            }
            else if (!fox.bell)
                h.training = epilogue ? "Try for Mira's bell at the outpost" :
                    "Bell goal   Weak-point kill + no beacon damage";
            else
                h.training = "Mira's bell blocks the first beacon hit each night";
            if (const char* direction=FoxTraining::scent(*this,slot))
                h.training = std::string("Pip has a scent   /   ")+direction;
        }
        else if (fox.owner == -1)
        {
            if (!p.talked) h.companion = "Pip   /   Talk to Mira first, then C near the fox";
            else h.companion = besidePip(p) ? "C   Bond with Pip" : "Find Pip by Mira   /   C to bond";
            h.training = fox.points + fox.guard + fox.scout == 0 ?
                "Guard protects the beacon. Scout finds charges." : pip + "   /   " + guard + "   " + scout;
        }
        else
        {
            h.companion = pip + "   /   Bonded to player " + num(fox.owner + 1);
            h.training = guard + "   " + scout;
        }
    }
    else
    {
        h.title = "Night " + num(day) + " / 3    " + num(remaining()) + " attackers";
        h.objective = day == 3 ? "Stop the wardens before they break through." :
            "Protect the beacon. Hold the three approaches.";
        if (seed)
        {
            h.title = "Night " + num(worldDay()) + (wayline ? " / 6    " : " / 3    ") +
                (nightLeft < 10.f ? "First light" : wayline ? Wayline::outpost(seed) : "Mercy Line");
            h.objective = "Hold until dawn. Shots draw attention. Crouch to move quietly.";
        }
        if (fox.owner == slot)
            h.companion = fox.bell ? "Pip   /   Mira's bell" : "Pip   /   On watch";
    }
    if (p.down > 0) return h;
    const int id = nearSite(slot);
    if (id == Grove) h.prompt = ripe ? "E   Harvest Sunreed   +4 timber" :
        !atBed(slot) ? "Sunreed regrows at dawn" :
        !grubs ? "E   Turn the soil for fishing grubs" : KitchenGarden::prompt(crop,KitchenGarden::row(p.x,p.y,p.yaw));
    if (id == Mira) h.prompt = p.talked == day ? "E   Hear Mira's tip again" : "E   Talk to Mira   +8 charges";
    if (id == Beacon) h.prompt = "E   Repair beacon   2 timber";
    if (seed)
    {
        if (id == -1 && phase == Phase::Day && FieldSlate::atBeacon(p.x,p.y))
            h.prompt = p.slate.upgrades == 15 ? "M   Read the Field Slate" : "M   Craft at the beacon   /   2 charges per part";
        if (!wayline && ((id==Mira && p.talked==day) || (id==Record+Mercy::Radio && (p.memories&FerryLink::RadioBit))))
            if(const char* extra=FerryLink::prompt(p.link,p.letters,id!=Mira)) h.prompt=extra;
        if (id == Well) h.prompt = choice ? "E   Inspect the restored well" :
            relics == 7 ? "E   Decide who can draw water" : "E   Examine the salt well";
        if (id == Camp)
            h.prompt = choice == 2 ? "E   Read the chalk note" :
                p.link==FerryLink::FrostUsed || p.link==FerryLink::MendUsed ?
                "E   Show Ada the broken link" : "E   Ask Ada at the tent about the railway";
        if (id >= Find && id < Record) h.prompt = std::string("E   Recover for Mercy   /   ")+Mercy::relic(id-Find,relics).label;
        if (wayline)
        {
            if (id==Well) h.prompt=wagon ? "E   Read the note on the wagon" : "E   Unpack the supplies from Mercy";
            if (id==Camp) h.prompt=choice==2 ? "E   Read the chalk note" : "E   Ask Ada about the locals";
            if (id>=Find && id<Record)
            {
                const int line=id-Find;
                const std::string name=std::string(Wayline::relay(line))+"   /   Gate "+char('A'+line);
                h.prompt=Wayline::canLight(relays,day,line) ? "E   Connect "+name :
                    (relays&(1<<line)) ? name+"   /   Connected" : name+"   /   Wait for dawn";
            }
        }
        if (id >= Letter)
        {
            const auto name=Letters::entry(seed,id-Letter,p.letters).label;
            h.prompt=std::string((p.letters&(1<<(id-Letter))) ? "E   Reread   /   " : "E   Inspect   /   ")+name;
        }
        else if (id >= Record && h.prompt.empty())
        {
            const int index=id-Record;
            h.prompt=std::string("E   Inspect   /   ")+Mercy::site(index,p.memories).label;
            if(JoSong::byStory(index) && (p.memories&(1<<index)))
            {
                if(p.song==JoSong::Asked) h.prompt=std::string("E   Reread   /   ")+JoSong::next(p.memories);
                else if(p.song==JoSong::Stranger) h.prompt+="   /   Ask Jo at the kitchen behind Mira";
            }
        }
    }
    const int job=worksite(slot);
    if(job==Reclaim::Board)
        h.prompt=day==3 ? "Bram's shop   /   Last watch. No more orders." :
            stores.order==Reclaim::Rest ? "E   Ask Bram for timber at dawn   /   +2" :
            stores.order==Reclaim::Cut ? "E   Change order to iron   /   +1 at dawn" :
            "E   Cancel Bram's iron order";
    else if(job==Reclaim::Coffer)
        h.prompt=stores.stage[job]==0 ? "E   Pry open the iron coffer" :
            stores.stage[job]==1 ? "E   Take iron and charges for the watch" : "E   Read the invaders' tally";
    else if(job>=0)
    {
        const bool pine=job==Reclaim::Pine;
        if(stores.stage[job]>=2) h.prompt=pine ? "Stump   /   Timber delivered" : "Iron seam   /   Worked out";
        else if(p.weapon!=Reclaim::Tool) h.prompt=p.other==Reclaim::Tool ?
            "Q   Draw the axe and pick" : "B   Fit the Wood Axe at the bench";
        else if(!Reclaim::facing(map,job,p.x,p.y,p.yaw))
            h.prompt=pine ? "Face the marked pine" : "Face the iron seam";
        else h.prompt=std::string(pine ? "E   Fell the pine" : "E   Mine the iron seam")+
            "   /   "+num(stores.stage[job])+" of 2";
    }
    if(id<0 && job<0)
    {
        if(JoSong::hatch(*this,p)) h.prompt=JoSong::prompt(p);
        if(const int item=LastBoot::site(*this,p))
        {
            if(!LastBoot::trained(*this)) h.prompt="Blue wool   /   Teach Pip his first skill to follow the trail";
            else h.prompt=std::string(LastBoot::seen(p.boot,item) ? "E   Reread   /   ":"E   Follow Pip   /   ")+
                (item==LastBoot::Patterns ? "Boot rack":"Broken beam");
        }
    }
    if(LastBoot::canFit(*this,p))
        h.prompt=job==Reclaim::Board && day<3 ? "C   Ask Bram about the child's boot    /    "+h.prompt :
            "C   Ask Bram about the boot";
    if (id >= 0 && id < 3)
    {
        if (gates[id] == 120) h.prompt = (bait&(1<<id)) ? "Bait hung   /   First hit protected" :
            seed && phase==Phase::Day && !epilogue && p.creel.held() ?
            "E   Bait gate   /   Spend your fish" : "Barricade at full strength";
        else if(stage(id) && seed && stores.iron) h.prompt = "E   Plate barricade   1 iron";
        else h.prompt = stage(id) ? "E   Reinforce   2 timber" : "E   Build barricade   2 timber";
    }
    if(p.onRoad())
    {
        h.prompt.clear();
        h.companion.clear();
        if(!(p.lessons&1) && squared(p.x-Road::SatchelX,p.y-Road::center(Road::SatchelX)-Road::SatchelOffset)<6.25f)
            h.prompt="E   Search the courier's bag";
    }
    else if(p.quest==2 && squared(p.x-CacheX,p.y-CacheY)<6.25f)
        h.prompt="E   Take the repeater and the axe";
    if(const int market=Market::stall(*this,p); market>=0)
        h.prompt=Market::label(*this,market);
    if (postNearby(slot)) h.prompt=MailRun::prompt(mail);
    if(canFish(slot))
    {
        if(p.creel.active()) h.prompt=std::string("E   ")+Creel::gauge(p.creel,fishing(slot)).action;
        else if(p.creel.code>=Creel::Held) h.prompt=p.creel.held() ? "Fish packed   /   Bait a full gate or keep for supper" : "Restock at dawn";
        else h.prompt=fishingBait()?"E   Cast with grubs   /   Longer bite":"E   Cast a line at the backwater";
    }
    if (recall) h.objective=p.outside() ? "The watch is calling you home." : "Hold for the patrol on the gorge road.";
    if (p.noticeTime > 0)
    {
        if(Market::receipt(p.notice)) h.notice=Market::read(*this,p.notice);
        else if(yard(slot)) h.notice=Oilskin::describe(p.notice,p.coat);
        else if(p.notice>=LastBoot::RackWord && p.notice<=LastBoot::SplintWord)
            h.notice=LastBoot::notice(p.notice,p.boot);
        else if(p.notice>=JoSong::Question && p.notice<=JoSong::ReceiveCoil)
            h.notice=JoSong::notice(p,choice);
        else if(p.notice>FishBase && p.notice<TurnBed)
            h.notice=Creel::notice(Creel::Event(p.notice-FishBase));
        else switch (p.notice)
        {
            case TurnBed: h.notice=KitchenGarden::notice(crop); break;
            case Answer::Mounted: h.notice="Ruth's Answer fitted to the Rail Lance. The needle beats in time with your pulse."; break;
            case Answer::Sent: h.notice="Ruth's Answer   /   You sent a healing pulse to a nearby keeper."; break;
            case Answer::Received: h.notice="Ruth's Answer   /   The wire hummed. Your wound closed a little."; break;
            case BaitHung: h.notice="Bait hung. The first attacker will bite it instead of the gate."; break;
            case BaitTaken: h.notice="Bait taken. Your gate held. Cold from the backwater slows the prowler."; break;
            case Supper: h.notice="Supper from the backwater. You recovered 25 HP."; break;
            case Clue:
                if (seed) { h.notice = wayline ? Wayline::rumor(seed,day-1) : rumor(day-1); break; }
                if (day == 1) h.notice = "Mira: A cord binds the bones inside their ribs. Fire keeps burning after a hit.";
                if (day == 2) h.notice = "Mira: The drowned breathe through a sac under one shoulder. Frost slows them. Each carries a charge.";
                if (day == 3) h.notice = "Mira: A warden's horns are brittle at the root. They carry timber. Thunder jumps between nearby foes.";
                break;
            case PostWord: h.notice=MailRun::discovery(seed,mail); break;
            case PostHorn: h.notice="June's posthorn. The echo draws them back toward the sorting shed."; break;
            case Arrival: h.notice=Wayline::arrival(seed); break;
            case NeedSignal: h.notice="This outpost needs a voice. Find a dark relay and connect it before nightfall."; break;
            case Broadcast: h.notice=Wayline::broadcast(seed,Wayline::lit(relays)); break;
            case RelayBusy: h.notice=mustLight() ? "This relay is connected. Find one still dark." :
                "One line a day. Fortify the gate marked on the relay."; break;
            case Supplies: h.notice=choice==1 ? "A second pump meant water for the forge. The smith sent two iron for your gates." :
                choice==2 ? "Eight charges for each watcher, wrapped in oilskin. The barrels came through. The traders didn't." :
                "Four lengths of timber. A boy's hand has carved a tally into each. The healer's seat is empty."; break;
            case Departure: h.notice=Wayline::departure(choice); break;
            case Chop: h.notice = "The trunk is splitting. One more swing."; break;
            case CutPine: h.notice = "Three lengths of pine delivered.   +3 timber"; break;
            case Chip: h.notice = "Iron under the glass. Strike the seam again."; break;
            case Mined: h.notice = "+2 iron for the watch. Plate a standing gate with one ingot."; break;
            case Pry: h.notice = "Two people engraved on the bank. Three reflections in the water. The one in the middle has horns."; break;
            case Hoard: h.notice = "One iron for the village. Each watcher receives four charges. There's a tally under the tray."; break;
            case Ledger: h.notice = "A furnace tally. Six iron doors. Sixteen beds. All melted down to cast rails for a town with no people."; break;
            case RestOrder: h.notice = day>=3 ? "Bram has boarded up for the last night." : "Bram can rest tonight. No extra delivery."; break;
            case CutOrder: h.notice = "Bram will cut two extra timbers by dawn. Use his bench again to order iron instead."; break;
            case MineOrder: h.notice = "Bram will bring one iron by dawn. Use his bench again to let him rest."; break;
            case NeedAxe:
                if(p.weapon!=Reclaim::Tool && (job==Reclaim::Pine || job==Reclaim::Vein))
                    h.notice = "The Wood Axe has a pick on its back. Bring it here to work.";
                break;
            case FaceSite:
                if((job==Reclaim::Pine || job==Reclaim::Vein) && !Reclaim::facing(map,job,p.x,p.y,p.yaw))
                    h.notice = "Turn toward the mark before you swing.";
                break;
            case Plated: h.notice = "Iron plates fitted.   -1 iron   /   up to +60 barricade"; break;
            case Harvest: h.notice = "+4 timber for the village"; break;
            case Built: h.notice = "Barricade built"; break;
            case Stronger: case Fix: h.notice = "Barricade reinforced"; break;
            case Empty: h.notice = "Next harvest at dawn"; break;
            case NeedWood: h.notice = "The village needs two timber"; break;
            case OutOfMagic: h.notice = "No charges. Ask Mira during the day."; break;
            case RepairBeacon: h.notice = "Beacon repaired"; break;
            case Learned:
                h.notice = "Weapon training   /   Power " + num(p.power) + "   Handling " + num(p.speed);
                break;
            case Loot: h.notice = "Warden salvage   +2 timber"; break;
            case Bonded:
                h.notice = fox.bell ? "Pip trusts you. Mira's bell blocks the first beacon hit each night." :
                    "Pip trusts you. Earn Mira's bell with a precision kill and no beacon damage in one night.";
                break;
            case GuardLesson:
            case ScoutLesson:
            {
                const auto learned=FoxTraining::skills(fox);
                h.notice = p.notice==GuardLesson ?
                    "Pip blocks " + num(learned.beacon) + " damage per beacon hit." :
                    "Pip brings you " + num(learned.charges) + " elemental charges each dusk.";
                if (seed && !wayline && !p.boot) h.notice+=" Follow his blue wool trail near the backwater.";
                else if (learned.rank + fox.points < FoxTraining::RankCap)
                {
                    if (day < 3) h.notice += " Stay bonded for a point at dawn.";
                    else if (seed && !wayline) h.notice += " Next point after night 4 at the outpost.";
                }
                break;
            }
            case BellEarned: h.notice = "Pip earned Mira's bell! It blocks the first beacon hit each night."; break;
            case BellRang: h.notice = "Pip's bell stopped a beacon strike."; break;
            case MadeSlate: h.notice = "Field Slate assembled. The clock tracks the night."; break;
            case MadeLog: h.notice = "Log fitted. Ask Mira or Ada to tell you what they heard."; break;
            case MadeChart: h.notice = "Chart fitted. Each step fills in the places you visit."; break;
            case MadeDetector: h.notice = "Coil fitted. The signal grows stronger near an unrecovered relic."; break;
            case NoParts: h.notice = "Build at the beacon by day. Each part needs two charges."; break;
            case CampWord:
                if (wayline) { h.notice=Wayline::rumor(seed,3); break; }
                // Keep the rail clue audible without a log. The reply to
                // the broken link follows this player's own discovery.
                if (p.link==FerryLink::FrostUsed)
                    h.notice = "Ada: Kit asks if the chain still keeps them back. Now I can say yes. Hear the class in the pipes? Their teacher has Hal's name.";
                else if (p.link==FerryLink::MendUsed)
                    h.notice = "Ada: That link held people together? Wait till I tell Kit. Hear the class in the pipes? Their teacher has Hal's name.";
                else if (choice==1)
                    h.notice = "Ada: Jo's got soup for Bram at the gate. At low water we hear a class in the pipes. Their teacher has Hal's last name.";
                else if (choice==3)
                    h.notice = "Ada: Your healer sleeps here now. She heard the children in the pipes, too. Their teacher has Hal's last name.";
                else h.notice = rumor(3);
                break;
            case Book: case Regulator: case Hinge:
            {
                const auto foundRelic = Mercy::relic(p.notice-Book,relics);
                h.notice = std::string(foundRelic.label)+"   /   Village relic "+num(recovered())+" of 3.   "+
                    (relics == 7 ? Mercy::Joined : foundRelic.notice);
                if(p.notice==Regulator && Answer::earned(*this,slot)) h.notice+=" Ruth's Answer fitted.";
                break;
            }
            case Chair: case Dispatch: case Case: case Radio:
            {
                const int index=p.notice-Chair;
                h.notice=p.song==JoSong::Asked && JoSong::byStory(index) ? JoSong::clue(index) :
                    Mercy::site(index,p.memories).notice;
                break;
            }
            case Stitch: case BellSwitch: case WinterBook: case Ivo:
                h.notice=Letters::entry(seed,p.notice-Stitch,p.letters).notice;
                if(p.letters==Letters::All && p.link==FerryLink::Unfound) h.notice+=" Ask Mira about the red coat.";
                break;
            case LinkStory: h.notice=FerryLink::entry(p.link,choice).notice; break;
            case ClassReply: h.notice = Mercy::reveal(p.memories).notice; break;
            case DryWell:
                if (relics == 7) h.notice = "The spring can run again. Gather your watch at the pump.";
                else h.notice = "The water tastes of salt. The pump needs "+num(3-recovered())+
                    (recovered()==2 ? " more relic." : " more relics.");
                break;
            case WellVote: h.notice = "Vote recorded. More than half the watch must agree."; break;
            case Water: h.notice = Mercy::outcome(choice).notice; break;
            case Fitted: h.notice = std::string(Arsenal::get(p.weapon).name)+" ready. Second weapon   /   "+Arsenal::get(p.other).name+"."; break;
            case ForgeLocked: h.notice = "Check the rank, relics and charges at the bench."; break;
            case Combust: h.notice = Resonance::reaction(p.reaction); break;
            case LowCharge: h.notice = "Your light is spent. It returns over time and with each kill."; break;
            case Warded: h.notice = std::string(Resonance::spell(p.lastSpell).name)+". Damage halved inside your circle."; break;
            case Satchel: h.notice = "Four charges and a wet note. 'Follow the twin stripes. We still keep watch at Mercy.'"; break;
            case Wake: h.notice = "A blue light runs under your skin. The same light that took you out of Bracken Ferry."; break;
            case GunRack: h.notice = "Mira: That mark on your wrist... I saw it on the pump. Keep the repeater and axe. You're on watch tonight."; break;
            case GoRack: h.notice = "Mira: You on the road! Take a weapon from the red crate. They're coming back tonight."; break;
            case NoBlood: h.notice = "Too weak to bind the thread. Recover first."; break;
            case LampReturn: case KindlingHit: case IceHit: case WireHit: case BloodReturn:
                h.notice=SpellPractice::Ledger[p.notice-LampReturn].spent; break;
            case Mended: h.notice = "A watchkeeper shared their strength through the blood oath."; break;
            case LearnedSpell: h.notice = std::string(Resonance::spell(p.spell).name)+"   /   "+Resonance::spell(p.spell).perk; break;
            case NoRefit: h.notice = "Use the bench by day with a free hand. Switch to the other weapon to refit it."; break;
            case NoMarket:
                if (wayline) { h.notice="Ada's chalk arrow points back to the ridge. No tracks return to camp."; break; }
                h.notice = p.link>=FerryLink::Heard ?
                    "Ada's chalk note: Gone looking for water. Kit says to keep low if you hear a chain on the ridge." :
                    "A note in chalk: The little ones can't drink promises. We've gone looking for a well.";
                break;
            case Later:
                if (wayline) h.notice=day==2 ?
                    "The first line still hums. Connect a second before dusk.   +2 timber" :
                    "Last line. Listen for an answer from the other side.   +2 timber";
                else if (epilogue) h.notice = relics == 7 ?
                    "Mercy held. Mira has set out three cups beside the pump. Who draws water first?" :
                    "Mercy held. The well still tastes of salt. There's time to find the missing relics.";
                else h.notice = day == 2 ?
                    "First light. Bram brings two lengths of timber for repairs. Two nights left." :
                    "Mira pinches out the last wick. 'One more night. Then I get to sleep.'   +2 timber";
                if(!epilogue && stores.delivered==Reclaim::Cut) h.notice+=" Bram left two extra.";
                if(!epilogue && stores.delivered==Reclaim::Mine) h.notice+=" Bram left one iron.";
                break;
            case ReadyWell: h.notice = "The spring can run again. Gather your watch at the pump."; break;
        }
    }
    return h;
}
} // namespace Watch
