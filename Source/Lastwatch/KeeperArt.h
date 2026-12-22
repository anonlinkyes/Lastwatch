#pragma once
#include "ArtTypes.h"

// Shared adult portraits and workwear. The renderer still poses each
// expression, limb, tool and piece of kit on the original motion rig.
namespace Watch::SurvivorArt::Wardrobe
{
    struct Look;
    // The prologue holds one fixed expression. The two town rigs have
    // separate jaw pieces. The close conversation rig also moves the
    // inner brows and mouth corners independently.
    struct Hinges
    {
        Brush* Lower=nullptr;
        Brush* Inner=nullptr;
        Brush* Corners=nullptr;
        int Worker=-1;
    };
    void features(const Look& Fit, Brush& Face, Brush& Eyes, Brush& Focus, Brush& Brows, Brush& Lips,
                  Hinges FaceParts={});
    void hair(const Look& Fit, Brush& Face, Brush& Braid);
    void coat(const Look& Fit, Brush& Chest, Brush& Hips, Brush& Tail);
}
namespace Watch::KeeperArt
{
    void limbs(const SurvivorArt::Wardrobe::Look& Fit, Brush* Parts, bool Militia);
    void worker(Brush* Parts, int Who);
    void willow(Brush& Thigh, Brush& Shank);
}
