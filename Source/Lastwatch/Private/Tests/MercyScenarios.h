#pragma once

#include "../../Mercy.h"
#include <algorithm>
#include <cstring>

namespace LastwatchTests
{
    inline const char* MercyDiscoveries()
    {
        namespace Story = Watch::Mercy;
        namespace Valley = Watch::Wild;
        auto fits = [](const Story::Entry& entry)
        {
            return *entry.label && *entry.title && *entry.text && *entry.notice &&
                   std::strlen(entry.label) <= 16 && std::strlen(entry.title) <= 31 &&
                   std::strlen(entry.text) <= 170 && std::strlen(entry.notice) <= 70;
        };

        int order[] = {Story::Chair, Story::Dispatch, Story::Case, Story::Radio};
        int orders = 0;
        do
        {
            int first = 0, partner = 0;
            for (int i = 0; i < Story::SiteCount; ++i)
            {
                const int before = first, id = order[i];
                if (!Story::inspect(first,id) || first != (before | (1 << id)))
                    return "An optional discovery required another clue first";
                const int after = first;
                if (Story::inspect(first,id) || first != after)
                    return "Rereading a clue must not grant another discovery";
                if (partner != 0 || *Story::reveal(partner).text)
                    return "One watcher's discoveries leaked into another watcher's log";
                const bool complete = i == Story::SiteCount - 1;
                if ((*Story::reveal(first).text != 0) != complete)
                    return "Only the fourth clue should trigger the conversation";
                for (int j = 0; j <= i; ++j)
                {
                    const auto read=Story::site(order[j],first);
                    if (!fits(read))
                        return "A discovered journal card is empty or exceeds its text budget";
                    if (!complete && (std::strstr(read.notice,"gate C") || std::strstr(read.text,"gate C")))
                        return "The train appeared before the fourth personal memory";
                }
            }
            if (first != Story::All || !fits(Story::reveal(first)) ||
                std::strcmp(Story::site(Story::Radio,first).text,Story::reveal(first).text))
                return "The radio must keep the conversation after any discovery order";
            const auto answer=Story::reveal(first);
            if(!std::strstr(answer.notice,"Dad, get a pencil") || !std::strstr(answer.notice,"above gate C") ||
               !std::strstr(answer.text,"gate C") || !std::strstr(answer.text,"three, then two"))
                return "The final call must direct the keeper to the carriage and preserve the five knocks";
            if (!Story::inspect(partner,order[0]) || first != Story::All ||
                !std::strcmp(Story::site(order[0],partner).text,Story::site(order[0],first).text))
                return "A first reading and a completed reread should have different context";
            ++orders;
        } while (std::next_permutation(order,order + Story::SiteCount));
        if (orders != 24) return "A possible discovery order was not checked";

        int none = 0;
        if (Story::inspect(none,-1) || Story::inspect(none,Story::SiteCount) || none ||
            *Story::site(-1,0).text || *Story::site(Story::SiteCount,0).text ||
            *Story::relic(3).text || *Story::outcome(0).text || *Story::outcome(4).text)
            return "Invalid story IDs must not reveal an entry";
        for (int i = 0; i < 3; ++i)
            if (!fits(Story::relic(i)) || !fits(Story::outcome(i+1)))
                return "The well story has an incomplete or oversized card";

        // Use the actual collision query. Every site has a clear approach
        // from the front and is also inspectable at its collision boundary.
        for (unsigned seed = 0; seed < 128; ++seed)
        {
            const auto map = Valley::layout(seed);
            for (int i = 0; i < Story::SiteCount; ++i)
            {
                const auto point = Valley::Stories[i];
                float x = point.x, y = point.y;
                Valley::pushOut(map,x,y);
                if (x - point.x < .919f || Story::nearby(x,y) != i)
                    return "The story object needs a solid, reachable footprint";
                x = point.x + 1.28f;
                y = point.y;
                Valley::pushOut(map,x,y);
                if (x != point.x + 1.28f || y != point.y || Story::nearby(x,y) != i)
                    return "Seeded scenery blocks a story approach";
                if (Story::nearby(point.x + Story::Reach + .05f,point.y) >= 0)
                    return "An inspection is possible beyond the interaction radius";
            }
        }
        return nullptr;
    }
}
