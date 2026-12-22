#pragma once

#include "../../FieldSlate.h"
#include <algorithm>
#include <cstdint>

namespace LastwatchTests
{
    inline const char* SlateCraft()
    {
        using Slate = Watch::FieldSlate;
        Slate blank;
        int charges = 8;
        if (!blank.valid() || blank.upgrades || blank.rumors || blank.visited || blank.sites)
            return "A new defender must begin without a device or discoveries";
        if (blank.hear(0) || blank.craft(Slate::Device, charges, false, 1.7f, 0.f) ||
            blank.craft(Slate::Device, charges, true, 2.46f, 0.f) ||
            blank.craft(Slate::Device, charges, true, 2.f, 2.f))
            return "Only a daytime visit within reach of the beacon enables crafting";
        const int invalid[] = {-1, 0, 3, 6, 15, 16, 255};
        for (int request : invalid)
            if (blank.craft(request, charges, true, 1.7f, 0.f))
                return "Each request must select one real part";
        int parts[] = {Slate::Log, Slate::Chart, Slate::Detector};
        for (int part : parts)
            if (blank.craft(part, charges, true, 1.7f, 0.f))
                return "A module needs the device first";
        int poor = 1;
        if (blank.craft(Slate::Device, poor, true, 1.7f, 0.f) || poor != 1 ||
            charges != 8 || blank.upgrades || blank.rumors)
            return "A rejected purchase cannot alter charges or the slate";

        // Mira's first gift can pay for the complete kit in any module order.
        do
        {
            Slate slate;
            int wallet = 8;
            if (!slate.craft(Slate::Device, wallet, true, 0.f, -2.45f) || wallet != 6 ||
                slate.hear(0) || slate.has(Slate::Log))
                return "The base device alone cannot remember a conversation";
            for (int request : invalid)
                if (slate.craft(request, wallet, true, 1.7f, 0.f))
                    return "Owning a device cannot permit unknown or bundled upgrades";
            for (int part : parts)
            {
                const int before = wallet;
                if (!slate.canCraft(part, wallet, true, 1.7f, 0.f) ||
                    !slate.craft(part, wallet, true, 1.7f, 0.f) ||
                    slate.craft(part, wallet, true, 1.7f, 0.f) || wallet != before - 2 ||
                    !slate.valid() || !slate.has(part))
                    return "Each purchase must enable exactly one module and debit two charges once";
            }
            if (wallet != 0 || slate.upgrades != 15 || slate.rumors ||
                slate.hear(-1) || slate.hear(4) || !slate.hear(0) || slate.hear(0) || slate.rumors != 1)
                return "The fitted log must wait for a real, possibly repeated, conversation";
            if (!slate.hear(Slate::CampStory) || slate.rumors != 9 || !slate.hear(2) ||
                slate.rumors != 13 || !slate.valid() || blank.rumors || blank.upgrades)
                return "Hearing a later tip must not fill skipped days or other players' logs";
        } while (std::next_permutation(parts, parts + 3));

        Slate bad;
        bad.upgrades = Slate::Chart;
        if (bad.valid()) return "Reject a module with no base device";
        bad.upgrades = Slate::Device;
        bad.rumors = 1;
        if (bad.valid()) return "Reject rumors without a log";
        bad.rumors = 0;
        bad.visited = 1;
        if (bad.valid()) return "Reject map progress without a chart";
        bad.upgrades = 15;
        bad.sites = 1 << Slate::SiteCount;
        if (bad.valid()) return "Reject out-of-range site bits";
        bad.sites = 1;
        bad.visited = std::uint64_t{1} << 60;
        if (bad.valid()) return "Reject out-of-range terrain bits";
        bad.visited = 0;
        if (bad.valid()) return "A known landmark requires at least one visit";
        bad.sites = 0;
        bad.rumors = 16;
        if (bad.valid()) return "Reject out-of-range rumor bits";
        bad.rumors = 0;
        bad.upgrades = 17;
        if (bad.valid()) return "Reject out-of-range upgrade bits";
        return nullptr;
    }

