#pragma once
#include "Valley.h"

namespace Watch::Wild
{
    // A finite correction speed keeps an impact in a densely packed street
    // from kicking other bodies instantly across the road. Each pair reads
    // the same positions and is counted once. No per-frame allocations.
    constexpr float radius(int kind) { return kind==2?.515f:kind==1?.365f:.321f; }
    constexpr float mass(int kind) { return kind==2?2.9f:kind==1?1.26f:1.f; }

    template<typename Foe, int N>
    inline void spread(Foe (&foes)[N], const Layout& map, const int (&gates)[3],float dt)
    {
        if(!(dt>0) || !std::isfinite(dt)) return;
        Point offset[N]{};
        const float softness=1.f-std::exp(-33.f*dt);
        for(int i=0;i<N;++i)
        {
            const auto& a=foes[i];
            if(!a.alive) continue;
            for(int j=i+1;j<N;++j)
            {
                const auto& b=foes[j];
                if(!b.alive) continue;
                const float width=radius(a.kind)+radius(b.kind);
                const float dx=a.x-b.x,dy=a.y-b.y,dist2=Detail::length2(dx,dy);
                if(dist2>=width*width) continue;
                const float dist=std::sqrt(dist2);
                // In a perfect tie use the side of the road. This also
                // resolves several identical arrivals in a stable order.
                const float ux=dist<.001f ? 0.f:dx/dist;
                const float uy=dist<.001f ? -1.f:dy/dist;
                const float total=(width-dist)*softness;
                const float ma=mass(a.kind)*(a.engaged?2.f:1.f);
                const float mb=mass(b.kind)*(b.engaged?2.f:1.f);
                const float pushA=total*mb/(ma+mb);
                const float pushB=total-pushA;
                offset[i].x+=ux*pushA; offset[i].y+=uy*pushA;
                offset[j].x-=ux*pushB; offset[j].y-=uy*pushB;
            }
        }
        for(int i=0;i<N;++i)
        {
            const auto change=offset[i];
            const float d2=Detail::length2(change.x,change.y);
            if(d2<.00000001f) continue;
            auto& a=foes[i];
            const float limit=std::min(.14f,(a.engaged?1.25f:2.9f)*dt);
            const float scale=std::min(1.f,limit/std::sqrt(d2));
            float x=a.x+scale*change.x,y=a.y+scale*change.y;
            constrain(x,y,a.x,a.y,&map,gates);
            a.x=x; a.y=y;
        }
    }
}
