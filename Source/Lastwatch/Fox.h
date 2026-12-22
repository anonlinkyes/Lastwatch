#pragma once

#include "ArtTypes.h"

namespace Watch::Pip
{
    // Rest pose in metres, facing +X. The rig is built only once. Both the
    // unadorned collar and the optional bell share the same neck anchor.
    enum Joint
    {
        Body, Neck, Head, Eyes, LeftEar, RightEar, Tail, Tip, Bell,
        FrontLeft, FrontRight, RearLeft, RearRight,
        ShinFL, ShinFR, ShinRL, ShinRR, HockLeft, HockRight,
        PawFL, PawFR, PawRL, PawRR,
        Muzzle, Jaw, Pupil, ChestTuft, Count
    };

    constexpr unsigned Russet = 0xd74518, Copper = 0xf77321, Honey = 0xffa548;
    constexpr unsigned Sable = 0x542d30, Coal = 0x231c28, Chestnut = 0x953322;
    constexpr unsigned Ivory = 0xffedd1, Buff = 0xe9b27f, Amber = 0xf4b349;
    constexpr unsigned Teal = 0x136163, Brass = 0xb6742c;

    void make(Brush (&Parts)[Count]);
}
