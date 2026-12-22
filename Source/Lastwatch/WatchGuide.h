#pragma once

// Keep page order shared by the field desk, keyboard and pointer input.
// The older pages retain their numbers for the guided playthrough.
namespace Watch::FieldGuide
{
    enum Page : int { Approach, Defense, Armory, Current, Spells, Slate, Salvage, Fishing, Pickup, Count };
    inline constexpr float RowHeight=46.f;
    inline constexpr bool valid(int page) { return page>=0 && page<Count; }
    inline constexpr float top(int page) { return 142.f+52.f*page; }
    inline constexpr int turn(int page,int direction)
    {
        return valid(page) ? (page+Count+(direction<0 ? -1:1))%Count:Approach;
    }
}

// Only a watch that has set out from Mercy has an outpost dispatch sheet.
// Keep page indices stable for both modes and the slots below the journal.
namespace Watch::FieldNotes
{
    inline constexpr int HomeEntries=12;
    inline constexpr int entries(int page,bool away)
    {
        return page==2 ? 4:page==3 ? HomeEntries+(away ? 1:0):0;
    }
    inline constexpr float rowHeight(int page,bool away)
    {
        return page==2 ? 49.f:away ? 26.7f:28.9f;
    }

    // Near the player, put the site's number at the end of a short leader.
    // Keep the arrow's 24-unit tip and the corners of the number clear.
    struct Mark { float x, y; };
    inline Mark label(Mark site,Mark player,Mark low,Mark high,const Mark* others,int count)
    {
        const auto square=[](float v){return v*v;};
        if(square(site.x-player.x)+square(site.y-player.y)>=42.f*42.f) return site;
        const Mark offsets[]={{42,0},{-42,0},{0,42},{0,-42},{30,30},{30,-30},{-30,30},{-30,-30}};
        Mark best=site;
        float score=1.e6f;
        for(Mark d:offsets)
        {
            Mark at{player.x+d.x,player.y+d.y};
            if(at.x<low.x+11 || at.y<low.y+11 || at.x>high.x-11 || at.y>high.y-11) continue;
            float cost=square(at.x-site.x)+square(at.y-site.y);
            for(int i=0;i<count;++i)
            {
                if(others[i].x==site.x && others[i].y==site.y) continue;
                if(square(at.x-others[i].x)<24*24 && square(at.y-others[i].y)<24*24) cost+=10000;
            }
            if(cost<score) { best=at; score=cost; }
        }
        return best;
    }
}
