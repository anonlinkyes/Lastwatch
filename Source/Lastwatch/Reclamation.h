#pragma once

#include "Valley.h"
#include <algorithm>
#include <cmath>

// Three public worksites per valley. Their state belongs to the watch,
// so arriving late or changing a weapon can never refill the same coffer.
namespace Watch::Reclaim
{
    enum Site { Pine, Vein, Coffer, Count, Board=Count };
    enum Order { Rest, Cut, Mine };
    constexpr int Tool=12;
    constexpr float Reach=2.15f;
    constexpr int Planks=3, Ingots=2, CacheCharges=4;
    inline Wild::Point spot(const Wild::Layout& map,int id)
    {
        return id>=0 && id<Count ? map.works[id] : map.decor[6];
    }
    inline float distance2(const Wild::Layout& map,int id,float x,float y)
    {
        const auto p=spot(map,id);
        return Wild::Detail::length2(x-p.x,y-p.y);
    }
    inline bool facing(const Wild::Layout& map,int id,float x,float y,float yaw)
    {
        if(!std::isfinite(yaw)) return false;
        const auto p=spot(map,id);
        const float dx=p.x-x, dy=p.y-y;
        const float d2=Wild::Detail::length2(dx,dy);
        if(d2>Reach*Reach || d2<.01f) return false;
        const float angle=yaw*.01745329252f;
        return dx*std::cos(angle)+dy*std::sin(angle)>=.7071f*std::sqrt(d2);
    }
    inline int nearby(const Wild::Layout& map,float x,float y)
    {
        for(int i=0;i<=Board;++i)
            if(distance2(map,i,x,y)<Reach*Reach) return i;
        return -1;
    }
    // One queued order per watch. Paid at the next dawn, never on the
    // vote. An order can be changed or cancelled until night begins.
    struct Stores
    {
        int stage[Count]={};
        int order=Rest, iron=0;
        int delivered=Rest;
        bool valid() const
        {
            for(int n:stage) if(n<0 || n>2) return false;
            return order>=Rest && order<=Mine && iron>=0 && iron<=63 &&
                   delivered>=Rest && delivered<=Mine;
        }
        void rotate() { order=(order+1)%3; }
        void dawn(int& wood)
        {
            delivered=order;
            order=Rest;
            if(delivered==Cut) wood=std::min(65535,wood+2);
            if(delivered==Mine) iron=std::min(63,iron+1);
        }
        bool strike(int id,int& wood)
        {
            if(id<0 || id>=Count || stage[id]>=2) return false;
            if(++stage[id]==2)
            {
                if(id==Pine) wood=std::min(65535,wood+Planks);
                else iron=std::min(63,iron+(id==Vein?Ingots:1));
            }
            return true;
        }
        int pack() const
        {
            return stage[Pine]|(stage[Vein]<<2)|(stage[Coffer]<<4)|(order<<6)|(iron<<8)|(delivered<<14);
        }
        bool read(int value)
        {
            if(value<0 || value>65535) return false;
            Stores out;
            for(int i=0;i<Count;++i) out.stage[i]=(value>>(2*i))&3;
            out.order=(value>>6)&3;
            out.iron=(value>>8)&63;
            out.delivered=value>>14;
            if(!out.valid()) return false;
            *this=out;
            return true;
        }
    };
}