    inline const char* SlateDiscovery()
    {
        using Slate = Watch::FieldSlate;
        using Watch::Wild::Point;
        const auto map = Watch::Wild::layout(81721u);
        Slate chart, detector;
        int first = 4, second = 4;
        chart.visit(map.camp.x, map.camp.y, map);
        if (!chart.craft(Slate::Device, first, true, 1.7f, 0.f) ||
            !chart.craft(Slate::Chart, first, true, 1.7f, 0.f) || chart.sites || chart.visited)
            return "Chart installation must not reveal earlier travels";
        if (Slate::cell(-6.f, -11.f) != 0 || Slate::cell(31.f, -11.f) != 9 ||
            Slate::cell(-6.f, 11.f) != 50 || Slate::cell(31.f, 11.f) != 59 ||
            Slate::cell(31.1f, 0.f) != -1 || Slate::cell(0.f, -11.1f) != -1)
            return "The chart must cover all four valley corners without wrapping";
        chart.visit(32.f, 0.f, map);
        chart.visit(1.7f, 0.f, map);
        chart.visit(1.7f, 0.f, map);
        Point found{-99.f, -99.f};
        if (chart.visited != (std::uint64_t{1} << 32) || chart.sites != 1 ||
            chart.location(Slate::Camp, map, found) || chart.location(-1, map, found) ||
            chart.location(Slate::SiteCount, map, found) || found.x != -99.f || found.y != -99.f)
            return "The starting view must not populate adjacent cells or expose hidden coordinates";

        const Point stops[] = {{0, 0}, {10, -6}, {10, 0}, {10, 6}, {3, 4}, {3, -4},
                               Watch::Wild::Well, map.camp, map.relics[0], map.relics[1], map.relics[2]};
        for (int i = 0; i < Slate::SiteCount; ++i)
        {
            const Point p = stops[i];
            chart.visit(p.x, p.y, map);
            if (!chart.location(i, map, found) || found.x != p.x || found.y != p.y || !chart.valid())
                return "A visited site must point to its actual location in this valley";
        }
        for (int row = 0; row < Slate::Rows; ++row)
            for (int col = 0; col < Slate::Columns; ++col)
            {
                const float x = -6.f + (col + .5f) * 37.f / Slate::Columns;
                const float y = -11.f + (row + .5f) * 22.f / Slate::Rows;
                if (Slate::cell(x, y) != row * Slate::Columns + col)
                    return "The chart's cell index must match its row and column";
                chart.visit(x, y, map);
            }
        if (!chart.valid() || chart.visited != (std::uint64_t{1} << 60) - 1 ||
            chart.sites != 2047 || chart.rumors || chart.signal(stops[8].x, stops[8].y, map, 0) != 0.f)
            return "Completing a map must not grant rumors or detector abilities";

        if (!detector.craft(Slate::Device, second, true, 1.7f, 0.f) ||
            !detector.craft(Slate::Detector, second, true, 1.7f, 0.f))
            return "The detector should work independently of the chart and log";
        // Arrange two overlapping signals. Removing the nearest must leave
        // the weaker one, with the same output from either side.
        auto field = map;
        field.relics[0] = {4, 0};
        field.relics[1] = {10, 0};
        field.relics[2] = {26, 0};
        if (detector.signal(4, 0, field, 0) != 1.f || detector.signal(4, 0, field, 1) != .25f ||
            detector.signal(4, 0, field, 3) != 0.f || detector.signal(26, 0, field, 7) != 0.f ||
            detector.signal(18, 0, field, 0) != 0.f || detector.signal(19, 0, field, 0) != .125f ||
            detector.signal(26, 4, field, 0) != detector.signal(26, -4, field, 0))
            return "Detector strength must follow the closest remaining relic within eight metres";
        detector.visit(map.camp.x, map.camp.y, map);
        if (!detector.valid() || detector.sites || detector.visited || detector.rumors ||
            detector.location(Slate::Camp, map, found))
            return "Detector readings and another player's travels must never fill one's chart";
        return nullptr;
    }
}
