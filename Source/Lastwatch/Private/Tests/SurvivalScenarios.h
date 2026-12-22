#pragma once

#include "../../WatchGame.h"
#include "../../WatchPacket.h"
#include "../../Mercy.h"
#include <algorithm>
#include <cmath>

namespace LastwatchTests
{
namespace SurvivalDetail
{
    using Watch::Action;
    using Watch::Match;
    using Watch::Phase;
    using Watch::Wild::Point;
    constexpr float Dt = 1.f / 30.f;
    constexpr unsigned Seed = 81721u;

    inline void frames(Match& game, int count)
    {
        for (int i = 0; i < count; ++i) game.tick(Dt);
    }

    inline bool same(Point a, Point b) { return a.x == b.x && a.y == b.y; }

    inline bool mirrors(const Match& game)
    {
        Match client;
        const auto bytes = Watch::encode(game);
        if (bytes.empty() || bytes.size() > Watch::Packet::MaxBytes ||
            !Watch::decode(bytes.data(),int(bytes.size()),client)) return false;
        if (client.phase != game.phase || client.day != game.day || client.seed != game.seed ||
            client.epilogue != game.epilogue || client.choice != game.choice || client.relics != game.relics ||
            std::abs(client.nightLeft-game.nightLeft) > .01f || !same(client.map.camp,game.map.camp)) return false;
        for (int i = 0; i < 3; ++i)
            if (!same(client.map.relics[i],game.map.relics[i])) return false;
        for (int i = 0; i < Watch::PlayerCount; ++i)
        {
            const auto& a = game.players[i];
            const auto& b = client.players[i];
            if (a.active != b.active || a.memories != b.memories || a.wellVote != b.wellVote ||
                a.slate.upgrades != b.slate.upgrades || a.slate.rumors != b.slate.rumors ||
                a.slate.sites != b.slate.sites || a.slate.visited != b.slate.visited) return false;
        }
        for (int i = 0; i < Watch::EnemyCount; ++i)
        {
            const auto& a = game.enemies[i];
            const auto& b = client.enemies[i];
            if (a.alive != b.alive || (a.alive && (std::abs(a.x-b.x) > .003f || std::abs(a.y-b.y) > .003f)))
                return false;
        }
        return true;
    }

    // The end-to-end run uses movement, interaction and rifle inputs only.
    // Keep a finite frame budget for each leg so a blocked route fails fast.
    inline bool walk(Match& game, int slot, float x, float y)
    {
        const auto& player = game.players[slot];
        for (int frame = 0; frame < 240; ++frame)
        {
            const float dx = x-player.x, dy = y-player.y;
            const float length = std::sqrt(dx*dx + dy*dy);
            if (length < .01f) return true;
            const float scale = std::min(1.f,game.pace(slot,false,false,false,false)*Dt/length);
            game.move(slot,dx*scale,dy*scale);
            game.tick(Dt);
        }
        return false;
    }

    inline bool salvage(Match& game, int item)
    {
        const Point target = game.map.relics[item];
        const float x = item == 0 ? 5.25f : target.x;
        const float y = (target.y > 0 ? 1.f : -1.f)*(item == 0 ? 6.6f : 1.7f);
        if (!walk(game,0,x,0) || !walk(game,0,x,y)) return false;
        const int before = game.relics;
        game.act(0,Action::Use);
        return game.relics == (before | (1 << item)) && walk(game,0,x,0) && walk(game,0,1.7f,0);
    }

    inline bool toWell(Match& game, int slot)
    {
        const float x = Watch::Wild::Well.x;
        return walk(game,slot,1.7f,2) && walk(game,slot,x,2) && walk(game,slot,x,3.6f) && game.atWell(slot);
    }

