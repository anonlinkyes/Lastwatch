#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include "MarketRoute.h"

// The map is rebuilt from the shared seed. Per-enemy attention and search
// progress stay on the server. All coordinates and distances are in metres.
namespace Watch::Wild
{
struct Point { float x = 0, y = 0; };
inline constexpr Point Well{-2.6f, 5.4f};
inline constexpr bool westStreet(unsigned seed) { return seed && (seed&3u)==0; }
inline constexpr float WestEnd=Market::West;
inline constexpr float sideLimit(unsigned seed) { return westStreet(seed) ? Market::BankEdge : 11.f; }
inline constexpr float westLimit(unsigned seed) { return westStreet(seed) ? WestEnd : -6.f; }

// Every seeded approach starts beyond 34.1 m. The three tracks cross a
// fissure outside the piers. Position alone drives the climb, so a late
// join sees the same exposed head and torso as the authority.
inline float burial(float x,int kind)
{
    const float t=std::clamp((x-32.1f)*.5f,0.f,1.f);
    return (kind==2 ? 3.65f:2.65f)*t*t*(3.f-2.f*t);
}
// The old line stays put as the camp, salvage and relics move around it.
// In story order: memorial chair, dispatch desk, luggage, station radio.
inline constexpr Point Stories[] = {{-3.5f,-5.8f}, {6.85f,-2.8f}, {27.55f,-7.6f}, {6.85f,2.8f}};
struct Layout
{
    Point relics[3], camp, decor[8], works[3];
    float west=-6.f;
    bool market() const { return west==WestEnd; }
    float sides() const { return market() ? Market::BankEdge : 11.f; }
};

namespace Detail
{
    // Integer draws and sixteenth-metre offsets give the same placements on
    // clients regardless of the standard library's random distributions.
    struct Draws
    {
        std::uint32_t state;
        std::uint32_t next()
        {
            state = state * 1664525u + 1013904223u;
            return state >> 8;
        }
        float shift(int extent)
        {
            return (int(next() % (2u * unsigned(extent) + 1u)) - extent) / 16.f;
        }
        float sign() { return (next() & 1u) ? 1.f : -1.f; }
    };

    inline float length2(float x, float y) { return x*x + y*y; }
    inline float distance2(Point a, Point b) { return length2(a.x - b.x, a.y - b.y); }
    inline int laneAt(float y) { return y < -3.f ? 0 : (y > 3.f ? 2 : 1); }
    inline float road(int lane) { return (lane - 1) * 6.f; }
    inline float bearing(float x, float y)
    {
        if (y == 0.f) return x > 0 ? 0.f : 180.f;
        return std::clamp(std::atan2(y, x) * 57.29577951f, -180.f, 180.f);
    }

    template<class Visit>
    inline void obstacles(const Layout& map, Visit visit)
    {
        visit(Well, 1.1f);
        for (Point p : Stories) visit(p, .6f);
        visit(map.camp, 1.35f);
        for (Point p : map.relics) visit(p, .35f);
        for (Point p : map.decor) visit(p, .5f);
        for (Point p : map.works) visit(p, .61f);
    }

