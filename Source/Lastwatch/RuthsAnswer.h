#pragma once

namespace Watch
{
    struct Match;

    namespace Answer
    {
        // These are existing item, relic and school IDs. Ownership is a
        // consequence of the keeper's own history and the shared regulator.
        inline constexpr int Weapon=2, Regulator=1<<1, Lightning=3, Blood=4;
        inline constexpr float Reach=5.f, Heal=8.f;

        // The same byte as the armory and training notices. No extra flag,
        // inventory slot, cooldown or hit-zone information crosses the wire.
        inline constexpr int Mounted=128, Sent=129, Received=130;
        bool earned(const Match& match,int slot);
        bool fitted(const Match& match,int slot,int weapon);
        const char* clue(const Match& match,int slot);
    }
}