    inline bool aim(Match& game, int slot, float limit)
    {
        const auto& shooter = game.players[slot];
        if (shooter.cooldown > 0 || shooter.reload > 0 || shooter.hp <= 0) return false;
        const Watch::Enemy* target = nullptr;
        float best = limit*limit;
        for (const auto& enemy : game.enemies)
        {
            if (!enemy.alive || (game.seed && enemy.x>32.1f)) continue;
            const float dx = enemy.x-shooter.x, dy = enemy.y-shooter.y;
            const float distance = dx*dx + dy*dy;
            if (distance < best) { best = distance; target = &enemy; }
        }
        if (!target) return false;
        if (shooter.rank > 1 + shooter.speed + shooter.power) game.act(slot,Action::Power);
        const Watch::Target point = Watch::Weak[target->kind];
        constexpr float radians = .01745329252f;
        const float c = std::cos(target->yaw*radians), s = std::sin(target->yaw*radians);
        const float x = target->x-shooter.x + c*point.x - s*point.y;
        const float y = target->y-shooter.y + s*point.x + c*point.y;
        return game.fire(slot,std::atan2(y,x)/radians,
            std::atan2(point.z-shooter.eyeZ(),std::sqrt(x*x+y*y))/radians);
    }

    // Focused scenarios below use isolated fixtures to arrange exact contact
    // and deadline conditions. No fixture is used in SurvivalWatch.
    inline void useAt(Match& game, int slot, Point point)
    {
        game.players[slot].x = point.x;
        game.players[slot].y = point.y;
        game.act(slot,Action::Use);
    }

