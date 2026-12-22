#pragma once

#include "Valley.h"

namespace Watch::Mercy
{
    enum Site : int { Chair, Dispatch, Case, Radio, SiteCount };
    inline constexpr int All = (1 << SiteCount) - 1;
    inline constexpr float Reach = 1.65f;
    static_assert(sizeof(Wild::Stories)/sizeof(Wild::Stories[0]) == SiteCount);

    struct Entry
    {
        const char* label = "";
        const char* title = "";
        const char* text = "";
        const char* notice = "";
    };

    inline int nearby(float x, float y)
    {
        for (int i = 0; i < SiteCount; ++i)
        {
            const float dx = x - Wild::Stories[i].x, dy = y - Wild::Stories[i].y;
            if (dx*dx + dy*dy <= Reach*Reach) return i;
        }
        return -1;
    }

    // Personal knowledge survives revisits, regardless of whether the player
    // has built a log. The three well relics use a separate party-wide mask.
    inline bool inspect(int& mask, int index)
    {
        if (index < 0 || index >= SiteCount || mask < 0 || mask > All) return false;
        const int bit = 1 << index;
        if (mask & bit) return false;
        mask |= bit;
        return true;
    }

    // The last find can be anywhere. Save this exchange on the radio card
    // even when the player inspected the radio at the very start.
    inline Entry reveal(int mask)
    {
        if (mask != All) return {};
        return {"Radio", "The teacher in Car Six",
            "Hal names the dead. 'Dad, it's Annie. Get a pencil. We made it to Orra. "
            "There's a lot of us you can take off that list.' Above gate C, the lamps blink three, then two.",
            "Annie answers. 'Dad, get a pencil. We're in Orra.' Look above gate C."};
    }

    // A prompt can always use the label. Only show the journal text for
    // discovered bits. Re-evaluate from the current mask when rereading.
    inline Entry site(int index, int mask)
    {
        switch (index)
        {
        case Chair:
            if (mask == All)
                return {"Chair", "A use for the little chair",
                    "Annie was nine when the train vanished. Hal asks if he can put her chair away now. "
                    "'Could you measure it, Dad? Half my class still has to stand.'",
                    "Annie needs the chair measured. Her pupils need seats."};
            if (mask & (1 << Dispatch))
                return {"Chair", "Taller than her father",
                    "Beside the five cuts for Dad's knock, Hal kept penciling in how tall Annie might have grown. "
                    "At sixteen he wrote, 'Probably taller than me now.'",
                    "Hal kept guessing how tall his daughter would be."};
            return {"Chair", "Three knocks, then two",
                "ANNIE, 9. Each spring Hal ties fresh red wool to her empty chair. Under the seat, five cuts in the wood. "
                "'Three knocks, then two. That's Dad coming off shift.'",
                "Annie, age nine. Three knocks, then two. That's Dad."};

        case Dispatch:
            if (mask == All)
                return {"Dispatch log", "Four minutes early",
                    "Hal says, 'I sent the order to drown those things before they got to Mercy. I thought I'd drowned you too.' "
                    "'Dad, we were in Orra before the water came.'",
                    "Hal thought he'd drowned Annie to save the village."};
            if (mask & (1 << Case))
                return {"Dispatch log", "His hand on both pages",
                    "Hal signed Annie onto the train. At 02:16 he relayed the order to flood the tracks to stop the invasion. "
                    "His daughter needed four more minutes.",
                    "Hal sent the flood order with his own daughter aboard."};
            return {"Dispatch log", "The dam held",
                "The papers said the dam broke. The wire book says, '02:16. Open sluices. Stop the column before it reaches Mercy.' "
                "Hal relayed it. Train due clear at 02:20.",
                "Hal relayed the flood order at 02:16. Train due clear at 02:20."};

        case Case:
            if (mask == All)
                return {"Suitcase", "The seat facing forward",
                    "A pupil ties red wool to a seat in Car Six. 'For Miss Annie's dad. He gets sick going backwards.' "
                    "The train hasn't moved in nearly twenty years.",
                    "Even on Orra, Annie saved her father's seat."};
            if (mask & (1 << Radio))
                return {"Suitcase", "The school on the ticket",
                    "The teacher broadcasts from Car Six. That's the number on Annie's ticket. "
                    "On the back, 'Dad, I saved you the seat facing forward. I know you get sick.'",
                    "The school broadcasts from the carriage on Annie's ticket."};
            return {"Suitcase", "A ticket in red wool",
                "Red wool holds a punched ticket to the handle. ANNIE, CAR SIX. "
                "On the back, 'Dad, I saved you the seat facing forward. I know you get sick.'",
                "Annie's ticket says Car Six. She saved her dad a seat."};

        case Radio:
            if (mask == All) return reveal(mask);
            if (mask & (1 << Chair))
                return {"Radio", "Someone knows the knock",
                    "Three taps, then two. Hal knocks back. A woman hushes her class in Car Six. "
                    "'Can somebody on Earth please tell me who's working the night shift?'",
                    "The teacher knows Hal's knock. He taps it back."};
            return {"Radio", "A classroom on the line",
                "A woman takes attendance. 'Car Six school, Orra. Lily?' 'Here, Miss.' "
                "Three knocks, a pause, two more. Hal drops his pencil.",
                "Class is in session in Car Six. The teacher says she's on Orra."};
        default: return {};
        }
    }

