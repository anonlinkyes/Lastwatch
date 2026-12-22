#pragma once

#include "WatchGame.h"
#include "Mercy.h"

namespace Watch::SixTicket
{
    // The signal belongs to Mercy. Its keepsake follows the keeper's
    // discoveries across the pass, including on a guest's replica.
    inline bool earned(const Match& town,int slot)
    {
        return town.seed && slot>=0 && slot<PlayerCount && town.players[slot].active &&
            town.players[slot].memories==Mercy::All;
    }

    inline bool equipped(const Match& town,int slot)
    {
        return earned(town,slot) && town.players[slot].weapon==0;
    }

    inline const char* inscription(const Match& town,int slot)
    {
        return earned(town,slot) ?
            "Hal tied a brass 6 to my repeater with red wool. He punched his knock along the edge. Three, then two." : nullptr;
    }
}
