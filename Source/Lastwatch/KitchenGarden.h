#pragma once

#include <cmath>

namespace Watch::KitchenGarden
{
    enum Seed : int { Empty, Rush, Mint };
    inline constexpr float X=3.f, Y=4.f, Row=.58f;
    inline constexpr float signX(int seed) { return X+(seed==Rush ? -Row:Row); }
    inline constexpr int guard(int seed) { return seed==Rush ? 1 : 0; }
    inline constexpr float light(int seed) { return seed==Mint ? 1.f : 0.f; }

    // Repeating a request never changes the choice. Pitch is free so
    // players can aim along a furrow standing or crouched. Viewed end-on,
    // the nearer of the two stakes wins a tie.
    inline int row(float x,float y,float yaw)
    {
        const float a=yaw*.01745329252f,c=std::cos(a),s=std::sin(a);
        float best=1.f;
        int pick=Empty;
        for(int seed=Rush;seed<=Mint;++seed)
        {
            const float dx=signX(seed)-x,dy=Y-y;
            const float along=dx*c+dy*s;
            const float miss=std::abs(dx*s-dy*c);
            if(along<-.02f || miss>.46f) continue;
            const float score=miss+.045f*along;
            if(score<best) { best=score; pick=seed; }
        }
        return pick;
    }

    inline const char* prompt(int seed,int pick)
    {
        if(pick==Empty) return "Face a stake   /   Gold for gates or blue for light";
        if(pick==seed) return seed==Rush ? "Binding rush planted   /   Gates take 1 less per hit" :
                                           "Lamp mint planted   /   +1 light per second";
        if(pick==Rush) return "E   Sow binding rush   /   Gates take 1 less per hit";
        return "E   Sow lamp mint   /   +1 light per second";
    }

    inline const char* notice(int seed)
    {
        if(seed==Rush) return "Binding rush for tonight. Each strike on a barricade deals 1 less damage.";
        if(seed==Mint) return "Lamp mint for tonight. Each keeper recovers 1 extra light per second.";
        return "Grubs help everyone fish today. Face either stake to plant for tonight.";
    }
}
