#pragma once

#include "ArtTypes.h"
#include "WillPenny.h"
#include <cmath>

namespace Watch::PennyArt
{
    // The near rail ends at x=-.22. Leave both the hanging trout and the
    // sights above the rail clear. A polished face points into the village.
    inline constexpr float X=-.393f, Z=.527f;
    inline constexpr unsigned Iron=0x372c2c, Copper=0xce8e43, Edge=0xffca82, Thread=0xa12a25;
    inline constexpr unsigned Inlay[]={0xffdf7e,0xff712f,0x69ddff,0xc69cff,0xff4259};
    inline constexpr float Degree=.01745329252f;

    inline void hook(Brush& b)
    {
        b.box(-.193f,0,.739f,.081f,.134f,.163f,Iron);
        b.box(-.285f,0,.819f,.309f,.074f,.043f,Copper);
        b.box(-.392f,0,.798f,.064f,.077f,.084f,Iron);
        b.tube(-.168f,0,.845f,.052f,.052f,.034f,Iron);
        b.tube(X,0,.728f,.017f,.017f,.125f,Thread);
        for(int i=0;i<4;++i)
            b.tube(-.412f,0,.791f+i*.009f,.056f,.057f,.014f,i==2?Edge:Thread);
        b.tube(X,0,.746f,.037f,.037f,.028f,Copper);
        for(float side:{-1.f,1.f})
            b.box(-.407f,side*.039f,.767f,.014f,.014f,.099f,Thread,0,0,-side*48);
    }

    inline void face(Brush& b,int family)
    {
        if(!Penny::known(family)) return;
        const unsigned ink=Inlay[family];
        const auto disk=[&](float x,float r,float depth,unsigned dye)
        {
            b.tube(x,0,0,2*r,2*r,depth,dye,0,90);
        };
        disk(0,.154f,.028f,Copper);
        disk(-.015f,.146f,.011f,Edge);
        disk(-.022f,.129f,.008f,Iron);
        disk(.015f,.139f,.008f,Iron);
        disk(.021f,.123f,.007f,Copper);
        // Nicks in the rolled rim and a pair of hammered lugs on the cord.
        for(int i=0;i<18;++i)
        {
            const float t=(i*20.f+4.f)*Degree;
            b.tube(-.021f,.138f*std::cos(t),.138f*std::sin(t),.012f,.012f,.005f,i%4 ? Copper:Iron,0,90);
        }
        b.tube(0,0,.155f,.062f,.062f,.044f,Copper,0,90);
        b.tube(0,0,.155f,.035f,.035f,.047f,Iron,0,90);
        b.tube(0,0,.161f,.019f,.019f,.048f,Thread,0,90);

        // Tails. All five carry the same little ferry on the worn side.
        b.box(.027f,0,-.033f,.008f,.137f,.042f,Iron);
        b.box(.027f,.009f,.015f,.008f,.013f,.119f,Iron);
        b.box(.027f,.04f,.055f,.008f,.053f,.025f,Iron);
        for(float side:{-1.f,1.f})
        {
            b.box(.027f,side*.072f,-.033f,.008f,.022f,.052f,Iron,0,0,-side*32);
            b.box(.027f,side*.043f,-.074f,.008f,.066f,.01f,Iron,0,0,side*4);
        }

        // Heads. The five enamel shapes follow the marks in Mira's book.
        const auto stroke=[&](float u,float v,float a,float d)
        {
            constexpr float scale=.099f;
            const float dy=a-u,dz=v-d;
            b.box(-.032f,.5f*(u+a)*scale,-.5f*(v+d)*scale,.012f,
                std::sqrt(dy*dy+dz*dz)*scale+.007f,.013f,ink,0,0,std::atan2(-dz,dy)/Degree,true);
        };
        if(family==Penny::Ward)
        {
            for(float s:{-1.f,1.f})
            {
                stroke(0,-.87f,.78f*s,-.57f);
                stroke(.78f*s,-.57f,.58f*s,.33f);
                stroke(.58f*s,.33f,0,.92f);
            }
            b.box(-.031f,0,.015f,.014f,.032f,.032f,ink,0,0,45,true);
        }
        else if(family==Penny::Ice)
        {
            for(int i=0;i<6;++i)
            {
                const float t=Degree*(i*60.f-30.f), c=std::cos(t),s=std::sin(t);
                stroke(0,0,c,s);
                for(float h:{-.22f,.22f}) stroke(.56f*c,.56f*s,.78f*c-s*h,.78f*s+c*h);
            }
        }
        else if(family==Penny::Lightning)
        {
            stroke(.45f,-.96f,-.67f,.13f); stroke(-.67f,.13f,.12f,.13f);
            stroke(.12f,.13f,-.39f,1); stroke(-.39f,1,.68f,-.19f);
            stroke(.68f,-.19f,.03f,-.19f); stroke(.03f,-.19f,.45f,-.96f);
        }
        else
        {
            for(int i=0;i<8;++i)
            {
                const float t=i*22.5f*Degree,q=t+22.5f*Degree;
                stroke(.66f*std::cos(t),.21f+.66f*std::sin(t),.66f*std::cos(q),.21f+.66f*std::sin(q));
            }
            stroke(.66f,.21f,0,-.99f);
            if(family==Penny::Fire)
            {
                stroke(0,-.99f,-.24f,-.12f); stroke(-.24f,-.12f,-.52f,-.43f); stroke(-.52f,-.43f,-.66f,.21f);
                stroke(-.23f,.8f,0,.19f); stroke(.29f,.78f,0,.19f);
            }
            else
            {
                stroke(-.66f,.21f,0,-.99f);
                stroke(-.38f,.21f,-.28f,.46f); stroke(-.28f,.46f,-.04f,.55f);
            }
        }
    }

    inline int position(const Match& world,int family)
    {
        const int lane=Penny::laneOf(world,family);
        return lane>=0 && world.gates[lane]>0 ? lane : -1;
    }
}
