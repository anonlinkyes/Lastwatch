#pragma once
#include "Valley.h"
#include <algorithm>
#include <cmath>

// Authoritative short displacements, measured in metres. Only the server
// integrates these. All clients already receive the resulting foot positions.
namespace Watch::StrikeMotion
{
    constexpr float MaxShove=.79f, Drag=13.8f;

    struct Reaction
    {
        float x=0,y=0; // remaining displacement
        float size() const { return std::sqrt(x*x+y*y); }
        void add(float dx,float dy,float reach,int kind)
        {
            const float d=std::sqrt(dx*dx+dy*dy);
            if(!std::isfinite(d) || d<.001f || !std::isfinite(reach) || reach<=0) return;
            const float mass=kind==2?2.9f:kind==1?1.26f:1.f;
            const float scale=std::min(MaxShove,reach)/(d*mass);
            x+=dx*scale;
            y+=dy*scale;
            const float total=size();
            if(total>MaxShove/mass)
            {
                const float cap=MaxShove/(mass*total);
                x*=cap;
                y*=cap;
            }
        }

        // A heavy impact interrupts forward travel briefly. Damping is
        // integrated exactly rather than subtracting a fixed amount per tick.
        float move(float& px,float& py,const Wild::Layout* map,const int (&gates)[3],float dt)
        {
            const float left=size();
            if(left<.001f) { x=0; y=0; return 1.f; }
            if(!(dt>0) || !std::isfinite(dt)) return 1.f;
            const float release=1.f-std::exp(-Drag*dt);
            const int steps=1+int(left*release/.048f);
            const float dx=x*release/steps,dy=map ? y*release/steps : 0.f;
            for(int i=0;i<steps;++i)
            {
                float nx=std::clamp(px+dx,map?map->west:0.f,40.f);
                float ny=std::clamp(py+dy,map?-11.f:-6.f,map?11.f:6.f);
                Wild::constrain(nx,ny,px,py,map,gates);
                px=nx;
                py=ny;
            }
            x*=1.f-release;
            y*=1.f-release;
            return 1.f-std::clamp((left-.08f)*2.12f,0.f,.95f);
        }
    };

    // Pellet grouping at the contact site ensures only the portion that
    // landed contributes. Neither precision damage nor burn amplifies force.
    inline float push(int weapon,float damage,float full,bool magic,int element,bool fractured)
    {
        if(magic) return fractured?.398f:element==3?.19f:element==1?.12f:.07f;
        if(weapon>=12) return weapon==15?.77f:weapon==14?.55f:weapon==12?.48f:.35f;
        if(weapon>=6 && weapon<=8) return .59f*std::clamp(damage/std::max(full,1.f),0.f,1.f);
        return weapon==1 || weapon==5 ? .127f:weapon<3?.063f:.031f;
    }
}
