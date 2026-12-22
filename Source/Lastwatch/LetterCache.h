#pragma once

#include "LandscapeRegions.h"
#include "Mercy.h"

namespace Watch { struct Brush; }

namespace Watch::Letters
{
    // A different set of four is found in each biome. Personal bits describe
    // the four stops in the current world, independently of Hal's memorial.
    inline constexpr int Count = 4, All = (1 << Count)-1;
    inline constexpr float Reach = 1.58f;
    inline constexpr int Decor[Count] = {4,1,2,7};
    enum Object : int { Thread, Treadle, Press, Skates, Pitcher, Helmet, Stove, Lamp, ObjectCount };

    inline constexpr int slot(int decor)
    {
        for (int i = 0; i < Count; ++i) if (decor == Decor[i]) return i;
        return -1;
    }

    inline constexpr float yaw(int index)
    {
        return index == 0 ? 0.f : index == 3 ? -90.f : 90.f;
    }

    inline constexpr Object object(unsigned seed, int index)
    {
        const Regions::Biome land = Regions::biome(seed);
        if (index == 0) return Thread;
        if (index == 1) return Treadle;
        if (index == 2)
            return land == Regions::Boreal ? Skates : land == Regions::Desert ? Pitcher :
                   land == Regions::Island ? Helmet : Press;
        if (index == 3) return land == Regions::Autumn || land == Regions::Boreal ? Stove : Lamp;
        return ObjectCount;
    }

    inline int nearby(const Wild::Layout& map, float x, float y)
    {
        for (int i = 0; i < Count; ++i)
        {
            const Wild::Point p = map.decor[Decor[i]];
            const float dx = x-p.x, dy = y-p.y;
            if (dx*dx+dy*dy <= Reach*Reach) return i;
        }
        return -1;
    }

    inline bool inspect(int& mask, int index)
    {
        if (mask < 0 || mask > All || index < 0 || index >= Count || (mask & (1 << index)))
            return false;
        mask |= 1 << index;
        return true;
    }

    // The alarm in the opening is audible in the toy-boat shot. These
    // four ordinary objects let the player work out who rang it. The
    // final report is always saved on the heat source, even if found first.
    inline Mercy::Entry entry(unsigned seed, int index, int letters)
    {
        Mercy::Entry note;
        switch (object(seed,index))
        {
        case Thread:
            if (letters & 4)
                note = {"Red thread", "The first stitch",
                    "Mira held the red thread between their wrists as the surgeon took her brother's fingers. "
                    "The blood charm drew so much from her that Ivo had to tell her when to let go.",
                    "Mira gave her brother blood through the red thread."};
            else
                note = {"Red thread", "Paid twice",
                    "A blood charm and a receipt. 'Dear Mira, you and your brother keep paying for the same operation. "
                    "I put the extra coins in the lining of Ivo's coat.'",
                    "Mira and Ivo each paid for the same operation."};
            break;
        case Treadle:
            if ((letters & 5) == 5)
                note = {"Bell treadle", "Under the desk",
                    "Hal built the switch to fit the heel of Ivo's boot. A spark of lightning here in Mercy "
                    "rings the bell at Bracken Ferry. In the brass, the little crescents of his hobnails.",
                    "The switch Hal made for Ivo rings the bell at Bracken Ferry."};
            else
                note = {"Bell treadle", "A switch at floor level",
                    "Hal's drawing shows a lightning coil wired all the way to the bell at Bracken Ferry. "
                    "The handle has been sawn off. Somebody moved the switch under the desk.",
                    "The ferry bell can be rung from Mercy. Hal wired it."};
            break;
        case Press:
            note = {"Cider press", "The day the mill ran backwards",
                "When Earth met Orra, the mill wheel reversed and caught Mira's coat. "
                "Her little brother froze the axle with both hands. The miller had to thaw him off it.",
                "Mira's brother held the mill still with frost until she was free."};
            break;
        case Skates:
            note = {"Skates", "A pair to grow into",
                "The day the worlds met, a hot tide split the ice beneath Mira. Her little brother "
                "held a bridge of frost until she crawled ashore. His mittens were still frozen to the lake in June.",
                "He held the ice together for Mira. His mittens froze to the lake."};
            break;
        case Pitcher:
            note = {"Water jar", "Ten fingerprints",
                "The day the worlds met, water burst through the roof of the cistern. "
                "Mira's little brother sealed the breach with frost while she climbed out. "
                "The potter kept the last jar he made with both hands.",
                "He froze the leak until Mira got out. This was his last jar."};
            break;
        case Helmet:
            note = {"Diving helmet", "The tide from Orra",
                "The first Orran tide tore Mira's air hose. Her little brother sealed it with frost "
                "while the crew hauled her up. The surgeon had to cut his gloves off the pipe.",
                "He froze the split in Mira's air hose until they could pull her up."};
            break;
        case Stove:
            note = {"Iron stove", "An envelope of blank paper",
                "Bracken Ferry's night report looks empty. The stove door bears a flame charm and a warning "
                "from Hal. 'Use the low grate. Onion ink goes black before the paper does.'",
                "The ferry report looks blank. Hal reads onion ink over a flame."};
            break;
        case Lamp:
            note = {"Storm lamp", "The writing on the glass",
                "A flame charm keeps the wick burning in the wind. Behind the glass lies a blank slip "
                "from Bracken Ferry. Hal scratched directions in the soot. 'Hold the paper here to read it.'",
                "A blank report from Bracken Ferry needs the heat of the lamp."};
            break;
        default: return {};
        }
        if (index == 3 && letters == All)
        {
            note.title = "Who rang the ferry bell?";
            note.text = "The letters darken over the flame. 'Alarm received. Two boatloads clear. "
                "Thank the man on the bell.' Underneath, in Hal's hand, 'Ivo, your sister wants this one framed.'";
            note.notice = "Ivo rang the alarm from Mercy. Two boats got away from Bracken Ferry.";
        }
        return note;
    }

    // Local +X faces the reader. Uses the same footprint and physical
    // exclusion radius as the four piles of salvage it replaces.
    void art(Brush& b, unsigned seed, int index);
}
