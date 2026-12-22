#pragma once

#include "ArtTypes.h"
#include "KitchenGarden.h"

namespace Watch::KitchenGarden
{
    // Local to the turned bed. Both faces carry the same carved symbol,
    // so the choice reads from the path or the back fence. The roots and
    // grubs tin are part of the underlying plot and stay after planting.
    inline void build(Brush& b,int crop)
    {
        constexpr unsigned Bark=0x624230, Oak=0x98603a, Edge=0xc18a52, Pitch=0x39261e;
        constexpr unsigned Gold=0xf1ae44, Sun=0xf8d786, Jade=0x168c86, Blue=0x55e9e1;
        constexpr unsigned RushLeaf=0x758531, MintLeaf=0x237161;
        for(int patch=Rush;patch<=Mint;++patch)
        {
            const bool blue=patch==Mint;
            const float x=signX(patch)-X;
            const unsigned trim=blue?Jade:Gold,ink=blue?Blue:Sun;
            b.box(x,0,.494f,.063f,.083f,.796f,Bark);
            b.box(x-.018f,-.005f,.459f,.012f,.087f,.53f,Oak);
            b.box(x,0,.766f,.403f,.069f,.332f,Oak);
            b.box(x,0,.771f,.36f,.077f,.278f,blue?0x143749:0x552917);
            b.box(x,0,.945f,.426f,.108f,.041f,Edge,0,blue?2.f:-2.f);
            b.box(x+.013f,0,.96f,.409f,.042f,.033f,trim);
            b.box(x,0,.602f,.41f,.076f,.026f,trim);
            for(float side:{-1.f,1.f})
            {
                const float y=.046f*side;
                for(float end:{-1.f,1.f})
                    b.ball(x+.174f*end,y,.766f,.022f,.016f,.023f,Edge);
                if(blue)
                {
                    // A glass lamp between two broad leaves.
                    b.box(x,y,.799f,.105f,.016f,.105f,ink,0,45,0,true);
                    b.box(x,y,.708f,.092f,.018f,.022f,ink);
                    for(float end:{-1.f,1.f})
                    {
                        b.ball(x+.082f*end,y,.706f,.104f,.021f,.045f,ink,0,36.f*end);
                        b.box(x+.093f*end,y,.828f,.041f,.014f,.015f,Blue,0,17.f*end);
                    }
                }
                else
                {
                    // Two bound rails crossed by a diagonal brace.
                    for(float end:{-1.f,1.f})
                    {
                        b.box(x+.098f*end,y,.768f,.031f,.019f,.21f,ink);
                        b.box(x,y,.768f+.067f*end,.251f,.021f,.027f,ink);
                    }
                    b.box(x,y+.006f*side,.768f,.235f,.016f,.022f,Gold,0,34.f);
                }
            }
            for(int i=0;i<3;++i)
                b.tube(x,0,.529f+.019f*i,.109f,.116f,.018f,crop==patch?trim:Pitch,0,i-1.f);
            if(crop!=patch) continue;
            b.box(x+.101f,0,.523f,.209f,.034f,.056f,trim,0,-14.f);
            b.box(x+.135f,.014f,.464f,.091f,.035f,.051f,trim,0,39.f);
            for(int i=0;i<6;++i)
            {
                const float y=(i<3 ? -.684f:.151f)+.191f*(i%3);
                const float stem=x+.082f*(i%2 ? 1.f:-1.f);
                const float height=.21f+.037f*((5*i)%4),tip=.157f+height;
                b.tube(stem,y,.149f+height*.5f,.021f,.019f,height,blue?MintLeaf:RushLeaf);
                for(float side:{-1.f,1.f})
                {
                    const float dx=.068f*side;
                    b.ball(stem+dx,y,tip-.083f,.18f,blue?.092f:.035f,.029f,
                        blue?MintLeaf:RushLeaf,side*(8+i*3),side*(blue?21.f:52.f));
                    b.ball(stem+dx*.71f,y,tip-.031f,.136f,blue?.068f:.032f,.027f,
                        blue?Jade:0x9da040,-side*28.f,side*43.f);
                }
                if(blue)
                {
                    for(int petal=0;petal<3;++petal)
                        b.ball(stem,y,tip+.038f,.109f,.034f,.036f,petal?Jade:Blue,petal*60.f);
                    b.ball(stem,y,tip+.059f,.043f,.041f,.048f,Blue,0,0,0,true);
                }
                else
                {
                    b.ball(stem,y,tip+.035f,.044f,.048f,.155f,Gold,0,8.f-i*3);
                    for(int j=0;j<3;++j)
                        b.ball(stem+(j%2?.017f:-.017f),y,tip+.015f+j*.034f,.032f,.039f,.052f,Sun,0,19.f);
                }
            }
        }
    }
}
