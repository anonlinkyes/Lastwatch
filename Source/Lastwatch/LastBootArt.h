#pragma once

#include "ArtTypes.h"
#include <cmath>

// The blue wool, split-grain timber and copper fittings echo the left
// boot at Bram's shop. The two props reuse existing valley reservations.
namespace Watch::LastBootArt
{
    inline constexpr unsigned Willow=0x58372e, Heart=0xa2623d, Honey=0xc89961, Copper=0xce8e43;
    inline constexpr unsigned Boots=0x6e3926, Indigo=0x154071, Wool=0x297aaf, Edge=0x63c2e3;
    inline constexpr unsigned Dark=0x31252a, Paper=0xe5c88c, Green=0x699546, Teal=0x55c2ac;

    inline void tie(Brush& b,float x,float y,float z)
    {
        // Two tapered ribbons, one trapped beneath the knot.
        b.ball(x,y,z,.089f,.136f,.079f,Wool);
        b.ball(x+.03f,y-.02f,z+.004f,.053f,.047f,.061f,Edge);
        for(int s:{-1,1})
        {
            b.ball(x,y+.067f*s,z+.023f,.037f,.106f,.049f,Wool,0,0,-31.f*s);
            b.ball(x+.015f,y+.081f*s,z+.028f,.021f,.056f,.02f,Indigo,0,0,-31.f*s);
            for(int i=0;i<(s>0 ? 5:4);++i)
            {
                const float v=y+(.049f+.011f*i)*s+.024f*std::sin(i*1.55f);
                const float h=z-.053f-.063f*i;
                b.box(x+.009f*i,v,h,.014f,.061f,.084f,i%2?Wool:Indigo,0,-7.f,9.f*s);
                b.box(x+.01f+.009f*i,v-.022f,h,.008f,.01f,.082f,Edge,0,-7.f,9.f*s);
            }
        }
    }

    inline void prints(Brush& b)
    {
        // Paw impressions in the loose shavings. Two rakes expose the knot.
        for(int i=0;i<3;++i)
        {
            const float x=.34f-i*.079f,y=.15f-i*.09f;
            b.ball(x,y,.045f,.072f,.077f,.017f,Dark);
            for(int toe=-1;toe<=1;++toe)
                b.ball(x-.052f+.011f*std::abs(toe),y+toe*.035f,.046f,.033f,.027f,.015f,Dark);
        }
        for(int s:{-1,1})
            for(int i=0;i<6;++i)
                b.box(.06f+.044f*i,.21f*s+.04f*std::sin(2.f*i),.052f,.092f,.021f,.016f,
                    i%2?Honey:Heart,i*51.f,4.f*s,12.f);
    }

    inline void rack(Brush& b)
    {
        b.box(0,0,.018f,.72f,.61f,.034f,Heart);
        prints(b);
        for(int s:{-1,1})
        {
            b.box(-.1f,.324f*s,.733f,.081f,.076f,1.438f,Willow);
            b.box(-.049f,.324f*s,.772f,.022f,.034f,1.194f,Heart);
            b.box(-.031f,.308f*s,.086f,.433f,.092f,.086f,Willow);
            b.box(.051f,.302f*s,.251f,.038f,.045f,.342f,Heart,0,32.f);
            for(int j=0;j<3;++j) b.box(-.046f,.324f*s,.23f+j*.024f,.104f,.085f,.014f,Copper,0,0,5.f*s);
        }

        // Each pattern has a rounded toe, an inset instep and one narrow
        // heel. The twenty left-foot forms get longer from top to bottom.
        float rise=1.365f;
        for(int row=0;row<4;++row)
        {
            b.box(-.074f,0,rise,.045f,.653f,.052f,Heart);
            for(int col=0;col<5;++col)
            {
                const int i=5*row+col;
                const float scale=.155f+.0082f*i;
                const float y=(col-2)*.115f;
                const float z=rise-.032f;
                const unsigned face=i%3==0 ? Paper : i%3==1 ? Honey:0xcd9657;
                b.tube(.004f,y,rise,.013f,.013f,.141f,Copper,0,90);
                b.box(.016f,y,z-.29f*scale,.026f,.036f,scale*.67f,face,0,0,-4);
                b.ball(.018f,y-.006f,z-.647f*scale,.035f,.05f+.172f*scale,.447f*scale,face);
                b.ball(.019f,y+.007f,z-.13f*scale,.032f,.035f+.1f*scale,.281f*scale,face);
                b.tube(.037f,y+.006f,z-.13f*scale,.018f,.018f,.008f,i==0?Wool:Willow,0,90);
                b.tube(.046f,y+.006f,z-.13f*scale,.009f,.009f,.006f,Copper,0,90);
                b.box(.038f,y-.009f,z-.59f*scale,.007f,.042f,.008f,i==0?Wool:Heart,0,0,6.f);
            }
            rise-=.227f+.038f*row;
        }
        b.box(-.032f,0,1.44f,.276f,.788f,.067f,Willow,0,-6.f);
        for(int i=0;i<5;++i)
            b.box(-.014f,(i-2)*.15f,1.482f,.308f,.141f,.032f,i%2 ? Heart:Honey,0,-6.f);
        b.box(.139f,0,1.444f,.024f,.772f,.072f,Indigo);
        b.box(.149f,0,1.464f,.011f,.773f,.014f,Edge);
        tie(b,.125f,-.289f,1.434f);
        b.box(.13f,.261f,.286f,.036f,.182f,.214f,Paper,0,4.f,-7.f);
        b.tube(.161f,.26f,.367f,.031f,.031f,.014f,Copper,0,90);
        for(int i=0;i<4;++i)
            b.box(.161f,.252f,.33f-.032f*i,.009f,.11f-.012f*(i%3),.007f,Willow,0,0,-6.f);
    }

