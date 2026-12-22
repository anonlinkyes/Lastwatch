#pragma once
#include "MarketStreet.h"
#include <cstdint>

// Body clearance is different from vision. A hunter may see across a
// counter but has to walk around it. Plan only against the permanent
// street; Valley still handles camp props, opponents and live barricades.
namespace Watch::Market::Route
{
    inline float squared(XY a,XY b)
    {
        const float x=b.x-a.x,y=b.y-a.y;
        return x*x+y*y;
    }

    // The gate line passes THROUGH the kiln and inn. Each room belongs
    // to the bank its only entrance opens onto, even at the far counter.
    inline XY entrance(XY p)
    {
        if(!outer(p.x,p.y) || std::abs(p.x-10.f)>4.8f) return p;
        const int room=support(p.x,p.y).room;
        return room<0 ? p : frame(room).world(OuterX+.58f,DoorY);
    }

    struct Trail
    {
        XY target{};
        std::uint16_t stops[16]{};
        int current=0,count=0;
        float retry=0.f;
    };

    namespace Detail
    {
        constexpr int Capacity=320;
        constexpr float Far=10000.f;
        // Block::crosses inflates a square corner; collision rounds it
        // instead. A tangent endpoint may already be inside that square.
        // Restrict the smaller, inscribed-square test to those endpoints.
        inline float padAt(XY p)
        {
            if(!outer(p.x,p.y)) return Radius+.004f;
            return obstructed(p,p,Radius+.004f) ? Radius*.705f:Radius+.004f;
        }

        struct Network
        {
            XY nodes[Capacity]{};
            bool east[Capacity]{};
            float edges[Capacity][Capacity]{};
            int size=0;

            void add(XY p)
            {
                if(p.x<West || p.x>31.f || std::abs(p.y)>BankEdge ||
                   obstructed(p,p,Radius+.018f) || size>=Capacity) return;
                nodes[size]=p;
                east[size]=entrance(p).x>=10.f;
                ++size;
            }

            Network()
            {
                // Local room coordinates rotate and scale with each shop.
                // Two points on the centre line keep the turn outside the
                // jamb. The interior one also clears the display cabinet.
                constexpr float pad=Radius+.12f;
                for(int i=0;i<Places;++i)
                {
                    const auto& f=frame(i);
                    const float d=pad/f.scale;
                    if(i<Count)
                    {
                        add(f.world(.79f,DoorY));
                        add(f.world(OuterX+.58f,DoorY));
                    }
                    for(float s:{-1.f,1.f})
                    {
                        const float y=s*((i<Count ? OuterY:2.64f)+d);
                        add(f.world(-(i<Count ? OuterX:2.07f)-d,y));
                        add(f.world((i>=Count ? 2.43f:i<=Guard && s>0 ? 3.65f:OuterX)+d,y));
                    }
                    if(i<=Guard) add(f.world(3.65f+d,.22f-d));
                }
                for(const Block& yard:Yards)
                    for(float x:{yard.x0-pad,yard.x1+pad})
                        for(float y:{yard.y0-pad,yard.y1+pad}) add({x,y});
                for(const auto& o:Street)
                {
                    if(o.r<.7f) continue;
                    for(int j=0;j<8;++j)
                    {
                        const float a=j*.78539816f,r=(o.r+pad)*1.083f;
                        add({o.x+r*std::cos(a),o.y+r*std::sin(a)});
                    }
                }
                for(float x:{-29.f,-21.f,-16.f,-11.f,-4.f,2.f,8.f,11.5f,17.f,23.f,29.f})
                    for(float y:{-20.7f,-11.05f,11.05f,20.7f}) add({x,y});
                for(float x:{-28.f,-18.f,-8.f,5.f,14.f,20.f,25.f,30.f})
                    add({x,0.f});

                // This graph is invariant across all Mercy seeds. Never
                // connect banks here; the existing gate decision supplies
                // the explicit cross-bank step when a lane is breachable.
                for(int i=0;i<size;++i)
                    for(int j=0;j<i;++j)
                    {
                        const float d2=squared(nodes[i],nodes[j]);
                        if(east[i]!=east[j] || d2<.0025f || d2>18.f*18.f ||
                           obstructed(nodes[i],nodes[j],Radius+.012f)) continue;
                        edges[i][j]=edges[j][i]=std::sqrt(d2);
                    }
            }

            // Find the least-distance visible way in and out. A short
            // per-hunter trail survives across updates, including the
            // pauses between remote movement samples. No heap allocation.
            void plan(Trail& trail,XY from,XY goal,float fromPad,float goalPad) const
            {
                const bool bank=entrance(from).x>=10.f;
                float cost[Capacity];
                int next[Capacity];
                bool done[Capacity]{};
                for(int i=0;i<size;++i)
                {
                    next[i]=-1;
                    cost[i]=(east[i]!=bank || obstructed(nodes[i],goal,goalPad))
                        ? Far:std::sqrt(squared(nodes[i],goal));
                }
                int first=-1;
                float best=Far;
                for(;;)
                {
                    int at=-1;
                    float low=best;
                    for(int j=0;j<size;++j)
                        if(!done[j] && cost[j]<low) { at=j; low=cost[j]; }
                    if(at<0) break;
                    done[at]=true;
                    const float d=std::sqrt(squared(from,nodes[at]));
                    if(d>.08f && d+low<best && !obstructed(from,nodes[at],fromPad))
                    {
                        best=d+low;
                        first=at;
                    }
                    for(int j=0;j<size;++j)
                    {
                        const float gap=edges[at][j];
                        if(gap>0.f && low+gap<cost[j])
                        {
                            cost[j]=low+gap;
                            next[j]=at;
                        }
                    }
                }
                trail.target=goal;
                trail.count=trail.current=0;
                for(int i=first;i>=0 && trail.count<16;i=next[i])
                    trail.stops[trail.count++]=std::uint16_t(i);
            }
        };

        inline const Network& network()
        {
            static const Network graph;
            return graph;
        }
    }

    inline XY guide(Trail& trail,XY from,XY goal,float dt)
    {
        if(!outer(from.x,from.y) && !outer(goal.x,goal.y))
        {
            trail.count=0;
            trail.retry=0.f;
            return goal;
        }
        if(squared(trail.target,goal)>.49f)
        {
            trail.count=0;
            trail.retry=0.f;
        }
        // A sound can originate inside a prop. Don't repeatedly search
        // the graph while sliding toward the closest reachable surface.
        if(trail.retry>0.f)
        {
            trail.retry=std::max(0.f,trail.retry-dt);
            return goal;
        }
        if(trail.current<trail.count)
        {
            const auto& graph=Detail::network();
            while(trail.current<trail.count &&
                  squared(from,graph.nodes[trail.stops[trail.current]])<.0064f) ++trail.current;
            if(trail.current<trail.count)
            {
                const XY via=graph.nodes[trail.stops[trail.current]];
                if(!obstructed(from,via,Radius*.705f)) return via;
            }
        }
        const float fromPad=Detail::padAt(from),goalPad=Detail::padAt(goal);
        if(!obstructed(from,goal,std::min(fromPad,goalPad)))
        {
            trail.count=0;
            return goal;
        }
        const auto& graph=Detail::network();
        graph.plan(trail,from,goal,fromPad,goalPad);
        if(trail.count==0) trail.retry=.35f;
        return trail.current<trail.count ? graph.nodes[trail.stops[trail.current]] : goal;
    }
}
