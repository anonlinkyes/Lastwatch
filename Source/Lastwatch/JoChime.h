#pragma once

#include "ArtTypes.h"
#include "JoRhythm.h"
#include <cmath>

namespace Watch::JoChime
{
    // The children left a spoon on a cord as a dinner bell. A second place
    // is still set outside the cookhouse fence. All positions are in metres.
    // Clear the serving window at standing eye height. Move the whole
    // mechanism as one piece so the spoon still strikes the chipped lip.
    inline constexpr float PegX=2.245f, PegY=-11.68f, PegZ=2.45f, Lever=.398f;
    inline constexpr float BowlX=PegX+.310f, BowlZ=PegZ-.395f, Radius=.183f;
    inline constexpr float MarksY=-11.634f;
    inline constexpr unsigned Deep=0x183b62, Blue=0x257dbc, White=0xe0edda, Tin=0x8f9385;
    inline constexpr unsigned Beam=0x553629, Cedar=0x9c6239, Weathered=0x775842, String=0xe1ad66;
    inline constexpr unsigned Coal=0x352e35, Leaf=0x267463, Olive=0x4a8c67, Sun=0xe6b456;

    inline void service(Brush& B)
    {
        B.box(3.12f,-11.736f,1.098f,2.06f,.45f,.085f,Cedar);
        B.box(3.12f,-11.484f,1.098f,2.06f,.08f,.085f,Weathered);
        for(float X : {2.204f,3.956f}) {
            B.box(X,-11.605f,.905f,.125f,.112f,.371f,Beam);
            B.box(X,-11.525f,.92f,.133f,.178f,.115f,Cedar);
            B.box(X,-11.678f,.94f,.085f,.091f,.323f,Weathered,0,0,43);
            B.tube(X,-11.434f,.921f,.039f,.039f,.024f,Tin,0,0,90);
        }
        constexpr float Foot=1.102f, Top=PegZ+.054f;
        B.box(2.185f,-11.829f,(Top+Foot)*.5f,.092f,.095f,Top-Foot,Beam);
        B.box(2.496f,-11.82f,PegZ+.007f,.748f,.124f,.094f,Weathered);
        B.box(2.423f,-11.78f,PegZ+.018f,.064f,.14f,.143f,Tin);
        B.box(2.182f,-11.774f,PegZ-.018f,.091f,.024f,.154f,Cedar);
        B.box(2.185f,-11.829f,1.211f,.111f,.116f,.146f,Deep);
        for(float Z:{1.205f,PegZ-.033f})
            B.tube(2.185f,-11.763f,Z,.037f,.037f,.034f,Tin,0,0,90);
        B.tube(PegX,-11.743f,PegZ,.033f,.033f,.25f,Tin,0,0,90);
        B.tube(PegX,-11.625f,PegZ,.052f,.052f,.017f,Coal,0,0,90);
        for(float S : {-1.f,1.f})
        {
            const float X=BowlX+.072f*S;
            B.tube(X,-11.775f,PegZ-.015f,.023f,.023f,.15f,Tin,0,0,90);
            B.tube(X,-11.723f,PegZ-.127f,.015f,.015f,.233f,String);
            B.tube(X,-11.725f,BowlZ+.177f,.032f,.032f,.048f,Deep);
        }
        // Rolled edge, two layers of cobalt enamel and a hand-painted rim
        // with a chipped crescent. The four scuffs record the long third tap.
        B.ball(BowlX,-11.759f,BowlZ,.356f,.176f,.356f,Deep);
        B.tube(BowlX,-11.703f,BowlZ,2*Radius,2*Radius,.069f,Blue,0,0,90);
        B.tube(BowlX,-11.661f,BowlZ,.331f,.331f,.021f,White,0,0,90);
        B.tube(BowlX,-11.648f,BowlZ,.299f,.299f,.01f,Blue,0,0,90);
        B.tube(BowlX,-11.642f,BowlZ,.282f,.282f,.009f,White,0,0,90);
        for(int I=0;I<4;++I) {
            const float X=BowlX+(I-1.5f)*.05f;
            B.box(X,MarksY,BowlZ,.018f,.009f,I==JoRhythm::Held?.148f:.077f,Deep,0,11.f);
        }
        for(int I=0;I<5;++I)
        {
            const float A=(.61f+.059f*I);
            B.box(BowlX+.168f*std::cos(A),-11.648f,BowlZ+.168f*std::sin(A),
                I==2?.049f:.029f,.017f,.016f,I==1?Tin:Coal,0,A*57.29578f);
        }
        // A faded towel, one empty bowl and the matching short spoon.
        B.box(3.702f,-11.687f,1.15f,.678f,.483f,.022f,Leaf);
        B.box(3.702f,-11.438f,1.002f,.678f,.029f,.313f,Leaf);
        for(int I=0;I<3;++I)
            B.box(3.702f,-11.419f,.902f+.021f*I,.673f,.011f,.012f,I==1?Olive:String);
        for(int I=0;I<11;++I)
            B.box(3.39f+.062f*I,-11.438f,.835f-.002f*(I%4),.047f,.024f,.043f+.009f*(I%4),I%3?Leaf:Olive);
        B.tube(3.64f,-11.675f,1.181f,.211f,.211f,.041f,Deep);
        B.ball(3.64f,-11.675f,1.245f,.302f,.302f,.154f,Blue);
        B.tube(3.64f,-11.675f,1.278f,.306f,.306f,.071f,Blue);
        B.tube(3.64f,-11.675f,1.312f,.322f,.322f,.026f,White);
        B.tube(3.64f,-11.675f,1.328f,.283f,.283f,.01f,Deep);
        B.box(3.922f,-11.663f,1.178f,.028f,.257f,.021f,Tin,9);
        B.ball(3.944f,-11.786f,1.183f,.076f,.118f,.032f,Tin,9);
    }

    inline void spoon(Brush& B)
    {
        B.tube(0,0,0,.063f,.063f,.03f,String,0,0,90);
        B.tube(0,0,-.054f,.017f,.017f,.095f,String);
        B.tube(0,0,-.149f,.03f,.03f,.137f,Weathered);
        for(int I=0;I<3;++I)
            B.tube(0,0,-.114f-.021f*I,.035f,.035f,.013f,String);
        B.box(0,0,-.279f,.02f,.014f,.17f,Tin);
        B.ball(0,0,-Lever,.079f,.037f,.119f,Tin);
        B.ball(0,.014f,-Lever,.061f,.018f,.092f,White);
    }

    // The swing reaches the left lip, rebounds once, then damps away.
    // Use elapsed simulation time so even silent clients see the pattern.
    inline float turn(float Clock,float Since)
    {
        const float Rest=-1.1f+std::sin(Clock*2.53f)*.85f;
        if(Since<0.f || Since>JoRhythm::Repeat) return Rest;
        float Force=0;
        for(int I=0;I<4;++I)
        {
            const float T=Since-JoRhythm::Tap[I];
            if(T<-.067f || T>.366f) continue;
            const float A=T<0 ? std::cos(T*23.44f) :
                std::cos(T*20.f)*std::exp(-T*(I==JoRhythm::Held ? 10.5f:17.f));
            if(std::abs(A)>std::abs(Force)) Force=A;
        }
        return Rest+Force*(12.7f-Rest);
    }
}