    // A relic belongs to the watch. Its journal entry can change even if
    // someone else brings the final piece home.
    inline constexpr const char* Joined = "You're the conduit. Take Orra's heat to the well in Mercy.";
    inline Entry relic(int index, int recovered = 7)
    {
        switch (index)
        {
        case 0: return {"Tide book", "The fisher's tide book",
            "Nearly twenty years of tides. Earth in black ink, Orra in green. "
            "Yesterday the lines met. Today you can hardly tell them apart.",
            "The tides of Earth and Orra are falling into step."};
        case 1: return {"Regulator", "The station regulator",
            "You catch your breath. The brass needle slows. A voice on the radio counts your pulse, beat for beat. "
            "'My gauge is doing it too. How are you doing that?'",
            "A gauge on the far shore keeps time with your pulse."};
        case 2:
            if (recovered != 7) return {"Hinge", "A child's inheritance",
                "NELL. 'That's my gran,' a pupil says. 'She made that for the pump. Hold it up to the light.' "
                "The brass warms in your palm. A drop of fresh water runs down your wrist.",
                "The hinge warms in your hand. A drop of fresh water falls."};
            return {"Hinge", "A child's inheritance",
                "NELL. 'That's my gran,' a pupil says. 'Turn it till the heat comes through and the salt stays behind.' "
                "You're the conduit. You can reclaim Earth and let magic live.",
                Joined};
        default: return {};
        }
    }

    // These cards describe consequences. The simulation owns the decision.
    inline Entry outcome(int choice)
    {
        switch (choice)
        {
        case 1: return {"Share the spring", "Two pumps at dawn",
            "Two boards went into a second pump. A woman from the camp brings a bucket to the guard. "
            "'Go home. See your children. I'll take your watch.'",
            "Both pumps run clear. The camp sends volunteers to the gate."};
        case 2: return {"Keep the reserve", "A market in chalk",
            "There's water for every house in Mercy. By morning the camp has moved on. "
            "Someone chalked a message by the cold fire. 'The little ones can't drink promises.'",
            "The village has water. The camp has taken its market elsewhere."};
        case 3: return {"Demand labor", "Half a bucket",
            "A shift on the gate buys half a bucket. A boy asks if he can work his mother's turn. "
            "The healer hands back her key and takes her medicine to the camp.",
            "The gate is stronger. The healer has left for the camp."};
        default: return {};
        }
    }
}