    inline void separate(float& x, float& y, Point center, float clearance)
    {
        const float dx = x - center.x, dy = y - center.y;
        const float d2 = length2(dx, dy);
        if (d2 >= clearance * clearance) return;
        if (d2 < .000001f) { x = center.x + clearance; y = center.y; return; }
        const float scale = clearance / std::sqrt(d2);
        x = center.x + dx * scale;
        y = center.y + dy * scale;
    }
}

inline Layout layout(unsigned seed)
{
    Detail::Draws r{seed ^ 0xba751e59u};
    Layout result;
    result.west=westLimit(seed);
    // One find near home, two along different field margins beyond the gates.
    // Each reservation has a walkable approach independent of the other draws.
    result.relics[0] = {5.25f + r.shift(17), r.sign() * (7.875f + r.shift(7))};
    const float side = r.sign();
    result.relics[1] = {16.75f + r.shift(38), side * (3.f + r.shift(5))};
    result.relics[2] = {25.5f + r.shift(43), -side * (3.f + r.shift(5))};
    result.camp = {20.5f + r.shift(77), r.sign() * 9.25f};
    for (int i = 0; i < 2; ++i)
    {
        const float s = i == 0 ? -1.f : 1.f;
        result.decor[4*i] = {-4.8125f + r.shift(4), s * (1.5625f + r.shift(6))};
        result.decor[4*i+1] = {.25f + r.shift(20), s * (9.8125f + r.shift(3))};
        result.decor[4*i+2] = {12.25f + r.shift(9), s * (9.8125f + r.shift(3))};
        result.decor[4*i+3] = {29.f + r.shift(12), s * (9.8125f + r.shift(3))};
    }
    // The old cut and quarry run along the bank opposite Ada's camp.
    // The iron cache is near the east end and clear of the luggage stack.
    const float bank=result.camp.y>0 ? -1.f:1.f;
    result.works[0]={15.625f+r.shift(5),bank*(8.375f+r.shift(5))};
    result.works[1]={21.75f+r.shift(16),bank*(8.875f+r.shift(6))};
    // Leave a clear interaction lane between the coffer, a possible relic
    // near y=3.31 and the sealed letter behind it near y=9.62.
    const float edge=result.decor[7].x-1.3125f;
    result.works[2]={std::min(27.75f+r.shift(4),edge),7.75f+r.shift(2)};
    return result;
}

inline void pushOut(const Layout& map, float& x, float& y, float radius = .32f)
{
    x = std::clamp(x, map.west, 31.f);
    y = std::clamp(y, -map.sides(),map.sides());
    Detail::obstacles(map, [&](Point p, float size) { Detail::separate(x, y, p, size + radius); });
    if(map.market()) Market::separate(x,y,radius);
    x = std::clamp(x, map.west, 31.f);
    y = std::clamp(y, -map.sides(),map.sides());
}

// Overhead boards leave a standing target visible. A crouching defender
// can keep out of view behind the canvas, the well or a reinforced gate.
// Sound still travels across all three. The tall beacon hides either stance.
inline bool concealed(Point from, Point to, float crouch, const int (&gates)[3], const Layout& map)
{
    const float dx=to.x-from.x,dy=to.y-from.y;
    const float span=Detail::length2(dx,dy);
    if(span<.0025f) return false;
    auto crosses=[&](Point p,float radius)
    {
        const float frac=((p.x-from.x)*dx+(p.y-from.y)*dy)/span;
        return frac>0 && frac<1 &&
            Detail::length2(from.x+frac*dx-p.x,from.y+frac*dy-p.y)<radius*radius;
    };
    if(crosses({0,0},.64f)) return true;
    if(map.market() && Market::obstructed({from.x,from.y},{to.x,to.y})) return true;
    if(crouch<.72f) return false;
    if(crosses(map.camp,.92f) || crosses(Well,.85f)) return true;
    if((from.x<10.f)==(to.x<10.f)) return false;
    const float crossing=from.y+(10.f-from.x)*dy/dx;
    const int lane=Detail::laneAt(crossing);
    return gates[lane]>60 && std::abs(crossing-Detail::road(lane))<2.25f;
}

// Shared constraint for knocks and crowd contact. A body touching the
// corner of a barricade slides along it instead of jumping to its far side.
inline void constrain(float& x,float& y,float prevX,float prevY,const Layout* map,const int (&gates)[3])
{
    if(map)
    {
        Detail::obstacles(*map,[&](Point p,float radius){Detail::separate(x,y,p,radius+.32f);});
        Detail::separate(x,y,{0,0},1.32f);
        Detail::separate(x,y,{3,-4},.66f);
    }
    x=std::clamp(x,map?map->west:0.f,40.f);
    const float edge=map ? map->sides() : 6.f;
    if(map && map->market()) Market::separate(x,y);
    x=std::clamp(x,map?map->west:0.f,40.f);
    y=std::clamp(y,-edge,edge);
    const int lane=Detail::laneAt(y);
    const float road=Detail::road(lane);
    if(gates[lane]<=0 || std::abs(y-road)>=2.52f || std::abs(x-10.f)>=.91f) return;
    if(std::abs(prevY-road)>=2.52f && std::abs(prevX-10.f)<.91f)
        y=road+std::copysign(2.52f,prevY-road);
    else x=prevX<10.f ? 9.09f:10.91f;
}

struct Mind
{
    Point lead, verge, search;
    float memory = 0, strength = 0, flank = 0, scan = 0;
    bool roaming = false, searching = false;
    Market::Route::Trail trail;
};

struct Decision
{
    int player = -1, gate = -1;
    bool core = false;
    float yaw = 180.f;
};

inline Point spawn(Mind& mind, unsigned seed, int serial, int day, int& lane)
{
    Detail::Draws r{seed ^ (unsigned(day) * 7919u) ^ (unsigned(serial) * 104729u)};
    mind = Mind{};
    lane = int(r.next() % 3u);
    const float road = Detail::road(lane);
    mind.flank = r.shift(18);
    mind.verge = {24.f + r.shift(45), road + r.shift(22)};
    mind.search = {5.875f + r.shift(9), road * .82f + mind.flank};
    mind.roaming = mind.searching = true;
    // Some emerge along a track, others from the woods to either side.
    if (lane != 1 && (r.next() & 1u))
        return {35.5f + r.shift(21), (lane == 0 ? -1.f : 1.f) * (9.875f + r.shift(11))};
    return {38.f + r.shift(27), road + r.shift(27)};
}

// Heard places are remembered, never live references to the sound's maker.
// A faint footstep cannot immediately replace a nearby rifle report.
inline bool hear(Mind& mind, float x, float y, float soundX, float soundY, float radius)
{
    const float d2 = Detail::length2(soundX - x, soundY - y);
    if (!std::isfinite(d2) || !std::isfinite(radius) || radius <= 0 || d2 > radius * radius) return false;
    const float strength = radius - std::sqrt(d2) + .2f * radius;
    if (mind.memory > 0 && strength < mind.strength) return false;
    mind.lead = {soundX, soundY};
    mind.strength = strength;
    mind.memory = std::min(12.f, 2.f + radius * .22f);
    mind.scan = 0;
    mind.roaming = false;
    return true;
}

namespace Detail
{
    // Turn toward a tangent of the nearest intervening prop. Steering before
    // collision prevents a straight approach from sticking on a pedestal.
    inline void walk(float& x, float& y, Point goal, float distance, const Layout* map, bool toCore)
    {
        const float d = std::sqrt(distance2({x, y}, goal));
        if (d < .0001f || distance <= 0) return;
        const float ux = (goal.x - x) / d, uy = (goal.y - y) / d;
        float vx = ux, vy = uy, nearest = d;
        auto steer = [&](Point center, float size)
        {
            const float dx = center.x - x, dy = center.y - y;
            const float along = dx * ux + dy * uy, across = dx * uy - dy * ux;
            const float clearance = size + .34f;
            if (along <= 0 || along >= nearest || std::abs(across) >= clearance) return;
            // Don't let a distant field prop pull a hunter off the line
            // through a shop doorway or into a post on the opposite jamb.
            if (map && map->market() && Market::outer(x,y) && along > clearance + .8f) return;
            nearest = along;
            const float range = std::sqrt(length2(dx, dy));
            const float s = std::copysign(std::min(1.f, clearance / range), across);
            const float c = std::sqrt(std::max(0.f, 1.f - s*s));
            vx = (dx * c - dy * s) / range;
            vy = (dy * c + dx * s) / range;
        };
        if (map) obstacles(*map, steer);
        if (!toCore) steer({0, 0}, 1.f);
        steer({3, -4}, .34f);
        const float stride = std::min(distance, d);
        x += vx * stride;
        y += vy * stride;
        if (map) obstacles(*map, [&](Point p, float size) { separate(x, y, p, size + .32f); });
        separate(x, y, {0, 0}, 1.32f);
        separate(x, y, {3, -4}, .66f);
        const float edge=map ? map->sides() : 11.f;
        if(map && map->market()) Market::separate(x,y);
        x = std::clamp(x, map?map->west:-6.f, 40.f);
        y = std::clamp(y,-edge,edge);
    }
}

// A tick chooses one attack target or takes a step. The calling simulation
// handles cooldowns, damage and animation. Players need active, hp, x, y, crouch.
template<class Players>
inline Decision step(Mind& mind, float& x, float& y, int& lane, const int (&gates)[3],
                     const Players& players, float dt, float speed, float reach, const Layout* map = nullptr)
{
    Decision result;
    if (!std::isfinite(dt) || dt < 0 || !std::isfinite(speed)) return result;
    lane = std::clamp(lane, 0, 2);
    mind.memory = std::max(0.f, mind.memory - dt);
    mind.strength = std::max(0.f, mind.strength - 6.f * dt);
    const int underfoot = Detail::laneAt(y);
    if (gates[underfoot] > 0 && std::abs(y - Detail::road(underfoot)) < 2.52f && std::abs(x - 10) < .91f)
        x = x < 10 ? 9.09f : 10.91f;

    int seen = -1, slot = 0;
    float nearest = 10000.f;
    for (const auto& p : players)
    {
        const float sight = 10.f - 6.f * std::clamp(p.crouch, 0.f, 1.f);
        const float d2 = Detail::length2(p.x - x, p.y - y);
        if (p.active && p.hp > 0 && d2 < nearest && d2 <= sight * sight &&
            (!map || !concealed({x,y},{p.x,p.y},p.crouch,gates,*map)))
        {
            seen = slot;
            nearest = d2;
        }
        ++slot;
    }
    if (seen >= 0)
    {
        mind.lead = {players[seen].x, players[seen].y};
        mind.roaming = false;
        mind.memory = 2.4f;
        // Seeing over a counter and walking through it are different.
        // Remember only this sighting long enough to round the stall:
        // otherwise each brief glimpse can reverse the same detour.
        if (map && map->market() && Market::outer(mind.lead.x,mind.lead.y) &&
            Market::obstructed({x,y},{mind.lead.x,mind.lead.y},Market::Radius))
            mind.memory += std::min(4.f, std::sqrt(nearest)/std::max(.5f,speed));
        mind.strength = 0;
        mind.scan = 0;
    }
    else if (mind.memory > 0 && Detail::distance2({x,y}, mind.lead) < .25f)
    {
        mind.memory = 0;
        mind.scan = 1.25f;
    }
    if (mind.scan > 0)
    {
        // Investigate the last known location before resuming the village search.
        mind.scan = std::max(0.f, mind.scan - dt);
        result.yaw = 110.f + 130.f * mind.scan;
        if (result.yaw > 180.f) result.yaw -= 360.f;
        return result;
    }
    if (x <= mind.verge.x + .3f) mind.roaming = false;
    if (x < 3.f || Detail::distance2({x,y}, mind.search) < .49f) mind.searching = false;
    const bool following = mind.memory > 0;
    const bool toCore = !following && !mind.roaming && !mind.searching;
    Point goal = following ? mind.lead : (mind.roaming ? mind.verge : (mind.searching ? mind.search : Point{}));
    const bool market = map && map->market();
    const Market::XY from{x,y}, intent{goal.x,goal.y};
    const auto departure = market ? Market::Route::entrance(from) : from;
    const auto arrival = market ? Market::Route::entrance(intent) : intent;

    // The four lamp piers leave three approach roads. Cross between them,
    // even if the sound came from a different side of the valley.
    if (x > 31.6f && goal.x < 31.6f)
    {
        if (x > 33.f && following) lane = Detail::laneAt(goal.y);
        goal = {x > 33.f || std::abs(y - Detail::road(lane)) > 1.4f ? 32.9f : 30.5f,
                Detail::road(lane) + mind.flank};
    }
    else if ((departure.x >= 10.f) != (arrival.x >= 10.f))
    {
        // Choose an approach before reaching the defenses. A traveler leaving
        // the village must break through the same barricade from its back.
        const float side = departure.x < 10.f ? -1.f : 1.f;
        const float gap = std::abs(departure.x - 10.f);
        if (gap > 1.15f && following)
            lane = Detail::laneAt(departure.y + (arrival.y - departure.y) *
                                   ((10.f - departure.x) / (arrival.x - departure.x)));
        if (gap <= 1.15f) lane = underfoot;
        const float gateY = Detail::road(lane);
        const bool aligned = gap <= 1.15f && std::abs(y - gateY) < 2.52f;
        if (aligned && gates[lane] > 0)
        {
            result.gate = lane;
            result.yaw = side > 0 ? 180.f : 0.f;
            return result;
        }
        goal = {10.f + (aligned ? -1.05f : 1.05f) * side, gateY + mind.flank};
    }
    else if (seen >= 0 && nearest <= reach * reach)
    {
        result.player = seen;
        result.yaw = Detail::bearing(goal.x - x, goal.y - y);
        return result;
    }
    else if (toCore && Detail::length2(x,y) <= 1.4f * 1.4f)
    {
        result.core = true;
        result.yaw = Detail::bearing(-x, -y);
        return result;
    }
    const float oldX = x, oldY = y;
    if (market)
    {
        const auto waypoint = Market::Route::guide(mind.trail,from,{goal.x,goal.y},dt);
        goal = {waypoint.x,waypoint.y};
    }
    Detail::walk(x, y, goal, dt * speed, map, toCore);
    result.yaw = Detail::bearing(x - oldX, y - oldY);
    return result;
}
}
