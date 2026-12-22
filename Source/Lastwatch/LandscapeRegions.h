#pragma once

namespace Valley { struct FCanvasMesh; }

// The map seed already travels in the world snapshot. Keep its two low
// bits readable in the menu and leave the other bits for local variation.
namespace Watch::Regions
{
    enum Biome : int { Autumn, Boreal, Desert, Island, BiomeCount };

    inline constexpr Biome biome(unsigned seed)
    {
        return static_cast<Biome>(seed & 3u);
    }

    inline constexpr unsigned select(unsigned seed, Biome target)
    {
        const unsigned chosen = (seed & ~3u) | (static_cast<unsigned>(target) & 3u);
        return chosen ? chosen : 4u; // Zero is reserved for classic waves.
    }

    inline constexpr const char* name(Biome type)
    {
        switch (type)
        {
        case Boreal: return "Boreal snow";
        case Desert: return "Red desert";
        case Island: return "Shore island";
        default:     return "Autumn";
        }
    }

    // Alternate sections replace Forest, VillageFloor and Range as a set.
    // Autumn uses the original three sections. For story play the first
    // part of the island or valley ends on a shared seam at the toll road.
    void ApplyLandscape(Valley::FCanvasMesh& Floor, Valley::FCanvasMesh& Trees,
                        Valley::FCanvasMesh& Ridges, unsigned seed, bool Journey = false);
    void ApplyJourney(Valley::FCanvasMesh& Ground, Valley::FCanvasMesh& Trees, unsigned seed);
}