    inline Watch::Enemy& attacker(Match& game, int id, float x, float y, int kind = 0)
    {
        auto& enemy = game.enemies[id];
        enemy.alive = true;
        enemy.x = x;
        enemy.y = y;
        enemy.kind = kind;
        return enemy;
    }
}

inline const char* SurvivalWatch()
{
    using namespace SurvivalDetail;
    for (int count : {1,Watch::PlayerCount})
    {
        Match game;
        const unsigned seed = Seed + unsigned(count);
        game.setValley(seed);
        for (int i = 0; i < count; ++i)
            if (!game.join(i)) return "The survival roster could not join";
        if (!salvage(game,0) || !salvage(game,1)) return "Could not reach the first two relics on foot";
        if (count == 1)
        {
            if (!salvage(game,2) || !toWell(game,0)) return "The last relic or the well was inaccessible";
            game.act(0,Action::Share);
            if (game.choice != 1 || !walk(game,0,Watch::Wild::Well.x,2) ||
                !walk(game,0,1.7f,2) || !walk(game,0,1.7f,0))
                return "The solo defender could not return from sharing the spring";
        }
        for (int night = 1; night <= 3; ++night)
        {
            const float expected = game.duration();
            for (int i = 0; i <= count/2; ++i) game.act(i,Action::Ready);
            if (game.phase != Phase::Night || game.day != night || game.pending ||
                game.nightLeft != expected || game.remaining() != 0)
                return "Seeded nights must begin with a clock and an empty approach";
            int elapsed = 0, shots = 0;
            while (game.phase == Phase::Night && elapsed*Dt < expected+1.f)
            {
                for (int i = 0; i < count; ++i) if (aim(game,i,27.f)) ++shots;
                game.tick(Dt);
                ++elapsed;
                if (elapsed == 46 && !mirrors(game)) return "Clients lost a live seeded defense";
            }
            if (game.core <= 0 || game.phase == Phase::Lost || !shots)
                return "An armed watch failed to defend the village";
            if (std::abs(elapsed*Dt-expected) > 2*Dt || game.nightLeft || game.remaining())
                return "Dawn must follow elapsed time and clear all active prowlers";
            if (night < 3 && (game.day != night+1 || game.phase != Phase::Day || game.epilogue))
                return "A successful defense skipped its preparation day";
        }
        if (count > 1)
        {
            if (!game.epilogue || game.phase != Phase::Day || game.day != 3 || game.recovered() != 2 ||
                !mirrors(game)) return "Missing relics should leave a playable final dawn";
            for (int i = 0; i < count; ++i) game.act(i,Action::Ready);
            frames(game,90);
            if (game.phase != Phase::Day || game.remaining() || !salvage(game,2))
                return "A fourth night blocked the missing relic or the last collection failed";
            for (int i = 0; i <= count/2; ++i)
            {
                if (!toWell(game,i) || game.choice) return "The final well vote was blocked or won too early";
                game.act(i,Action::Reserve);
            }
            if (game.choice != 2) return "The final dawn could not resolve a majority vote";
        }
        if (game.phase != Phase::Won || game.day != 3 || !mirrors(game))
            return "The defended valley did not finish with a replicated well outcome";
        for (int i = 0; i <= count/2; ++i)
        {
            if (game.phase != Phase::Won) return "A restart needs a strict majority";
            game.act(i,Action::Restart);
        }
        if (game.phase != Phase::Day || game.day != 1 || game.count() != count || game.seed != seed ||
            game.relics || game.choice || game.epilogue || game.players[0].shots || !mirrors(game))
            return "Restart should keep the same seeded map and roster with clean progress";
    }
    return nullptr;
}

inline const char* SurvivalThreats()
{
    using namespace SurvivalDetail;
    Match game;
    game.setValley(Seed);
    game.join(0);
    game.ready(0);
    frames(game,24);
    if (game.phase != Phase::Night || game.remaining() || game.spawned)
        return "A quiet opening was mistaken for clearing a wave";
    frames(game,10);
    if (game.spawned != 1 || game.enemies[0].x < 34.1f || !game.enemies[0].mind.roaming)
        return "The first arrival must begin under the outer approach";
    const auto& first=game.enemies[0];
    // Reserve one empty interval after the climb. A second walker can
    // otherwise arrive while the first is still under the track.
    game.spawnTimer+=3.f;
    const float angle=std::atan2(first.y,first.x-game.players[0].x)*57.29578f;
    if(!game.fire(0,angle,0) || game.players[0].impact==2)
        return "A shot must pass above the unexposed arrival";
    for(int frame=0;frame<300 && first.x>32.1f;++frame) frames(game,1);
    if (first.x>32.1f || !aim(game,0,50.f) || first.alive)
        return "The first arrival must surface and become vulnerable to a precision shot";
    frames(game,20);
    if (game.phase != Phase::Night || game.remaining() || game.nightLeft <= 0)
        return "A quiet interval after a kill must not end a timed night";
    frames(game,360);
    if (game.spawned < 2 || !game.remaining()) return "No new arrivals after the road fell quiet";

    // Same starting distance, different movement. Leave sight range intact
    // so only the emitted noise can explain a change of destination.
    Match street;
    street.setValley(Seed);
    street.join(0);
    street.ready(0);
    street.spawnTimer = 20;
    attacker(street,0,17.5f,0);
    for (int mode = 0; mode < 3; ++mode)
    {
        Match walkTest = street;
        const float speed = walkTest.pace(0,mode == 2,mode == 0,false,false);
        frames(walkTest,5);
        for (int i = 0; i < 22; ++i)
        {
            walkTest.move(0,speed*Dt,0);
            walkTest.tick(Dt);
            if (walkTest.players[0].stepTravel == 0) break;
        }
        const auto& mind = walkTest.enemies[0].mind;
        if (walkTest.players[0].stepTravel != 0 || (mind.memory > 0) != (mode == 2))
            return "Only sprinting should draw a distant listener to these footsteps";
        if (mode == 2)
        {
            const Point heard = mind.lead;
            walkTest.move(0,0,.2f);
            walkTest.tick(Dt);
            if (!same(heard,mind.lead)) return "An unseen player was tracked between sounds";
        }
        walkTest.pace(0,false,false,false,false);
        if (!walkTest.fire(0,90,0) || mind.memory <= 0 ||
            !same(mind.lead,{walkTest.players[0].x,walkTest.players[0].y}))
            return "A missed rifle shot should override the last footstep";
    }

    Match road;
    road.setValley(Seed);
    road.join(0);
    useAt(road,0,{9.2f,0});
    road.ready(0);
    road.spawnTimer = 20;
    auto& heavy = attacker(road,0,13,0,2);
    for (int n = 0; n < 75 && !heavy.engaged; ++n) road.tick(Dt);
    if (!heavy.engaged || heavy.x <= 10 || road.gates[1] != 60 || heavy.attack < .35f)
        return "A prowler must approach and wind up before striking a defended road";
    frames(road,15);
    if (road.gates[1] != 28 || road.players[0].hp != 100)
        return "A warden reached through a standing barricade";
    frames(road,90);
    if (road.gates[1] || heavy.x >= 10 || road.players[0].hp >= 100)
        return "A warden did not follow the defender through the broken gate";

    // Two identical final frames, separated by just one point of health.
    // The attack resolves before deciding whether sunrise has saved Mercy.
    Match deadline;
    deadline.setValley(Seed);
    deadline.join(0);
    deadline.players[0].x = 24;
    deadline.ready(0);
    attacker(deadline,0,1.36f,0);
    deadline.tick(Dt);
    if (!deadline.enemies[0].engaged || deadline.core != 100)
        return "The first beacon strike must have a warning";
    deadline.enemies[0].attack = Dt*.5f;
    deadline.nightLeft = Dt*.5f;
    deadline.core = 10;
    Match saved = deadline, early = deadline;
    saved.core = 11;
    early.nightLeft = 10;
    saved.tick(Dt);
    deadline.tick(Dt);
    early.tick(Dt);
    if (deadline.phase != Phase::Lost || deadline.core || early.phase != Phase::Lost ||
        early.nightLeft <= 0 || !mirrors(deadline))
        return "A lethal beacon hit must cause defeat even on the last tick";
    if (saved.core != 1 || saved.day != 2 || saved.phase != Phase::Day || saved.remaining())
        return "One remaining beacon point must carry a live defense through dawn";
    deadline.restart(0);
    if (deadline.seed != Seed || deadline.core != 100 || deadline.remaining() || deadline.phase != Phase::Day)
        return "A failed watch could not retry the same valley";
    return nullptr;
}

inline const char* SurvivalMemories()
{
    using namespace SurvivalDetail;
    namespace Mercy = Watch::Mercy;
    Match game, different;
    game.setValley(0x8b5d03e1u);
    different.setValley(Seed);
    if (same(game.map.camp,different.map.camp) && same(game.map.relics[0],different.map.relics[0]))
        return "Two distinct seeds gave the same camp and first relic";
    game.join(0);
    auto& owner = game.players[0];
    const auto inspect = [&](int slot, int index)
    {
        const Point point = Watch::Wild::Stories[index];
        useAt(game,slot,{point.x+1.2f,point.y});
    };
    inspect(0,Mercy::Radio);
    inspect(0,Mercy::Radio);
    if (owner.memories != (1<<Mercy::Radio) || owner.slate.upgrades)
        return "An optional clue must be readable exactly once before crafting";
    useAt(game,0,{2,-4});
    game.move(0,0,4);
    for (auto action : {Action::MakeSlate,Action::MakeChart,Action::MakeDetector,Action::MakeLog})
        game.act(0,action);
    if (!owner.slate.has(15) || owner.charges || owner.slate.rumors || !owner.memories)
        return "Crafting the slate lost prior personal discoveries or invented rumors";
    useAt(game,0,{2,-4});
    useAt(game,0,{game.map.camp.x+1.8f,game.map.camp.y});
    if (owner.slate.rumors != 9 || owner.charges)
        return "Mira and Ada should record independent clues without repeating gifts";
    const Point item = game.map.relics[2];
    owner.x = item.x+1;
    owner.y = item.y;
    game.move(0,0,0);
    if (owner.slate.signal(owner.x,owner.y,game.map,game.relics) < .8f)
        return "The fitted detector missed an unclaimed relic";
    game.use(0);
    if (game.relics != 4 || game.recovered() != 1 || !game.join(9) || !mirrors(game))
        return "A late arrival must see the team's partial relic progress";
    const auto& guest = game.players[9];
    if (guest.memories || guest.slate.upgrades || guest.slate.visited || guest.slate.rumors)
        return "The late arrival inherited another person's journal";
    useAt(game,9,{item.x+1,item.y});
    if (game.recovered() != 1 || game.relics != 4 || game.wood != 2 ||
        owner.slate.signal(owner.x,owner.y,game.map,game.relics) > .8f)
        return "A second player could reclaim a party relic or trigger its detector";
    for (int id : {Mercy::Case,Mercy::Chair,Mercy::Dispatch}) inspect(0,id);
    inspect(9,Mercy::Chair);
    if (owner.memories != Mercy::All || guest.memories != 1 || !mirrors(game))
        return "The completed radio exchange and a partial journal failed to coexist";
    game.leave(9);
    game.ready(0);
    frames(game,40);
    if (!game.join(9) || guest.memories || owner.memories != Mercy::All ||
        game.relics != 4 || game.phase != Phase::Night || !mirrors(game))
        return "A mid-night replacement must have a fresh journal in the same valley";

    // Stress the real snapshot budget with a full roster and every approach,
    // including travelers behind the village and near both field boundaries.
    for (int i = 1; i < 9; ++i) game.join(i);
    for (int i = 0; i < Watch::EnemyCount; ++i)
        attacker(game,i,-5.5f+i*1.4f,i%2 ? 10.8f : -10.8f,i%3);
    if (!mirrors(game)) return "A full survival crowd did not fit or round-trip the packet";
    owner.memories = Mercy::All + 1;
    if (!Watch::encode(game).empty()) return "An invalid personal story mask entered a snapshot";
    owner.memories = Mercy::All;
    game.choice = 1;
    if (!Watch::encode(game).empty()) return "A well decision cannot precede all three relics";
    return nullptr;
}

inline const char* SurvivalCouncil()
{
    using namespace SurvivalDetail;
    const Point pump{Watch::Wild::Well.x,Watch::Wild::Well.y-1.8f};
    Match start;
    start.setValley(Seed);
    for (int i = 0; i < 3; ++i) start.join(i);
    useAt(start,0,pump);
    start.act(0,Action::Reserve);
    if (start.choice || start.players[0].wellVote) return "A dry well accepted a vote without relics";
    for (int i : {1,0,2})
    {
        const auto point = start.map.relics[i];
        useAt(start,i,{point.x+1,point.y});
    }
    if (start.relics != 7 || start.recovered() != 3) return "Party finds did not unlock the well";
    start.act(0,Action::Demand);
    if (start.players[0].wellVote) return "The well accepted a remote vote";
    useAt(start,0,pump);
    useAt(start,1,pump);
    Match poor = start;
    useAt(poor,2,{9,0});
    poor.act(0,Action::Share);
    if (poor.wood || poor.players[0].wellVote || poor.choice)
        return "A free second pump cannot be promised without its timber";
    for (int option = 1; option <= 3; ++option)
    {
        Match game = start;
        game.core = 43;
        game.gates[1] = 60;
        game.players[2].x = 10;
        game.players[2].y = -6;
        const auto action = option == 1 ? Action::Share : option == 2 ? Action::Reserve : Action::Demand;
        const auto other = option == 1 ? Action::Demand : Action::Share;
        game.act(0,action);
        game.act(0,action);
        game.act(1,other);
        if (game.votesFor(option) != 1 || game.choice || game.wood != 2 || !mirrors(game))
            return "A repeated or split ballot should not spend resources or bind a party";
        game.act(1,action);
        game.act(0,other);
        if (game.choice != option || game.votesFor(option) || !mirrors(game) ||
            game.wood != (option == 1 ? 0 : 2) || game.core != (option == 2 ? 78 : 43))
            return "A changed vote must produce exactly one shared, irreversible outcome";
        if (option == 3 && (game.gates[0] != 120 || game.gates[1] != 120 || game.gates[2] != 120 ||
            std::abs(game.players[2].x - 10.f) < .62f))
            return "Reinforcement must finish all gates without trapping a defender";
        useAt(game,0,{2,-4});
        game.move(0,0,4);
        game.act(0,Action::MakeSlate);
        game.act(0,Action::MakeLog);
        useAt(game,0,{game.map.camp.x+1.8f,game.map.camp.y});
        if (game.players[0].slate.rumors != (option == 2 ? 0 : 8))
            return "Reserving the water should remove the traveling market's conversation";
        for (int i = 0; i < 3; ++i) game.players[i].x = 26;
        game.ready(0);
        game.ready(1);
        const int gate = game.gates[1];
        const float beacon = game.core;
        attacker(game,0,11,0);
        attacker(game,1,1.36f,0);
        frames(game,17);
        if (game.gates[1] != gate-(option == 1 ? 6 : 10) ||
            game.core != beacon-(option == 1 ? 8 : 10))
            return "Only volunteers from the shared pump should soften gate and beacon damage";
        game.players[0].hp = 15;
        game.players[1].hp = 73;
        game.nightLeft = Dt*.5f;
        game.tick(Dt);
        if (game.phase != Phase::Day || game.choice != option || game.relics != 7 ||
            game.players[0].hp != (option == 3 ? 40 : 100) ||
            game.players[1].hp != (option == 3 ? 73 : 100) || !mirrors(game))
            return "After forced labor the healer leaves, reducing recovery without hurting healthier allies";
    }
    return nullptr;
}
}
