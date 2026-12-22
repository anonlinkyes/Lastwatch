#pragma once

#include "Valley.h"
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace Watch
{
    // Personal state only. Joining with a fresh Player never inherits another
    // watcher's discoveries. Coordinates come from the valley, never a request.
    struct FieldSlate
    {
        std::uint64_t visited = 0;
        int sites = 0, rumors = 0, upgrades = 0;

        static constexpr int Device = 1, Log = 2, Chart = 4, Detector = 8, Cost = 2;
        static constexpr int Columns = 10, Rows = 6;
        static constexpr int Home = 0, Gate0 = 1, Grove = 4, Mira = 5, Well = 6;
        static constexpr int Camp = 7, Relic0 = 8, SiteCount = 11;
        static constexpr int CampStory = 3;
        static constexpr float Reach = 2.45f, Range = 8.f;

        bool has(int module) const
        {
            return module > 0 && module <= 15 && (upgrades & module) == module;
        }

        bool valid() const
        {
            return upgrades >= 0 && upgrades <= 15 && (!upgrades || has(Device)) &&
                   rumors >= 0 && rumors <= 15 && (!rumors || has(Log)) &&
                   sites >= 0 && sites < (1 << SiteCount) && (!sites || visited) &&
                   (visited >> (Rows * Columns)) == 0 && (!visited || has(Chart));
        }

        static bool atBeacon(float x, float y)
        {
            return x*x + y*y <= Reach*Reach;
        }

        bool canCraft(int module, int charges, bool daytime, float x, float y) const
        {
            const bool single = module == Device || module == Log || module == Chart || module == Detector;
            return single && valid() && daytime && atBeacon(x, y) && charges >= Cost &&
                   !has(module) && (module == Device || has(Device));
        }

        // The match supplies the live player's balance and position. Recheck
        // everything at purchase time, even if the menu showed an available part.
        bool craft(int module, int& charges, bool daytime, float x, float y)
        {
            if (!canCraft(module, charges, daytime, x, y)) return false;
            charges -= Cost;
            upgrades |= module;
            return true;
        }

        // Dialogue events only. Mira's three tips use day - 1. Listening again
        // after fitting the log can record a tip without granting its gift twice.
        bool hear(int source)
        {
            if (!has(Log) || source < 0 || source > CampStory) return false;
            const int bit = 1 << source;
            if (rumors & bit) return false;
            rumors |= bit;
            return true;
        }

        static int cell(float x, float y)
        {
            if (!(x >= Wild::WestEnd && x <= 31.f && y >= -11.f && y <= 11.f)) return -1;
            // Keep all existing survey bits and extend only the western edge.
            x=std::max(-6.f,x);
            const int column = std::min(Columns - 1, int((x + 6.f) * Columns / 37.f));
            const int row = std::min(Rows - 1, int((y + 11.f) * Rows / 22.f));
            return row * Columns + column;
        }

        void visit(float x, float y, const Wild::Layout& map)
        {
            if (!has(Chart)) return;
            // Mercy keeps the same 60 survey bits. Stretch the paper to the
            // actual fence only here. Other biomes retain their old grid.
            const int index = map.market() ?
                cell(-6.f+(x-map.west)*37.f/(31.f-map.west),y*11.f/map.sides()):cell(x,y);
            if (index < 0) return;
            visited |= std::uint64_t{1} << index;
            // Mark only the cell underfoot. A landmark in reach is a separate
            // discovery and does not reveal the terrain around it.
            for (int id = 0; id < SiteCount; ++id)
                if (!(sites & (1 << id)) && distance2(x, y, position(id, map)) <= Reach*Reach)
                    sites |= 1 << id;
        }

        bool location(int id, const Wild::Layout& map, Wild::Point& out) const
        {
            if (!has(Chart) || id < 0 || id >= SiteCount || !(sites & (1 << id))) return false;
            out = position(id, map);
            return true;
        }

        // This query neither marks the chart nor reports which find produced
        // the reading. It works with the detector alone, in either phase.
        float signal(float x, float y, const Wild::Layout& map, int collectedMask) const
        {
            if (!has(Detector) || cell(x, y) < 0) return 0.f;
            float nearest = Range*Range;
            for (int i = 0; i < 3; ++i)
                if (!(collectedMask & (1 << i)))
                    nearest = std::min(nearest, distance2(x, y, map.relics[i]));
            return 1.f - std::sqrt(nearest) / Range;
        }

    private:
        static float distance2(float x, float y, Wild::Point p)
        {
            const float dx = x - p.x, dy = y - p.y;
            return dx*dx + dy*dy;
        }

        static Wild::Point position(int id, const Wild::Layout& map)
        {
            switch (id)
            {
                case Home: return {0.f, 0.f};
                case Grove: return {3.f, 4.f};
                case Mira: return {3.f, -4.f};
                case Well: return Wild::Well;
                case Camp: return map.camp;
                default: return id < Grove ? Wild::Point{10.f, (id - Gate0 - 1) * 6.f}
                                           : map.relics[id - Relic0];
            }
        }
    };
}