    inline void beam(Brush& b)
    {
        b.ball(0,0,.018f,.916f,.826f,.062f,Willow);
        prints(b);
        for(int i=0;i<9;++i)
        {
            const float a=i*.74f;
            b.ball(.293f*std::cos(a)-.049f,.328f*std::sin(a),.085f+.023f*(i%3),
                .163f,.134f,.18f,i%2 ? 0x605758:0x968471,17.f*i,0,11.f*i);
        }
        // Split lengthwise, propped on a short pier. Sap still rises
        // through a thin vein in timber cut the year the realms met.
        b.box(-.126f,.074f,.301f,.278f,.664f,.185f,Heart,0,0,-12.f);
        b.box(-.069f,.004f,.424f,.32f,.736f,.244f,Willow,0,0,-12.f);
        b.box(.09f,0,.443f,.021f,.736f,.093f,Heart,0,0,-12.f);
        b.box(.106f,0,.447f,.012f,.72f,.012f,Teal,0,0,-12.f,true);
        for(int i=0;i<7;++i)
        {
            const float h=.58f+.087f*((i*3)%5);
            const float y=-.243f+.047f*i;
            b.box(-.066f,y,.364f+h*.44f,.207f,.045f,h, i%2?Heart:Willow,0,-6.f,7.f);
            b.box(.056f,y-.009f,.42f+h*.49f,.029f,.018f,h*.91f,Honey,0,-6.f,7.f);
            b.cone(-.015f,y+.076f,.377f+.934f*h,.146f,.051f,.151f,i%2 ? Honey:Heart,0,-6.f,7.f);
        }
        // The left boot is still caught under the beam. An open lacing,
        // battered brass eyelets and a tongue folded over the little toe.
        b.ball(.235f,-.119f,.119f,.352f,.207f,.075f,Dark,-11);
        b.ball(.267f,-.127f,.165f,.292f,.202f,.138f,Boots,-11);
        b.ball(.348f,-.14f,.171f,.118f,.189f,.113f,Heart,-11);
        b.tube(.16f,-.1f,.234f,.196f,.188f,.179f,Boots,0,17.f);
        b.tube(.139f,-.108f,.326f,.209f,.205f,.042f,Wool,0,17.f);
        b.tube(.133f,-.108f,.347f,.164f,.164f,.013f,Dark,0,17.f);
        for(int j=0;j<4;++j)
        {
            for(int s:{-1,1}) b.ball(.28f-j*.012f,-.121f+s*.046f,.23f+.021f*j,.021f,.019f,.019f,Copper);
            b.box(.287f-j*.012f,-.121f,.231f+.021f*j,.012f,.093f,.012f,Edge,0,0,j%2?7.f:-7.f);
        }
        for(int i=0;i<4;++i)
        {
            const float y=.125f+i*.047f;
            b.tube(.027f,y,.72f,.019f,.024f,.54f,Honey,0,-6.f,7.f);
            b.ball(.044f,y+.034f,.952f,.039f,.057f,.195f,i%2?Green:Teal,7.f,23.f,34.f);
            b.ball(.032f,y-.014f,.912f,.039f,.058f,.144f,Green,0,16.f,-38.f);
        }
        tie(b,.128f,.146f,1.005f);
    }
}
