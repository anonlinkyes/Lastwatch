// Portable C++17 tests for the survival map and tactics. No engine or game loop required.
#include "../Source/Lastwatch/Valley.h"
#include <cstdio>

namespace
{
using namespace Watch::Wild;
constexpr float Tick = 1.f / 30.f;

struct Person
{
    bool active = false;
    float hp = 100, x = 0, y = 0, crouch = 0;
};

bool same(Point a, Point b) { return a.x == b.x && a.y == b.y; }
float distance(Point a, Point b) { return std::hypot(a.x - b.x, a.y - b.y); }
constexpr int GridWidth = 75, GridHeight = 45;
Point gridPoint(int cell)
{
    return {(cell % GridWidth) * .5f - 6.f, (cell / GridWidth) * .5f - 11.f};
}

// Flood the half-metre walking grid from the player's spawn, including the
// narrow paths between barricades after all three have been built.
bool reachable(const Layout& map)
{
    bool visited[GridWidth * GridHeight]{};
    int queue[GridWidth * GridHeight]{};
    int head = 0, tail = 0, found = 0;
    auto visit = [&](int i, int j)
    {
        if (i < 0 || i >= GridWidth || j < 0 || j >= GridHeight) return;
        const int cell = j * GridWidth + i;
        if (visited[cell]) return;
        visited[cell] = true;
        Point p = gridPoint(cell), adjusted = p;
        pushOut(map, adjusted.x, adjusted.y);
        if (!same(adjusted, p) || distance(p, {}) < 1.33f || distance(p, {3,-4}) < .66f) return;
        for (int line : {-6, 0, 6})
            if (std::abs(p.x - 10) < .62f && std::abs(p.y - line) < 2.52f) return;
        queue[tail++] = cell;
    };
    visit(16, 22);
    while (head < tail)
    {
        const int cell = queue[head++];
        const Point p = gridPoint(cell);
        for (int i = 0; i < 3; ++i) if (distance(p, map.relics[i]) < 1.5f) found |= 1 << i;
        if (distance(p, map.camp) < 2.3f) found |= 8;
        if (distance(p, Well) < 2.3f) found |= 16;
        if (found == 31) return true;
        const int i = cell % GridWidth, j = cell / GridWidth;
        visit(i + 1, j); visit(i - 1, j); visit(i, j + 1); visit(i, j - 1);
    }
    return false;
}

bool placement()
{
    for (unsigned seed = 0; seed < 128; ++seed)
    {
        const Layout map = layout(seed), copy = layout(seed);
        if (!same(map.camp, copy.camp) || !reachable(map)) return false;
        for (int i = 0; i < 8; ++i)
            if (!same(map.decor[i], copy.decor[i]) || distance(map.decor[i], Well) < 2.4f) return false;
        for (int i = 0; i < 3; ++i)
            if (!same(map.relics[i], copy.relics[i]) || distance(map.relics[i], Well) < 2.4f) return false;
        auto clear = [&](Point center, float radius)
        {
            Point p = center;
            pushOut(map, p.x, p.y);
            return distance(center, p) >= radius + .319f && p.x >= -6 && p.x <= 31 && std::abs(p.y) <= 11;
        };
        if (!clear(Well, 1.1f) || !clear(map.camp, 1.35f)) return false;
        for (Point p : map.decor) if (!clear(p, .5f)) return false;
        for (Point p : map.relics) if (!clear(p, .35f)) return false;
    }
    return !same(layout(0).camp, layout(137).camp) && !same(layout(7).relics[1], layout(42).relics[1]);
}

bool attention()
{
    Mind mind;
    float x = 20, y = 0;
    int gates[3]{}, lane = 1;
    Person people[3]{{true, 0, 21, 0}, {true, 100, 27, 0, 1}, {false, 100, 20, 0}};
    step(mind, x, y, lane, gates, people, Tick, 2.f, 1.45f);
    if (x >= 20) return false; // Quiet crouching, downed and absent players stay unnoticed.
    people[1].crouch = 0;
    const float before = x;
    step(mind, x, y, lane, gates, people, Tick, 2.f, 1.45f);
    if (x <= before) return false;
    people[1].active = false;
    mind = {};
    if (hear(mind, x, y, 26, 2, 3) || !hear(mind, x, y, 26, 2, 20)) return false;
    if (hear(mind, x, y, 18, 0, 4)) return false;
    bool visited = false;
    for (int i = 0; i < 700; ++i)
    {
        const auto d = step(mind, x, y, lane, gates, people, Tick, 2.f, 1.45f);
        if (d.player != -1 || d.gate != -1) return false;
        if (distance({x,y}, {26,2}) < .51f) visited = true;
        if (d.core) return visited; // A stale sound must eventually be abandoned.
    }
    return false;
}

bool gatesBothWays()
{
    for (int side : {-1,1}) for (int road = 0; road < 3; ++road)
    {
        Mind mind;
        int gates[3]{}, lane = road;
        gates[road] = 60;
        float x = 10.f + side, y = (road - 1) * 6.f;
        Person people[1]{{true, 100, 10.f - side, y}};
        const auto hit = step(mind, x, y, lane, gates, people, Tick, 2.f, 2.6f);
        if (hit.gate != road || hit.player != -1 || hit.core || hit.yaw != (side > 0 ? 180.f : 0.f)) return false;
        gates[road] = 0;
        bool reached = false;
        for (int frame = 0; frame < 45; ++frame)
            if (step(mind, x, y, lane, gates, people, Tick, 2.f, 1.45f).player == 0) reached = true;
        if (!reached) return false;
    }
    return true;
}

bool prowl()
{
    Person nobody[1]{};
    int routes = 0;
    for (unsigned seed = 0; seed < 128; ++seed)
    {
        Mind mind, replay;
        const Layout map = layout(seed);
        int lane = 0, sameLane = 0, gates[3]{60,60,60};
        Point p = spawn(mind, seed, 3, 2, lane);
        if (!same(p, spawn(replay, seed, 3, 2, sameLane)) || lane != sameLane || p.x < 33.f) return false;
        bool broken = false, arrived = false;
        for (int frame = 0; frame < 1000; ++frame)
        {
            const auto d = step(mind, p.x, p.y, lane, gates, nobody, Tick, 2.f, 1.45f, &map);
            if (!std::isfinite(p.x + p.y + d.yaw) || p.x < -6 || p.x > 40 || std::abs(p.y) > 11 ||
                std::abs(d.yaw) > 180 || lane < 0 || lane > 2 || (!broken && p.x < 10)) return false;
            if (d.gate >= 0)
            {
                if (broken || d.gate != lane || std::abs(p.y - (lane - 1) * 6.f) >= 2.52f) return false;
                routes |= 1 << lane;
                gates[lane] = 0;
                broken = true;
            }
            if (d.core) { arrived = true; break; }
        }
        if (!broken || !arrived) return false;
    }
    return routes == 7;
}

bool detour()
{
    for (unsigned seed = 0; seed < 32; ++seed)
    {
        const Layout map = layout(seed);
        int gates[3]{}, lane = 1;
        Person people[1]{{true, 100, map.camp.x - 3.2f, map.camp.y}};
        float x = map.camp.x + 3.2f, y = map.camp.y;
        Mind mind;
        bool arrived = false;
        for (int frame = 0; frame < 200; ++frame)
        {
            const auto d = step(mind, x, y, lane, gates, people, Tick, 2.f, 1.45f, &map);
            if (distance({x,y}, map.camp) < 1.669f) return false;
            if (d.player == 0) { arrived = true; break; }
        }
        if (!arrived) return false;
    }
    return true;
}
}

int main()
{
    const struct Test { const char* name; bool (*run)(); } suite[] = {
        {"Seeded layout and accessibility", placement}, {"Sight, sound and search", attention},
        {"Two-sided gate defense", gatesBothWays}, {"Outskirts to village", prowl}, {"Camp detour", detour}
    };
    int failed = 0;
    for (const auto& test : suite)
    {
        const bool passed = test.run();
        std::printf("%s  %s\n", passed ? "PASS" : "FAIL", test.name);
        if (!passed) ++failed;
    }
    return failed ? 1 : 0;
}
